#include "pid.h"
#include "estado.h"

static float pidMedidaAnteriorA = 0.0f;
static bool pidTemMedidaAnterior = false;

// ============================================================================
// PID de corrente — movido de src/main.cpp na Fase A3 (mecânica).
// ============================================================================

// ============================================================================
// PID DE CORRENTE — loop de controle NORMAL da aplicação (produção + bancada).
// O setpoint deriva do alvo percentual: sp_A = alvo% × I nominal. Durante a
// sessão de Limpeza de Eletrodos, o setpoint passa a LIMPEZA_INOM_A.
// Atua somente com potência liberada, leitura INA válida, alvo > 0, sem falha,
// sem inversão pendente.
// ============================================================================
void pidResetar() {
    pidIntegral = 0.0f;
    pidMedidaAnteriorA = 0.0f;
    pidTemMedidaAnterior = false;
    msUltimoPid = 0;
}

// Setpoint efetivo do PID em ampères (derivado do alvo percentual da FSM)
float pidSetpointEfetivoA() {
    if (limpezaSessaoAtiva) return limpezaInomA; // sessão de limpeza: corrente elevada
    return ((float)correnteRampaPct / 100.0f) * pidINominalA;
}

// Um passo do PID (chamado a cada rampaPassoMs). Retorna o duty 0-100%.
uint8_t pidPasso(float medidaA) {
    unsigned long agora = millis();
    if (msUltimoPid == 0) msUltimoPid = agora;
    float dt = (agora - msUltimoPid) / 1000.0f;
    if (dt <= 0.0001f) dt = 0.05f;
    msUltimoPid = agora;

    float erro = pidSetpointEfetivoA() - medidaA;
    // Derivada sobre a medição: evita o pico derivativo causado por degrau no setpoint.
    float dMedida = pidTemMedidaAnterior ? (medidaA - pidMedidaAnteriorA) / dt : 0.0f;
    pidMedidaAnteriorA = medidaA;
    pidTemMedidaAnterior = true;

    // Anti-windup condicional: não integra mais para dentro de uma saturação.
    float saidaSemNovaIntegral = pidKp * erro + pidKi * pidIntegral - pidKd * dMedida;
    bool saturandoAlto = (saidaSemNovaIntegral >= 100.0f && erro > 0.0f);
    bool saturandoBaixo = (saidaSemNovaIntegral <= 0.0f && erro < 0.0f);
    if (!saturandoAlto && !saturandoBaixo) pidIntegral += erro * dt;

    // Mantém um limite numérico para a parcela integral.
    float limIntegral = (pidKi > 0.01f) ? (100.0f / pidKi) : 1000.0f;
    if (pidIntegral > limIntegral) pidIntegral = limIntegral;
    if (pidIntegral < -limIntegral) pidIntegral = -limIntegral;

    float u = pidKp * erro + pidKi * pidIntegral - pidKd * dMedida;
    if (u < 0.0f) u = 0.0f;
    if (u > 100.0f) u = 100.0f;
    return (uint8_t)u;
}

bool pidPodeAtuar() {
    if (IonizadorConfig::MODO_CARACTERIZACAO_CELULA) return false;
#if FIRMWARE_ENGENHARIA
    if (pidMalhaAbertaTeste) return false; // teste A/B de bancada: malha aberta
#endif
    return saidaPotenciaHabilitada && leituraSensorValida &&
           correnteRampaPct > 0 && !emDeadTimeInversao &&
           (estadoSistema == SystemState::RAMP_UP ||
            estadoSistema == SystemState::RUNNING ||
            estadoSistema == SystemState::RAMP_DOWN);
}
