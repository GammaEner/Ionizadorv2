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
#include <WiFi.h>
#include <stdlib.h>

// ============================================================================
// Rotas — extraídas de setupServidorWeb (src/main.cpp) na Fase A5.
// Mudança mecânica: os corpos dos handlers são byte-idênticos ao original.
// ============================================================================

void registrarRotasConfig() {
    server.on("/api/tempo", HTTP_GET, []() {
        if (!autenticado()) return;
        const EstadoHorario horario = obterEstadoHorario();
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"valido\":%s,\"epoch\":%lu,\"ultima_sincronizacao_epoch\":%lu,\"origem\":\"%s\"}",
            horario.valido ? "true" : "false",
            (unsigned long)horario.epoch,
            (unsigned long)horario.ultimaSincronizacaoEpoch,
            horario.origem);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/tempo/ajustar", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) {
            server.send(403, "application/json",
                "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}");
            return;
        }
        if (!server.hasArg("plain")) {
            server.send(400, "application/json",
                "{\"status\":\"erro\",\"mensagem\":\"Epoch ausente\"}");
            return;
        }

        const String corpo = server.arg("plain");
        const char* valor = jsonLocalizar(corpo.c_str(), "epoch");
        if (!valor || *valor < '0' || *valor > '9') {
            server.send(400, "application/json",
                "{\"status\":\"erro\",\"mensagem\":\"Epoch invalido\"}");
            return;
        }
        char* fim = nullptr;
        const unsigned long epoch = strtoul(valor, &fim, 10);
        while (fim && (*fim == ' ' || *fim == '\t' || *fim == '\r' || *fim == '\n')) fim++;
        if (!fim || (*fim != ',' && *fim != '}') ||
            epoch < 1700000001UL || epoch > 4102444799UL) {
            server.send(400, "application/json",
                "{\"status\":\"erro\",\"mensagem\":\"Epoch fora do intervalo permitido\"}");
            return;
        }

        bool persistido = false;
        if (!ajustarHorario((uint32_t)epoch, persistido)) {
            server.send(500, "application/json",
                "{\"status\":\"erro\",\"mensagem\":\"Nao foi possivel ajustar o relogio\"}");
            return;
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"epoch\":%lu,\"persistido\":%s}",
            epoch, persistido ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 9. Calculadora & Estimativa Manual de PPM de Cobre (Fases Inicial e Manutenção)
    server.on("/api/ppm/calcular", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        float ppmAtual = 0.0f;
        float ppmAlvo = IonizadorConfig::PPM_DEFAULT_TARGET;
        bool faseIni = true;
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            const char* corpo = corpoStr.c_str();
            ppmAtual = jsonDecimal(corpo, "ppm_atual", 0.0f);
            ppmAlvo  = jsonDecimal(corpo, "ppm_alvo", IonizadorConfig::PPM_DEFAULT_TARGET);
            char fase[16];
            if (jsonTexto(corpo, "fase", fase, sizeof(fase)) && strcmp(fase, "manutencao") == 0) faseIni = false;
            if (jsonBooleano(corpo, "fase_inicial") == 0) faseIni = false;
        }
        PpmCalculoResultado r = calcularDosagemPpm(ppmAtual, ppmAlvo, faseIni);
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"ppm_atual\":%.2f,\"ppm_alvo\":%.2f,\"massa_cu_g\":%.2f,\"horas_recomendadas\":%.1f,\"fase_inicial\":%s}",
            r.ppm_atual, r.ppm_alvo, r.massa_cu_g, r.horas_recomendadas, r.fase_inicial ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 18b. Troca da senha da API (autenticado)
    server.on("/api/auth/senha", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            String cs = server.arg("plain");
            char nova[40] = "";
            jsonTexto(cs.c_str(), "senha", nova, sizeof(nova));
            if (strlen(nova) >= 4) {
                apiSenha = nova;
                prefs.putString("api_pass", apiSenha);
                server.send(200, "application/json", "{\"status\":\"ok\",\"mensagem\":\"Senha atualizada\"}");
            } else {
                server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Senha muito curta (min 4)\"}");
            }
        } else {
            server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Corpo vazio\"}");
        }
    });

    // 19. Injeção de Cenários de Bancada (rota de ENGENHARIA)
        // ---- Configuração de Rede Wi-Fi (STA) e Ponto de Acesso ----
    server.on("/api/wifi/scan", HTTP_GET, []() {
        if (!autenticado()) return;
        int n = WiFi.scanNetworks();
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "application/json", "");
        server.sendContent("[");
        char buf[120];
        for (int i = 0; i < n; i++) {
            snprintf(buf, sizeof(buf), "%s{\"ssid\":\"%s\",\"rssi\":%d,\"enc\":%d}",
                     (i > 0) ? "," : "", WiFi.SSID(i).c_str(), (int)WiFi.RSSI(i), (int)WiFi.encryptionType(i));
            server.sendContent(buf);
        }
        server.sendContent("]");
        WiFi.scanDelete();
    });

    server.on("/api/wifi/config", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (!server.hasArg("plain")) { server.send(400, "application/json", "{\"status\":\"erro\"}"); return; }
        String cs = server.arg("plain");
        const char* c = cs.c_str();
        if (jsonBooleano(c, "esquecer") == 1) {
            prefs.remove("sta_ssid");
            prefs.remove("sta_pass");
            WiFi.disconnect(true, true);
            WiFi.mode(WIFI_AP_STA);
            WiFi.softAP(IonizadorConfig::AP_SSID_DEFAULT, apSenha);
            apLigado = true;
            Serial.println("[WIFI] Credenciais STA esquecidas; AP reativado.");
            server.send(200, "application/json", "{\"status\":\"ok\",\"mensagem\":\"Rede esquecida\"}");
            return;
        }
        char ssid[33] = "", senha[65] = "";
        jsonTexto(c, "ssid", ssid, sizeof(ssid));
        jsonTexto(c, "senha", senha, sizeof(senha));
        if (strlen(ssid) > 0) {
            prefs.putString("sta_ssid", ssid);
            prefs.putString("sta_pass", senha);
            WiFi.begin(ssid, senha);
            Serial.printf("[WIFI] Conectando ao STA '%s'...\n", ssid);
            server.send(200, "application/json", "{\"status\":\"ok\",\"mensagem\":\"Conectando ao Wi-Fi...\"}");
        } else {
            server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"SSID vazio\"}");
        }
    });

    server.on("/api/wifi/ap", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (!server.hasArg("plain")) { server.send(400, "application/json", "{\"status\":\"erro\"}"); return; }
        String cs = server.arg("plain");
        char nova[65] = "";
        jsonTexto(cs.c_str(), "senha", nova, sizeof(nova));
        size_t n = strlen(nova);
        if (n == 0 || n >= 8) {
            // WPA2 aceita no máximo 63 caracteres: strlcpy copia até 63 + NUL
            // (mesma semântica do snprintf anterior, sem warning de truncamento)
            strlcpy(apSenha, nova, sizeof(apSenha));
            prefs.putString("ap_pass", apSenha);
            if (apLigado) WiFi.softAP(IonizadorConfig::AP_SSID_DEFAULT, apSenha);
            Serial.println("[WIFI] Senha do AP atualizada.");
            server.send(200, "application/json", "{\"status\":\"ok\",\"mensagem\":\"Senha do AP atualizada\"}");
        } else {
            server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"WPA2 exige >=8 caracteres (ou vazio p/ aberto)\"}");
        }
    });

    server.begin();
    Serial.println("[HTTP] Servidor Web iniciado na porta 80.");
}
