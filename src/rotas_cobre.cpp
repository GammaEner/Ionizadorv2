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

// ============================================================================
// Rotas — extraídas de setupServidorWeb (src/main.cpp) na Fase A5.
// Mudança mecânica: os corpos dos handlers são byte-idênticos ao original.
// ============================================================================

void registrarRotasCobre() {
    // 9b. Cobre — rotas do USUÁRIO (status, registro, histórico e exportação CSV)
    server.on("/api/cobre/status", HTTP_GET, []() {
        if (!autenticado()) return;
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"ppm_estimado\":%.3f,\"ppm_ultima_medida\":%.3f,\"tem_medicao\":%s,"
            "\"dias_desde_medida\":%.2f,\"massa_acum_g\":%.2f,\"carga_desde_medida_ah\":%.3f,"
            "\"volume_litros\":%u,\"historico_total\":%u,\"estimativa_habilitada\":%s}",
            ppmCobreEstimado(),
            (ppmUltimaMedida < 0.0f) ? 0.0f : ppmUltimaMedida,
            (ppmUltimaMedida >= 0.0f) ? "true" : "false",
            diasDesdeMedida(), massaCuAcumuladaG, cuCargaDesdeMedidaAh,
            (unsigned)volumePiscinaLitros,
            (unsigned)cuHistTotal,
            (cuHistTotal >= IonizadorConfig::CU_MEDICOES_MIN_ESTIMATIVA) ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/cobre/registrar", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            float ppm = jsonDecimal(server.arg("plain").c_str(), "ppm_medido", -1.0f);
            if (ppm >= 0.0f && ppm <= 5.0f) registrarMedicaoCobre(ppm);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"ppm_estimado\":%.3f}", ppmCobreEstimado());
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/cobre/historico", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "application/json", "");
        server.sendContent("[");
        char bufCuU[176];
        for (uint8_t i = 0; i < cuHistTotal; i++) {
            uint8_t idx = (cuHistInd + IonizadorConfig::CU_HISTORICO_MAX - cuHistTotal + i) % IonizadorConfig::CU_HISTORICO_MAX;
            RegistroCobre &m = historicoCobre[idx];
            snprintf(bufCuU, sizeof(bufCuU),
                "%s{\"id\":%d,\"epoch\":%u,\"uptime_s\":%u,\"ppm_medido\":%.2f,\"ppm_estimado\":%.2f,\"massa_acum_g\":%.2f}",
                (i > 0) ? "," : "", i + 1, (unsigned)m.epoch, (unsigned)m.uptime_s,
                m.ppm_medido, m.ppm_estimado, m.massa_acum_g);
            server.sendContent(bufCuU);
        }
        server.sendContent("]");
        server.sendContent("");
    });

    server.on("/api/cobre/exportar.csv", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.sendHeader("Content-Disposition", "attachment; filename=\"historico_cobre.csv\"");
        server.send(200, "text/csv; charset=utf-8", "");
        server.sendContent("ID;Data_Hora;Uptime_s;PPM_Medido;PPM_Estimado;Massa_Acumulada_g;Corrente_A\r\n");
        char linhaCuU[IonizadorConfig::BUFFER_CSV_LINHA_BYTES];
        char dbufU[24] = "epoch_invalido";
        for (uint8_t i = 0; i < cuHistTotal; i++) {
            uint8_t idx = (cuHistInd + IonizadorConfig::CU_HISTORICO_MAX - cuHistTotal + i) % IonizadorConfig::CU_HISTORICO_MAX;
            RegistroCobre &m = historicoCobre[idx];
            if (m.epoch > 0) {
                time_t t = (time_t)m.epoch;
                struct tm *lt = localtime(&t);
                if (lt) strftime(dbufU, sizeof(dbufU), "%Y-%m-%d %H:%M:%S", lt);
            } else {
                snprintf(dbufU, sizeof(dbufU), "boot+%us", (unsigned)m.uptime_s);
            }
            snprintf(linhaCuU, sizeof(linhaCuU), "%d;%s;%u;%.2f;%.2f;%.2f;%.2f\r\n",
                     i + 1, dbufU, (unsigned)m.uptime_s, m.ppm_medido, m.ppm_estimado,
                     m.massa_acum_g, m.corrente_a);
            server.sendContent(linhaCuU);
        }
        server.sendContent("");
    });

    // 10. Reset Manual do Barramento I2C (rota de bancada)
    }
