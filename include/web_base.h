#pragma once
// ============================================================================
// BASE DO SERVIDOR WEB: instância única, autenticação (S1) e verificação de
// origem anti-CSRF (S4), buffer JSON estático global e composição das rotas.
// ============================================================================

#include <Arduino.h>
#include <WebServer.h>
#include "config.h"

// Instância única do servidor HTTP (definida em src/web_base.cpp)
extern WebServer server;

// Buffer Estático Global para Respostas JSON (Zero Fragmentação de Heap)
extern char jsonBufferEstatico[IonizadorConfig::BUFFER_JSON_ESTATICO_BYTES];

// Exige autenticação HTTP Basic. Se falhar, envia o desafio 401 e retorna false.
bool autenticado();

// Bloqueia requisições cross-site. Se houver cabeçalho Origin, ele deve casar com o host.
bool origemConfiavel();

// Coleta o cabeçalho Origin (anti-CSRF) e registra todas as rotas da API.
void setupServidorWeb();
