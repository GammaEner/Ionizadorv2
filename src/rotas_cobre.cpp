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
            "\"volume_litros\":%u}",
            ppmCobreEstimado(),
            (ppmUltimaMedida < 0.0f) ? 0.0f : ppmUltimaMedida,
            (ppmUltimaMedida >= 0.0f) ? "true" : "false",
            diasDesdeMedida(), massaCuAcumuladaG, cuCargaDesdeMedidaAh,
            (unsigned)volumePiscinaLitros);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/cobre/registrar", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            String corpoTexto = server.arg("plain");
            const char* corpo = corpoTexto.c_str();
            float ppm = jsonDecimal(corpo, "ppm_medido", -1.0f);
            if (ppm >= 0.0f && ppm <= 5.0f) {
                registrarMedicaoCobre(ppm,
                    jsonDecimal(corpo, "ph", -1.0f),
                    jsonDecimal(corpo, "alcalinidade_mg_l", -1.0f),
                    jsonDecimal(corpo, "cloro_livre_mg_l", -1.0f),
                    jsonDecimal(corpo, "temperatura_agua_c", -1.0f),
                    jsonDecimal(corpo, "dureza_calcio_mg_l", -1.0f));
            }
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
        char bufCuU[320];
        for (uint8_t i = 0; i < cuHistTotal; i++) {
            uint8_t idx = (cuHistInd + IonizadorConfig::CU_HISTORICO_MAX - cuHistTotal + i) % IonizadorConfig::CU_HISTORICO_MAX;
            RegistroCobre &m = historicoCobre[idx];
            snprintf(bufCuU, sizeof(bufCuU),
                "%s{\"id\":%d,\"epoch\":%u,\"uptime_s\":%u,\"ppm_medido\":%.2f,\"ppm_estimado\":%.2f,\"massa_acum_g\":%.2f,\"contexto_flags\":%u,\"ph\":%.2f,\"alcalinidade_mg_l\":%.1f,\"cloro_livre_mg_l\":%.2f,\"temperatura_agua_c\":%.1f,\"dureza_calcio_mg_l\":%.1f,\"volume_litros\":%u}",
                (i > 0) ? "," : "", i + 1, (unsigned)m.epoch, (unsigned)m.uptime_s,
                m.ppm_medido, m.ppm_estimado, m.massa_acum_g, (unsigned)m.contexto_flags,
                m.ph, m.alcalinidade_mg_l, m.cloro_livre_mg_l, m.temperatura_agua_c,
                m.dureza_calcio_mg_l, (unsigned)m.volume_litros);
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
        server.sendContent("ID;Data_Hora;Uptime_s;PPM_Medido;PPM_Estimado;Massa_Acumulada_g;Corrente_A;pH;Alcalinidade_mg_L;Cloro_Livre_mg_L;Temperatura_Agua_C;Dureza_Calcio_mg_L;Volume_L;Contexto_Flags\r\n");
        char linhaCuU[320];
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
            char ph[16] = "", alk[16] = "", cl[16] = "", temp[16] = "", dureza[16] = "";
            if (m.contexto_flags & (1U << 0)) snprintf(ph, sizeof(ph), "%.2f", m.ph);
            if (m.contexto_flags & (1U << 1)) snprintf(alk, sizeof(alk), "%.1f", m.alcalinidade_mg_l);
            if (m.contexto_flags & (1U << 2)) snprintf(cl, sizeof(cl), "%.2f", m.cloro_livre_mg_l);
            if (m.contexto_flags & (1U << 3)) snprintf(temp, sizeof(temp), "%.1f", m.temperatura_agua_c);
            if (m.contexto_flags & (1U << 4)) snprintf(dureza, sizeof(dureza), "%.1f", m.dureza_calcio_mg_l);
            snprintf(linhaCuU, sizeof(linhaCuU), "%d;%s;%u;%.2f;%.2f;%.2f;%.2f;%s;%s;%s;%s;%s;%u;%u\r\n",
                     i + 1, dbufU, (unsigned)m.uptime_s, m.ppm_medido, m.ppm_estimado,
                     m.massa_acum_g, m.corrente_a, ph, alk, cl, temp, dureza,
                     (unsigned)m.volume_litros, (unsigned)m.contexto_flags);
            server.sendContent(linhaCuU);
        }
        server.sendContent("");
    });

    // 10. Reset Manual do Barramento I2C (rota de bancada)
    }
