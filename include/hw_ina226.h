#pragma once
// ============================================================================
// INA226 — medidor high-side (shunt 10 mΩ) em I2C 400 kHz. Dono exclusivo do
// barramento Wire: init, leitura bruta, heartbeat de falhas, janela deslizante
// de diagnóstico e recuperação por 9 pulsos de clock.
// ============================================================================
#include <Arduino.h>

// Inicializa o I2C e configura o INA226 (média de 16 amostras, ~23 ms/conversão).
void inicializarINA226();

// Recupera barramento travado (9 pulsos de clock em SCL + condição de STOP).
void recoverI2CBus();

// Lê tensão/corrente. Em falha mantém os últimos valores válidos e pode latchear
// E_I2C_FAILURE (via registrarFalha) quando a falha persiste após a recuperação.
void lerINA226(float &tensao, float &corrente);

// Avalia a janela deslizante de amostras I2C. Retorna true se a taxa de falhas
// ultrapassar o limiar (barramento instável, mesmo com sucessos esporádicos).
// (usada internamente por lerINA226 e exposta para telemetria/diagnóstico)
bool verificarTaxaFalhasI2C();
