#pragma once
// ============================================================================
// BANCADA (FIRMWARE_ENGENHARIA) — strobe não-bloqueante dos LEDs de teste.
// ============================================================================
#include <Arduino.h>

#if FIRMWARE_ENGENHARIA
void atualizarStrobeLeds();
#endif
