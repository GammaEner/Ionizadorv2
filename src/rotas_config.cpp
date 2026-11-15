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
#include "comandos.h"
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

    server.on("/api/wifi/ap", HTTP_GET, []() {
        if (!autenticado()) return;
        server.send(200, "text/plain", apSenha);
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

    // ============================================================================
    // Eletrodo (disponível também em produção — usado pela calculadora da aba Configuração)
    // ============================================================================
    server.on("/api/eng/eletrodo", HTTP_GET, []() {
        if (!autenticado()) return;
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"diam_mm\":%.2f,\"comp_mm\":%.0f,\"pares\":%u,"
            "\"decay_pct\":%.2f,\"decay_auto_medicacoes\":%u}",
            eletrodoDiamMm, eletrodoCompMm, (unsigned)eletrodoPares,
            cuDecaimentoPctDia, (unsigned)decayAutoMedicoes);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/eletrodo", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            const char* corpo = corpoStr.c_str();
            float f = jsonDecimal(corpo, "diam_mm", -1.0f);
            if (f > 2.0f && f <= 60.0f) { eletrodoDiamMm = f; prefs.putFloat("el_diam", eletrodoDiamMm); }
            f = jsonDecimal(corpo, "comp_mm", -1.0f);
            if (f >= 50.0f && f <= 600.0f) { eletrodoCompMm = f; prefs.putFloat("el_comp", eletrodoCompMm); }
            long p = jsonInteiro(corpo, "pares", -1);
            if (p >= 1 && p <= 8) { eletrodoPares = (uint8_t)p; prefs.putUChar("el_pares", eletrodoPares); }
            Serial.printf("[CONFIG] Eletrodo: diam=%.2f mm, comp=%.0f mm, pares=%u.\n",
                          eletrodoDiamMm, eletrodoCompMm, (unsigned)eletrodoPares);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"diam_mm\":%.2f,\"comp_mm\":%.0f,\"pares\":%u}",
            eletrodoDiamMm, eletrodoCompMm, (unsigned)eletrodoPares);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/eletrodo/calc", HTTP_GET, []() {
        if (!autenticado()) return;
        float diam   = server.hasArg("diam_mm")   ? server.arg("diam_mm").toFloat()   : eletrodoDiamMm;
        float comp   = server.hasArg("comp_mm")   ? server.arg("comp_mm").toFloat()   : eletrodoCompMm;
        int   pares  = server.hasArg("pares")     ? server.arg("pares").toInt()       : eletrodoPares;
        float volL   = server.hasArg("volume_l")  ? server.arg("volume_l").toFloat()  : (float)volumePiscinaLitros;
        float hDia   = server.hasArg("h_bomba")   ? server.arg("h_bomba").toFloat()   : 4.5f;
        float ppmAl  = server.hasArg("ppm_alvo")  ? server.arg("ppm_alvo").toFloat()  : IonizadorConfig::PPM_DEFAULT_TARGET;
        float decay  = server.hasArg("decay_pct") ? server.arg("decay_pct").toFloat() : cuDecaimentoPctDia;
        float gapMm  = server.hasArg("gap_mm")    ? server.arg("gap_mm").toFloat()    : IonizadorConfig::ELETRODO_GAP_MM;
        float fonteV = server.hasArg("fonte_v")   ? server.arg("fonte_v").toFloat()   : IonizadorConfig::FONTE_NOMINAL_V;
        float kappa  = server.hasArg("kappa_ms")  ? server.arg("kappa_ms").toFloat()/1000.0f : IonizadorConfig::CONDUTIVIDADE_REF_S_CM;
        float e0CelulaV = server.hasArg("e0_celula_v") ? server.arg("e0_celula_v").toFloat() : IonizadorConfig::E0_CELULA_V;
        float areaPct = server.hasArg("area_efetiva_pct") ? server.arg("area_efetiva_pct").toFloat() : 100.0f;
        float correnteProjetoA = server.hasArg("corrente_projeto_a") ? server.arg("corrente_projeto_a").toFloat() : -1.0f;
        if (pares < 1) pares = 1;
        if (pares > 8) pares = 8;

        if (!(volL >= 100.0f && volL <= 1000000.0f) ||
            !(areaPct > 0.0f && areaPct <= 100.0f) ||
            !(e0CelulaV >= 0.0f && e0CelulaV <= 5.0f) ||
            (server.hasArg("corrente_projeto_a") &&
             !(correnteProjetoA > 0.0f && correnteProjetoA <= IonizadorConfig::ELETRODO_I_MAX_A))) {
            server.send(200, "application/json",
                "{\"ok\":false,\"motivo\":\"volume/area efetiva/corrente de projeto fora dos limites\"}");
            return;
        }

        float ppmAtual = ppmCobreEstimado();

        // Opção A: usar resistência real medida (pior caso das duas polaridades) quando disponível
        bool rMedidoValido = leituraSensorValida && resistividadeCalibrado &&
                             resistividadeMediaDiretaOhm > 0.0f && resistividadeMediaReversaOhm > 0.0f;
        EletrodoDimensionamento e = calcularDimensionamentoEletrodo(
            diam, comp, (uint8_t)pares, (uint32_t)volL, decay, ppmAl, hDia, ppmAtual,
            gapMm, fonteV, kappa,
            resistividadeMediaDiretaOhm, resistividadeMediaReversaOhm, rMedidoValido, areaPct, correnteProjetoA, e0CelulaV);
        if (!e.entrada_ok) {
            const char* motivo = "parametros invalidos";
            if (diam <= 2.0f || diam > 60.0f)          motivo = "bitola fora de 2-60 mm";
            else if (comp < 50.0f || comp > 600.0f)    motivo = "comprimento fora de 50-600 mm";
            else if (pares < 1 || pares > 8)           motivo = "pares fora de 1-8";
            snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
                "{\"ok\":false,\"motivo\":\"%s\","
                "\"eco\":{\"diam_mm\":%.2f,\"comp_mm\":%.0f,\"pares\":%d,"
                "\"volume_l\":%.0f,\"h_bomba\":%.1f,\"ppm_alvo\":%.2f,\"decay_pct\":%.2f}}",
                motivo, diam, comp, pares, volL, hDia, ppmAl, decay);
            server.send(200, "application/json", jsonBufferEstatico);
            return;
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"ok\":true,"
            "\"diam_mm\":%.2f,"
            "\"comp_mm\":%.0f,"
            "\"pares\":%u,"
            "\"area_barra_cm2\":%.1f,"
            "\"massa_barra_g\":%.0f,"
            "\"area_anodo_cm2\":%.1f,"
            "\"area_efetiva_pct\":%.1f,"
            "\"limite_corrente_simulado\":%s,"
            "\"massa_util_g\":%.0f,"
            "\"corrente_recomendada_a\":%.2f,"
            "\"pwm_recomendado_pct\":%.0f,"
            "\"corrente_demanda_a\":%.2f,"
            "\"pwm_demanda_pct\":%.0f,"
            "\"j_demanda_ma_cm2\":%.1f,"
            "\"j_recomendado_ma_cm2\":%.1f,"
            "\"j_atual_ma_cm2\":%.1f,"
            "\"j_ok\":%s,"
            "\"ppm_atual\":%.3f,"
            "\"horas_fase_inicial\":%.2f,"
            "\"capacidade_g_dia\":%.2f,"
            "\"demanda_g_dia\":%.2f,"
            "\"demanda_ok\":%s,"
            "\"horas_necessarias\":%.1f,"
            "\"vida_dias\":%.0f,"
            "\"vida_meses\":%.1f,"
            "\"corrente_maxima_a\":%.2f,"
            "\"corrente_necessaria_a\":%.2f,"
            "\"pwm_necessario_pct\":%.1f,"
            "\"j_limite_ma_cm2\":%.1f,"
            "\"j_ok\":%s,"
            "\"capacidade_maxima_g_dia\":%.2f,"
            "\"diferenca_g_dia\":%.2f,"
            "\"status\":%u,"
            "\"volume_litros\":%.0f,"
            "\"h_bomba\":%.1f,"
            "\"ppm_alvo\":%.2f,"
            "\"decay_pct\":%.2f,"
            "\"gap_mm\":%.0f,"
            "\"fonte_v\":%.0f,"
            "\"kappa_ms\":%.1f,"
            "\"e0_celula_v\":%.2f,"
            "\"resistencia_estimada_ohm\":%.2f,"
            "\"tensao_prevista_v\":%.2f,"
            "\"duty_previsto_pct\":%.1f,"
            "\"fonte_ok\":%s,"
            "\"resistencia_nova_ohm\":%.2f,"
            "\"tensao_nova_v\":%.2f,"
            "\"duty_novo_pct\":%.1f,"
            "\"fonte_nova_ok\":%s,"
            "\"resistencia_base_ohm\":%.2f,"
            "\"resistencia_direta_ohm\":%.2f,"
            "\"resistencia_reversa_ohm\":%.2f,"
            "\"fonte_resistencia\":\"%s\","
            "\"polaridade_limitante\":\"%s\","
            "\"config_ok\":%s,"
            "\"config_msg\":\"%s\","
            "\"pares_min\":%u,"
            "\"comp_min_mm\":%.0f,"
            "\"diam_min_mm\":%.2f,"
            "\"pwm_inicial_pct\":%.0f,"
            "\"duty_inicial_pct\":%.0f,"
            "\"fonte_inicial_ok\":%s,"
            "\"inicial_horas_alerta\":%s,"
            "\"duty_manutencao_pct\":%.0f,"
            "\"manutencao_fonte_ok\":%s,"
            "\"corrente_manutencao_max_a\":%.2f,"
            "\"demanda_deficit_g_dia\":%.2f}",
            diam, comp, (unsigned)pares,
            e.area_barra_cm2, e.massa_barra_g, e.area_anodo_cm2, e.area_efetiva_pct,
            e.limite_corrente_simulado ? "true" : "false", e.massa_util_g,
            e.corrente_recomendada_a, e.pwm_recomendado_pct,
            e.corrente_demanda_a, e.pwm_demanda_pct, e.j_demanda_ma_cm2,
            e.j_recomendado_ma_cm2, e.j_atual_ma_cm2, e.j_ok ? "true" : "false",
            e.ppm_atual, e.horas_fase_inicial,
            e.capacidade_g_dia, e.demanda_g_dia, e.demanda_ok ? "true" : "false", e.horas_necessarias,
            e.vida_dias, e.vida_meses,
            e.corrente_maxima_a, e.corrente_necessaria_a, e.pwm_necessario_pct,
            e.j_limite_ma_cm2, e.j_ok ? "true" : "false", e.capacidade_maxima_g_dia, e.diferenca_g_dia, (unsigned)e.status,
            volL, hDia, ppmAl, decay,
            gapMm, fonteV, kappa * 1000.0f, e0CelulaV,
            e.resistencia_estimada_ohm, e.tensao_prevista_v, e.duty_previsto_pct, e.fonte_ok ? "true" : "false",
            e.resistencia_nova_ohm, e.tensao_nova_v, e.duty_novo_pct, e.fonte_nova_ok ? "true" : "false",
            e.resistencia_base_ohm, e.resistencia_direta_ohm, e.resistencia_reversa_ohm,
            e.fonte_resistencia, e.polaridade_limitante,
            e.config_ok ? "true" : "false", e.config_msg,
            (unsigned)e.pares_min, e.comp_min_mm, e.diam_min_mm,
            e.pwm_inicial_pct, e.duty_inicial_pct, e.fonte_inicial_ok ? "true" : "false", e.inicial_horas_alerta ? "true" : "false",
            e.duty_manutencao_pct, e.manutencao_fonte_ok ? "true" : "false", e.corrente_manutencao_max_a, e.demanda_deficit_g_dia);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // Reset da referência de resistência (usado pelo botão da aba Configuração)
    server.on("/api/eng/reset_resistencia", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        comandosExecutar(Cmd::RESET_RESISTENCIA);
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"resistencia_calibrado\":%s}", resistividadeCalibrado ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.begin();
    Serial.println("[HTTP] Servidor Web iniciado na porta 80.");
}
