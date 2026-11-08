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
#include "protecoes.h"
#include <WiFi.h>

// ============================================================================
// Rotas — extraídas de setupServidorWeb (src/main.cpp) na Fase A5.
// Mudança mecânica: os corpos dos handlers são byte-idênticos ao original.
// ============================================================================

void registrarRotasEng() {
#if FIRMWARE_ENGENHARIA
    // Leitura/ajuste do intervalo de inversão automática (anti-desgaste dos eletrodos)
    server.on("/api/eng/inversao", HTTP_GET, []() {
        if (!autenticado()) return;
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"intervalo_s\":%u,\"carga_alvo_mah\":%.0f,\"carga_atual_mah\":%.0f,\"tempo_ion_s\":%u,\"polaridade_direta\":%s}",
            (unsigned)inversaoIntervaloSeg, alvoCargaAh * 1000.0f, cargaAcumuladaAh * 1000.0f,
            (unsigned)(msIonizacaoAcumulada / 1000UL), polaridadeDireta ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/inversao", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            const char* corpo = corpoStr.c_str();
            long val = jsonInteiro(corpo, "intervalo_s", -1);
            if (val >= 0) {
                if (val < 60) val = 60;
                if (val > 86400) val = 86400;
                inversaoIntervaloSeg = (uint32_t)val;
                prefs.putUInt("inv_int", inversaoIntervaloSeg);
            }
            long mah = jsonInteiro(corpo, "carga_alvo_mah", -1);
            if (mah >= 0) {
                if (mah < 10) mah = 10;         // mínimo 10 mAh
                if (mah > 100000) mah = 100000; // máximo 100 Ah
                alvoCargaAh = mah / 1000.0f;
                prefs.putFloat("inv_carga", alvoCargaAh);
            }
            Serial.printf("[ENG] Inversao: carga alvo=%.0f mAh, tempo max=%u s.\n",
                          alvoCargaAh * 1000.0f, (unsigned)inversaoIntervaloSeg);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"intervalo_s\":%u,\"carga_alvo_mah\":%.0f}",
            (unsigned)inversaoIntervaloSeg, alvoCargaAh * 1000.0f);
        server.send(200, "application/json", jsonBufferEstatico);
    });

server.on("/api/teste/potencia_hab", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            int hab = jsonBooleano(server.arg("plain").c_str(), "habilitada");
            if (hab == 1) {
                // Liberacao recusada com falha ativa: o latch FAULT so sai por
                // /api/reset com condicoes de seguranca confirmadas.
                if (estadoSistema == SystemState::FAULT) {
                    server.send(409, "application/json",
                                "{\"status\":\"erro\",\"mensagem\":\"Falha ativa: resolva a causa e use /api/reset antes de liberar a potencia\"}");
                    return;
                }
                comandosExecutar(Cmd::POTENCIA_HABILITAR, 1);
            } else if (hab == 0) {
                comandosExecutar(Cmd::POTENCIA_HABILITAR, 0);
            }
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"potencia_habilitada\":%s}", saidaPotenciaHabilitada ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

server.on("/api/teste/cenario", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        char cenario[24] = "";
        if (server.hasArg("plain")) {
            jsonTexto(server.arg("plain").c_str(), "cenario", cenario, sizeof(cenario));
        }

        if (strcmp(cenario, "normal") == 0) {
            sensorTensaoV = 12.0f;
            sensorTemperaturaC = 25.0f;
            resistividadeMediaOhm = 24.0f;
            resistividadeOhm = 24.0f;
            divergenciaResistividadePct = 0.0f;
            alarmeResistividadeDivergente = false;
            Serial.println("[SIM] Sensores normalizados: 12.0V, 25C, Fluxo OK.");
        } else if (strcmp(cenario, "subtensao") == 0) {
            sensorTensaoV = 9.2f;
            registrarFalha("E_UNDERVOLTAGE", "Subtensao de barramento (<10.5V)");
        } else if (strcmp(cenario, "sobretensao") == 0) {
            sensorTensaoV = 14.5f;
            registrarFalha("E_OVERVOLTAGE", "Sobretensao de barramento (>13.8V)");
        } else if (strcmp(cenario, "sobrecorrente") == 0) {
            sensorCorrenteA = 2.85f;
            registrarFalha("E_OVERCURRENT", "Sobrecorrente no circuito (>1.5A)");
        } else if (strcmp(cenario, "sobretemperatura") == 0) {
            sensorTemperaturaC = 68.0f;
            if (sensorTempHabilitado) {
                registrarFalha("E_OVERTEMP", "Sobretemperatura no controlador (>60C)");
            } else {
                Serial.println("[SIM] Sobretemperatura ignorada: sensor desativado (fallback 25C).");
            }
        } else if (strcmp(cenario, "calcificacao") == 0) {
            resistividadeOhm = 42.0f;
            divergenciaResistividadePct = 75.0f;
            alarmeResistividadeDivergente = true;
            Serial.println("[RESISTIVIDADE] Incrustacao injetada: R=42 Ohm (+75% divergencia).");
        } else {
            server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Cenario desconhecido\"}");
            return;
        }

        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"cenario\":\"%s\"}", cenario);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 20. Acionamento DIRETO da Bomba Auxiliar (bypass da sequência automática;
    //     permitido apenas com o sistema em repouso para não brigar com a FSM)
    server.on("/api/eng/bomba", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (estadoSistema != SystemState::OFF && estadoSistema != SystemState::BOOT_WAIT) {
            server.send(409, "application/json",
                        "{\"status\":\"erro\",\"mensagem\":\"Sequencia automatica em curso: aguarde ou desligue antes do acionamento direto\"}");
            return;
        }
        if (server.hasArg("plain")) {
            int ligar = jsonBooleano(server.arg("plain").c_str(), "ligar");
            if (ligar == 1) comandosExecutar(Cmd::BOMBA, 1);
            else if (ligar == 0) comandosExecutar(Cmd::BOMBA, 0);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
                 "{\"status\":\"ok\",\"bomba_ligada\":%s}", bombaLigada ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 21. Strobe dos LEDs de Status (GPIO 23) e Falha (GPIO 4) — teste visual
    server.on("/api/eng/leds", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            int ativar = jsonBooleano(server.arg("plain").c_str(), "ativo");
            if (ativar == 1) comandosExecutar(Cmd::STROBE_LEDS, 1);
            else if (ativar == 0) comandosExecutar(Cmd::STROBE_LEDS, 0);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
                 "{\"status\":\"ok\",\"strobe_ativo\":%s}", engStrobeAtivo ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 22. Parâmetros de bancada: tempos e rampa — leitura (GET) e gravação NVS (POST)
    server.on("/api/eng/tempos", HTTP_GET, []() {
        if (!autenticado()) return;
        bool alterado = (tempoPreFluxoS != IonizadorConfig::BOMBA_ATRASO_PRE_FLUXO_PADRAO_S ||
                         tempoPospurgaS != IonizadorConfig::BOMBA_ATRASO_POS_PURGA_PADRAO_S ||
                         duracaoSondagemMs != IonizadorConfig::PROBE_DURATION_MS ||
                         tempoEstabilizacaoMs != IonizadorConfig::STABILIZATION_MS ||
                         deadTimeInversaoMs != IonizadorConfig::DRV8871_DEAD_TIME_MS ||
                         rampaIncSubidaPct != IonizadorConfig::RAMP_INC_PERCENT ||
                         rampaIncDescidaPct != IonizadorConfig::RAMP_INC_PERCENT ||
                         rampaPassoMs != IonizadorConfig::RAMP_STEP_MS);
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"pre_fluxo_s\":%u,\"pos_purga_s\":%u,\"sondagem_ms\":%u,\"estabilizacao_ms\":%u,\"dead_time_ms\":%u,"
            "\"rampa_subida_pct\":%u,\"rampa_descida_pct\":%u,\"rampa_passo_ms\":%u,"
            "\"padrao_fabrica\":{\"pre_fluxo_s\":%u,\"pos_purga_s\":%u,\"sondagem_ms\":%u,\"estabilizacao_ms\":%u,\"dead_time_ms\":%u,"
            "\"rampa_subida_pct\":%u,\"rampa_descida_pct\":%u,\"rampa_passo_ms\":%u},"
            "\"alterado_do_padrao\":%s}",
            (unsigned)tempoPreFluxoS, (unsigned)tempoPospurgaS, (unsigned)duracaoSondagemMs,
            (unsigned)tempoEstabilizacaoMs, (unsigned)deadTimeInversaoMs,
            (unsigned)rampaIncSubidaPct, (unsigned)rampaIncDescidaPct, (unsigned)rampaPassoMs,
            (unsigned)IonizadorConfig::BOMBA_ATRASO_PRE_FLUXO_PADRAO_S,
            (unsigned)IonizadorConfig::BOMBA_ATRASO_POS_PURGA_PADRAO_S,
            (unsigned)IonizadorConfig::PROBE_DURATION_MS,
            (unsigned)IonizadorConfig::STABILIZATION_MS,
            (unsigned)IonizadorConfig::DRV8871_DEAD_TIME_MS,
            (unsigned)IonizadorConfig::RAMP_INC_PERCENT,
            (unsigned)IonizadorConfig::RAMP_INC_PERCENT,
            (unsigned)IonizadorConfig::RAMP_STEP_MS,
            alterado ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/tempos", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            const char* corpo = server.arg("plain").c_str();
            if (jsonBooleano(corpo, "padrao_fabrica") == 1) {
                // Restaurar padrões de fábrica (apaga as chaves da NVS)
                tempoPreFluxoS = IonizadorConfig::BOMBA_ATRASO_PRE_FLUXO_PADRAO_S;
                tempoPospurgaS = IonizadorConfig::BOMBA_ATRASO_POS_PURGA_PADRAO_S;
                duracaoSondagemMs = IonizadorConfig::PROBE_DURATION_MS;
                tempoEstabilizacaoMs = IonizadorConfig::STABILIZATION_MS;
                deadTimeInversaoMs = IonizadorConfig::DRV8871_DEAD_TIME_MS;
                rampaIncSubidaPct = IonizadorConfig::RAMP_INC_PERCENT;
                rampaIncDescidaPct = IonizadorConfig::RAMP_INC_PERCENT;
                rampaPassoMs = IonizadorConfig::RAMP_STEP_MS;
                prefs.remove("t_pre_s"); prefs.remove("t_pos_s"); prefs.remove("t_probe_ms");
                prefs.remove("t_estab_ms"); prefs.remove("t_dead_ms");
                prefs.remove("r_up"); prefs.remove("r_dn"); prefs.remove("r_ms");
                Serial.println("[ENG] Parametros de tempo/rampa restaurados para os padroes de fabrica.");
            } else {
                long v;
                v = jsonInteiro(corpo, "pre_fluxo_s", -1);
                if (v >= 0) {
                    tempoPreFluxoS = (uint32_t)constrain((unsigned long)v,
                                        (unsigned long)IonizadorConfig::TEMPO_PRE_FLUXO_MIN_S,
                                        (unsigned long)IonizadorConfig::TEMPO_PRE_FLUXO_MAX_S);
                    prefs.putUInt("t_pre_s", tempoPreFluxoS);
                }
                v = jsonInteiro(corpo, "pos_purga_s", -1);
                if (v >= 0) {
                    tempoPospurgaS = (uint32_t)constrain((unsigned long)v,
                                         (unsigned long)IonizadorConfig::TEMPO_POS_PURGA_MIN_S,
                                         (unsigned long)IonizadorConfig::TEMPO_POS_PURGA_MAX_S);
                    prefs.putUInt("t_pos_s", tempoPospurgaS);
                }
                v = jsonInteiro(corpo, "sondagem_ms", -1);
                if (v >= 0) {
                    duracaoSondagemMs = (uint32_t)constrain((unsigned long)v,
                                          (unsigned long)IonizadorConfig::SONDAGEM_MIN_MS,
                                          (unsigned long)IonizadorConfig::SONDAGEM_MAX_MS);
                    prefs.putUInt("t_probe_ms", duracaoSondagemMs);
                }
                v = jsonInteiro(corpo, "estabilizacao_ms", -1);
                if (v >= 0) {
                    tempoEstabilizacaoMs = (uint32_t)constrain((unsigned long)v,
                                             (unsigned long)IonizadorConfig::ESTABILIZACAO_MIN_MS,
                                             (unsigned long)IonizadorConfig::ESTABILIZACAO_MAX_MS);
                    prefs.putUInt("t_estab_ms", tempoEstabilizacaoMs);
                }
                v = jsonInteiro(corpo, "dead_time_ms", -1);
                if (v >= 0) {
                    deadTimeInversaoMs = (uint32_t)constrain((unsigned long)v,
                                           (unsigned long)IonizadorConfig::DEAD_TIME_MIN_MS,
                                           (unsigned long)IonizadorConfig::DEAD_TIME_MAX_MS);
                    prefs.putUInt("t_dead_ms", deadTimeInversaoMs);
                }
                v = jsonInteiro(corpo, "rampa_subida_pct", -1);
                if (v >= 0) {
                    rampaIncSubidaPct = (uint8_t)constrain((unsigned long)v,
                                          (unsigned long)IonizadorConfig::RAMPA_INC_MIN_PCT,
                                          (unsigned long)IonizadorConfig::RAMPA_INC_MAX_PCT);
                    prefs.putUChar("r_up", rampaIncSubidaPct);
                }
                v = jsonInteiro(corpo, "rampa_descida_pct", -1);
                if (v >= 0) {
                    rampaIncDescidaPct = (uint8_t)constrain((unsigned long)v,
                                           (unsigned long)IonizadorConfig::RAMPA_INC_MIN_PCT,
                                           (unsigned long)IonizadorConfig::RAMPA_INC_MAX_PCT);
                    prefs.putUChar("r_dn", rampaIncDescidaPct);
                }
                v = jsonInteiro(corpo, "rampa_passo_ms", -1);
                if (v >= 0) {
                    rampaPassoMs = (uint16_t)constrain((unsigned long)v,
                                     (unsigned long)IonizadorConfig::RAMPA_PASSO_MIN_MS,
                                     (unsigned long)IonizadorConfig::RAMPA_PASSO_MAX_MS);
                    prefs.putUShort("r_ms", rampaPassoMs);
                }
                Serial.printf("[ENG] Bancada: pre=%us pos=%us probe=%ums estab=%ums dead=%ums | rampa: +%u%%/-%u%% a cada %ums\n",
                              (unsigned)tempoPreFluxoS, (unsigned)tempoPospurgaS, (unsigned)duracaoSondagemMs,
                              (unsigned)tempoEstabilizacaoMs, (unsigned)deadTimeInversaoMs,
                              (unsigned)rampaIncSubidaPct, (unsigned)rampaIncDescidaPct, (unsigned)rampaPassoMs);
            }
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"pre_fluxo_s\":%u,\"pos_purga_s\":%u,\"sondagem_ms\":%u,\"estabilizacao_ms\":%u,\"dead_time_ms\":%u,"
            "\"rampa_subida_pct\":%u,\"rampa_descida_pct\":%u,\"rampa_passo_ms\":%u}",            (unsigned)tempoPreFluxoS, (unsigned)tempoPospurgaS, (unsigned)duracaoSondagemMs,
            (unsigned)tempoEstabilizacaoMs, (unsigned)deadTimeInversaoMs,
            (unsigned)rampaIncSubidaPct, (unsigned)rampaIncDescidaPct, (unsigned)rampaPassoMs);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 23. Diagnóstico INA226/I2C + Informações do Sistema (rota de ENGENHARIA)
    server.on("/api/eng/diagnostico", HTTP_GET, []() {
        if (!autenticado()) return;
        uint32_t taxaFalhaPct = 0;
        if (amostrasJanelaI2C > 0) taxaFalhaPct = (uint32_t)falhasJanelaI2C * 100U / amostrasJanelaI2C;
        unsigned long idadeUltimaLeitura = millis() - msUltimaLeituraValida;
        int rssi = (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0;
        int nJson = snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"tensao_v\":%.3f,\"corrente_a\":%.4f,\"leitura_valida\":%s,"
            "\"mfg_id\":\"0x%04X\",\"mfg_ok\":%s,"
            "\"i2c\":{\"janela_ms\":%u,\"amostras\":%u,\"falhas\":%u,\"taxa_falha_pct\":%u,"
            "\"falhas_consecutivas\":%u,\"idade_ultima_leitura_ms\":%u},"
            "\"controle\":{\"pid_ativo\":%s,\"pwm_alvo_pct\":%u,\"pwm_atual_pct\":%u,"
            "\"corrente_estimada_a\":%.3f,\"corrente_real_a\":%.3f},"
            "\"sistema\":{\"versao\":\"%s\",\"uptime_s\":%lu,\"heap_livre\":%u,\"rssi_dbm\":%d,"
            "\"wifi_conectado\":%s,\"ap_ativo\":%s,\"ip\":\"%s\",\"strobe_ativo\":%s}}",
            sensorTensaoV, sensorCorrenteA,
            leituraSensorValida ? "true" : "false",
            inaManufacturerId, inaIdentificadoNoBoot ? "true" : "false",
            (unsigned)IonizadorConfig::I2C_JANELA_DIAGNOSTICO_MS,
            (unsigned)amostrasJanelaI2C, (unsigned)falhasJanelaI2C, (unsigned)taxaFalhaPct,
            (unsigned)falhasConsecutivasI2C, (unsigned)idadeUltimaLeitura,
            (!pidMalhaAbertaTeste) ? "true" : "false",
            (unsigned)correnteTargetPct, (unsigned)correnteAtualPct,
            correnteEstimadaA, sensorCorrenteA,
            IonizadorConfig::FIRMWARE_VERSION,
            (unsigned long)(millis() / 1000UL), (unsigned)ESP.getFreeHeap(), rssi,
            (WiFi.status() == WL_CONNECTED) ? "true" : "false",
            apLigado ? "true" : "false",
            WiFi.localIP().toString().c_str(),
            engStrobeAtivo ? "true" : "false");
        if (nJson < 0 || (size_t)nJson >= sizeof(jsonBufferEstatico)) {
            Serial.println("[HTTP] AVISO: resposta /api/eng/diagnostico TRUNCADA (buffer JSON insuficiente).");
        }
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 24. Relatório de Comissionamento: snapshot completo em JSON streaming chunked
    //     (mesmo padrão da exportação de auditoria — suporta histórico de 50 falhas)
    server.on("/api/eng/relatorio", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.sendHeader("Content-Disposition", "attachment; filename=\"relatorio_comissionamento.json\"");
        server.send(200, "application/json", "");

        // Buffer LOCAL de STACK (sem fragmentação de heap). Pior caso calculado
        // por chunk: cabecalho ~147B, sensores ~294B, i2c+tempos ~262B, pid ~92B.
        // Antes: bufRel[512] com os trechos i2c+tempos+pid unificados (~463B) —
        // margem de apenas ~49B: qualquer campo novo truncaria o JSON
        // SILENCIOSAMENTE no meio do stream, corrompendo o relatório baixado.
        char bufRel[640];
        uint32_t taxaFalhaPct = (amostrasJanelaI2C > 0)
                                ? (uint32_t)falhasJanelaI2C * 100U / amostrasJanelaI2C : 0;

        // Cabeçalho + identificação do equipamento
        int nRel = snprintf(bufRel, sizeof(bufRel),
            "{\"tipo\":\"relatorio_comissionamento\",\"versao_firmware\":\"%s\","
            "\"uptime_s\":%lu,\"heap_livre\":%u,\"rssi_dbm\":%d,\"ip\":\"%s\",",
            IonizadorConfig::FIRMWARE_VERSION, (unsigned long)(millis() / 1000UL),
            (unsigned)ESP.getFreeHeap(),
            (WiFi.status() == WL_CONNECTED) ? (int)WiFi.RSSI() : 0,
            WiFi.localIP().toString().c_str());
        if (nRel < 0 || (size_t)nRel >= sizeof(bufRel)) {
            Serial.println("[HTTP] AVISO: relatorio TRUNCADO no cabecalho (buffer insuficiente).");
        }
        server.sendContent(bufRel);

        // Snapshot dos sensores no instante do relatório
        nRel = snprintf(bufRel, sizeof(bufRel),
            "\"sensores\":{\"tensao_v\":%.3f,\"corrente_a\":%.4f,\"temperatura_c\":%.1f,"
            "\"resistividade_ohm\":%.1f,\"resistividade_media_ohm\":%.1f,\"leitura_valida\":%s,"
            "\"fluxo_detectado\":%s,\"bomba_ligada\":%s,\"polaridade_direta\":%s,"
            "\"potencia_habilitada\":%s,\"corrente_atual_pct\":%u},",
            sensorTensaoV, sensorCorrenteA, sensorTemperaturaC,
            resistividadeOhm, resistividadeMediaOhm,
            leituraSensorValida ? "true" : "false",
            "true", // fluxostato removido: campo mantido por compatibilidade
            bombaLigada ? "true" : "false",
            polaridadeDireta ? "true" : "false",
            saidaPotenciaHabilitada ? "true" : "false",
            (unsigned)correnteAtualPct);
        if (nRel < 0 || (size_t)nRel >= sizeof(bufRel)) {
            Serial.println("[HTTP] AVISO: relatorio TRUNCADO no trecho sensores (buffer insuficiente).");
        }
        server.sendContent(bufRel);

        // Diagnóstico I2C e parâmetros de tempo de bancada (trecho dividido em 2:
        // antes i2c+tempos+pid saíam numa única snprintf de ~463B — agora cada
        // parte tem folga >300B e o PID fica em um chunk próprio, facilmente auditável)
        nRel = snprintf(bufRel, sizeof(bufRel),
            "\"i2c\":{\"mfg_id\":\"0x%04X\",\"mfg_ok\":%s,\"amostras_janela\":%u,\"falhas_janela\":%u,"
            "\"taxa_falha_pct\":%u,\"falhas_consecutivas\":%u},"
            "\"tempos_bancada\":{\"pre_fluxo_s\":%u,\"pos_purga_s\":%u,\"sondagem_ms\":%u,"
            "\"estabilizacao_ms\":%u,\"dead_time_ms\":%u,\"rampa_subida_pct\":%u,\"rampa_descida_pct\":%u,"
            "\"rampa_passo_ms\":%u,\"inversao_intervalo_s\":%u,\"carga_alvo_mah\":%.0f},",
            inaManufacturerId, inaIdentificadoNoBoot ? "true" : "false",
            (unsigned)amostrasJanelaI2C, (unsigned)falhasJanelaI2C, (unsigned)taxaFalhaPct,
            (unsigned)falhasConsecutivasI2C,
            (unsigned)tempoPreFluxoS, (unsigned)tempoPospurgaS, (unsigned)duracaoSondagemMs,
            (unsigned)tempoEstabilizacaoMs, (unsigned)deadTimeInversaoMs,
            (unsigned)rampaIncSubidaPct, (unsigned)rampaIncDescidaPct, (unsigned)rampaPassoMs,
            (unsigned)inversaoIntervaloSeg, alvoCargaAh * 1000.0f);
        if (nRel < 0 || (size_t)nRel >= sizeof(bufRel)) {
            Serial.println("[HTTP] AVISO: relatorio TRUNCADO no trecho i2c/tempos (buffer insuficiente).");
        }
        server.sendContent(bufRel);

        // Controlador PID de corrente (estado no instante do relatório)
        nRel = snprintf(bufRel, sizeof(bufRel),
            "\"pid\":{\"ativo\":%s,\"setpoint_a\":%.2f,\"inom_a\":%.2f,\"kp\":%.1f,\"ki\":%.1f,\"kd\":%.1f},",
            (!pidMalhaAbertaTeste) ? "true" : "false", pidSetpointEfetivoA(), pidINominalA, pidKp, pidKi, pidKd);
        if (nRel < 0 || (size_t)nRel >= sizeof(bufRel)) {
            Serial.println("[HTTP] AVISO: relatorio TRUNCADO no trecho pid (buffer insuficiente).");
        }
        server.sendContent(bufRel);

        // Limpeza de Eletrodos (parâmetros no instante do relatório)
        nRel = snprintf(bufRel, sizeof(bufRel),
            "\"limpeza\":{\"inom_a\":%.2f,\"duracao_min\":%u,\"purga_janela_min\":%u,\"purga_modo\":%u},",
            limpezaInomA, (unsigned)limpezaDuracaoMin, (unsigned)purgaJanelaMin, (unsigned)purgaModo);
        if (nRel < 0 || (size_t)nRel >= sizeof(bufRel)) {
            Serial.println("[HTTP] AVISO: relatorio TRUNCADO no trecho limpeza (buffer insuficiente).");
        }
        server.sendContent(bufRel);

        // Histórico circular de falhas (mesmo padrão da rota 14)
        server.sendContent("\"historico_falhas\":[");
        char bufReg[288];
        for (uint8_t i = 0; i < totalFalhasRegistradas; i++) {
            uint8_t idx = (indiceHistoricoFalhas + IonizadorConfig::MAX_HISTORICO_FALHAS - totalFalhasRegistradas + i) % IonizadorConfig::MAX_HISTORICO_FALHAS;
            RegistroFalhaAuditoria &f = historicoFalhas[idx];
            int nReg = snprintf(bufReg, sizeof(bufReg),
                "%s{\"id\":%d,\"data\":\"+%us\",\"codigo\":\"%s\",\"motivo\":\"%s\",\"v\":%.1f,\"a\":%.2f,\"t\":%.1f}\n",
                (i > 0) ? "," : "", i + 1, (unsigned)f.timestamp_s, f.codigo, f.motivo,
                f.tensao_v, f.corrente_a, f.temperatura_c);
            if (nReg < 0 || (size_t)nReg >= sizeof(bufReg)) {
                Serial.println("[HTTP] AVISO: relatorio TRUNCADO em historico_falhas (buffer insuficiente).");
            }
            server.sendContent(bufReg);
        }
        server.sendContent("]");
        server.sendContent("}");
        server.sendContent(""); // Finaliza o stream chunked
    });

    // 25. Reset de Fábrica pela WEB — exige {"confirmar":"SIM"} no corpo.
    //     Mesmo efeito do botão físico: apaga a NVS inteira e reinicia.
    server.on("/api/eng/reset_fabrica", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        char confirmacao[8] = "";
        if (server.hasArg("plain")) {
            jsonTexto(server.arg("plain").c_str(), "confirmar", confirmacao, sizeof(confirmacao));
        }
        if (strcmp(confirmacao, "SIM") != 0) {
            server.send(400, "application/json",
                        "{\"status\":\"erro\",\"mensagem\":\"Confirmacao obrigatoria: envie {\\\"confirmar\\\":\\\"SIM\\\"}\"}");
            return;
        }
        Serial.println("[RESET] RESET DE FABRICA via web: apagando NVS...");
        // Corte seguro de saídas: passa por comando porque quem escreve no estágio
        // de potência é a task de CONTROLE (Nível 1) — e aqui esperamos o corte
        // acontecer antes de apagar a NVS e reiniciar.
        comandosExecutarEAguardar(Cmd::CORTE_SEGURO, 0, 0, 500);
        delay(50);
        prefs.clear();
        delay(400);
        ESP.restart();
    });

    // 26. Controlador PID de corrente (loop de controle NORMAL da aplicação):
    //     leitura de ganhos/estado (GET) e ajuste/persistência NVS (POST).
    //     O setpoint em A deriva do alvo % da FSM (sp = alvo% × I nominal).
    //     Em Engenharia, "malha_aberta_teste" suspende o PID p/ teste A/B.
    server.on("/api/eng/pid", HTTP_GET, []() {
        if (!autenticado()) return;
        int nJson = snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"ativo\":%s,\"malha_aberta_teste\":%s,\"setpoint_a\":%.2f,\"inom_a\":%.2f,"
            "\"kp\":%.1f,\"ki\":%.1f,\"kd\":%.1f,"
            "\"pwm_alvo_pct\":%u,\"pwm_atual_pct\":%u,"
            "\"corrente_real_a\":%.3f,\"corrente_estimada_a\":%.3f}",
            (!pidMalhaAbertaTeste) ? "true" : "false", pidMalhaAbertaTeste ? "true" : "false",
            pidSetpointEfetivoA(), pidINominalA, pidKp, pidKi, pidKd,
            (unsigned)correnteTargetPct, (unsigned)correnteAtualPct,
            sensorCorrenteA, correnteEstimadaA);
        if (nJson < 0 || (size_t)nJson >= sizeof(jsonBufferEstatico)) {
            Serial.println("[HTTP] AVISO: resposta /api/eng/pid TRUNCADA (buffer JSON insuficiente).");
        }
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/pid", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            const char* corpo = server.arg("plain").c_str();
            if (jsonBooleano(corpo, "padrao_fabrica") == 1) {
                pidKp = IonizadorConfig::PID_KP_PADRAO;
                pidKi = IonizadorConfig::PID_KI_PADRAO;
                pidKd = IonizadorConfig::PID_KD_PADRAO;
                pidINominalA = IonizadorConfig::PID_INOMINAL_PADRAO_A;
                prefs.remove("pid_kp"); prefs.remove("pid_ki"); prefs.remove("pid_kd"); prefs.remove("pid_inom");
                Serial.println("[ENG] Ganhos do PID restaurados para os padroes de fabrica.");
            } else {
                float f = jsonDecimal(corpo, "kp", -1.0f);
                if (f >= 0.0f) {
                    pidKp = constrain(f, 0.0f, IonizadorConfig::PID_KP_MAX);
                    prefs.putFloat("pid_kp", pidKp);
                }
                f = jsonDecimal(corpo, "ki", -1.0f);
                if (f >= 0.0f) {
                    pidKi = constrain(f, 0.0f, IonizadorConfig::PID_KI_MAX);
                    prefs.putFloat("pid_ki", pidKi);
                }
                f = jsonDecimal(corpo, "kd", -1.0f);
                if (f >= 0.0f) {
                    pidKd = constrain(f, 0.0f, IonizadorConfig::PID_KD_MAX);
                    prefs.putFloat("pid_kd", pidKd);
                }
                f = jsonDecimal(corpo, "inom_a", -1.0f);
                if (f >= 0.0f) {
                    // Corrente nominal a 100% de duty (calibração da célula na bancada)
                    pidINominalA = constrain(f, IonizadorConfig::PID_INOMINAL_MIN_A, IonizadorConfig::PID_INOMINAL_MAX_A);
                    prefs.putFloat("pid_inom", pidINominalA);
                }
                // Compatibilidade: setpoint em A agora deriva do alvo % da FSM
                f = jsonDecimal(corpo, "setpoint_a", -1.0f);
                if (f >= 0.0f && pidINominalA > 0.05f) {
                    long pctSp = (long)(((float)f / pidINominalA) * 100.0f + 0.5f);
                    comandosExecutar(Cmd::ALVO_CORRENTE, (uint8_t)constrain(pctSp, 0, 100));
                    Serial.printf("[ENG] Setpoint %.2fA -> alvo %d%% (I nom %.2fA)\n",
                                  f, (int)correnteTargetPct, pidINominalA);
                }
            }
            // Teste A/B de bancada: "malha_aberta_teste" suspende o PID (rampa pura).
            // "ativo" mantido por compatibilidade: 1 = malha fechada, 0 = malha aberta.
            int aberta = jsonBooleano(corpo, "malha_aberta_teste");
            if (aberta < 0) {
                int at = jsonBooleano(corpo, "ativo");
                if (at >= 0) aberta = (at == 1) ? 0 : 1;
            }
            if (aberta == 1) {
                pidMalhaAbertaTeste = true;
                pidResetar();
                prefs.putBool("pid_aberta", true);
            } else if (aberta == 0) {
                pidMalhaAbertaTeste = false;
                pidResetar();
                prefs.putBool("pid_aberta", false);
            }
            Serial.printf("[ENG] PID: malha_fechada=%s sp=%.2fA inom=%.2fA Kp=%.1f Ki=%.1f Kd=%.1f\n",
                          (!pidMalhaAbertaTeste) ? "true" : "false", pidSetpointEfetivoA(),
                          pidINominalA, pidKp, pidKi, pidKd);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"ativo\":%s,\"malha_aberta_teste\":%s,\"setpoint_a\":%.2f,\"inom_a\":%.2f,\"kp\":%.1f,\"ki\":%.1f,\"kd\":%.1f}",
            (!pidMalhaAbertaTeste) ? "true" : "false", pidMalhaAbertaTeste ? "true" : "false",
            pidSetpointEfetivoA(), pidINominalA, pidKp, pidKi, pidKd);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 27. Limpeza de Eletrodos (bancada): parâmetros NVS + status da sessão 1:2:1
    server.on("/api/eng/limpeza", HTTP_GET, []() {
        if (!autenticado()) return;
        uint32_t restanteS = 0;
        if (limpezaSessaoAtiva && limpezaSessaoTotalMs > 0) {
            unsigned long decorridoTotal = (limpezaFase >= 2 ? (unsigned long)limpezaFase1Ms : 0) +
                                           (limpezaFase >= 3 ? (unsigned long)limpezaFase2Ms : 0) +
                                           (millis() - msInicioFaseLimpeza);
            restanteS = (limpezaSessaoTotalMs > decorridoTotal)
                        ? (uint32_t)((limpezaSessaoTotalMs - decorridoTotal) / 1000UL) : 0;
        }
        bool polaridadeOk = (!limpezaSessaoAtiva) || (polaridadeDireta == limpezaPolaridadeInicial);
        int nJson = snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"inom_a\":%.2f,\"duracao_min\":%u,\"purga_janela_min\":%u,\"purga_modo\":%u,"
            "\"intervalo_h\":%.1f,\"horas_acum\":%.1f,"
            "\"sessao_ativa\":%s,\"fase\":%u,\"polaridade_ok\":%s,\"restante_s\":%u,"
            "\"modo_unico\":%s,\"purg_pendente\":%s}",
            limpezaInomA, (unsigned)limpezaDuracaoMin, (unsigned)purgaJanelaMin, (unsigned)purgaModo,
            limpezaIntervaloHoras, horasDesdeLimpeza,
            limpezaSessaoAtiva ? "true" : "false", (unsigned)limpezaFase,
            polaridadeOk ? "true" : "false", (unsigned)restanteS,
            modoLimpezaAtivo ? "true" : "false",
            (limpezaPendAgenda || limpezaPendManual) ? "true" : "false");
        if (nJson < 0 || (size_t)nJson >= sizeof(jsonBufferEstatico)) {
            Serial.println("[HTTP] AVISO: resposta /api/eng/limpeza TRUNCADA (buffer JSON insuficiente).");
        }
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/limpeza", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            const char* corpo = server.arg("plain").c_str();
            if (jsonBooleano(corpo, "padrao_fabrica") == 1) {
                limpezaInomA = IonizadorConfig::LIMPEZA_INOM_PADRAO_A;
                limpezaDuracaoMin = IonizadorConfig::LIMPEZA_DURACAO_PADRAO_MIN;
                purgaJanelaMin = IonizadorConfig::PURGA_JANELA_PADRAO_MIN;
                purgaModo = IonizadorConfig::PURGA_MODO_PADRAO;
                limpezaIntervaloHoras = IonizadorConfig::LIMPEZA_INTERVALO_HORAS_PADRAO;
                prefs.remove("lim_inom"); prefs.remove("lim_min");
                prefs.remove("purg_min"); prefs.remove("purg_modo");
                prefs.remove("lim_int_h");
                Serial.println("[ENG] Parâmetros de limpeza restaurados para os padrões de fábrica.");
            } else {
                float f = jsonDecimal(corpo, "inom_a", -1.0f);
                if (f >= 0.0f) {
                    limpezaInomA = constrain(f, IonizadorConfig::LIMPEZA_INOM_MIN_A, IonizadorConfig::LIMPEZA_INOM_MAX_A);
                    prefs.putFloat("lim_inom", limpezaInomA);
                }
                long v = jsonInteiro(corpo, "duracao_min", -1);
                if (v >= 0) {
                    limpezaDuracaoMin = (uint8_t)constrain((unsigned long)v,
                        (unsigned long)IonizadorConfig::LIMPEZA_DURACAO_MIN_MIN,
                        (unsigned long)IonizadorConfig::LIMPEZA_DURACAO_MAX_MIN);
                    prefs.putUChar("lim_min", limpezaDuracaoMin);
                }
                v = jsonInteiro(corpo, "purga_janela_min", -1);
                if (v >= 0) {
                    purgaJanelaMin = (uint8_t)constrain((unsigned long)v,
                        (unsigned long)IonizadorConfig::PURGA_JANELA_MIN_MIN,
                        (unsigned long)IonizadorConfig::PURGA_JANELA_MAX_MIN);
                    prefs.putUChar("purg_min", purgaJanelaMin);
                }
                v = jsonInteiro(corpo, "purga_modo", -1);
                if (v >= 0) {
                    purgaModo = (uint8_t)constrain(v, 0L, (long)IonizadorConfig::PURGA_MODO_MAX);
                    prefs.putUChar("purg_modo", purgaModo);
                }
                float fh = jsonDecimal(corpo, "intervalo_h", -1.0f);
                if (fh >= 0.0f) {
                    limpezaIntervaloHoras = constrain(fh,
                        IonizadorConfig::LIMPEZA_INTERVALO_HORAS_MIN, IonizadorConfig::LIMPEZA_INTERVALO_HORAS_MAX);
                    prefs.putFloat("lim_int_h", limpezaIntervaloHoras);
                }
            }
            // iniciarLimpeza recusa internamente se já houver limpeza em andamento
            if (jsonBooleano(corpo, "iniciar") == 1) comandosExecutar(Cmd::LIMPEZA_INICIAR, (uint8_t)ModoOperacao::MANUAL, 0);
            if (jsonBooleano(corpo, "cancelar") == 1) comandosExecutar(Cmd::LIMPEZA_CANCELAR);
            Serial.printf("[ENG] Limpeza: inom=%.2fA dur=%umin purga=%umin modo=%u\n",
                          limpezaInomA, (unsigned)limpezaDuracaoMin,
                          (unsigned)purgaJanelaMin, (unsigned)purgaModo);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"inom_a\":%.2f,\"duracao_min\":%u,\"purga_janela_min\":%u,\"purga_modo\":%u,\"intervalo_h\":%.1f}",
            limpezaInomA, (unsigned)limpezaDuracaoMin, (unsigned)purgaJanelaMin, (unsigned)purgaModo,
            limpezaIntervaloHoras);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 27b. Parâmetros de Resistência da Célula por Polaridade (ajustáveis em Engenharia)
    server.on("/api/eng/resistencia", HTTP_GET, []() {
        if (!autenticado()) return;
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"alpha_media\":%.3f,\"alpha_direta\":%.3f,\"alpha_reversa\":%.3f,\"limiar_div_pct\":%.1f,\"limiar_delta_pol_pct\":%.1f,\"tempo_calib_h\":%.1f}",
            resistenciaAlphaMedia, resistenciaAlphaDireta, resistenciaAlphaReversa, resistenciaLimiarDivPct, resistenciaLimiarDeltaPolPct, resistenciaTempoCalibH);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/resistencia", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            const char* corpo = server.arg("plain").c_str();
            if (jsonBooleano(corpo, "padrao_fabrica") == 1) {
                resistenciaAlphaMedia = IonizadorConfig::RESISTIVIDADE_ALPHA_MEDIA;
                resistenciaAlphaDireta = IonizadorConfig::RESISTIVIDADE_ALPHA_MEDIA;
                resistenciaAlphaReversa = IonizadorConfig::RESISTIVIDADE_ALPHA_MEDIA;
                resistenciaLimiarDivPct = IonizadorConfig::RESISTIVIDADE_DIVERGENCIA_LIMIAR_PCT;
                resistenciaLimiarDeltaPolPct = IonizadorConfig::RESISTIVIDADE_DELTA_POLARIDADE_LIMIAR_PCT;
                resistenciaTempoCalibH = IonizadorConfig::RESISTIVIDADE_CALIBRACAO_MIN_H;
                prefs.remove("res_alpha"); prefs.remove("res_al_dir"); prefs.remove("res_al_rev");
                prefs.remove("res_lim_div");
                prefs.remove("res_lim_dp"); prefs.remove("res_calib_h");
                Serial.println("[ENG] Parametros de resistencia restaurados para os padroes de fabrica.");
            } else {
                float f = jsonDecimal(corpo, "alpha_media", -1.0f);
                if (f >= 0.0f) {
                    // Compat: alpha_media aplica aos dois alphas
                    resistenciaAlphaMedia = constrain(f, 0.001f, 1.0f);
                    resistenciaAlphaDireta = resistenciaAlphaMedia;
                    resistenciaAlphaReversa = resistenciaAlphaMedia;
                    prefs.putFloat("res_alpha", resistenciaAlphaMedia);
                }
                f = jsonDecimal(corpo, "alpha_direta", -1.0f);
                if (f >= 0.0f) {
                    resistenciaAlphaDireta = constrain(f, 0.001f, 1.0f);
                    prefs.putFloat("res_al_dir", resistenciaAlphaDireta);
                }
                f = jsonDecimal(corpo, "alpha_reversa", -1.0f);
                if (f >= 0.0f) {
                    resistenciaAlphaReversa = constrain(f, 0.001f, 1.0f);
                    prefs.putFloat("res_al_rev", resistenciaAlphaReversa);
                }
                f = jsonDecimal(corpo, "limiar_div_pct", -1.0f);
                if (f >= 0.0f) {
                    resistenciaLimiarDivPct = constrain(f, 1.0f, 200.0f);
                    prefs.putFloat("res_lim_div", resistenciaLimiarDivPct);
                }
                f = jsonDecimal(corpo, "limiar_delta_pol_pct", -1.0f);
                if (f >= 0.0f) {
                    resistenciaLimiarDeltaPolPct = constrain(f, 1.0f, 200.0f);
                    prefs.putFloat("res_lim_dp", resistenciaLimiarDeltaPolPct);
                }
                f = jsonDecimal(corpo, "tempo_calib_h", -1.0f);
                if (f >= 0.0f) {
                    resistenciaTempoCalibH = constrain(f, 0.1f, 24.0f);
                    prefs.putFloat("res_calib_h", resistenciaTempoCalibH);
                }
                Serial.printf("[ENG] Resistencia: alpha=%.3f limDiv=%.1f limDP=%.1f tempoCalib=%.1fh\n",
                              resistenciaAlphaMedia, resistenciaLimiarDivPct, resistenciaLimiarDeltaPolPct, resistenciaTempoCalibH);
            }
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"alpha_media\":%.3f,\"alpha_direta\":%.3f,\"alpha_reversa\":%.3f,\"limiar_div_pct\":%.1f,\"limiar_delta_pol_pct\":%.1f,\"tempo_calib_h\":%.1f}",
            resistenciaAlphaMedia, resistenciaAlphaDireta, resistenciaAlphaReversa, resistenciaLimiarDivPct, resistenciaLimiarDeltaPolPct, resistenciaTempoCalibH);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 27c. Modo "Acompanha a Bomba": corrente alvo (ajustável na Engenharia)
    server.on("/api/eng/modo", HTTP_GET, []() {
        if (!autenticado()) return;
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"modo\":\"%s\",\"acompanha_corrente_pct\":%u}",
            nomeModoUsuario(modoUsuario), (unsigned)modoAcompanhaCorrentePct);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/modo", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            const char* corpo = server.arg("plain").c_str();
            long v = jsonInteiro(corpo, "acompanha_corrente_pct", -1);
            if (v >= 0) {
                comandosExecutar(Cmd::ALVO_ACOMPANHA, (uint8_t)constrain(v, 0L, 100L));
                prefs.putUChar("modo_ac_pct", modoAcompanhaCorrentePct);
            }
            Serial.printf("[ENG] Modo Acompanha a Bomba: corrente=%u%%\n", (unsigned)modoAcompanhaCorrentePct);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"acompanha_corrente_pct\":%u}", (unsigned)modoAcompanhaCorrentePct);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 28. Dosagem de Cobre: modelo Faraday + registro de medições do usuário
    server.on("/api/eng/cobre", HTTP_GET, []() {
        if (!autenticado()) return;
        int nJson = snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"ppm_estimado\":%.3f,\"ppm_ultima_medida\":%.3f,\"tem_medicao\":%s,"
            "\"dias_desde_medida\":%.2f,\"massa_acum_g\":%.2f,\"carga_desde_medida_ah\":%.3f,"
            "\"eficiencia\":%.2f,\"decaimento_pct\":%.1f,\"historico_total\":%u,\"volume_litros\":%u}",
            ppmCobreEstimado(),
            (ppmUltimaMedida < 0.0f) ? 0.0f : ppmUltimaMedida,
            (ppmUltimaMedida >= 0.0f) ? "true" : "false",
            diasDesdeMedida(), massaCuAcumuladaG, cuCargaDesdeMedidaAh,
            cuEficiencia, cuDecaimentoPctDia, (unsigned)cuHistTotal,
            (unsigned)volumePiscinaLitros);
        if (nJson < 0 || (size_t)nJson >= sizeof(jsonBufferEstatico)) {
            Serial.println("[HTTP] AVISO: resposta /api/eng/cobre TRUNCADA (buffer JSON insuficiente).");
        }
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/cobre", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }        if (server.hasArg("plain")) {
            const char* corpo = server.arg("plain").c_str();
            if (jsonBooleano(corpo, "padrao_fabrica") == 1) {
                cuEficiencia = IonizadorConfig::CU_EFICIENCIA_PADRAO;
                cuDecaimentoPctDia = IonizadorConfig::CU_DECAY_PADRAO_PCT_DIA;
                prefs.remove("cu_ef"); prefs.remove("cu_dec");
                Serial.println("[ENG] Parâmetros de cobre restaurados para os padrões de fábrica.");
            } else {
                float f = jsonDecimal(corpo, "eficiencia", -1.0f);
                if (f >= 0.0f) {
                    cuEficiencia = constrain(f, IonizadorConfig::CU_EFICIENCIA_MIN, IonizadorConfig::CU_EFICIENCIA_MAX);
                    prefs.putFloat("cu_ef", cuEficiencia);
                }
                f = jsonDecimal(corpo, "decaimento_pct", -1.0f);
                if (f >= 0.0f) {
                    cuDecaimentoPctDia = constrain(f, IonizadorConfig::CU_DECAY_MIN_PCT, IonizadorConfig::CU_DECAY_MAX_PCT);
                    prefs.putFloat("cu_dec", cuDecaimentoPctDia);
                }
            }
            float ppm = jsonDecimal(corpo, "ppm_medido", -1.0f);
            if (ppm >= 0.0f && ppm <= 5.0f) registrarMedicaoCobre(ppm);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"eficiencia\":%.2f,\"decaimento_pct\":%.1f,\"ppm_estimado\":%.3f}",
            cuEficiencia, cuDecaimentoPctDia, ppmCobreEstimado());
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // ==========================================================================
    // PROTEÇÕES E LIMITES (Engenharia, NVS) — constantes de fábrica viraram
    // variáveis ajustáveis; cuidado: afetam limites de segurança.
    // ==========================================================================
    server.on("/api/eng/protecoes", HTTP_GET, []() {
        if (!autenticado()) return;
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"corrente_max_a\":%.2f,\"tensao_min_v\":%.1f,\"tensao_max_v\":%.1f,"
            "\"temp_max_c\":%.1f,\"temp_autoreset_c\":%.1f,\"sensor_freeze_s\":%u,"
            "\"bomba_feedback_s\":%u,\"term_rate_c_min\":%.2f,\"term_abs_c\":%.1f,"
            "\"term_margem_c\":%.1f,\"term_imin_a\":%.2f,\"eletrodo_j_alvo\":%.1f,\"eletrodo_j_max\":%.1f}",
            protCorrenteMaxA, protTensaoMinV, protTensaoMaxV,
            protTempMaxC, protTempAutoResetC, (unsigned)(protSensorFreezeMs / 1000UL),
            (unsigned)protBombaFeedbackS, termRateLimiteCMin, termAbsAlarmeC,
            termBaselineMargemC, termCorrenteMinA, eletrodoJAlvoMaCm2, eletrodoJMaxMaCm2);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/protecoes", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            const char* corpo = server.arg("plain").c_str();
            if (jsonBooleano(corpo, "padrao_fabrica") == 1) {
                protCorrenteMaxA = IonizadorConfig::CORRENTE_MAX_A_PADRAO;
                protTensaoMinV = IonizadorConfig::TENSAO_MIN_V_PADRAO;
                protTensaoMaxV = IonizadorConfig::TENSAO_MAX_V_PADRAO;
                protTempMaxC = IonizadorConfig::TEMP_MAX_OPERA_C_PADRAO;
                protTempAutoResetC = IonizadorConfig::TEMP_AUTO_RESET_C_PADRAO;
                protSensorFreezeMs = IonizadorConfig::SENSOR_FREEZE_TIMEOUT_MS;
                protBombaFeedbackS = IonizadorConfig::BOMBA_FEEDBACK_TIMEOUT_S;
                termRateLimiteCMin = IonizadorConfig::TERM_RATE_LIMITE_C_MIN;
                termAbsAlarmeC = IonizadorConfig::TERM_ABS_ALARME_C;
                termBaselineMargemC = IonizadorConfig::TERM_BASELINE_MARGEM_C;
                termCorrenteMinA = IonizadorConfig::TERM_CORRENTE_MIN_A;
                eletrodoJAlvoMaCm2 = IonizadorConfig::ELETRODO_J_ALVO_MA_CM2;
                eletrodoJMaxMaCm2 = IonizadorConfig::ELETRODO_J_MAX_MA_CM2;
                const char* chaves[] = {"prot_imax","prot_vmin","prot_vmax","prot_tmax","prot_trst",
                    "prot_frz","prot_bfb","term_rate","term_abs","term_base","term_imin","el_jalvo","el_jmax"};
                for (unsigned i = 0; i < sizeof(chaves)/sizeof(chaves[0]); i++) prefs.remove(chaves[i]);
                Serial.println("[ENG] Protecoes restauradas para os padroes de fabrica.");
            } else {
                float f;
                long l;
                f = jsonDecimal(corpo, "corrente_max_a", -1.0f);
                if (f >= 0.3f) { protCorrenteMaxA = constrain(f, 0.3f, IonizadorConfig::PROT_I_MAX_LIMIT_A); prefs.putFloat("prot_imax", protCorrenteMaxA); }
                f = jsonDecimal(corpo, "tensao_min_v", -1.0f);
                if (f >= 0.0f) { protTensaoMinV = constrain(f, IonizadorConfig::PROT_TENSAO_MIN_LIMIT, 24.0f); prefs.putFloat("prot_vmin", protTensaoMinV); }
                f = jsonDecimal(corpo, "tensao_max_v", -1.0f);
                if (f >= 0.0f) { protTensaoMaxV = constrain(f, protTensaoMinV + 1.0f, 36.0f); prefs.putFloat("prot_vmax", protTensaoMaxV); }
                f = jsonDecimal(corpo, "temp_max_c", -1.0f);
                if (f >= 0.0f) { protTempMaxC = constrain(f, 30.0f, IonizadorConfig::PROT_TEMP_MAX_LIMIT_C); prefs.putFloat("prot_tmax", protTempMaxC); }
                f = jsonDecimal(corpo, "temp_autoreset_c", -1.0f);
                if (f >= 0.0f) { protTempAutoResetC = constrain(f, 20.0f, protTempMaxC - 5.0f); prefs.putFloat("prot_trst", protTempAutoResetC); }
                l = jsonInteiro(corpo, "sensor_freeze_s", -1);
                if (l >= 5) { protSensorFreezeMs = (uint32_t)constrain(l, 5L, 300L) * 1000UL; prefs.putULong("prot_frz", protSensorFreezeMs); }
                l = jsonInteiro(corpo, "bomba_feedback_s", -1);
                if (l >= 3) { protBombaFeedbackS = (uint32_t)constrain(l, 3L, 120L); prefs.putULong("prot_bfb", protBombaFeedbackS); }
                f = jsonDecimal(corpo, "term_rate_c_min", -1.0f);
                if (f >= 0.0f) { termRateLimiteCMin = constrain(f, 0.1f, 10.0f); prefs.putFloat("term_rate", termRateLimiteCMin); }
                f = jsonDecimal(corpo, "term_abs_c", -1.0f);
                if (f >= 0.0f) { termAbsAlarmeC = constrain(f, 30.0f, 90.0f); prefs.putFloat("term_abs", termAbsAlarmeC); }
                f = jsonDecimal(corpo, "term_margem_c", -1.0f);
                if (f >= 0.0f) { termBaselineMargemC = constrain(f, 0.5f, 30.0f); prefs.putFloat("term_base", termBaselineMargemC); }
                f = jsonDecimal(corpo, "term_imin_a", -1.0f);
                if (f >= 0.0f) { termCorrenteMinA = constrain(f, 0.05f, 2.0f); prefs.putFloat("term_imin", termCorrenteMinA); }
                f = jsonDecimal(corpo, "eletrodo_j_alvo", -1.0f);
                if (f >= 0.0f) { eletrodoJAlvoMaCm2 = constrain(f, 1.0f, 15.0f); prefs.putFloat("el_jalvo", eletrodoJAlvoMaCm2); }
                f = jsonDecimal(corpo, "eletrodo_j_max", -1.0f);
                if (f >= 0.0f) { eletrodoJMaxMaCm2 = constrain(f, 2.0f, IonizadorConfig::ELETRODO_J_MAX_LIMIT); prefs.putFloat("el_jmax", eletrodoJMaxMaCm2); }
                Serial.printf("[ENG] Protecoes: Imax=%.2fA V=%.1f-%.1fV Tmax=%.0fC reset=%.0fC freeze=%us bfb=%us\n",
                              protCorrenteMaxA, protTensaoMinV, protTensaoMaxV, protTempMaxC,
                              protTempAutoResetC, (unsigned)(protSensorFreezeMs/1000UL), (unsigned)protBombaFeedbackS);
            }
        }
        server.send(200, "application/json", "{\"status\":\"ok\"}");
    });

    // ==========================================================================
    // SENSORES (NTC) — Beta ajustável (validação em bancada) + leituras atuais
    // ==========================================================================
    server.on("/api/eng/sensores", HTTP_GET, []() {
        if (!autenticado()) return;
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"ntc_beta_k\":%.0f,\"temp_controlador_c\":%.1f,\"temp_terminal_c\":%.1f,"
            "\"temp_terminal_invalido\":%s}",
            ntcBetaK, sensorTemperaturaC, sensorTempTerminalC,
            fluxoTermicoInvalido ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/sensores", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            const char* corpo = server.arg("plain").c_str();
            if (jsonBooleano(corpo, "padrao_fabrica") == 1) {
                ntcBetaK = IonizadorConfig::NTC_BETA_K;
                prefs.remove("ntc_beta");
            } else {
                float f = jsonDecimal(corpo, "ntc_beta_k", -1.0f);
                if (f >= 0.0f) { ntcBetaK = constrain(f, 2000.0f, 6000.0f); prefs.putFloat("ntc_beta", ntcBetaK); }
            }
            Serial.printf("[ENG] Sensores: NTC Beta=%.0f K\n", ntcBetaK);
        }
        server.send(200, "application/json", "{\"status\":\"ok\"}");
    });

    // ==========================================================================
    // GET /api/eng/eletrodo       -> configuração salva + telemetria de decay
    // POST /api/eng/eletrodo      -> salva bitola/comprimento/pares (NVS)
    // GET /api/eng/eletrodo/calc  -> dimensionamento (query args com fallback p/ salvo)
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
            Serial.printf("[ENG] Eletrodo: diam=%.2f mm, comp=%.0f mm, pares=%u.\n",
                          eletrodoDiamMm, eletrodoCompMm, (unsigned)eletrodoPares);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"diam_mm\":%.2f,\"comp_mm\":%.0f,\"pares\":%u}",
            eletrodoDiamMm, eletrodoCompMm, (unsigned)eletrodoPares);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/eletrodo/calc", HTTP_GET, []() {
        if (!autenticado()) return;
        // Argumentos opcionais; sem argumento usa a configuração salva/globals
        float diam  = server.hasArg("diam_mm")   ? server.arg("diam_mm").toFloat()   : eletrodoDiamMm;
        float comp  = server.hasArg("comp_mm")   ? server.arg("comp_mm").toFloat()   : eletrodoCompMm;
        int   pares = server.hasArg("pares")     ? server.arg("pares").toInt()       : eletrodoPares;
        float volL  = server.hasArg("volume_l")  ? server.arg("volume_l").toFloat()  : (float)volumePiscinaLitros;
        float hDia  = server.hasArg("h_bomba")   ? server.arg("h_bomba").toFloat()   : 4.5f;
        float ppmAl = server.hasArg("ppm_alvo")  ? server.arg("ppm_alvo").toFloat()  : IonizadorConfig::PPM_DEFAULT_TARGET;
        float decay = server.hasArg("decay_pct") ? server.arg("decay_pct").toFloat() : cuDecaimentoPctDia;
        if (pares < 1) pares = 1;
        if (pares > 8) pares = 8;

        float ppmAtual = ppmCobreEstimado();
        EletrodoDimensionamento e = calcularDimensionamentoEletrodo(
            diam, comp, (uint8_t)pares, (uint32_t)volL, decay, ppmAl, hDia, ppmAtual);
        if (!e.entrada_ok) {
            // SEM 400 cego: sempre 200 com motivo específico + eco do recebido
            // (o card mostra o que o servidor recebeu; diferenciável de rota
            // inexistente/404 e de NaN no parse).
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
            "{\"ok\":true,\"diam_mm\":%.2f,\"comp_mm\":%.0f,\"pares\":%u,"
            "\"area_barra_cm2\":%.1f,\"massa_barra_g\":%.0f,\"area_anodo_cm2\":%.1f,\"massa_util_g\":%.0f,"
            "\"corrente_recomendada_a\":%.2f,\"pwm_recomendado_pct\":%.0f,"
            "\"corrente_demanda_a\":%.2f,\"pwm_demanda_pct\":%.0f,\"j_demanda_ma_cm2\":%.1f,"
            "\"j_recomendado_ma_cm2\":%.1f,\"j_atual_ma_cm2\":%.1f,\"j_ok\":%s,"
            "\"ppm_atual\":%.3f,\"horas_fase_inicial\":%.2f,"
            "\"capacidade_g_dia\":%.2f,\"demanda_g_dia\":%.2f,\"demanda_ok\":%s,\"horas_necessarias\":%.1f,"
            "\"vida_dias\":%.0f,\"vida_meses\":%.1f,"
            "\"volume_litros\":%.0f,\"h_bomba\":%.1f,\"ppm_alvo\":%.2f,\"decay_pct\":%.2f}",
            diam, comp, (unsigned)pares,
            e.area_barra_cm2, e.massa_barra_g, e.area_anodo_cm2, e.massa_util_g,
            e.corrente_recomendada_a, e.pwm_recomendado_pct,
            e.corrente_demanda_a, e.pwm_demanda_pct, e.j_demanda_ma_cm2,
            e.j_recomendado_ma_cm2, e.j_atual_ma_cm2,
            (e.j_recomendado_ma_cm2 <= IonizadorConfig::ELETRODO_J_MAX_MA_CM2) ? "true" : "false",
            e.ppm_atual, e.horas_fase_inicial,
            e.capacidade_g_dia, e.demanda_g_dia, e.demanda_ok ? "true" : "false", e.horas_necessarias,
            e.vida_dias, e.vida_meses,
            volL, hDia, ppmAl, decay);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 29. Histórico de medições de cobre (streaming chunked)
    server.on("/api/eng/cobre/historico", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "application/json", "");
        server.sendContent("[");
        char bufCu[176];
        for (uint8_t i = 0; i < cuHistTotal; i++) {
            uint8_t idx = (cuHistInd + IonizadorConfig::CU_HISTORICO_MAX - cuHistTotal + i) % IonizadorConfig::CU_HISTORICO_MAX;
            RegistroCobre &m = historicoCobre[idx];
            snprintf(bufCu, sizeof(bufCu),
                "%s{\"id\":%d,\"epoch\":%u,\"uptime_s\":%u,\"ppm_medido\":%.2f,\"ppm_estimado\":%.2f,\"massa_acum_g\":%.2f,\"corrente_a\":%.2f}",
                (i > 0) ? "," : "", i + 1, (unsigned)m.epoch, (unsigned)m.uptime_s,
                m.ppm_medido, m.ppm_estimado, m.massa_acum_g, m.corrente_a);
            server.sendContent(bufCu);
        }
        server.sendContent("]");
        server.sendContent("");
    });

    // 29b. Reset da referência de resistência — botão "Reiniciar referência dos eletrodos"
    //     Disponível em Engenharia e (via UI) para o usuário final.
    server.on("/api/eng/reset_resistencia", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        comandosExecutar(Cmd::RESET_RESISTENCIA);
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"resistencia_calibrado\":%s}", resistividadeCalibrado ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 30. Exportação CSV do histórico de cobre (mesmo padrão da auditoria)
    server.on("/api/eng/cobre/exportar.csv", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.sendHeader("Content-Disposition", "attachment; filename=\"cobre_historico.csv\"");
        server.send(200, "text/csv; charset=utf-8", "");
        server.sendContent("ID;Data_Hora;Uptime_s;PPM_Medido;PPM_Estimado;Massa_Acumulada_g;Corrente_A\r\n");
        char linhaCu[IonizadorConfig::BUFFER_CSV_LINHA_BYTES];
        char dbuf[24] = "epoch_invalido";
        for (uint8_t i = 0; i < cuHistTotal; i++) {
            uint8_t idx = (cuHistInd + IonizadorConfig::CU_HISTORICO_MAX - cuHistTotal + i) % IonizadorConfig::CU_HISTORICO_MAX;
            RegistroCobre &m = historicoCobre[idx];
            if (m.epoch > 0) {
                time_t t = (time_t)m.epoch;
                struct tm *lt = localtime(&t);
                if (lt) strftime(dbuf, sizeof(dbuf), "%Y-%m-%d %H:%M:%S", lt);
            } else {
                snprintf(dbuf, sizeof(dbuf), "boot+%us", (unsigned)m.uptime_s);
            }
            snprintf(linhaCu, sizeof(linhaCu), "%d;%s;%u;%.2f;%.2f;%.2f;%.2f\r\n",
                     i + 1, dbuf, (unsigned)m.uptime_s, m.ppm_medido, m.ppm_estimado,
                     m.massa_acum_g, m.corrente_a);
            server.sendContent(linhaCu);
        }
        server.sendContent("");
    });

#endif
}
