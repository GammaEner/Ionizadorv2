#pragma once
// ============================================================================
// PROTEÇÕES, FALHAS E AUDITORIA
// Verificação periódica (100 ms) das proteções elétricas/térmicas, latch de
// FAULT com corte imediato de potência, reset seguro e histórico circular de
// auditoria (20 registros) em SRAM.
// ============================================================================
#include <Arduino.h>

// Verifica sobrecorrente, sobre/subtensão e proteção térmica. Em falha,
// latcheia FAULT via registrarFalha; sobretemperatura entra em OVERTEMP_HOLD.
void verificarProtecoes();

// Latcheia FAULT: corta potência, desliga bomba, cancela limpeza/manual e grava
// o registro na tabela circular de auditoria.
void registrarFalha(const char* codigo, const char* motivo);

// Limpa a falha SOMENTE com confirmação real de segurança (leitura válida do
// INA226 + condições elétricas/térmicas dentro da histerese).
void aplicarResetFalha();

// Registra evento informativo na auditoria SEM alterar o estado do sistema.
void registrarEventoAuditoria(const char* codigo, const char* motivo);
