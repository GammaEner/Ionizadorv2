#include "web_base.h"
#include "estado.h"

WebServer server(80);

// Buffer Estático Global para Respostas JSON (Zero Fragmentação de Heap)
char jsonBufferEstatico[IonizadorConfig::BUFFER_JSON_ESTATICO_BYTES];

// ============================================================================
// SEGURANÇA DA API: autenticação básica (S1) + verificação de origem anti-CSRF (S4)
// ============================================================================

// Exige autenticação HTTP Basic. Se falhar, envia o desafio 401 e retorna false.
bool autenticado() {
    if (server.authenticate(IonizadorConfig::API_USER, apiSenha.c_str())) return true;
    server.requestAuthentication();
    return false;
}

// Bloqueia requisições cross-site. Se houver cabeçalho Origin, ele deve casar com o host.
// Navegadores enviam Origin em requisições POST (inclusive cross-site/CSRF); clientes
// diretos não enviam e ficam cobertos pela autenticação.
bool origemConfiavel() {
    String origem = server.header("Origin");
    if (origem.length() == 0) return true;
    return origem.indexOf(server.hostHeader()) >= 0;
}
