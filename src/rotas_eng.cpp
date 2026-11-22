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
#include "diagnostico.h"
#include <WiFi.h>
#include <Update.h>
#include <time.h>

// ============================================================================
// Rotas — extraídas de setupServidorWeb (src/main.cpp) na Fase A5.
// Mudança mecânica: os corpos dos handlers são byte-idênticos ao original.
// ============================================================================

#if FIRMWARE_ENGENHARIA
namespace {
bool otaUploadAutorizado = false;
bool otaUploadFalhou = false;
bool otaGravacaoIniciada = false;
bool otaGravacaoConcluida = false;

void reiniciarAposFalhaOta() {
    if (manutencaoOtaAtiva) {
        delay(500);
        ESP.restart();
    }
}
}

static float dacTensaoPinoNominal(uint8_t codigo) {
    return IonizadorConfig::DAC_TENSAO_MAX_ESTIMADA_V * (float)codigo / 255.0f;
}

static float dacTensaoDivisorEstimada(uint8_t codigo) {
    const float soma = IonizadorConfig::DAC_DIVISOR_R_SUPERIOR_OHM +
                       IonizadorConfig::DAC_DIVISOR_R_INFERIOR_OHM;
    if (soma <= 0.0f) return 0.0f;
    return dacTensaoPinoNominal(codigo) *
           IonizadorConfig::DAC_DIVISOR_R_INFERIOR_OHM / soma;
}

static const char* diagModo(uint8_t modo) {
    return (modo == 0) ? "MANUAL" : ((modo == 1) ? "SEMANAL" : "LIMPEZA");
}

static const char* diagEstado(uint8_t estado) {
    switch ((SystemState)estado) {
        case SystemState::BOOT_WAIT: return "BOOT_WAIT";
        case SystemState::OFF: return "OFF";
        case SystemState::WAIT_PUMP_PRE: return "WAIT_PUMP_PRE";
        case SystemState::RUNNING: return "RUNNING";
        case SystemState::RAMP_UP: return "RAMP_UP";
        case SystemState::RAMP_DOWN: return "RAMP_DOWN";
        case SystemState::WAIT_PUMP_POST: return "WAIT_PUMP_POST";
        case SystemState::OVERTEMP_HOLD: return "OVERTEMP_HOLD";
        case SystemState::PROBING_OVERCURRENT: return "PROBING";
        case SystemState::WAIT_VOLTAGE_STABILIZATION: return "STABILIZING";
        case SystemState::FAULT: return "FAULT";
        default: return "UNKNOWN";
    }
}

static void diagDataHora(uint32_t epoch, uint32_t uptime, char* destino, size_t tamanho) {
    if (epoch) {
        time_t t = (time_t)epoch;
        struct tm* tmLocal = localtime(&t);
        if (tmLocal && strftime(destino, tamanho, "%Y-%m-%d %H:%M:%S", tmLocal)) return;
    }
    snprintf(destino, tamanho, "boot+%us", (unsigned)uptime);
}

static void diagEnviarResumo(const DiagnosticoResumo& r, void*) {
    char data[24], linha[320];
    diagDataHora(r.epoch, r.uptime_s, data, sizeof(data));
    bool ina = (r.flags & 1U) != 0;
    bool temp = (r.flags & (1U << 1)) != 0;
    bool term = (r.flags & (1U << 2)) != 0;
    float rApp = (ina && r.corrente_media_ma) ? (float)r.vbus_media_mv / r.corrente_media_ma : 0.0f;
    snprintf(linha, sizeof(linha),
        "%u;%u;%s;%u;%u;%s;%s;%s;%u;%u;%.3f;%.3f;%.3f;%.3f;%.3f;%.3f;%.3f;%u;%.3f;%.1f;%.1f;%.1f;%.1f;%.2f;%u;%u;%u;%u;%u;%u\r\n",
        (unsigned)r.sequencia, (unsigned)r.epoch, data, (unsigned)r.uptime_s, (unsigned)r.amostras_total,
        diagModo(r.modo), diagEstado(r.estado), (r.flags & (1U << 4)) ? "MISTA" : ((r.flags & (1U << 3)) ? "REVERSA" : "DIRETA"),
        (r.flags & (1U << 5)) ? 1U : 0U, ina ? (unsigned)r.amostras_ina : 0U,
        ina ? r.corrente_media_ma / 1000.0f : 0.0f,
        ina ? r.corrente_min_ma / 1000.0f : 0.0f,
        ina ? r.corrente_max_ma / 1000.0f : 0.0f,
        ina ? r.vbus_media_mv / 1000.0f : 0.0f,
        ina ? r.vbus_min_mv / 1000.0f : 0.0f,
        ina ? r.vbus_max_mv / 1000.0f : 0.0f,
        ina ? r.setpoint_medio_ma / 1000.0f : 0.0f,
        (unsigned)r.pwm_medio_pct, r.carga_intervalo_mah / 1000.0f,
        temp ? r.temp_ctrl_media_dc / 10.0f : 0.0f, temp ? r.temp_ctrl_max_dc / 10.0f : 0.0f,
        term ? r.temp_term_media_dc / 10.0f : 0.0f, term ? r.temp_term_max_dc / 10.0f : 0.0f,
        rApp, ina ? 1U : 0U, temp ? 1U : 0U, term ? 1U : 0U,
        (r.flags & (1U << 4)) ? 1U : 0U, (r.flags & (1U << 6)) ? 1U : 0U, (unsigned)r.flags);
    server.sendContent(linha);
}

static void diagEnviarEvento(const DiagnosticoEvento& e, void*) {
    char data[24], linha[256];
    diagDataHora(e.epoch, e.uptime_s, data, sizeof(data));
    bool ina = (e.flags & 1U) != 0;
    bool temp = (e.flags & (1U << 1)) != 0;
    snprintf(linha, sizeof(linha),
        "%u;%u;%s;%u;%s;%s;%s;%s;%u;%u;%u;%u;%.3f;%.3f;%.1f;%.1f;%u;%.3f;%u\r\n",
        (unsigned)e.sequencia, (unsigned)e.epoch, data, (unsigned)e.uptime_s,
        e.tipo, e.detalhe, diagEstado(e.estado), diagModo(e.modo),
        (e.flags & (1U << 3)) ? 0U : 1U, (e.flags & (1U << 5)) ? 1U : 0U,
        (e.flags & (1U << 6)) ? 1U : 0U, ina ? 1U : 0U,
        ina ? e.corrente_ma / 1000.0f : 0.0f, ina ? e.vbus_mv / 1000.0f : 0.0f,
        temp ? e.temperatura_dc / 10.0f : 0.0f,
        ina ? e.resistencia_aparente_x10 / 10.0f : 0.0f,
        (unsigned)e.pwm_pct, e.setpoint_ma / 1000.0f, (unsigned)e.flags);
    server.sendContent(linha);
}

static void diagEnviarAmostraPid(const DiagnosticoPidAmostra& a, void* contexto) {
    const DiagnosticoPidCapturaInfo* i = (const DiagnosticoPidCapturaInfo*)contexto;
    char linha[192];
    float corrente = a.corrente_ma / 1000.0f;
    float setpoint = a.setpoint_ma / 1000.0f;
    snprintf(linha, sizeof(linha), "%u;%u;%u;%.3f;%.3f;%.3f;%.1f;%u;%s;%s;%u;%u;%u;%u;%.2f;%.2f;%.2f;%.2f\r\n",
        (unsigned)a.tempo_100ms * 100U, (unsigned)i->inicio_epoch,
        (unsigned)i->inicio_uptime_s, corrente, setpoint, setpoint - corrente,
        a.integral_deci_as / 10.0f,
        (unsigned)a.pwm_pct, diagEstado(a.estado), diagModo(a.modo), (a.flags & 1U) ? 1U : 0U,
        (a.flags & 2U) ? 1U : 0U, (a.flags & 4U) ? 1U : 0U, (a.flags & 8U) ? 0U : 1U,
        i->kp, i->ki, i->kd, i->inom_a);
    server.sendContent(linha);
}
#endif

void registrarRotasEng() {
#if FIRMWARE_ENGENHARIA
    // Teste isolado do DAC interno do ESP32 clássico (GPIO25/DAC1).
    // Não há conexão física presumida com o conversor XL4015.
    server.on("/api/eng/dac", HTTP_GET, []() {
        if (!autenticado()) return;
        DacTesteStatus s = dacTesteObterStatus();
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"ativo\":%s,\"varredura\":%s,\"codigo\":%u,\"tensao_gpio_nominal_v\":%.4f,\"tensao_estimada_v\":%.4f,\"divisor_r_superior_ohm\":%.0f,\"divisor_r_inferior_ohm\":%.0f,\"estado\":\"%s\",\"sistema_pronto\":%s,\"potencia_bloqueada\":%s}",
            s.ativo ? "true" : "false", s.varredura ? "true" : "false",
            (unsigned)s.codigo, dacTensaoPinoNominal(s.codigo), dacTensaoDivisorEstimada(s.codigo),
            IonizadorConfig::DAC_DIVISOR_R_SUPERIOR_OHM,
            IonizadorConfig::DAC_DIVISOR_R_INFERIOR_OHM,
            diagEstado((uint8_t)estadoSistema),
            (estadoSistema == SystemState::OFF || estadoSistema == SystemState::BOOT_WAIT) ? "true" : "false",
            !saidaPotenciaHabilitada ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/dac", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (!server.hasArg("plain")) { server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Corpo JSON ausente\"}"); return; }
        String corpoStr = server.arg("plain");
        const char* corpo = corpoStr.c_str();
        char acao[16] = {0};
        jsonTexto(corpo, "acao", acao, sizeof(acao));
        bool ok = false;
        const char* mensagem = "Acao DAC invalida";

        if (strcmp(acao, "iniciar") == 0) {
            ok = dacTesteIniciar();
            mensagem = ok ? "DAC iniciado em zero" : "Requer estado OFF/BOOT, potencia bloqueada, corrente zerada e sem bomba/limpeza";
        } else if (strcmp(acao, "definir") == 0) {
            long codigo = jsonInteiro(corpo, "codigo", -1);
            if (codigo >= 0 && codigo <= 255) ok = dacTesteDefinir((uint8_t)codigo);
            mensagem = ok ? "Codigo DAC aplicado" : "DAC inativo ou codigo ausente/invalido";
        } else if (strcmp(acao, "varrer") == 0) {
            if (!dacTesteAtivo()) ok = dacTesteIniciar();
            if (ok || dacTesteAtivo()) {
                long inicio = constrain(jsonInteiro(corpo, "inicio", 0), 0L, 255L);
                long fim = constrain(jsonInteiro(corpo, "fim", 255), 0L, 255L);
                long passo = constrain(jsonInteiro(corpo, "passo", 1), 1L, 64L);
                long intervalo = constrain(jsonInteiro(corpo, "intervalo_ms", 500), 100L, 10000L);
                ok = dacTesteIniciarVarredura((uint8_t)inicio, (uint8_t)fim,
                                              (uint8_t)passo, (uint16_t)intervalo);
            }
            mensagem = ok ? "Varredura iniciada" : "Nao foi possivel iniciar a varredura";
        } else if (strcmp(acao, "parar") == 0) {
            dacTestePararVarredura();
            ok = dacTesteAtivo();
            mensagem = ok ? "Varredura parada; DAC zerado" : "DAC inativo";
        } else if (strcmp(acao, "encerrar") == 0) {
            dacTesteEncerrar();
            ok = !dacTesteAtivo();
            mensagem = "DAC zerado e controle LEDC restaurado";
        }

        if (!ok) {
            snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
                "{\"status\":\"erro\",\"mensagem\":\"%s\"}", mensagem);
            server.send(409, "application/json", jsonBufferEstatico);
            return;
        }
        DacTesteStatus s = dacTesteObterStatus();
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"mensagem\":\"%s\",\"ativo\":%s,\"varredura\":%s,\"codigo\":%u,\"tensao_gpio_nominal_v\":%.4f,\"tensao_estimada_v\":%.4f}",
            mensagem, s.ativo ? "true" : "false", s.varredura ? "true" : "false",
            (unsigned)s.codigo, dacTensaoPinoNominal(s.codigo), dacTensaoDivisorEstimada(s.codigo));
        server.send(200, "application/json", jsonBufferEstatico);
    });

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
            String corpoTexto = server.arg("plain");
            const char* corpo = corpoTexto.c_str();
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
            "\"pwm_alvo_pct\":%u,\"pwm_rampa_pct\":%u,\"pwm_atual_pct\":%u,"
            "\"corrente_real_a\":%.3f,\"corrente_estimada_a\":%.3f}",
            (!pidMalhaAbertaTeste) ? "true" : "false", pidMalhaAbertaTeste ? "true" : "false",
            pidSetpointEfetivoA(), pidINominalA, pidKp, pidKi, pidKd,
            (unsigned)correnteTargetPct, (unsigned)correnteRampaPct, (unsigned)correnteAtualPct,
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
                prefs.putBool("pid_aberta", true);
            } else if (aberta == 0) {
                pidMalhaAbertaTeste = false;
                prefs.putBool("pid_aberta", false);
            }
            comandosExecutar(Cmd::PID_RESET);
            diagnosticoRegistrarEvento("CONFIG_PID", "PID ou setpoint atualizado");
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
            String corpoTexto = server.arg("plain");
            const char* corpo = corpoTexto.c_str();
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
            "{\"corrente_max_a\":%.2f,"
            "\"temp_max_c\":%.1f,\"temp_autoreset_c\":%.1f,\"sensor_freeze_s\":%u,"
            "\"bomba_feedback_s\":%u,\"term_rate_c_min\":%.2f,\"term_abs_c\":%.1f,"
            "\"term_margem_c\":%.1f,\"term_imin_a\":%.2f,\"eletrodo_j_alvo\":%.1f,\"eletrodo_j_max\":%.1f}",
            protCorrenteMaxA,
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
                Serial.printf("[ENG] Protecoes: Imax=%.2fA Tmax=%.0fC reset=%.0fC freeze=%us bfb=%us\n",
                              protCorrenteMaxA, protTempMaxC,
                              protTempAutoResetC, (unsigned)(protSensorFreezeMs/1000UL), (unsigned)protBombaFeedbackS);
            }
            diagnosticoRegistrarEvento("CONFIG_LIM", "Limites e parametros de protecao atualizados");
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

    // GET/POST /api/eng/eletrodo e GET /api/eng/eletrodo/calc foram movidos
    // para rotas_config.cpp (disponíveis também em produção, FIRMWARE_ENGENHARIA=0).

    // (POST /api/eng/eletrodo movido para rotas_config.cpp)


    // 29. Histórico de medições de cobre (streaming chunked)
    server.on("/api/eng/cobre/historico", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "application/json", "");
        server.sendContent("[");
        char bufCu[360];
        for (uint8_t i = 0; i < cuHistTotal; i++) {
            uint8_t idx = (cuHistInd + IonizadorConfig::CU_HISTORICO_MAX - cuHistTotal + i) % IonizadorConfig::CU_HISTORICO_MAX;
            RegistroCobre &m = historicoCobre[idx];
            snprintf(bufCu, sizeof(bufCu),
                "%s{\"id\":%d,\"epoch\":%u,\"uptime_s\":%u,\"ppm_medido\":%.2f,\"ppm_estimado\":%.2f,\"massa_acum_g\":%.2f,\"corrente_a\":%.2f,\"contexto_flags\":%u,\"ph\":%.2f,\"alcalinidade_mg_l\":%.1f,\"cloro_livre_mg_l\":%.2f,\"temperatura_agua_c\":%.1f,\"dureza_calcio_mg_l\":%.1f,\"volume_litros\":%u}",
                (i > 0) ? "," : "", i + 1, (unsigned)m.epoch, (unsigned)m.uptime_s,
                m.ppm_medido, m.ppm_estimado, m.massa_acum_g, m.corrente_a,
                (unsigned)m.contexto_flags, m.ph, m.alcalinidade_mg_l,
                m.cloro_livre_mg_l, m.temperatura_agua_c, m.dureza_calcio_mg_l,
                (unsigned)m.volume_litros);
            server.sendContent(bufCu);
        }
        server.sendContent("]");
        server.sendContent("");
    });

    // (POST /api/eng/reset_resistencia movido para rotas_config.cpp)

    // 30. Exportação CSV do histórico de cobre (mesmo padrão da auditoria)
    server.on("/api/eng/cobre/exportar.csv", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.sendHeader("Content-Disposition", "attachment; filename=\"cobre_historico.csv\"");
        server.send(200, "text/csv; charset=utf-8", "");
        server.sendContent("ID;Data_Hora;Uptime_s;PPM_Medido;PPM_Estimado;Massa_Acumulada_g;Corrente_A;pH;Alcalinidade_mg_L;Cloro_Livre_mg_L;Temperatura_Agua_C;Dureza_Calcio_mg_L;Volume_L;Contexto_Flags\r\n");
        char linhaCu[320];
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
            char ph[16] = "", alk[16] = "", cl[16] = "", temp[16] = "", dureza[16] = "";
            if (m.contexto_flags & (1U << 0)) snprintf(ph, sizeof(ph), "%.2f", m.ph);
            if (m.contexto_flags & (1U << 1)) snprintf(alk, sizeof(alk), "%.1f", m.alcalinidade_mg_l);
            if (m.contexto_flags & (1U << 2)) snprintf(cl, sizeof(cl), "%.2f", m.cloro_livre_mg_l);
            if (m.contexto_flags & (1U << 3)) snprintf(temp, sizeof(temp), "%.1f", m.temperatura_agua_c);
            if (m.contexto_flags & (1U << 4)) snprintf(dureza, sizeof(dureza), "%.1f", m.dureza_calcio_mg_l);
            snprintf(linhaCu, sizeof(linhaCu), "%d;%s;%u;%.2f;%.2f;%.2f;%.2f;%s;%s;%s;%s;%s;%u;%u\r\n",
                     i + 1, dbuf, (unsigned)m.uptime_s, m.ppm_medido, m.ppm_estimado,
                     m.massa_acum_g, m.corrente_a, ph, alk, cl, temp, dureza,
                     (unsigned)m.volume_litros, (unsigned)m.contexto_flags);
            server.sendContent(linhaCu);
        }
        server.sendContent("");
    });

    // 31. Logs persistentes de bancada (resumos de 5 min e eventos)
    server.on("/api/eng/logs/status", HTTP_GET, []() {
        if (!autenticado()) return;
        DiagnosticoStatus s = diagnosticoObterStatus();
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"montado\":%s,\"resumos\":%u,\"eventos\":%u,\"bytes_livres\":%u,\"bytes_total\":%u,\"descartes_fila\":%u,\"erros_escrita\":%u}",
            s.montado ? "true" : "false", (unsigned)s.resumos, (unsigned)s.eventos,
            (unsigned)s.bytes_livres, (unsigned)s.bytes_total,
            (unsigned)s.descartes_fila, (unsigned)s.erros_escrita);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/logs/resumos.csv", HTTP_GET, []() {
        if (!autenticado()) return;
        if (!diagnosticoObterStatus().montado) {
            server.send(503, "application/json", "{\"status\":\"erro\",\"mensagem\":\"SPIFFS indisponivel\"}");
            return;
        }
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.sendHeader("Content-Disposition", "attachment; filename=\"resumos_operacionais_5min.csv\"");
        server.send(200, "text/csv; charset=utf-8", "");
        server.sendContent("Sequencia;Epoch;Data_Hora;Uptime_s;Amostras_Total;Modo;Estado;Polaridade;Bomba_Ativa;Amostras_INA;Corrente_Media_A;Corrente_Min_A;Corrente_Max_A;VBUS_Media_V;VBUS_Min_V;VBUS_Max_V;Setpoint_Medio_A;PWM_Medio_pct;Carga_Intervalo_Ah;Temp_Controlador_Media_C;Temp_Controlador_Max_C;Temp_Terminal_Media_C;Temp_Terminal_Max_C;Resistencia_Aparente_VBUS_I_Ohm;INA_Valida;Temp_Controlador_Valida;Temp_Terminal_Valida;Polaridade_Mista;Potencia_Ativa;Flags\r\n");
        diagnosticoPercorrerResumos(diagEnviarResumo, nullptr);
        server.sendContent("");
    });

    server.on("/api/eng/logs/eventos.csv", HTTP_GET, []() {
        if (!autenticado()) return;
        if (!diagnosticoObterStatus().montado) {
            server.send(503, "application/json", "{\"status\":\"erro\",\"mensagem\":\"SPIFFS indisponivel\"}");
            return;
        }
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.sendHeader("Content-Disposition", "attachment; filename=\"eventos_ionizador.csv\"");
        server.send(200, "text/csv; charset=utf-8", "");
        server.sendContent("Sequencia;Epoch;Data_Hora;Uptime_s;Tipo;Detalhe;Estado;Modo;Polaridade_Direta;Bomba_Ativa;Potencia_Habilitada;INA_Valida;Corrente_A;VBUS_V;Temperatura_Controlador_C;Resistencia_Aparente_VBUS_I_Ohm;PWM_Saida_pct;Setpoint_A;Flags\r\n");
        diagnosticoPercorrerEventos(diagEnviarEvento, nullptr);
        server.sendContent("");
    });

    server.on("/api/eng/pid/captura", HTTP_GET, []() {
        if (!autenticado()) return;
        DiagnosticoPidCapturaInfo i = diagnosticoPidObterInfo();
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"ativa\":%s,\"disponivel\":%s,\"amostras\":%u,\"duracao_s\":%u,\"inicio_epoch\":%u,\"kp\":%.2f,\"ki\":%.2f,\"kd\":%.2f,\"inom_a\":%.2f}",
            i.ativa ? "true" : "false", i.disponivel ? "true" : "false",
            (unsigned)i.amostras, (unsigned)DIAGNOSTICO_PID_DURACAO_S,
            (unsigned)i.inicio_epoch, i.kp, i.ki, i.kd, i.inom_a);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/pid/captura", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (diagnosticoPidIniciarCaptura()) {
            char resposta[64];
            snprintf(resposta, sizeof(resposta), "{\"status\":\"capturando\",\"duracao_s\":%u}",
                     (unsigned)DIAGNOSTICO_PID_DURACAO_S);
            char detalhe[44];
            snprintf(detalhe, sizeof(detalhe), "Captura PID iniciada; duracao %u s",
                     (unsigned)DIAGNOSTICO_PID_DURACAO_S);
            diagnosticoRegistrarEvento("PID_CAPTURE", detalhe);
            server.send(202, "application/json", resposta);
        } else {
            server.send(409, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Captura ativa ou espaco SPIFFS insuficiente\"}");
        }
    });

    server.on("/api/eng/pid/captura.csv", HTTP_GET, []() {
        if (!autenticado()) return;
        DiagnosticoPidCapturaInfo i = diagnosticoPidObterInfo();
        if (!i.disponivel || i.ativa) { server.send(404, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Captura ainda indisponivel\"}"); return; }
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.sendHeader("Content-Disposition", "attachment; filename=\"captura_pid_68s.csv\"");
        server.send(200, "text/csv; charset=utf-8", "");
        server.sendContent("Tempo_ms;Inicio_Epoch;Inicio_Uptime_s;Corrente_A;Setpoint_A;Erro_A;Integral_PID_As;PWM_pct;Estado;Modo;INA_Valida;PID_Ativo;Potencia_Ativa;Polaridade_Direta;Kp;Ki;Kd;INom_A\r\n");
        diagnosticoPidPercorrer(diagEnviarAmostraPid, &i);
        server.sendContent("");
    });

    // Atualização OTA protegida pela autenticação HTTP já usada pelo painel.
    server.on("/api/eng/firmware", HTTP_POST, []() {
        if (!otaUploadAutorizado) return; // o desafio 401/403 já foi enviado no callback
        if (!otaGravacaoConcluida) {
            server.send(400, "application/json",
                        "{\"status\":\"erro\",\"mensagem\":\"Arquivo .bin invalido, incompleto ou maior que a particao OTA; firmware atual preservado\"}");
            reiniciarAposFalhaOta();
            return;
        }
        server.send(200, "application/json", "{\"status\":\"ok\",\"mensagem\":\"Firmware gravado; reiniciando\"}");
        delay(500);
        ESP.restart();
    }, []() {
        HTTPUpload& upload = server.upload();
        switch (upload.status) {
            case UPLOAD_FILE_START: {
                otaUploadAutorizado = false;
                otaUploadFalhou = false;
                otaGravacaoIniciada = false;
                otaGravacaoConcluida = false;
                if (!autenticado()) return;
                if (!origemConfiavel()) {
                    server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}");
                    return;
                }
                otaUploadAutorizado = true;
                String nomeArquivo = upload.filename;
                nomeArquivo.toLowerCase();
                if (!nomeArquivo.endsWith(".bin")) {
                    otaUploadFalhou = true;
                    return;
                }
                if (!comandosExecutarEAguardar(Cmd::OTA_MODO_SEGURO, 0, 0, 1000)) {
                    otaUploadFalhou = true;
                    return;
                }
                if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) {
                    otaUploadFalhou = true;
                    return;
                }
                otaGravacaoIniciada = true;
                break;
            }
            case UPLOAD_FILE_WRITE:
                if (otaGravacaoIniciada && !otaUploadFalhou &&
                    Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
                    otaUploadFalhou = true;
                    Update.abort();
                }
                break;
            case UPLOAD_FILE_END:
                if (otaGravacaoIniciada && !otaUploadFalhou) {
                    otaGravacaoConcluida = Update.end(true) && !Update.hasError();
                    otaUploadFalhou = !otaGravacaoConcluida;
                }
                break;
            case UPLOAD_FILE_ABORTED:
                otaUploadFalhou = true;
                if (otaGravacaoIniciada) Update.abort();
                break;
            default:
                break;
        }
    });

#endif
}
