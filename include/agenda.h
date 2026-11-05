#pragma once
// ============================================================================
// AGENDA SEMANAL — 7 dias x 6 janelas, avaliação a cada 1 s, histerese de
// override manual ("janela consumida") e parser JSON tolerante.
// ============================================================================
#include <Arduino.h>
#include "estado.h"

// Procura uma janela habilitada em curso. Retorna true e preenche dia/slot.
bool agendaJanelaAberta(int &diaOut, int &slotOut);

void registrarHistereseManual();
void registrarJanelaConsumidaAgora();
void iniciarJanelaAgenda(int dia, int slot);
void atualizarAgendaSemanal();
bool parsearAgendaJSON(const char* corpo);
