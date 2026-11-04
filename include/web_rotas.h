#pragma once
// ============================================================================
// REGISTRO DAS ROTAS HTTP — cada módulo registra um domínio da API.
// Chamadas por setupServidorWeb() (src/web_base.cpp).
// ============================================================================
#include <Arduino.h>

void registrarRotasEstado();     // páginas + status
void registrarRotasManual();     // controle manual e limpeza
void registrarRotasSemanal();    // programação semanal
void registrarRotasConfig();     // volume, ppm, auth, Wi-Fi
void registrarRotasCobre();      // dosagem de cobre
void registrarRotasAuditoria();  // falhas, exportação, reset de I2C
void registrarRotasEng();        // engenharia/bancada (inclui /api/teste/*)
