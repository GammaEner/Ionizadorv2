#pragma once
// ============================================================================
// FLUXO DE AGUA INDIRETO — NTC no terminal do eletrodo (lado seco, GPIO 34).
// Fisica: com fluxo, a agua leva o calor da celula; sem fluxo, o calor sobe
// pelo cobre ate o terminal e a temperatura do lado seco sobe de forma
// sustentada. O monitor avalia a TAXA DE SUBIDA condicionada a corrente real
// (celula conduzindo), com janela de 1 min e alarme sustentado por 3 min.
// Fusao de sinais: so avalia com corrente >= TERM_CORRENTE_MIN_A; baseline
// comparativa com a temperatura do controlador (NTC GPIO 32) elimina o efeito
// de ambiente quente/sol. VALIDAR LIMIARES EM BANCADA (bomba ligada com
// valvula fechada) antes de confiar na protecao.
// ============================================================================
#include <Arduino.h>

// Aplica EMA leve na amostra bruta do NTC do terminal (chamado a 10 Hz por
// sensores.cpp) e publica em sensorTempTerminalC.
void fluxoTermicoAmostra(float tempTerminalC);

// Monitor de taxa termica nao-bloqueante; dispara E_SEM_FLUXO_TERMICO (latch
// FAULT) apos subida sustentada. Chamar no loop de controle apos os sensores.
void atualizarFluxoTermico();
