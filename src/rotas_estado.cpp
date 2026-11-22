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
#include "web_pages.h"
#include "web_assets.h"

#include <WiFi.h>
#include "comandos.h"
#include "protecoes.h"

// ============================================================================
// Rotas — extraídas de setupServidorWeb (src/main.cpp) na Fase A5.
// Mudança mecânica: os corpos dos handlers são byte-idênticos ao original.
// ============================================================================

// Copia 'src' para 'dst' (máx dstSize-1 chars) escapando caracteres que
// quebrariam JSON: aspas duplas e barra invertida são substituídas por espaço.
// Garante terminação nula. Retorna dst.
static char* copiarTextoJsonSeguro(char* dst, size_t dstSize, const char* src) {
    if (!src) src = "";
    size_t i = 0, j = 0;
    while (src[i] != '\0' && j + 1 < dstSize) {
        char c = src[i++];
        if (c == '"' || c == '\\') c = ' ';
        dst[j++] = c;
    }
    dst[j] = '\0';
    return dst;
}

// Buffers reutilizáveis para strings que vêm de fontes externas (falhas, Wi-Fi)
// e podem conter aspas/barra que quebrariam o JSON do /api/estado.
static char g_falhaCodigo[32]   = "";
static char g_falhaMsg[64]      = "";
static char g_wifiSsid[32]      = "";

void registrarRotasEstado() {
    // Recursos estaticos publicos e nao sensiveis, usados como logo e icones.
    server.on("/assets/zion-logo.jpg", HTTP_GET, []() {
        server.send_P(200, "image/jpeg", (const char*)WEB_LOGO_JPG, sizeof(WEB_LOGO_JPG));
    });
    server.on("/assets/zion-icon.png", HTTP_GET, []() {
        server.send_P(200, "image/png", (const char*)WEB_ICON_PNG, sizeof(WEB_ICON_PNG));
    });

    // 1. Página Principal em PROGMEM — servida em blocos (sendContent_P):    //    PAGE_INDEX + [PAGE_INDEX_ENG_LINK, somente em firmware de teste] + PAGE_INDEX_FIM.
    //    O link do rodapé para /engenharia NÃO existe no firmware de produção.
    server.on("/", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "text/html", "");
        server.sendContent_P(PAGE_INDEX);
#if FIRMWARE_ENGENHARIA
        server.sendContent_P(PAGE_INDEX_ENG_LINK);
#endif
        server.sendContent_P(PAGE_INDEX_FIM);
    });

    // 2. Página de Teste Exclusiva em PROGMEM
#if FIRMWARE_ENGENHARIA
    // Página de ENGENHARIA (somente em firmware de teste)
    server.on("/engenharia", HTTP_GET, []() {
        if (!autenticado()) return;
        server.send_P(200, "text/html", PAGE_TESTE);
    });
#endif

    // 3. API de Estado Geral (/api/estado)
    server.on("/api/estado", HTTP_GET, []() {
        if (!autenticado()) return;
        const char* stNome = "OFF";
        switch (estadoSistema) {
            case SystemState::BOOT_WAIT: stNome = "BOOT"; break;
            case SystemState::OFF: stNome = "OFF"; break;
            case SystemState::WAIT_PUMP_PRE: stNome = "PRE_BOMBA"; break;
            case SystemState::RUNNING: stNome = "RUNNING"; break;
            case SystemState::RAMP_UP: stNome = "RAMPA_SUBIDA"; break;
            case SystemState::RAMP_DOWN: stNome = "RAMPA_DESCIDA"; break;
            case SystemState::WAIT_PUMP_POST: stNome = "POS_BOMBA"; break;
            case SystemState::OVERTEMP_HOLD: stNome = "AGUARDA_TEMP"; break;
            case SystemState::PROBING_OVERCURRENT: stNome = "SONDAGEM"; break;
            case SystemState::WAIT_VOLTAGE_STABILIZATION: stNome = "ESTABILIZANDO"; break;
            case SystemState::FAULT: stNome = "FAULT"; break;
            default: stNome = "RUNNING"; break;
        }

        uint32_t restanteChoqueS = 0;
        if (modoLimpezaAtivo) {
            unsigned long decorridoS = (millis() - msInicioLimpeza) / 1000UL;
            unsigned long totalS = (unsigned long)limpezaDuracaoMin * 60UL; // duração em MINUTOS
            restanteChoqueS = (totalS > decorridoS) ? (totalS - decorridoS) : 0;
        }

        // Sanitiza strings de origem externa antes de montar o JSON, evitando
        // que aspas/barra em falhas ou SSID quebrem o parse do cliente.
        copiarTextoJsonSeguro(g_falhaCodigo, sizeof(g_falhaCodigo),
                              codigoFalhaAtiva ? codigoFalhaAtiva : "");
        copiarTextoJsonSeguro(g_falhaMsg, sizeof(g_falhaMsg),
                              mensagemFalhaAtiva ? mensagemFalhaAtiva : "");
        copiarTextoJsonSeguro(g_wifiSsid, sizeof(g_wifiSsid), WiFi.SSID().c_str());

        int nJson = snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"estado\":\"%s\",\"tensao_v\":%.2f,\"corrente_a\":%.3f,\"temperatura_c\":%.1f,"
            "\"corrente_target_pct\":%d,\"corrente_atual_pct\":%d,"
            "\"resistividade_ohm\":%.1f,\"resistividade_media_ohm\":%.1f,\"resistencia_media_direta_ohm\":%.1f,\"resistencia_media_reversa_ohm\":%.1f,\"delta_polaridade_pct\":%.1f,\"alarme_polaridade_divergente\":%s,\"divergencia_pct\":%.1f,\"alarme_divergencia\":%s,\"resistencia_calibrado\":%s,\"ms_ionizacao_calibracao\":%lu,"
            "\"falha_codigo\":\"%s\",\"falha_msg\":\"%s\",\"potencia_habilitada\":%s,"
            "\"potencia_aplicada\":%s,"
            "\"horas_ativas\":%.2f,\"volume_litros\":%u,"
            "\"sensor_temp_hab\":%s,"
            "\"bomba_ligada\":%s,\"xl4015_rele_ligado\":%s,\"polaridade_direta\":%s,\"rede_historico_sta\":%s,\"watchdog_suspenso\":%s,"
            "\"i2c_falhas\":%d,\"modo_choque\":%s,\"choque_restante_s\":%u,"
            "\"bomba_hab\":%s,\"manual_ativo\":%s,"
            "\"wifi_conectado\":%s,\"wifi_ssid\":\"%s\",\"wifi_ip\":\"%s\","
            "\"rssi_dbm\":%d,\"ap_ativo\":%s,\"modo\":\"%s\",\"modo_pendente\":\"%s\",\"transicao_modo\":%s,\"modo_acompanha_pct\":%u,"
            "\"agenda_rodando\":%s,\"agenda_dia\":%d,\"agenda_janela\":%d,"
            "\"volume_definido\":%s,"
            "\"bomba_sense\":%s,\"bomba_externa_ligada\":%s,"
            "\"temp_terminal_c\":%.1f,\"taxa_terminal_c_min\":%.2f,"
            "\"decay_pct\":%.2f,\"decay_auto_medicacoes\":%u,"
            "\"eletrodo_diam_mm\":%.2f,\"eletrodo_comp_mm\":%.0f,\"eletrodo_pares\":%u}",
            stNome,
            sensorTensaoV,
            sensorCorrenteA,
            sensorTemperaturaC,
            correnteTargetPct,
            correnteAtualPct,
            resistividadeOhm,
            resistividadeMediaOhm,
            resistividadeMediaDiretaOhm,
            resistividadeMediaReversaOhm,
            deltaPolaridadePct,
            alarmePolaridadeDivergente ? "true" : "false",
            divergenciaResistividadePct,
            alarmeResistividadeDivergente ? "true" : "false",
            resistividadeCalibrado ? "true" : "false",
            (unsigned long)msIonizacaoParaCalibracao,
            g_falhaCodigo,
            g_falhaMsg,
            saidaPotenciaHabilitada ? "true" : "false",
            (correnteAtualPct > 0 && !saidaPotenciaBloqueada()) ? "true" : "false",
            horasAtivasIonizacao,
            (unsigned)volumePiscinaLitros,
            sensorTempHabilitado ? "true" : "false",
            bombaLigada ? "true" : "false",
            digitalRead(IonizadorConfig::PIN_RELE_XL4015) == IonizadorConfig::RELE_XL4015_NIVEL_LIGADO ? "true" : "false",
            polaridadeDireta ? "true" : "false",
            jaConectouRoteadorAlgumaVez ? "true" : "false",
            watchdogSuspensoPorTempo ? "true" : "false",
            falhasConsecutivasI2C,
            modoLimpezaAtivo ? "true" : "false",
            (unsigned)restanteChoqueS,
            configPerifericos.bomba_aux_ativa ? "true" : "false",
            modoManualFuncaoAtiva ? "true" : "false",
            (WiFi.status() == WL_CONNECTED) ? "true" : "false",
            g_wifiSsid,
            WiFi.localIP().toString().c_str(),
            (WiFi.status() == WL_CONNECTED) ? (int)WiFi.RSSI() : 0,
            apLigado ? "true" : "false",
            nomeModoUsuario(modoUsuario),
            modoTransicaoPendente ? nomeModoUsuario(modoTransicaoDestino) : "",
            modoTransicaoPendente ? "true" : "false",
            (unsigned)modoAcompanhaCorrentePct,
            agendaRodando ? "true" : "false",
            (int)agendaDiaAtivo,
            (int)agendaJanelaAtiva,
            volumeDefinido ? "true" : "false",
            bombaSenseBruta ? "true" : "false",
            bombaExternaLigada ? "true" : "false",
            sensorTempTerminalC,
            taxaTempTerminalCMin,
            cuDecaimentoPctDia,
            (unsigned)decayAutoMedicoes,
            eletrodoDiamMm,
            eletrodoCompMm,
            (unsigned)eletrodoPares
        );
        if (nJson < 0 || (size_t)nJson >= sizeof(jsonBufferEstatico)) {
            Serial.println("[HTTP] AVISO: resposta /api/estado TRUNCADA (buffer JSON insuficiente).");
        }

        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 4. API de Diagnóstico e Configuração de Sensores
    server.on("/api/diagnostico/config", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            const char* corpo = corpoStr.c_str();
            int tp = jsonBooleano(corpo, "temp_ativa");
            if (tp == 0) {
                // Bloqueia desativar a proteção térmica com potência aplicada
                if (estadoSistema == SystemState::RUNNING || estadoSistema == SystemState::RAMP_UP) {
                    Serial.println("[SEGURANCA] Recusado desativar sensor de temperatura com potencia ativa.");
                } else {
                    comandosExecutar(Cmd::PERIFERICO_TEMP, 0);
                    // Grava o estado REAL resultante (o comando pode ter recusado)
                    prefs.putBool("per_temp", configPerifericos.sensor_temp_ativo);
                }
            } else if (tp == 1) { comandosExecutar(Cmd::PERIFERICO_TEMP, 1); prefs.putBool("per_temp", configPerifericos.sensor_temp_ativo); }

            if (jsonBooleano(corpo, "reset_rmedia") == 1) {
                resistividadeMediaOhm = (resistividadeOhm > 0.1f) ? resistividadeOhm : 24.0f;
            }

            long novoVol = jsonInteiro(corpo, "volume_litros", -1);
            if (novoVol > 0) {
                volumePiscinaLitros = (uint32_t)novoVol;
                volumeDefinido = true;
                prefs.putUInt("vol_piscina", volumePiscinaLitros);
                prefs.putBool("vol_set", true);
            }
        }
        server.send(200, "application/json", "{\"status\":\"ok\"}");
    });

    // 18. Reset Manual de Falha
    server.on("/api/reset", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        comandosExecutar(Cmd::RESET_FALHA);
        if (estadoSistema == SystemState::FAULT) {
            server.send(409, "application/json",
                "{\"status\":\"erro\",\"mensagem\":\"Falha mantida: verifique as condições elétricas e de temperatura, ou desative o monitoramento de temperatura antes de tentar novamente.\"}");
            return;
        }
        server.send(200, "application/json", "{\"status\":\"ok\",\"mensagem\":\"Falha resetada\"}");
    });

    // 19. Balanceamento de limpeza de eletrodos
    // GET  -> consulta o eletrodo devido e a polaridade atual
    // POST -> define o eletrodo devido: {"eletrodo":"direta"|"reversa"}
    server.on("/api/limpeza/balanceamento", HTTP_GET, []() {
        if (!autenticado()) return;
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"proximo_eletrodo\":\"%s\",\"polaridade_atual\":\"%s\",\"limpeza_ativa\":%s}",
            limpezaProximoEletrodoDireta() ? "direta" : "reversa",
            polaridadeDireta ? "direta" : "reversa",
            (modoLimpezaAtivo || limpezaSessaoAtiva) ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/limpeza/balanceamento", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (!server.hasArg("plain")) {
            server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Corpo da requisicao vazio\"}");
            return;
        }
        String cs = server.arg("plain");
        const char* corpo = cs.c_str();
        char eletrodo[16] = "";
        if (!jsonTexto(corpo, "eletrodo", eletrodo, sizeof(eletrodo))) {
            server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Campo 'eletrodo' nao informado\"}");
            return;
        }
        bool direta = (strcmp(eletrodo, "direta") == 0);
        if (strcmp(eletrodo, "direta") != 0 && strcmp(eletrodo, "reversa") != 0) {
            server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Valor invalido. Use 'direta' ou 'reversa'\"}");
            return;
        }
        limpezaDefinirProximoEletrodo(direta);
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"proximo_eletrodo\":\"%s\"}",
            direta ? "direta" : "reversa");
        server.send(200, "application/json", jsonBufferEstatico);
    });

}
