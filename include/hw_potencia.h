#pragma once
// ============================================================================
// ESTÁGIO DE POTÊNCIA — canais LEDC, ponte H DRV8871 (reversão estática 0 Hz),
// driver de corrente (LD24AJTA / buck) e relé da bomba auxiliar.
// Invariante deste módulo: a polaridade nunca muda com duty diferente de zero —
// flip só ocorre no dead-time (duty 0 e ponte em Hi-Z).
// ============================================================================
#include <Arduino.h>

// Anexa IN1/IN2/Buck/BuckFuturo ao LEDC e zera as saídas. Em falha de attach,
// latcheia E_LEDC_INIT e bloqueia permanentemente a aplicação de potência.
void inicializarLEDC();

// Aplica o nível de corrente (0-100%) respeitando todos os bloqueios de segurança.
void aplicarSaidaPotencia(uint8_t nivelPct);

// Relé da bomba auxiliar (GPIO 26, optoisolado, active-low).
void ligarBombaAux();
void desligarBombaAux();
