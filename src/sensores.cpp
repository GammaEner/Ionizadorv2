#include "sensores.h"
#include "estado.h"
#include "hw_ina226.h"
#include "hw_ntc.h"
#include "protecoes.h"

// ============================================================================
// Leitura de sensores — movida de src/main.cpp na Fase A3 (mecânica).
// ============================================================================

// ============================================================================
// MÁQUINAS DE ESTADO NÃO-BLOQUEANTES
// ============================================================================

PerifericosConfig obterPerifericosAtivos() {
    return configPerifericos; // mesma configuração para Manual e Semanal
}

void atualizarLeiturasSensores() {
    if (millis() - msUltimaLeituraSensores < 100) return; // 10 Hz
    msUltimaLeituraSensores = millis();

    // Política de falha do barramento fica AQUI (Fase B): o driver apenas reporta.
    if (lerINA226(sensorTensaoV, sensorCorrenteA) == LeituraINA::FALHA_PERSISTENTE) {
        registrarFalha("E_I2C_FAILURE", "Falha de comunicacao I2C persistente no INA226");
    }

    // Detecção de leitura congelada: com potência aplicada, um par V/I bit-exato
    // sem variação por tempo excessivo indica registrador travado do INA226.
    // O baseline é reiniciado no instante em que a potência passa a ser aplicada.
    bool potenciaAtiva = saidaPotenciaHabilitada && correnteAtualPct > 0;
    if (potenciaAtiva && !potenciaEstavaAtiva) {
        msUltimaMudancaSensor = millis();
    }
    potenciaEstavaAtiva = potenciaAtiva;

    if (leituraSensorValida && potenciaAtiva &&
        (millis() - msUltimaMudancaSensor >= IonizadorConfig::SENSOR_FREEZE_TIMEOUT_MS)) {
        leituraSensorValida = false;
        registrarFalha("E_SENSOR_FREEZE", "Leitura do INA226 congelada com potencia aplicada");
        return; // não propaga dados suspeitos para os cálculos
    }

    // Consulta configuração do modo ativo (Manual vs Semanal)
    PerifericosConfig per = obterPerifericosAtivos();
    sensorTempHabilitado = per.sensor_temp_ativo;

    // Leitura da Temperatura (Opcional com Fallback Neutro a 25.0 °C)
    if (sensorTempHabilitado) {
        int rawTemp = analogRead(IonizadorConfig::PIN_SENSOR_TEMP);
        bool tempPlausivel = false;
        sensorTemperaturaC = calcularTempNTC_C(rawTemp, tempPlausivel);
        // Plausibilidade: leitura nos extremos indica sensor aberto/curto-circuito
        sensorTempInvalido = !tempPlausivel; // extremos do ADC ou T fora da faixa calculada
    } else {
        sensorTemperaturaC = IonizadorConfig::TEMP_FALLBACK_PADRAO_C;
        sensorTempInvalido = false;
    }

    // Monitoramento da Resistividade da Célula (R = V / I)
    if (sensorCorrenteA >= IonizadorConfig::RESISTIVIDADE_CORRENTE_MIN_A && sensorTensaoV > 3.0f) {
        resistividadeOhm = sensorTensaoV / sensorCorrenteA;

        // Atualização da Média Móvel Exponencial (EMA)
        resistividadeMediaOhm = (resistividadeMediaOhm * (1.0f - IonizadorConfig::RESISTIVIDADE_ALPHA_MEDIA)) +
                                (resistividadeOhm * IonizadorConfig::RESISTIVIDADE_ALPHA_MEDIA);

        // Desvio percentual em relação à média de referência
        if (resistividadeMediaOhm > 0.01f) {
            divergenciaResistividadePct = (fabsf(resistividadeOhm - resistividadeMediaOhm) / resistividadeMediaOhm) * 100.0f;
            alarmeResistividadeDivergente = (divergenciaResistividadePct > IonizadorConfig::RESISTIVIDADE_DIVERGENCIA_LIMIAR_PCT);
        }
    } else {
        resistividadeOhm = 0.0f;
        divergenciaResistividadePct = 0.0f;
    }
}
