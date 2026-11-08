#pragma once
// ============================================================================
// TEMPO — NTP, ajuste pelo cliente web e relógio interno com fallback offline.
// ============================================================================
#include <Arduino.h>

// Relógio confiável? Sem isso a agenda não opera por horário.
bool horaValida();

struct EstadoHorario {
    bool valido;
    uint32_t epoch;
    uint32_t ultimaSincronizacaoEpoch;
    const char* origem;
};

EstadoHorario obterEstadoHorario();
void registrarHorarioRestaurado(uint32_t ultimaSincronizacaoEpoch);
bool ajustarHorario(uint32_t epoch, bool& persistido);

// Sincroniza NTP quando disponível e persiste o epoch periodicamente na NVS.
void gerenciarHorario();
