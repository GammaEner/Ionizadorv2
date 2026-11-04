#pragma once
// ============================================================================
// PERSISTÊNCIA — reset de fábrica por botão no boot (apaga a NVS e reinicia).
// Ponto de entrada único para operações destrutivas de NVS.
// ============================================================================
#include <Arduino.h>

void verificarResetFabrica();

// Marca que o estado periódico precisa ser gravado na NVS. Chamado pela task de
// CONTROLE (horímetro, fim de limpeza) — nunca grava flash lá.
void nvsMarcarSujo();

// Grava o estado periódico se houver algo marcado. Chamado pela task de REDE.
// Retorna true se gravou.
bool nvsFlushSeSujo();
