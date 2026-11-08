#pragma once
// ============================================================================
// DETECCAO DE BOMBA EXTERNA (GPIO 33, optoacoplador PC817 sentido unico)
// Entrada isolada nas linhas 110/220 VAC da bomba. Lado AC: PC817 + 1N4007
// em antiparalelo + 2x33k/1W. Lado logico: pull-up 10k + filtro 10 uF (tau
// ~100 ms amortece o ripple de 50 Hz da conducao em meio ciclo) + debounce
// digital de 400 ms com exigencia de estabilidade.
// Papel:
//  - ACOMPANHA_BOMBA: fonte de verdade (bomba energizada externamente).
//  - MANUAL/AGENDADO com bomba_aux_ativa: FEEDBACK da saida do rele GPIO 26
//    (rele ligado sem confirmacao de rede AC apos timeout -> E_BOMBA_SEM_TENSAO).
// ============================================================================
#include <Arduino.h>

// Configura a entrada (INPUT_PULLUP como redundancia do 10k externo) e zera o estado.
void inicializarSenseBomba();

// Chamada no loop de controle: leitura bruta + debounce nao-bloqueante.
// Atualiza bombaSenseBruta (instantaneo) e bombaExternaLigada (filtrado).
void atualizarSenseBomba();
