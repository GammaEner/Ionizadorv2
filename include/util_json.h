#pragma once
// ============================================================================
// PARSING JSON TOLERANTE (buffers fixos — sem uso de String, evita fragmentação)
// Funções puras: operam apenas sobre o corpo recebido e devolvem valores.
// ============================================================================

#include <Arduino.h>
#include <stddef.h>

// Localiza o valor de uma chave (após ':'), pulando espaços. Retorna nullptr se ausente.
const char* jsonLocalizar(const char* corpo, const char* chave);
long  jsonInteiro(const char* corpo, const char* chave, long padrao);
float jsonDecimal(const char* corpo, const char* chave, float padrao);
// Booleano: -1 = ausente, 0 = falso, 1 = verdadeiro (aceita true/false e 1/0).
int   jsonBooleano(const char* corpo, const char* chave);
// Copia o valor de texto (entre aspas) para 'out'. Retorna true se encontrou.
bool  jsonTexto(const char* corpo, const char* chave, char* out, size_t outSize);
