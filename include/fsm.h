#pragma once
// ============================================================================
// FSM DE POTÊNCIA — sequenciamento da bomba (pré-fluxo/purga), sondagem de
// célula seca, estabilização, rampa, dead-time de inversão anti-desgaste e
// acionamento do PID. Cadência: rampaPassoMs (padrão 50 ms).
// ============================================================================
#include <Arduino.h>

// Solicita o início da ionização (com ou sem bomba auxiliar) respeitando as
// fases de partida; se já em operação, apenas ajusta o nível.
void solicitarInicioIonizacao(bool bombaAuxAtiva);

// Acumula tempo/carga de ionização efetiva (inversão, cobre, horímetro de limpeza).
void atualizarTempoIonizacao();

// Um passo da FSM: rampa, dead-time, transições de estado e PID.
void atualizarRampaCorrente();
