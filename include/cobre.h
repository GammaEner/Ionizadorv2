#pragma once
// ============================================================================
// DOSAGEM DE COBRE — modelo Faraday (1,185 g/Ah) + decaimento diário + histórico
// de medições do usuário. Cálculo puro (calcularDosagemPpm) e estimativa
// acumulada com decaimento.
// ============================================================================
#include <Arduino.h>
#include "config.h"

// Calculadora de 2 fases (inicial/manutenção): massa de Cu e horas recomendadas.
PpmCalculoResultado calcularDosagemPpm(float ppmAtual, float ppmAlvo, bool faseInicial);

// Dias decorridos desde a última medição do kit de teste.
float diasDesdeMedida();

// ppm estimado hoje = última medição decaída + massa acumulada / volume.
float ppmCobreEstimado();

// Registra uma medição do usuário e grava o registro no histórico (NVS).
void registrarMedicaoCobre(float ppmMedido);
