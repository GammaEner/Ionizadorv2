#include "protecoes.h"
#include "estado.h"
#include "hw_potencia.h"
#include "limpeza.h"
#include "diagnostico.h"
#include <string.h>

// ============================================================================
// Proteções e auditoria — movidas de src/main.cpp na Fase A3 (mecânica).
// ============================================================================

void verificarProtecoes() {
    if (millis() - msUltimoLoopProtecoes < 100) return;
    msUltimoLoopProtecoes = millis();

    if (estadoSistema == SystemState::FAULT) {
        digitalWrite(IonizadorConfig::PIN_LED_FALHA, HIGH);
        return;
    }

    // Estado de espera térmica: potência já cortada; aguarda resfriamento (rearme automático)
    if (estadoSistema == SystemState::OVERTEMP_HOLD) {
        digitalWrite(IonizadorConfig::PIN_LED_FALHA, HIGH);
        return;
    }

    // Proteção de sobrecorrente: só avaliada com leitura INA226 confiável.
    // A tensão lida pelo INA226 é o barramento variável pós-buck, portanto
    // não é usada para inferir subtensão/sobretensão da fonte de 12 V.
    if (leituraSensorValida) {
        if (sensorCorrenteA > protCorrenteMaxA) {
            registrarFalha("E_OVERCURRENT", "Sobrecorrente no circuito (>1.5A)");
            return;
        }

    }

    // 4. Proteção Térmica (se sensor de temperatura estiver habilitado)
    // 4a. Sensor fora da faixa plausível (aberto/curto): não é seguro operar às cegas
    if (sensorTempHabilitado && sensorTempInvalido) {
        registrarFalha("E_TEMP_SENSOR", "Sensor de temperatura fora da faixa plausivel");
        return;
    }
    // 4b. Sobretemperatura: entra em espera térmica com rearme automático (histerese).
    // Não é uma falha latcheada: ao esfriar abaixo de TEMP_AUTO_RESET_C_PADRAO, retoma sozinho.
    if (sensorTempHabilitado && sensorTemperaturaC > protTempMaxC) {
        Serial.println("[TEMP] Sobretemperatura. Potencia cortada; aguardando resfriamento (rearme automatico).");
        correnteRampaPct = 0;
        correnteAtualPct = 0;
        aplicarSaidaPotencia(0);
        desligarXL4015();
        estadoSistema = SystemState::OVERTEMP_HOLD;
        digitalWrite(IonizadorConfig::PIN_LED_FALHA, HIGH);
        return;
    }

    digitalWrite(IonizadorConfig::PIN_LED_FALHA, LOW);
}

void registrarFalha(const char* codigo, const char* motivo) {
    if (modoTransicaoPendente) {
        modoUsuario = modoTransicaoDestino;
        modoTransicaoPendente = false;
        modoTransicaoPurgaPendente = false;
    }
    estadoSistema = SystemState::FAULT;
    codigoFalhaAtiva = codigo;
    mensagemFalhaAtiva = motivo;

    // Registra a condicao observada antes do corte para preservar corrente,
    // PWM e estado das saidas no instante em que a protecao atuou.
    diagnosticoRegistrarEvento(codigo, motivo);

    // Intertravamento de Segurança: Modo Choque desativado imediatamente em caso de qualquer falha
    if (modoLimpezaAtivo) {
        cancelarLimpeza(true);
        Serial.println("[LIMPEZA INTERTRAVAMENTO] Limpeza cancelada por registro de falha.");
    }

    // Corte imediato de potência
    correnteTargetPct = 0;
    correnteRampaPct = 0;
    correnteAtualPct = 0;
    modoManualFuncaoAtiva = false;
    emDeadTimeInversao = false; // cancela inversão pendente (evita flip após reset com potência)
    aplicarSaidaPotencia(0);
    desligarXL4015();
    // Desliga a bomba auxiliar em qualquer falha
    bombaLigada = false;
    digitalWrite(IonizadorConfig::PIN_RELE_BOMBA, IonizadorConfig::RELE_BOMBA_NIVEL_DESLIGADO);

    digitalWrite(IonizadorConfig::PIN_LED_FALHA, HIGH);

    // Grava registro na tabela circular de auditoria (até 50 na SRAM)
    RegistroFalhaAuditoria &reg = historicoFalhas[indiceHistoricoFalhas];
    reg.timestamp_s = (uint32_t)(millis() / 1000);
    snprintf(reg.codigo, sizeof(reg.codigo), "%s", codigo);
    snprintf(reg.motivo, sizeof(reg.motivo), "%s", motivo);
    reg.tensao_v = sensorTensaoV;
    reg.corrente_a = sensorCorrenteA;
    reg.temperatura_c = sensorTemperaturaC;
    reg.resistividade_ohm = resistividadeOhm;
    reg.fluxo_detectado = true; // fluxostato removido: campo mantido por compatibilidade
    reg.modo_operacao = (uint8_t)modoAtivo;

    indiceHistoricoFalhas = (indiceHistoricoFalhas + 1) % IonizadorConfig::MAX_HISTORICO_FALHAS;
    if (totalFalhasRegistradas < IonizadorConfig::MAX_HISTORICO_FALHAS) {
        totalFalhasRegistradas++;
    }

    Serial.printf("[FALHA DISPARADA] %s: %s (V=%.1f, A=%.2f, T=%.1f, R=%.1f, Modo=%d)\n",
                  codigo, motivo, sensorTensaoV, sensorCorrenteA, sensorTemperaturaC, resistividadeOhm,
                  reg.modo_operacao);
}

void aplicarResetFalha() {
    if (estadoSistema != SystemState::FAULT) return;

    // O reset sempre inicia com as saídas desenergizadas. Com potência cortada,
    // tensão baixa na célula é esperada e não deve impedir a recuperação.
    correnteTargetPct = 0;
    correnteRampaPct = 0;
    correnteAtualPct = 0;
    modoManualFuncaoAtiva = false;
    emDeadTimeInversao = false;
    aplicarSaidaPotencia(0);
    desligarXL4015();
    bombaLigada = false;
    digitalWrite(IonizadorConfig::PIN_RELE_BOMBA, IonizadorConfig::RELE_BOMBA_NIVEL_DESLIGADO);

    // Falta de tensão da bomba é um erro do feedback AC da bomba, não da leitura
    // INA da célula; após desligar as saídas, esse feedback ausente é esperado.
    const bool segurancaEletricaINA = leituraSensorValida &&
                      sensorCorrenteA <= protCorrenteMaxA;
    // Quando o INA foi explicitamente desativado em config.h para testes de
    // bancada, exigir leitura válida tornaria impossível sair de FAULT mesmo
    // com a potência cortada. O bypass só existe nesse modo de compilação;
    // em operação normal, a confirmação elétrica do INA continua obrigatória.
    const bool resetSemINAEmBancada =
        !leituraSensorValida && IonizadorConfig::DESATIVAR_INA_TEMPORARIAMENTE;
    const bool eletricoOk = segurancaEletricaINA || resetSemINAEmBancada;
    const bool termicoOk = !configPerifericos.sensor_temp_ativo ||
                     (!sensorTempInvalido && sensorTemperaturaC < protTempAutoResetC);

    if (eletricoOk && termicoOk) {
        estadoSistema = SystemState::OFF;
        codigoFalhaAtiva = nullptr;
        mensagemFalhaAtiva = nullptr;
        digitalWrite(IonizadorConfig::PIN_LED_FALHA, LOW);
        diagnosticoRegistrarEvento("RESET", "Falha limpa; sistema em standby");
        Serial.println("[RESET] Falha limpa com sucesso. Sistema em Standby.");
    } else {
        Serial.printf("[RESET RECUSADO] Confirmacao ausente: INA=%s temp=%s (T=%.1f C, invalido=%s, limite=%.1f C).\n",
                      eletricoOk ? "OK" : "PENDENTE",
                      termicoOk ? "OK" : "PENDENTE",
                      sensorTemperaturaC,
                      sensorTempInvalido ? "sim" : "nao",
                      protTempAutoResetC);
    }
}

// Registra evento informativo no histórico circular de auditoria (SEM alterar o estado;
// ao contrário de registrarFalha, não latcheia FAULT nem corta potência)
void registrarEventoAuditoria(const char* codigo, const char* motivo) {
    diagnosticoRegistrarEvento(codigo, motivo);
    RegistroFalhaAuditoria &reg = historicoFalhas[indiceHistoricoFalhas];
    reg.timestamp_s = (uint32_t)(millis() / 1000);
    snprintf(reg.codigo, sizeof(reg.codigo), "%s", codigo);
    snprintf(reg.motivo, sizeof(reg.motivo), "%s", motivo);
    reg.tensao_v = sensorTensaoV;
    reg.corrente_a = sensorCorrenteA;
    reg.temperatura_c = sensorTemperaturaC;
    reg.resistividade_ohm = resistividadeOhm;
    reg.fluxo_detectado = true; // fluxostato removido: campo mantido por compatibilidade
    reg.modo_operacao = (uint8_t)modoAtivo;
    indiceHistoricoFalhas = (indiceHistoricoFalhas + 1) % IonizadorConfig::MAX_HISTORICO_FALHAS;
    if (totalFalhasRegistradas < IonizadorConfig::MAX_HISTORICO_FALHAS) totalFalhasRegistradas++;
}
