#pragma once
// ============================================================================
// PERSISTÊNCIA — reset de fábrica por botão no boot (apaga a NVS e reinicia).
// Ponto de entrada único para operações destrutivas de NVS.
// ============================================================================
#include <Arduino.h>

void verificarResetFabrica();
