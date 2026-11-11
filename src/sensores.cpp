#include "sensores.h"
#include "estado.h"
#include "hw_ina226.h"
#include "hw_ntc.h"
#include "fluxo_termico.h"
#include "protecoes.h"
#include "persistencia.h"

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

    if (IonizadorConfig::DESATIVAR_INA_TEMPORARIAMENTE) {
        leituraSensorValida = false;
    } else {
        // Política de falha do barramento fica AQUI (Fase B): o driver apenas reporta.
        if (lerINA226(sensorTensaoV, sensorCorrenteA) == LeituraINA::FALHA_PERSISTENTE) {
            registrarFalha("E_I2C_FAILURE", "Falha de comunicacao I2C persistente no INA226");
        }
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
        (millis() - msUltimaMudancaSensor >= protSensorFreezeMs)) {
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
        sensorTemperaturaC = calcularTempNTC_C(rawTemp, tempPlausivel, ntcBetaK);
        // Plausibilidade: leitura nos extremos indica sensor aberto/curto-circuito
        sensorTempInvalido = !tempPlausivel; // extremos do ADC ou T fora da faixa calculada
    } else {
        sensorTemperaturaC = IonizadorConfig::TEMP_FALLBACK_PADRAO_C;
        sensorTempInvalido = false;
    }

    // Leitura do NTC do terminal (fluxo indireto, lado seco — GPIO 34).
    // Usa o mesmo divisor/conversão Beta do NTC principal e o mesmo flag
    // opcional (sensor_temp_ativo): com o sensor principal desligado, o
    // monitor de fluxo térmico fica inerte (fallback neutro 25 °C).
    sensorTermHabilitado = sensorTempHabilitado;
    if (sensorTermHabilitado) {
        int rawTerm = analogRead(IonizadorConfig::PIN_SENSOR_TERM_NTC);
        bool termPlausivel = false;
        float tTerm = calcularTempNTC_C(rawTerm, termPlausivel, ntcBetaK);
        fluxoTermicoInvalido = !termPlausivel;
        fluxoTermicoAmostra(tTerm);
    } else {
        fluxoTermicoInvalido = false;
        fluxoTermicoAmostra(IonizadorConfig::TEMP_FALLBACK_PADRAO_C);
    }

    // Monitoramento da Resistência da Célula (R = V / I) por polaridade
    bool potenciaValidaParaResistencia = (sensorCorrenteA >= IonizadorConfig::RESISTIVIDADE_CORRENTE_MIN_A &&
                                          sensorTensaoV > IonizadorConfig::RESISTIVIDADE_TENSAO_MIN_V);

    if (potenciaValidaParaResistencia) {
        resistividadeOhm = sensorTensaoV / sensorCorrenteA;

        // Atualiza a EMA da polaridade em uso (alpha por polaridade, Engenharia)
        if (polaridadeDireta) {
            resistividadeMediaDiretaOhm = (resistividadeMediaDiretaOhm * (1.0f - resistenciaAlphaDireta)) +
                                          (resistividadeOhm * resistenciaAlphaDireta);
            resistividadeMediaOhm = resistividadeMediaDiretaOhm; // compatibilidade com relatórios existentes
        } else {
            resistividadeMediaReversaOhm = (resistividadeMediaReversaOhm * (1.0f - resistenciaAlphaReversa)) +
                                           (resistividadeOhm * resistenciaAlphaReversa);
            resistividadeMediaOhm = resistividadeMediaReversaOhm; // compatibilidade com relatórios existentes
        }

        // Calibração automática na primeira inicialização:
        // acumula tempo de ionização válida até atingir o mínimo configurado
        // (padrão 1 hora). Somente depois travamos a referência de linha de tendência.
        if (!resistividadeCalibrado) {
            msIonizacaoParaCalibracao += 100; // leitura a 10 Hz -> +100 ms por ciclo
            unsigned long msMinimo = (unsigned long)(resistenciaTempoCalibH * 3600.0f * 1000.0f);
            if (msIonizacaoParaCalibracao >= msMinimo) {
                resistividadeCalibrado = true;
                Serial.printf("[RESISTENCIA] Calibracao completa: %lu ms de ionizacao valida. "
                              "Referencia direta=%.1f Ohm, reversa=%.1f Ohm.\n",
                              msIonizacaoParaCalibracao, resistividadeMediaDiretaOhm, resistividadeMediaReversaOhm);
                // Marca como sujo para a task de rede gravar na NVS
                nvsMarcarSujo();
            }
        }

        // Desvio percentual em relação à média da polaridade em uso
        float mediaRef = polaridadeDireta ? resistividadeMediaDiretaOhm : resistividadeMediaReversaOhm;
        if (mediaRef > 0.01f) {
            divergenciaResistividadePct = (fabsf(resistividadeOhm - mediaRef) / mediaRef) * 100.0f;
            alarmeResistividadeDivergente = (divergenciaResistividadePct > resistenciaLimiarDivPct);
        }

        // Delta entre polaridades (saúde assimétrica dos eletrodos)
        if (resistividadeMediaDiretaOhm > 0.01f && resistividadeMediaReversaOhm > 0.01f) {
            float mediaDasDuas = (resistividadeMediaDiretaOhm + resistividadeMediaReversaOhm) * 0.5f;
            deltaPolaridadePct = (fabsf(resistividadeMediaDiretaOhm - resistividadeMediaReversaOhm) / mediaDasDuas) * 100.0f;
            alarmePolaridadeDivergente = (deltaPolaridadePct > resistenciaLimiarDeltaPolPct);
        } else {
            deltaPolaridadePct = 0.0f;
            alarmePolaridadeDivergente = false;
        }
    } else {
        resistividadeOhm = 0.0f;
        divergenciaResistividadePct = 0.0f;
        deltaPolaridadePct = 0.0f;
        alarmeResistividadeDivergente = false;
        alarmePolaridadeDivergente = false;
    }
}
