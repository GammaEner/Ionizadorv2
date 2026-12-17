#include "web_rotas.h"
#include "web_base.h"
#include "estado.h"
#include "util_json.h"
#include "fsm.h"
#include "pid.h"
#include "limpeza.h"
#include "cobre.h"
#include "agenda.h"
#include "modos.h"
#include "tempo_ntp.h"
#include "rede.h"
#include "persistencia.h"
#include "hw_potencia.h"
#include "hw_ina226.h"
#include "sensores.h"
#include "eng.h"
#include "horimetro.h"
#include "diagnostico.h"

// ============================================================================
// Rotas — extraídas de setupServidorWeb (src/main.cpp) na Fase A5.
// Mudança mecânica: os corpos dos handlers são byte-idênticos ao original.
// ============================================================================

void registrarRotasAuditoria() {
server.on("/api/i2c/reset", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        recoverI2CBus();
        falhasConsecutivasI2C = 0;
        diagnosticoRegistrarEvento("I2C_RESET", "Recuperacao manual do barramento solicitada");
        server.send(200, "application/json", "{\"status\":\"ok\",\"mensagem\":\"Barramento I2C reinicializado via firmware com 9 pulsos em SCL\"}");
    });

    // 14. Tabela Circular de Falhas para Auditoria (streaming — suporta os 50 registros)
    server.on("/api/auditoria/falhas", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "application/json", "");
        server.sendContent("[");
        char bufReg[288];
        for (uint8_t i = 0; i < totalFalhasRegistradas; i++) {
            uint8_t idx = (indiceHistoricoFalhas + IonizadorConfig::MAX_HISTORICO_FALHAS - totalFalhasRegistradas + i) % IonizadorConfig::MAX_HISTORICO_FALHAS;
            RegistroFalhaAuditoria &f = historicoFalhas[idx];
            const char* modoStr = (f.modo_operacao == 0) ? "Manual" : ((f.modo_operacao == 1) ? "Semanal" : "Limpeza");
            snprintf(bufReg, sizeof(bufReg),
                "%s{\"id\":%d,\"data\":\"+%us\",\"codigo\":\"%s\",\"motivo\":\"%s\",\"v\":%.1f,\"a\":%.2f,\"t\":%.1f,\"r\":%.1f,\"fluxo\":\"%s\",\"modo\":\"%s\"}",
                (i > 0) ? "," : "", i + 1, (unsigned)f.timestamp_s, f.codigo, f.motivo,
                f.tensao_v, f.corrente_a, f.temperatura_c, f.resistividade_ohm,
                f.fluxo_detectado ? "Com Fluxo" : "Sem Fluxo", modoStr);
            server.sendContent(bufReg);
        }
        server.sendContent("]");
    });

    // 15. Exportação de Log CSV em Streaming Chunked (Suporta 50 eventos sem esgotar RAM)
    server.on("/api/auditoria/exportar.csv", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.sendHeader("Content-Disposition", "attachment; filename=\"historico_falhas_ionizador.csv\"");
        server.send(200, "text/csv; charset=utf-8", "");

        // Cabeçalho CSV
        server.sendContent("ID;Data_Hora;Codigo_Falha;Motivo;Tensao_V;Corrente_A;Temperatura_C;Resistividade_Ohm;Status_Fluxostato;Modo_Operacao\r\n");

        char linhaCsv[IonizadorConfig::BUFFER_CSV_LINHA_BYTES];
        for (uint8_t i = 0; i < totalFalhasRegistradas; i++) {
            uint8_t idx = (indiceHistoricoFalhas + IonizadorConfig::MAX_HISTORICO_FALHAS - totalFalhasRegistradas + i) % IonizadorConfig::MAX_HISTORICO_FALHAS;
            RegistroFalhaAuditoria &f = historicoFalhas[idx];
            const char* modoStr = (f.modo_operacao == 0) ? "Manual" : ((f.modo_operacao == 1) ? "Semanal" : "Limpeza");
            
            snprintf(linhaCsv, sizeof(linhaCsv),
                "%d;+%us;%s;%s;%.2f;%.2f;%.1f;%.1f;%s;%s\r\n",
                i + 1, (unsigned)f.timestamp_s, f.codigo, f.motivo,
                f.tensao_v, f.corrente_a, f.temperatura_c, f.resistividade_ohm,
                f.fluxo_detectado ? "Com Fluxo" : "Sem Fluxo", modoStr
            );
            server.sendContent(linhaCsv);
        }
        server.sendContent(""); // Finaliza o stream chunked
    });

}
