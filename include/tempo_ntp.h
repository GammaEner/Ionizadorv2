#pragma once
// ============================================================================
// TEMPO — NTP + relógio interno (fallback offline via epoch persistido).
// ============================================================================
#include <Arduino.h>

// Relógio confiável? Sem isso a agenda não opera por horário.
bool horaValida();

// Sincroniza NTP quando disponível e persiste o epoch periodicamente na NVS.
void gerenciarHorario();
