#pragma once
// ============================================================================
// GPIO E HARDWARE SEGURO NO BOOT
// Estado elétrico seguro antes de qualquer habilitação de saída: relé da bomba
// desligado, LEDs apagados, ADC do NTC configurado explicitamente (12 bits/11 dB).
// ============================================================================
#include <Arduino.h>

void inicializarHardware();
