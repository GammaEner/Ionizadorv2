#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <Wire.h>
#include <time.h>
#include <sys/time.h>
#include <string.h>
#include <stdlib.h>
#include <esp_system.h>
#include <esp_ota_ops.h>
#include <esp_task_wdt.h>
#include <esp_arduino_version.h>

#include "config.h"
#include "estado.h"

// Módulos de hardware
#include "hw_gpio.h"
#include "hw_potencia.h"
#include "hw_ina226.h"
#include "hw_ntc.h"
#include "hw_sense_bomba.h"
#include "fluxo_termico.h"
#include "sensores.h"
#include "diagnostico.h"

// Módulos de controle
#include "fsm.h"
#include "pid.h"
#include "protecoes.h"
#include "limpeza.h"
#include "agenda.h"
#include "modos.h"
#include "cobre.h"
#include "horimetro.h"

// Serviços
#include "rede.h"
#include "tempo_ntp.h"
#include "persistencia.h"
#include "comandos.h"
#include "web_base.h"
#include "util_json.h"
#if FIRMWARE_ENGENHARIA
#include "eng.h"
#endif

// ============================================================================
// IONIZADOR SMART V1 — FIRMWARE DE PRODUÇÃO ESP32
// Hardware: Módulo LD24AJTA (Protótipo) / Driver Buck + DRV8871 + INA226
// Topologia: Corrente Contínua Pura (sem PWM na água) + Reversão 0 Hz na Ponte H
// Segurança Elétrica: Zero strapping pins em periféricos de acionamento
// Conectividade: Watchdog Inteligente (15m a 48h pós-STA, inativo em AP, cessa >48h)
//
// Este arquivo contém APENAS a composição da aplicação: setup() e loop().
// A implementação vive nos módulos (ver docs/arquitetura-software.md):
//   hw_*          driver de hardware        fsm/pid      controle de potência
//   protecoes     falhas e auditoria        limpeza      ciclos 1:2:1
//   agenda/modos  programação e modos       rede/tempo   conectividade e NTP
//   rotas_*       endpoints HTTP            persistencia NVS (reset de fábrica)
// Estado global compartilhado: estado.h (declarações) + estado.cpp (definições)
// ============================================================================

// ============================================================================
// SETUP & LOOP PRINCIPAL (ZERO DELAY)
// ============================================================================

// ============================================================================
// TASK DE REDE (core 0) — HTTP, Wi-Fi, NTP, agenda e gravação da NVS.
//
// Antes, tudo isso rodava no MESMO laço do controle: um POST lento (página
// grande, socket de celular com sinal ruim) ou uma escrita de flash seguravam
// as proteções e o dead-time de inversão. Agora o controle tem o core 1 só para
// si e a rede vive no core 0, junto do Wi-Fi/lwIP.
//
// Contrato: a rede PEDE por comandos (comandos.h) — nunca muta estado de
// controle — e lê telemetria por variáveis de palavra única (leitura atômica;
// pode haver defasagem de até uma amostra, 100 ms). Toda decisão de segurança
// continua na task de controle. A NVS só é gravada aqui.
// ============================================================================
static TaskHandle_t taskRedeHandle = nullptr;
static TaskHandle_t taskControleHandle = nullptr;
static volatile uint32_t duracaoMaximaLoopUs = 0;

static const char *nomeMotivoReset(esp_reset_reason_t motivo) {
    switch (motivo) {
        case ESP_RST_POWERON: return "ligacao";
        case ESP_RST_EXT: return "reset_externo";
        case ESP_RST_SW: return "software";
        case ESP_RST_PANIC: return "panic";
        case ESP_RST_INT_WDT: return "watchdog_interrupcao";
        case ESP_RST_TASK_WDT: return "watchdog_task";
        case ESP_RST_WDT: return "watchdog";
        case ESP_RST_DEEPSLEEP: return "deep_sleep";
        case ESP_RST_BROWNOUT: return "queda_tensao";
        case ESP_RST_SDIO: return "SDIO";
        default: return "desconhecido";
    }
}

static void imprimirDiagnosticoRecursos() {
    const uint32_t heapTotal = ESP.getHeapSize();
    const uint32_t heapLivre = ESP.getFreeHeap();
    const uint32_t maiorBloco = ESP.getMaxAllocHeap();
    const uint32_t sketch = ESP.getSketchSize();
    const esp_partition_t *particaoApp = esp_ota_get_running_partition();
    const uint32_t tamanhoParticaoApp = particaoApp ? particaoApp->size : 0;
    const uint32_t espacoAppLivre = (tamanhoParticaoApp >= sketch)
        ? tamanhoParticaoApp - sketch : 0;
    const uint32_t usoAppPct = (tamanhoParticaoApp > 0)
        ? (sketch * 100U / tamanhoParticaoApp) : 0;
    const UBaseType_t stackControleLivre = taskControleHandle
        ? uxTaskGetStackHighWaterMark(taskControleHandle) : 0;
    const UBaseType_t stackRedeLivre = taskRedeHandle
        ? uxTaskGetStackHighWaterMark(taskRedeHandle) : 0;
    const String staSsidAtual = WiFi.SSID();
    const String staIp = WiFi.localIP().toString();
    const String apSsidAtual = WiFi.softAPSSID();
    const String apIp = WiFi.softAPIP().toString();
    const bool apModoAtivo = (WiFi.getMode() & WIFI_MODE_AP) != 0;

    Serial.printf(
        "[DIAG] heap=%u/%u B livre; minimo_desde_boot=%u B; maior_bloco=%u B; "
        "app=%u/%u KB; livre_app=%u KB; uso_app=%u%%; flash_total=%u KB; "
        "stack_min_controle=%u B; rede=%u B; ciclo_controle_max=%u us\n",
        (unsigned)heapLivre, (unsigned)heapTotal, (unsigned)ESP.getMinFreeHeap(),
        (unsigned)maiorBloco, (unsigned)(sketch / 1024U),
        (unsigned)(tamanhoParticaoApp / 1024U),
        (unsigned)(espacoAppLivre / 1024U), (unsigned)usoAppPct,
        (unsigned)(ESP.getFlashChipSize() / 1024U),
        (unsigned)stackControleLivre, (unsigned)stackRedeLivre,
        (unsigned)duracaoMaximaLoopUs);
    if (tamanhoParticaoApp == 0 || sketch > tamanhoParticaoApp) {
        Serial.println("[DIAG] ERRO: nao foi possivel validar o tamanho da particao de firmware.");
    }
    Serial.printf(
        "[WIFI-DIAG] modo=%u sta_status=%d sta_ssid='%s' sta_ip=%s "
        "ap_flag=%u ap_modo_ativo=%s ap_ssid='%s' ap_ip=%s ap_clientes=%u\n",
        (unsigned)WiFi.getMode(), (int)WiFi.status(), staSsidAtual.c_str(),
        staIp.c_str(), apLigado ? 1U : 0U, apModoAtivo ? "sim" : "nao",
        apSsidAtual.c_str(), apIp.c_str(),
        apModoAtivo ? (unsigned)WiFi.softAPgetStationNum() : 0U);
}

static void taskRede(void *param) {
    (void)param;
    uint32_t ultimaImpressaoDiagnostico = millis() - 10000U;
    for (;;) {
        diagnosticoPersistirPendentes(); // SPIFFS somente na task de rede, nunca no controle
        server.handleClient();      // HTTP (pode bloquear em socket lento — sem afetar o controle)
        gerenciarConectividadeRede();
        gerenciarAP();
        gerenciarHorario();
        atualizarAgendaSemanal();   // transições de janela saem por comando
        nvsFlushSeSujo();           // escrita em flash só aqui
        if (millis() - ultimaImpressaoDiagnostico >= 10000U) {
            ultimaImpressaoDiagnostico = millis();
            imprimirDiagnosticoRecursos();
        }
        vTaskDelay(1);              // 1 tick: cede a CPU e mantém a latência do HTTP baixa
    }
}

void setup() {
    Serial.begin(IonizadorConfig::SERIAL_BAUD);

    inicializarHardware();
    inicializarLEDC();
    if (IonizadorConfig::DESATIVAR_INA_TEMPORARIAMENTE) {
        leituraSensorValida = false;
        Serial.println("[I2C] INA226 desativado temporariamente; testes sem comunicacao I2C do sensor.");
    } else {
        inicializarINA226();
    }

    // Leitura das configurações salvas na NVS
    prefs.begin("ionizador", false);

    // Reset de fábrica por botão (segurar no boot) — apaga a NVS e reinicia
    verificarResetFabrica();
    horasAtivasIonizacao = prefs.getFloat("hr_ativas", 0.0f);
    resistividadeMediaOhm = prefs.getFloat("r_med", 24.0f);
    resistividadeMediaDiretaOhm = prefs.getFloat("r_dir", 24.0f);
    resistividadeMediaReversaOhm = prefs.getFloat("r_rev", 24.0f);
    resistividadeCalibrado = prefs.getBool("res_calibrado", false);
    msIonizacaoParaCalibracao = prefs.getULong("res_calib_ms", 0);
    volumePiscinaLitros = prefs.getUInt("vol_piscina", IonizadorConfig::VOLUME_PISCINA_PADRAO_L);
    volumeDefinido = prefs.getBool("vol_set", false);
    jaConectouRoteadorAlgumaVez = prefs.getBool("sta_ok", false);
    msQuedaAcumulada = prefs.getULong("net_down_ms", 0); // downtime acumulado entre reboots

    // Restaura a configuração de periféricos (comum aos dois modos)
    configPerifericos.sensor_temp_ativo = prefs.getBool("per_temp", true);
    configPerifericos.bomba_aux_ativa   = prefs.getBool("per_bomba", false);

    // Intervalo de inversão de polaridade (ajustável na página de Engenharia)
    inversaoIntervaloSeg = prefs.getUInt("inv_int", IonizadorConfig::INVERSAO_INTERVALO_PADRAO_S);
    if (inversaoIntervaloSeg < 60) inversaoIntervaloSeg = 60;       // mínimo 1 min (teste)
    if (inversaoIntervaloSeg > 86400) inversaoIntervaloSeg = 86400; // máximo 24 h
    alvoCargaAh = prefs.getFloat("inv_carga", IonizadorConfig::INVERSAO_CARGA_ALVO_AH);
    if (alvoCargaAh < 0.01f) alvoCargaAh = 0.01f;   // mínimo 10 mAh
    if (alvoCargaAh > 100.0f) alvoCargaAh = 100.0f; // máximo 100 Ah

#if FIRMWARE_ENGENHARIA
    // Parâmetros de tempo de bancada (NVS) — restam nos padrões de fábrica se ausentes
    tempoPreFluxoS = prefs.getUInt("t_pre_s", IonizadorConfig::BOMBA_ATRASO_PRE_FLUXO_PADRAO_S);
    tempoPospurgaS = prefs.getUInt("t_pos_s", IonizadorConfig::BOMBA_ATRASO_POS_PURGA_PADRAO_S);
    duracaoSondagemMs = prefs.getUInt("t_probe_ms", IonizadorConfig::PROBE_DURATION_MS);
    tempoEstabilizacaoMs = prefs.getUInt("t_estab_ms", IonizadorConfig::STABILIZATION_MS);
    deadTimeInversaoMs = prefs.getUInt("t_dead_ms", IonizadorConfig::DRV8871_DEAD_TIME_MS);
    // Clamp de segurança (mesmos limites da rota /api/eng/tempos)
    tempoPreFluxoS = constrain(tempoPreFluxoS, IonizadorConfig::TEMPO_PRE_FLUXO_MIN_S, IonizadorConfig::TEMPO_PRE_FLUXO_MAX_S);
    tempoPospurgaS = constrain(tempoPospurgaS, IonizadorConfig::TEMPO_POS_PURGA_MIN_S, IonizadorConfig::TEMPO_POS_PURGA_MAX_S);
    duracaoSondagemMs = constrain(duracaoSondagemMs, IonizadorConfig::SONDAGEM_MIN_MS, IonizadorConfig::SONDAGEM_MAX_MS);
    tempoEstabilizacaoMs = constrain(tempoEstabilizacaoMs, IonizadorConfig::ESTABILIZACAO_MIN_MS, IonizadorConfig::ESTABILIZACAO_MAX_MS);
    deadTimeInversaoMs = constrain(deadTimeInversaoMs, IonizadorConfig::DEAD_TIME_MIN_MS, IonizadorConfig::DEAD_TIME_MAX_MS);

    // Parâmetros de rampa de bancada (NVS) — subida/descida separadas + passo
    rampaIncSubidaPct = prefs.getUChar("r_up", IonizadorConfig::RAMP_INC_PERCENT);
    rampaIncDescidaPct = prefs.getUChar("r_dn", IonizadorConfig::RAMP_INC_PERCENT);
    rampaPassoMs = prefs.getUShort("r_ms", IonizadorConfig::RAMP_STEP_MS);
    rampaIncSubidaPct = constrain(rampaIncSubidaPct, IonizadorConfig::RAMPA_INC_MIN_PCT, IonizadorConfig::RAMPA_INC_MAX_PCT);
    rampaIncDescidaPct = constrain(rampaIncDescidaPct, IonizadorConfig::RAMPA_INC_MIN_PCT, IonizadorConfig::RAMPA_INC_MAX_PCT);
    rampaPassoMs = constrain(rampaPassoMs, IonizadorConfig::RAMPA_PASSO_MIN_MS, IonizadorConfig::RAMPA_PASSO_MAX_MS);

    // Parâmetros de resistência da célula (NVS em Engenharia)
    resistenciaAlphaMedia = prefs.getFloat("res_alpha", IonizadorConfig::RESISTIVIDADE_ALPHA_MEDIA);
    resistenciaLimiarDivPct = prefs.getFloat("res_lim_div", IonizadorConfig::RESISTIVIDADE_DIVERGENCIA_LIMIAR_PCT);
    resistenciaLimiarDeltaPolPct = prefs.getFloat("res_lim_dp", IonizadorConfig::RESISTIVIDADE_DELTA_POLARIDADE_LIMIAR_PCT);
    resistenciaTempoCalibH = prefs.getFloat("res_calib_h", IonizadorConfig::RESISTIVIDADE_CALIBRACAO_MIN_H);
    resistenciaAlphaMedia = constrain(resistenciaAlphaMedia, 0.001f, 1.0f);
    resistenciaLimiarDivPct = constrain(resistenciaLimiarDivPct, 1.0f, 200.0f);
    resistenciaLimiarDeltaPolPct = constrain(resistenciaLimiarDeltaPolPct, 1.0f, 200.0f);
    resistenciaTempoCalibH = constrain(resistenciaTempoCalibH, 0.1f, 24.0f);

#endif

    // Controlador PID de corrente — loop de controle NORMAL (produção + bancada
    // usam o MESMO controlador; a página de Engenharia apenas ajusta os ganhos)
    pidKp = prefs.getFloat("pid_kp", IonizadorConfig::PID_KP_PADRAO);
    pidKi = prefs.getFloat("pid_ki", IonizadorConfig::PID_KI_PADRAO);
    pidKd = prefs.getFloat("pid_kd", IonizadorConfig::PID_KD_PADRAO);
    pidINominalA = prefs.getFloat("pid_inom", IonizadorConfig::PID_INOMINAL_PADRAO_A);
    pidKp = constrain(pidKp, 0.0f, IonizadorConfig::PID_KP_MAX);
    pidKi = constrain(pidKi, 0.0f, IonizadorConfig::PID_KI_MAX);
    pidKd = constrain(pidKd, 0.0f, IonizadorConfig::PID_KD_MAX);
    pidINominalA = constrain(pidINominalA, IonizadorConfig::PID_INOMINAL_MIN_A, IonizadorConfig::PID_INOMINAL_MAX_A);
#if FIRMWARE_ENGENHARIA
    // Teste A/B (malha aberta) é exclusivo de bancada: produção é SEMPRE malha fechada
    pidMalhaAbertaTeste = prefs.getBool("pid_aberta", false);
#endif
    pidResetar();

    // Limpeza de Eletrodos (substitui o antigo Modo Choque) — parâmetros NVS
    limpezaInomA = prefs.getFloat("lim_inom", IonizadorConfig::LIMPEZA_INOM_PADRAO_A);
    limpezaInomA = constrain(limpezaInomA, IonizadorConfig::LIMPEZA_INOM_MIN_A, IonizadorConfig::LIMPEZA_INOM_MAX_A);
    limpezaDuracaoMin = prefs.getUChar("lim_min", IonizadorConfig::LIMPEZA_DURACAO_PADRAO_MIN);
    limpezaDuracaoMin = constrain(limpezaDuracaoMin, IonizadorConfig::LIMPEZA_DURACAO_MIN_MIN, IonizadorConfig::LIMPEZA_DURACAO_MAX_MIN);
    purgaJanelaMin = prefs.getUChar("purg_min", IonizadorConfig::PURGA_JANELA_PADRAO_MIN);
    purgaJanelaMin = constrain(purgaJanelaMin, IonizadorConfig::PURGA_JANELA_MIN_MIN, IonizadorConfig::PURGA_JANELA_MAX_MIN);
    purgaModo = prefs.getUChar("purg_modo", IonizadorConfig::PURGA_MODO_PADRAO);
    if (purgaModo > IonizadorConfig::PURGA_MODO_MAX) purgaModo = IonizadorConfig::PURGA_MODO_PADRAO;

    // Modo de operação do usuário + parâmetros do modo "Acompanha a Bomba"
    modoUsuario = (ModoUsuario)prefs.getUChar("modo_user", (uint8_t)ModoUsuario::ACOMPANHA_BOMBA);
    if ((uint8_t)modoUsuario > (uint8_t)ModoUsuario::AGENDADO)
        modoUsuario = ModoUsuario::ACOMPANHA_BOMBA;
    modoAcompanhaCorrentePct = prefs.getUChar("modo_ac_pct", IonizadorConfig::MODO_ACOMPANHA_CORRENTE_PCT_PADRAO);
    if (modoAcompanhaCorrentePct > 100) modoAcompanhaCorrentePct = 100;
    limpezaIntervaloHoras = prefs.getFloat("lim_int_h", IonizadorConfig::LIMPEZA_INTERVALO_HORAS_PADRAO);
    limpezaIntervaloHoras = constrain(limpezaIntervaloHoras,
        IonizadorConfig::LIMPEZA_INTERVALO_HORAS_MIN, IonizadorConfig::LIMPEZA_INTERVALO_HORAS_MAX);
    horasDesdeLimpeza = prefs.getFloat("lim_h_acum", 0.0f);
    proximoEletrodoLimpezaDireta = prefs.getBool("lim_pol_dir", true);

    // Dosagem de Cobre: modelo + histórico de medições (NVS)
    massaCuAcumuladaG = prefs.getFloat("cu_massa", 0.0f);
    cuCargaDesdeMedidaAh = prefs.getFloat("cu_carga", 0.0f);
    cuEficiencia = prefs.getFloat("cu_ef", IonizadorConfig::CU_EFICIENCIA_PADRAO);
    cuEficiencia = constrain(cuEficiencia, IonizadorConfig::CU_EFICIENCIA_MIN, IonizadorConfig::CU_EFICIENCIA_MAX);
    cuDecaimentoPctDia = prefs.getFloat("cu_dec", IonizadorConfig::CU_DECAY_PADRAO_PCT_DIA);
    cuDecaimentoPctDia = constrain(cuDecaimentoPctDia, IonizadorConfig::CU_DECAY_MIN_PCT, IonizadorConfig::CU_DECAY_MAX_PCT);
    // Configuração do eletrodo (calculadora de Engenharia)
    eletrodoDiamMm = prefs.getFloat("el_diam", 15.875f);
    eletrodoCompMm = prefs.getFloat("el_comp", 150.0f);
    eletrodoPares  = prefs.getUChar("el_pares", 1);
    // Proteções e limites (Engenharia, NVS)
    protCorrenteMaxA    = prefs.getFloat("prot_imax", IonizadorConfig::CORRENTE_MAX_A_PADRAO);
    // Remove legacy limits: INA226 measures the variable post-buck bus, not the 12 V source.
    prefs.remove("prot_vmin");
    prefs.remove("prot_vmax");
    protTempMaxC        = prefs.getFloat("prot_tmax", IonizadorConfig::TEMP_MAX_OPERA_C_PADRAO);
    protTempAutoResetC  = prefs.getFloat("prot_trst", IonizadorConfig::TEMP_AUTO_RESET_C_PADRAO);
    protSensorFreezeMs  = prefs.getULong("prot_frz", IonizadorConfig::SENSOR_FREEZE_TIMEOUT_MS);
    protBombaFeedbackS  = prefs.getULong("prot_bfb", IonizadorConfig::BOMBA_FEEDBACK_TIMEOUT_S);
    // Fluxo térmico / eletrodo J / NTC beta
    termRateLimiteCMin  = prefs.getFloat("term_rate", IonizadorConfig::TERM_RATE_LIMITE_C_MIN);
    termAbsAlarmeC      = prefs.getFloat("term_abs", IonizadorConfig::TERM_ABS_ALARME_C);
    termBaselineMargemC = prefs.getFloat("term_base", IonizadorConfig::TERM_BASELINE_MARGEM_C);
    termCorrenteMinA    = prefs.getFloat("term_imin", IonizadorConfig::TERM_CORRENTE_MIN_A);
    eletrodoJAlvoMaCm2  = prefs.getFloat("el_jalvo", IonizadorConfig::ELETRODO_J_ALVO_MA_CM2);
    eletrodoJMaxMaCm2   = prefs.getFloat("el_jmax", IonizadorConfig::ELETRODO_J_MAX_MA_CM2);
    ntcBetaK            = prefs.getFloat("ntc_beta", IonizadorConfig::NTC_BETA_K);
    ppmUltimaMedida = prefs.getFloat("cu_med_ppm", -1.0f);
    cuMedidaEpoch = prefs.getUInt("cu_med_ep", 0);
    cuMedidaUptime = prefs.getUInt("cu_med_up", 0);
    if (prefs.getBytesLength("cu_hist") == sizeof(historicoCobre)) {
        prefs.getBytes("cu_hist", historicoCobre, sizeof(historicoCobre));
    } else {
        struct RegistroCobreLegado {
            uint32_t epoch, uptime_s;
            float ppm_medido, ppm_estimado, massa_acum_g, corrente_a;
        };
        static_assert(sizeof(RegistroCobreLegado) == 24, "Formato legado de cobre inesperado");
        if (prefs.getBytesLength("cu_hist") == sizeof(RegistroCobreLegado) * IonizadorConfig::CU_HISTORICO_MAX) {
            RegistroCobreLegado legado[IonizadorConfig::CU_HISTORICO_MAX];
            if (prefs.getBytes("cu_hist", legado, sizeof(legado)) == sizeof(legado)) {
                memset(historicoCobre, 0, sizeof(historicoCobre));
                for (uint8_t i = 0; i < IonizadorConfig::CU_HISTORICO_MAX; ++i) {
                    historicoCobre[i].epoch = legado[i].epoch;
                    historicoCobre[i].uptime_s = legado[i].uptime_s;
                    historicoCobre[i].ppm_medido = legado[i].ppm_medido;
                    historicoCobre[i].ppm_estimado = legado[i].ppm_estimado;
                    historicoCobre[i].massa_acum_g = legado[i].massa_acum_g;
                    historicoCobre[i].corrente_a = legado[i].corrente_a;
                }
                prefs.putBytes("cu_hist", historicoCobre, sizeof(historicoCobre));
                Serial.println("[CU] Historico legado migrado; contexto da agua vazio nos registros antigos.");
            }
        }
    }
    if (prefs.isKey("cu_hn")) {
        cuHistTotal = (uint8_t)constrain((int)prefs.getUChar("cu_hn", 0), 0, (int)IonizadorConfig::CU_HISTORICO_MAX);
        cuHistInd = (uint8_t)(prefs.getUChar("cu_hi", 0) % IonizadorConfig::CU_HISTORICO_MAX);
    } else {
        // Recupera a ordem/count dos firmwares que gravavam o array, mas nao o
        // cursor do historico. Prioriza epoch e usa uptime como fallback.
        uint8_t validos = 0, maisNovo = 0;
        bool encontrouHistorico = false;
        for (uint8_t i = 0; i < IonizadorConfig::CU_HISTORICO_MAX; ++i) {
            const RegistroCobre& r = historicoCobre[i];
            if (!(r.epoch || r.uptime_s) || r.ppm_medido < 0.0f || r.ppm_medido > 5.0f) continue;
            ++validos;
            if (!encontrouHistorico) { maisNovo = i; encontrouHistorico = true; continue; }
            const RegistroCobre& atual = historicoCobre[maisNovo];
            if ((r.epoch && atual.epoch && r.epoch > atual.epoch) ||
                ((!r.epoch || !atual.epoch) && r.uptime_s > atual.uptime_s)) maisNovo = i;
        }
        cuHistTotal = validos;
        cuHistInd = validos ? (uint8_t)((maisNovo + 1U) % IonizadorConfig::CU_HISTORICO_MAX) : 0;
        prefs.putUChar("cu_hn", cuHistTotal);
        prefs.putUChar("cu_hi", cuHistInd);
    }

    // Relógio: aplica o fuso e restaura a última hora conhecida (fallback offline)
    setenv("TZ", IonizadorConfig::TZ_LOCAL, 1);
    tzset();
    uint32_t epochSalvo = prefs.getULong("epoch", 0);
    if (epochSalvo > 1700000000UL) {
        struct timeval tv;
        tv.tv_sec = (time_t)epochSalvo;
        tv.tv_usec = 0;
        if (settimeofday(&tv, nullptr) == 0) {
            registrarHorarioRestaurado(prefs.getULong("hora_sync", 0));
            Serial.printf("[HORARIO] Relogio interno restaurado da NVS (epoch=%u).\n", (unsigned)epochSalvo);
        } else {
            Serial.println("[HORARIO] Falha ao restaurar relogio interno da NVS.");
        }
    }

    // Carrega a agenda semanal persistida (fallback: nenhuma janela habilitada)
    if (prefs.getBytesLength("agenda") == sizeof(agendaSemanal)) {
        prefs.getBytes("agenda", agendaSemanal, sizeof(agendaSemanal));
        Serial.println("[AGENDA] Programacao semanal carregada da NVS.");
    }

    // Senha da API (HTTP Basic) — persistida na NVS; grava a padrão no 1º boot
    if (prefs.isKey("api_pass")) {
        apiSenha = prefs.getString("api_pass", IonizadorConfig::API_PASS_PADRAO);
    } else {
        apiSenha = IonizadorConfig::API_PASS_PADRAO;
        prefs.putString("api_pass", apiSenha);
    }
    Serial.printf("[AUTH] API protegida (usuario '%s'). Troque a senha padrao.\n", IonizadorConfig::API_USER);

    // Senha do Ponto de Acesso (NVS) — padrão de fábrica se não existir
    if (prefs.isKey("ap_pass")) {
        snprintf(apSenha, sizeof(apSenha), "%s", prefs.getString("ap_pass", IonizadorConfig::AP_PASS_DEFAULT).c_str());
    } else {
        snprintf(apSenha, sizeof(apSenha), "%s", IonizadorConfig::AP_PASS_DEFAULT);
        prefs.putString("ap_pass", apSenha);
    }

    // Rede: modo híbrido AP + STA. Se houver credenciais STA salvas, conecta;
    // o AP fica ligado até o STA conectar (desligado por gerenciarAP()).
    WiFi.mode(WIFI_AP_STA);
    String staSsid = prefs.getString("sta_ssid", "");
    String staPass = prefs.getString("sta_pass", "");
    if (staSsid.length() > 0) {
        WiFi.begin(staSsid.c_str(), staPass.c_str());
        Serial.printf("[WIFI] Conectando ao STA '%s'...\n", staSsid.c_str());
    }
    const bool apIniciado = WiFi.softAP(IonizadorConfig::AP_SSID_DEFAULT, apSenha);
    apLigado = apIniciado;
    Serial.printf(
        "[WIFI] AP solicitado='%s' iniciado=%s SSID_atual='%s' IP=%s\n",
        IonizadorConfig::AP_SSID_DEFAULT, apIniciado ? "sim" : "nao",
        WiFi.softAPSSID().c_str(), WiFi.softAPIP().toString().c_str());

    if (MDNS.begin(IonizadorConfig::MDNS_HOSTNAME)) {
        Serial.println("[MDNS] Respondedor mDNS ativo: http://ionizador.local");
    }

    setupServidorWeb();
    diagnosticoIniciar();

#if WATCHDOG_HARDWARE_ENABLED
  #if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    esp_task_wdt_config_t wdtConfig = { .timeout_ms = IonizadorConfig::WATCHDOG_HW_TIMEOUT_S * 1000UL, .idle_core_mask = 0, .trigger_panic = true };
    esp_err_t wdtInitResult = esp_task_wdt_init(&wdtConfig);
    if (wdtInitResult == ESP_ERR_INVALID_STATE) {
        wdtInitResult = esp_task_wdt_reconfigure(&wdtConfig);
    }
  #else
    esp_err_t wdtInitResult = esp_task_wdt_init(IonizadorConfig::WATCHDOG_HW_TIMEOUT_S, true);
  #endif
    if (wdtInitResult == ESP_OK) {
        esp_err_t wdtAddResult = esp_task_wdt_add(NULL);
        if (wdtAddResult == ESP_OK) {
            Serial.println("[WDT] Task Watchdog supervisiona o loop de controle.");
        } else {
            Serial.printf("[WDT] ERRO ao registrar loopTask: %s\n", esp_err_to_name(wdtAddResult));
        }
    } else {
        Serial.printf("[WDT] ERRO ao configurar Task Watchdog: %s\n", esp_err_to_name(wdtInitResult));
    }
#endif

    msInicioBoot = millis();
    msUltimaConexaoOk = millis();
    msUltimoTickIonizacao = millis();
    msUltimaLeituraValida = millis();
    msUltimaMudancaSensor = millis();

    Serial.println("==================================================");
    Serial.println("IONIZADOR SMART V1 — FIRMWARE ESP32 SEGURO");
    Serial.println("Controle CC: Módulo LD24AJTA (Pino DIM: GPIO 25)");
    Serial.println("Buck Futuro: GPIO 27 reservado (LEDC Ch 3 / 50 kHz)");
    Serial.println("Ponte H: DRV8871 (IN1=18, IN2=19) - Inversão 0 Hz");
    Serial.println("Sensor I2C: INA226 (SDA=21, SCL=22) c/ Pull-ups 4k7");
    Serial.println("Intertravamento celula: sondagem eletrica (corrente ~0 a 5% de duty)");
    Serial.println("Sensor Temp: NTC 10k GPIO 32 (Beta 3950K - VALIDAR EM BANCADA)");
    Serial.println("LED Status: GPIO 23 (Pino limpo sem strapping)");
    Serial.println("Relé Bomba: GPIO 26 (Optoisolado Active-Low)");
    Serial.println("Relé XL4015: GPIO 14 (Optoisolado Active-Low)");
    Serial.println("Sensor Bomba: opto PC817 GPIO 33 (110/220VAC lado da bomba)");
    Serial.println("NTC Terminal: GPIO 34 (fluxo indireto, lado seco - VALIDAR EM BANCADA)");
    Serial.println("Strapping Pins: GPIO 2, 0, 12, 15 mantidos livres");
    Serial.println("Resistividade: R = V / I com alarme de desvio >50%");
    Serial.printf("Watchdog Wi-Fi: %s (Reseta 15m a 48h, cessa >48h)\n",
                  jaConectouRoteadorAlgumaVez ? "ARMADO (STA anterior detectado)" : "DESARMADO (Modo AP puro)");
    Serial.println("==================================================");

    // Nível 1: esta task (loopTask do Arduino) é a dona do estado de controle.
    comandosRegistrarTaskControle();
    taskControleHandle = xTaskGetCurrentTaskHandle();

    // Task de REDE no core 0. Criada por ÚLTIMO: daqui em diante o HTTP deixa de
    // competir com o controle, e a fila de comandos já tem dono para drenar.
    BaseType_t resultadoTaskRede = xTaskCreatePinnedToCore(
        taskRede, "rede", 8192, nullptr, 2, &taskRedeHandle, 0);
    if (resultadoTaskRede != pdPASS) {
        Serial.println("[RTOS] ERRO: nao foi possivel criar a task de rede.");
    }
    Serial.printf(
        "[DIAG] chip=%s rev=%u cores=%u CPU=%u MHz flash=%u KB reset=%s\n",
        ESP.getChipModel(), (unsigned)ESP.getChipRevision(),
        (unsigned)ESP.getChipCores(), (unsigned)ESP.getCpuFreqMHz(),
        (unsigned)(ESP.getFlashChipSize() / 1024U),
        nomeMotivoReset(esp_reset_reason()));
    Serial.println("[RTOS] Controle: loopTask no core 1. Rede/HTTP/NVS: taskRede no core 0.");
}

// ============================================================================
// TASK DE CONTROLE (core 1, o loopTask do Arduino) — tudo que tem prazo:
// sensores, FSM, PID, proteções, dead-time de inversão, limpeza e horímetro.
// Nada aqui bloqueia em rede, socket ou flash.
// Cadências internas: sensores e proteções 100 ms, rampa/PID rampaPassoMs (50 ms),
// horímetro 1 s. O watchdog de hardware (30 s) supervisiona apenas o controle e é
// alimentado no fim do laço; HTTP pode esperar por clientes na task isolada de rede.
// ============================================================================
void loop() {
    const uint32_t inicioLoopUs = micros();

    // 0. Aplica o que a camada de rede pediu (fila de comandos)
    comandosProcessar();
    if (manutencaoOtaAtiva) {
#if WATCHDOG_HARDWARE_ENABLED
        esp_task_wdt_reset();
#endif
        vTaskDelay(1);
        return;
    }
#if FIRMWARE_ENGENHARIA
    // Varredura do DAC sem delay; GPIO25 só é transferido durante o modo
    // explícito de calibração e com a potência normal bloqueada.
    dacTesteAtualizar();
#endif

    // 0b. Detecção da bomba externa (opto GPIO 33) + reação dos modos:
    //     ACOMPANHA_BOMBA segue as bordas; Manual/Semanal verifica o feedback do relé.
    atualizarSenseBomba();
    atualizarModoBomba();

    // 1. Leitura dos Sensores Digitais e Analógicos
    atualizarLeiturasSensores();

    // 1b. Monitor de fluxo indireto (NTC do terminal, lado seco — GPIO 34)
    atualizarFluxoTermico();

    // 2. Acúmulo do tempo de ionização e Rampa Suave de Corrente / Inversão da Ponte H
    atualizarTempoIonizacao();
    atualizarRampaCorrente();

    // 3. Verificação Não-Bloqueante de Proteções Elétricas e Térmicas
    verificarProtecoes();

    // 4. Gerencia a sessão de Limpeza de Eletrodos (1:2:1) e disparos pendentes
    atualizarLimpeza();

    // 4b. Limpeza periódica do modo "Acompanha a Bomba" (a cada N horas ionizadas)
    verificarLimpezaPeriodica();

    // 5. Acúmulo do Horímetro (marca a NVS suja; quem grava é a task de rede)
    acumularHorimetro();

#if FIRMWARE_ENGENHARIA
    // 6. Strobe de LEDs de bancada
    atualizarStrobeLeds();
#endif

    // 7. Finalização da janela inicial de boot autônomo (5 minutos)
    if (estadoSistema == SystemState::BOOT_WAIT) {
        if (millis() - msInicioBoot >= IonizadorConfig::BOOT_DELAY_AUTONOMO_MS) {
            estadoSistema = SystemState::OFF;
            // Modo default "Acompanha a Bomba": inicia a ionização ao fim do boot.
            // Nos demais modos, fica em Standby e aguarda (agenda/comando manual).
            if (modoUsuario == ModoUsuario::ACOMPANHA_BOMBA) {
                aplicarModoUsuario(true);
            } else {
                Serial.println("[BOOT] 5 minutos concluídos. Sistema em Standby.");
            }
        }
    }

    diagnosticoAmostraControle();
    diagnosticoPidAmostraControle();
    diagnosticoObservarEstado();

#if WATCHDOG_HARDWARE_ENABLED
    esp_task_wdt_reset(); // alimenta o watchdog de hardware
#endif
    const uint32_t duracaoLoopUs = micros() - inicioLoopUs;
    if (duracaoLoopUs > duracaoMaximaLoopUs) {
        duracaoMaximaLoopUs = duracaoLoopUs;
    }
    vTaskDelay(1); // cede um tick para a task idle do core 1
}
