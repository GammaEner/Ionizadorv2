#include "pid.h"
#include "estado.h"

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
    pidErroAnterior = 0.0f;
    msUltimoPid = 0;
}

// Setpoint efetivo do PID em ampères (derivado do alvo percentual da FSM)
static float pidSetpointEfetivoA() {
    if (limpezaSessaoAtiva) return limpezaInomA; // sessão de limpeza: corrente elevada
    return ((float)correnteTargetPct / 100.0f) * pidINominalA;
}

// Um passo do PID (chamado a cada rampaPassoMs). Retorna o duty 0-100%.
uint8_t pidPasso() {
    unsigned long agora = millis();
    if (msUltimoPid == 0) msUltimoPid = agora;
    float dt = (agora - msUltimoPid) / 1000.0f;
    if (dt <= 0.0001f) dt = 0.05f;
    msUltimoPid = agora;

    float erro = pidSetpointEfetivoA() - sensorCorrenteA;
    float dErro = (erro - pidErroAnterior) / dt;
    pidErroAnterior = erro;

    // Anti-windup: limita o termo integral ao que satura a saída sozinho
    pidIntegral += erro * dt;
    float limIntegral = (pidKi > 0.01f) ? (100.0f / pidKi) : 1000.0f;
    if (pidIntegral > limIntegral) pidIntegral = limIntegral;
    if (pidIntegral < -limIntegral) pidIntegral = -limIntegral;

    float u = pidKp * erro + pidKi * pidIntegral + pidKd * dErro;
    if (u < 0.0f) u = 0.0f;
    if (u > 100.0f) u = 100.0f;
    return (uint8_t)u;
}

bool pidPodeAtuar() {
#if FIRMWARE_ENGENHARIA
    if (pidMalhaAbertaTeste) return false; // teste A/B de bancada: malha aberta
#endif
    return saidaPotenciaHabilitada && leituraSensorValida &&
           correnteTargetPct > 0 && !emDeadTimeInversao &&
           estadoSistema == SystemState::RUNNING;
}
