#include "util_json.h"
#include <string.h>
#include <stdlib.h>

// Localiza o valor de uma chave (após ':'), pulando espaços. Retorna nullptr se ausente.
const char* jsonLocalizar(const char* corpo, const char* chave) {
    if (!corpo || !chave) return nullptr;
    char alvo[48];
    snprintf(alvo, sizeof(alvo), "\"%s\"", chave);
    const char* p = strstr(corpo, alvo);
    if (!p) return nullptr;
    p += strlen(alvo);
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (*p != ':') return nullptr;
    p++;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    return p;
}

long jsonInteiro(const char* corpo, const char* chave, long padrao) {
    const char* v = jsonLocalizar(corpo, chave);
    if (!v) return padrao;
    char* fim = nullptr;
    long r = strtol(v, &fim, 10);
    return (fim == v) ? padrao : r;
}

float jsonDecimal(const char* corpo, const char* chave, float padrao) {
    const char* v = jsonLocalizar(corpo, chave);
    if (!v) return padrao;
    char* fim = nullptr;
    float r = strtof(v, &fim);
    return (fim == v) ? padrao : r;
}

// Booleano: -1 = ausente, 0 = falso, 1 = verdadeiro (aceita true/false e 1/0).
int jsonBooleano(const char* corpo, const char* chave) {
    const char* v = jsonLocalizar(corpo, chave);
    if (!v) return -1;
    if (strncmp(v, "true", 4) == 0) return 1;
    if (strncmp(v, "false", 5) == 0) return 0;
    if (*v == '1') return 1;
    if (*v == '0') return 0;
    return -1;
}

// Copia o valor de texto (entre aspas) para 'out'. Retorna true se encontrou.
bool jsonTexto(const char* corpo, const char* chave, char* out, size_t outSize) {
    const char* v = jsonLocalizar(corpo, chave);
    if (!v || *v != '"') return false;
    v++;
    size_t i = 0;
    while (*v && *v != '"' && i < outSize - 1) out[i++] = *v++;
    out[i] = '\0';
    return true;
}
