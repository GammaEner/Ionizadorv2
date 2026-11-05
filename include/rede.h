#pragma once
// ============================================================================
// REDE — watchdog inteligente (15 min a 48 h após STA, inativo em AP puro,
// cessa os resets acima de 48 h) e gestão do Ponto de Acesso.
// ============================================================================
#include <Arduino.h>

void gerenciarConectividadeRede();
void gerenciarAP();
