#pragma once
// ============================================================================
// MODOS DO USUÁRIO — Acompanha a Bomba / Agendado / Manual.
// ============================================================================
#include <Arduino.h>
#include "estado.h"

const char* nomeModoUsuario(ModoUsuario m);
void aplicarModoUsuario(bool noBoot);
bool solicitarTrocaModoUsuario(ModoUsuario novoModo);

// Acompanhamento contínuo (core 1): bordas da bomba detectada (opto GPIO 33)
// no modo ACOMPANHA_BOMBA e timeout de feedback do relé nos modos Manual/Semanal.
void atualizarModoBomba();
