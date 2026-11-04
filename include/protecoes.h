#pragma once
// ============================================================================
// PROTEÇÕES E AUDITORIA DE FALHAS
// Contrato mínimo criado na Fase A2 (os drivers precisam registrar falha).
// A implementação migra de src/main.cpp na Fase A3.
// ============================================================================
#include <Arduino.h>

void registrarFalha(const char* codigo, const char* motivo);
