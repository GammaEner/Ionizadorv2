#pragma once
// ============================================================================
// SENSORES — orquestra a leitura do INA226 (10 Hz) e do NTC, aplica a EMA de
// resistividade e detecta leitura congelada com potência aplicada.
// ============================================================================
#include <Arduino.h>
#include "config.h"

// Configuração de periféricos ativa (comum aos modos Manual e Semanal).
PerifericosConfig obterPerifericosAtivos();

// Leitura a 10 Hz + atualização de sensorTensaoV/CorrenteA/TemperaturaC,
// resistividadeOhm/média/divergência e das flags de validade.
void atualizarLeiturasSensores();
