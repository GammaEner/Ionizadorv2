#pragma once
// ============================================================================
// CONTROLADOR PID DE CORRENTE — malha fechada, mesmo controlador e mesmos
// parâmetros (NVS) em produção e bancada.
// Saída: duty 0-100% para o estágio de potência. Anti-windup em ±100/Ki.
// ============================================================================
#include <Arduino.h>

// Zera integral e derivada (troca de setpoint, dead-time, retomada).
void pidResetar();

// Um passo do controlador (chamado a cada rampaPassoMs). 'medidaA' é a corrente
// lida — entrada explícita: o controlador não lê o sensor por conta própria.
// Retorna duty 0-100%.
uint8_t pidPasso(float medidaA);

// Setpoint efetivo em ampères: alvo% × I nominal, ou LIMPEZA_INOM_A durante a limpeza.
float pidSetpointEfetivoA();

// Verdadeiro quando o PID pode atuar (potência liberada, leitura válida,
// alvo > 0, sem dead-time, em RUNNING e, na Engenharia, sem teste de malha aberta).
bool pidPodeAtuar();
