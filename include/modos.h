#pragma once
// ============================================================================
// MODOS DO USUÁRIO — Acompanha a Bomba / Agendado / Manual.
// ============================================================================
#include <Arduino.h>
#include "estado.h"

const char* nomeModoUsuario(ModoUsuario m);
void aplicarModoUsuario(bool noBoot);
