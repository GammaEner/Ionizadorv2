#pragma once
// ============================================================================
// LIMPEZA DE ELETRODOS 1:2:1 (substitui o "Modo Choque")
// Corrente elevada regulada pelo PID (LIMPEZA_INOM_A) em polaridade 1:2:1:
// 25% no polo atual -> 50% invertido -> 25% no polo atual, terminando SEMPRE na
// polaridade original. Mutuamente exclusiva com o controle manual; aborta por
// intertravamento se o sistema entrar em FAULT.
// ============================================================================
#include <Arduino.h>
#include "estado.h"

// Inicia a sessão efetiva 1:2:1 (chamada quando o sistema está em RUNNING).
void iniciarSessaoLimpeza(bool origemManual, uint16_t duracaoMin);

// Encerra a sessão; garante retorno à polaridade original (potência cai no dead-time).
void encerrarSessaoLimpeza(bool abortada);

// Solicita a limpeza (manual ou agenda). A partir do repouso executa a sequência
// segura (bomba -> sondagem -> estabilização -> rampa) e desliga ao final.
void iniciarLimpeza(ModoOperacao origem);

// Cancela a limpeza única (não interfere na purga automática da agenda).
void cancelarLimpeza(bool encerrarSessao);

// Qual eletrodo está devido para a próxima limpeza bem-sucedida (true = direta/A).
bool limpezaProximoEletrodoDireta();

// Força o eletrodo devido para a próxima limpeza (API/engenharia). Persistido na NVS.
void limpezaDefinirProximoEletrodo(bool direta);

// Máquina da sessão: disparos pendentes, fases 1:2:1 e intertravamentos.
void atualizarLimpeza();

// Purga periódica do modo "Acompanha a Bomba" (a cada N horas ionizadas).
void verificarLimpezaPeriodica();
