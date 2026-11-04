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
#include <esp_task_wdt.h>
#include <esp_arduino_version.h>
#include "config.h"
#include "web_pages.h"
#include "estado.h"
#include "util_json.h"
#include "web_base.h"

// ============================================================================
// IONIZADOR SMART V1 — FIRMWARE DE PRODUÇÃO ESP32
// Hardware: Módulo LD24AJTA (Protótipo) / Driver Buck + DRV8871 + INA226
// Topologia: Corrente Contínua Pura (sem PWM na água) + Reversão 0 Hz na Ponte H
// Segurança Elétrica: Zero strapping pins em periféricos de acionamento
// Conectividade: Watchdog Inteligente (15m a 48h pós-STA, inativo em AP, cessa >48h)
//
// Este arquivo contém apenas a composição da aplicação (setup/loop) e as
// máquinas de estado de alto nível ainda não extraídas para src/.
// Estado global: estado.h | Servidor/segurança: web_base.h | JSON: util_json.h
// ============================================================================

// ============================================================================
// ESTADO GLOBAL — movido para include/estado.h (declarações) e src/estado.cpp
// (definições e valores iniciais). O servidor HTTP e o buffer JSON estático
// ficam em src/web_base.cpp (Fase A1).
// ============================================================================

// ============================================================================
// SEGURANÇA DA API (autenticado/origemConfiavel) e PARSING JSON TOLERANTE
// foram movidos para src/web_base.cpp e src/util_json.cpp (Fase A1).
// ============================================================================

// ============================================================================
// PROTÓTIPOS DE FUNÇÕES
// ============================================================================
void inicializarHardware();
void inicializarLEDC();
void inicializarINA226();
void lerINA226(float &tensao, float &corrente);
bool verificarTaxaFalhasI2C();
void atualizarLeiturasSensores();
void atualizarRampaCorrente();
void atualizarTempoIonizacao();
void aplicarSaidaPotencia(uint8_t nivelPct);
void verificarProtecoes();
void registrarFalha(const char* codigo, const char* motivo);
void aplicarResetFalha();
void ligarBombaAux();
void desligarBombaAux();
void solicitarInicioIonizacao(bool bombaAuxAtiva);
bool horaValida();
void gerenciarHorario();
void atualizarAgendaSemanal();
const char* nomeModoUsuario(ModoUsuario m);
bool agendaJanelaAberta(int &diaOut, int &slotOut);
void aplicarModoUsuario(bool noBoot);
void verificarLimpezaPeriodica();
bool parsearAgendaJSON(const char* corpo);
void acumularHorimetro();
void gerenciarConectividadeRede();
void gerenciarAP();
void verificarResetFabrica();
void setupServidorWeb();
static void pidResetar(); // zera o integral/derivada do PID (definida na seção do controlador)
#if FIRMWARE_ENGENHARIA
void atualizarStrobeLeds();
#endif

// [Fase A2] Inicialização de GPIO movida para src/hw_gpio.cpp

// [Fase A2] Inicialização do LEDC movida para src/hw_potencia.cpp

// [Fase A2] Driver do INA226 (init, leitura, heartbeat, recuperação de bus)
// movido para src/hw_ina226.cpp

// [Fase A3] obterPerifericosAtivos/atualizarLeiturasSensores -> src/sensores.cpp

// [Fase A2] Conversão do NTC 10k movida para src/hw_ntc.cpp

// [Fase A3] Leitura de sensores movida para src/sensores.cpp

// [Fase A2] Controle do relé da bomba movido para src/hw_potencia.cpp

// [Fase A3] solicitarInicioIonizacao movida para src/fsm.cpp

// [Fase A3] registrarEventoAuditoria movida para src/protecoes.cpp

// [Fase A4] Limpeza de eletrodos 1:2:1 movida para src/limpeza.cpp

// [Fase A4] Calculadora de dosagem movida para src/cobre.cpp

// [Fase A3] atualizarTempoIonizacao movida para src/fsm.cpp

// [Fase A3] Controlador PID movido para src/pid.cpp

// [Fase A3] atualizarRampaCorrente movida para src/fsm.cpp

// [Fase A2] Aplicação de potência movida para src/hw_potencia.cpp

// [Fase A3] verificarProtecoes movida para src/protecoes.cpp

// [Fase A3] registrarFalha movida para src/protecoes.cpp

// [Fase A3] aplicarResetFalha movida para src/protecoes.cpp

// [Fase A4] Horímetro movido para src/horimetro.cpp

// ============================================================================
// CONECTIVIDADE E WATCHDOG INTELIGENTE DE REDE
// 1. Só reseta se já tiver sido conectado anteriormente em STA
// 2. Em modo AP nunca reseta
// 3. Reseta apenas entre 15m e 48h de desconexão contínua
// 4. Se passar de 48h sem sinal, CESSA os resets e opera indefinidamente
// ============================================================================

void gerenciarConectividadeRede() {
    if (WiFi.status() == WL_CONNECTED) {
        msUltimaConexaoOk = millis();
        msInicioDesconexao = 0;
        watchdogSuspensoPorTempo = false;

        // Rede restabelecida: zera o downtime acumulado persistido na NVS
        if (msQuedaAcumulada != 0) {
            msQuedaAcumulada = 0;
            prefs.putULong("net_down_ms", 0);
        }

        if (!jaConectouRoteadorAlgumaVez) {
            jaConectouRoteadorAlgumaVez = true;
            prefs.putBool("sta_ok", true);
        }

        digitalWrite(IonizadorConfig::PIN_LED_STATUS, HIGH);
        return;
    }

    // LED no GPIO 23 pisca suavemente indicando busca de sinal
    digitalWrite(IonizadorConfig::PIN_LED_STATUS, (millis() / 500) % 2);

    // REGRA 1: Se o sistema NUNCA se conectou a um roteador (Modo AP puro), o watchdog não reseta
    if (!jaConectouRoteadorAlgumaVez) {
        return;
    }

    // Dispositivo já conhecia uma rede: contabiliza o tempo de queda
    if (msInicioDesconexao == 0) {
        msInicioDesconexao = millis();
    }

    // Downtime acumulado entre reboots (NVS) + desta sessão: garante que a regra
    // das 48h realmente cesse os resets (o contador não pode zerar a cada boot).
    unsigned long tempoSemNet = msQuedaAcumulada + (millis() - msInicioDesconexao);

    // REGRA 3: Se a desconexão ultrapassar 48 horas ininterruptas (172.800.000 ms),
    // o watchdog cessa os resets. O controlador assume que o roteador foi trocado/desligado
    // e mantém a ionização e o AP funcionando indefinidamente sem jamais travar!
    if (tempoSemNet > IonizadorConfig::WATCHDOG_NET_RESET_MAX_MS) {
        watchdogSuspensoPorTempo = true;

        // Intervalo de reconexão lento (a cada 5 minutos) para não sobrecarregar a CPU
        if (millis() - msUltimaTentativaReconexao >= IonizadorConfig::RECONNECT_INTERVAL_SLOW_MS) {
            msUltimaTentativaReconexao = millis();
            Serial.println("[WIFI] >48h sem sinal. Tentativa de reconexão lenta em background (sem reset)...");
            WiFi.reconnect();
        }
        return;
    }

    // Tentativas de reconexão normais em segundo plano (a cada 15 segundos)
    if (millis() - msUltimaTentativaReconexao >= IonizadorConfig::RECONNECT_INTERVAL_FAST_MS) {
        msUltimaTentativaReconexao = millis();
        Serial.println("[WIFI] Tentando reconexão STA em segundo plano...");
        WiFi.reconnect();
    }

    // REGRA 2: Se ficar desconectado entre 15 minutos e 48 horas, executa reset de software.
    // Não reinicia com operação em andamento (protege a agenda offline e a ionização).
    if (tempoSemNet >= IonizadorConfig::WATCHDOG_NET_RESET_MIN_MS) {
        if (agendaRodando || correnteAtualPct > 0 ||
            estadoSistema == SystemState::RUNNING || estadoSistema == SystemState::RAMP_UP ||
            estadoSistema == SystemState::WAIT_PUMP_PRE || estadoSistema == SystemState::PROBING_OVERCURRENT ||
            estadoSistema == SystemState::WAIT_VOLTAGE_STABILIZATION) {
            return; // adia o reset enquanto houver operação em curso
        }
        Serial.println("[WATCHDOG REDE] 15 minutos sem conexão após histórico de STA. Executando ESP.restart()...");

        // Persiste o downtime para que a regra das 48h seja atingida mesmo após reboot
        prefs.putULong("net_down_ms", tempoSemNet);

        // Corte controlado de potência antes do reinício (não depender só dos pull-downs)
        correnteTargetPct = 0;
        correnteAtualPct = 0;
        aplicarSaidaPotencia(0);
        bombaLigada = false;
        digitalWrite(IonizadorConfig::PIN_RELE_BOMBA, IonizadorConfig::RELE_BOMBA_NIVEL_DESLIGADO);
        delay(20); // garante propagação das saídas antes do reset de hardware

        ESP.restart();
    }
}

// ============================================================================
// GESTÃO DO PONTO DE ACESSO (AP)
// Liga o AP quando o STA está desconectado; desliga quando o STA conecta.
// ============================================================================
void gerenciarAP() {
    static unsigned long msStaConectadoDesde = 0;
    bool staOk = (WiFi.status() == WL_CONNECTED);

    if (staOk) {
        if (msStaConectadoDesde == 0) msStaConectadoDesde = millis();
    } else {
        msStaConectadoDesde = 0;
    }

    if (!staOk && !apLigado) {
        WiFi.softAP(IonizadorConfig::AP_SSID_DEFAULT, apSenha);
        apLigado = true;
        Serial.println("[WIFI] STA desconectado — AP religado.");
    } else if (staOk && apLigado && (millis() - msStaConectadoDesde >= 20000UL)) {
        WiFi.softAPdisconnect(false);
        apLigado = false;
        Serial.println("[WIFI] STA conectado estavel — AP desligado.");
    }
}

// ============================================================================
// HORÁRIO (NTP + RELÓGIO INTERNO) E AGENDA SEMANAL
// ============================================================================

// Retorna true se o relógio tem hora plausível (sincronizada por NTP ou restaurada da NVS).
bool horaValida() {
    return (time(nullptr) > 1700000000); // > ~nov/2023
}

// ============================================================================
// DOSAGEM DE COBRE — modelo preditivo + registro de medições do usuário
// ppm estimado = última medição × (1 - decaimento)^dias + carga real (Ah) ×
//                 1,185 g/Ah × eficiência ÷ volume (m³). A medição do kit de
// teste recalibra o modelo (histórico circular persistido na NVS).
// ============================================================================
// [Fase A4] Estimativa/histórico de cobre movidos para src/cobre.cpp

void gerenciarHorario() {
    // NTP: sincroniza apenas quando há Wi-Fi. Uma vez sincronizado, o RTC interno
    // continua contando mesmo que a internet caia (operação offline).
    static bool ntpIniciado = false;
    if (!ntpIniciado && WiFi.status() == WL_CONNECTED) {
        configTzTime(IonizadorConfig::TZ_LOCAL, "pool.ntp.org", "a.ntp.br", "time.google.com");
        ntpIniciado = true;
        Serial.println("[NTP] Sincronizacao de horario iniciada (pool.ntp.org / a.ntp.br).");
    }

    // Persiste a hora atual na NVS para servir de base offline no próximo boot.
    if (horaValida() && (millis() - msUltimoSalvamentoHorario > IonizadorConfig::HORARIO_PERSIST_MS)) {
        msUltimoSalvamentoHorario = millis();
        prefs.putULong("epoch", (uint32_t)time(nullptr));
    }
}

// ============================================================================
// MODO DE OPERAÇÃO DO USUÁRIO (Acompanha a Bomba / Agendado / Manual)
// ============================================================================
const char* nomeModoUsuario(ModoUsuario m) {
    switch (m) {
        case ModoUsuario::ACOMPANHA_BOMBA: return "ACOMPANHA_BOMBA";
        case ModoUsuario::AGENDADO:        return "AGENDADO";
        case ModoUsuario::MANUAL:          return "MANUAL";
    }
    return "MANUAL";
}

// Detecta se há uma janela habilitada aberta agora; preenche dia/slot.
bool agendaJanelaAberta(int &diaOut, int &slotOut) {
    if (!horaValida()) return false;
    struct tm t;
    if (!getLocalTime(&t, 5)) return false;
    int minutos = t.tm_hour * 60 + t.tm_min;
    int dia = t.tm_wday;
    for (int i = 0; i < IonizadorConfig::MAX_JANELAS_POR_DIA; i++) {
        JanelaOperacao &j = agendaSemanal[dia][i];
        if (!j.habilitada) continue;
        int ini = j.hora_inicio * 60 + j.minuto_inicio;
        int fim = j.hora_fim * 60 + j.minuto_fim;
        if (fim <= ini) continue;
        if (minutos >= ini && minutos < fim) { diaOut = dia; slotOut = i; return true; }
    }
    return false;
}

// Histerese: se o override manual terminar a menos de AGENDA_HISTERESE_S do início
// da próxima janela, marca-a como "consumida" (suprimida por uma ocorrência).
void registrarHistereseManual() {
    if (modoUsuario != ModoUsuario::AGENDADO) return;
    if (!horaValida()) return;
    struct tm t;
    if (!getLocalTime(&t, 5)) return;
    uint32_t nowWeekSec = (uint32_t)t.tm_wday * 86400UL + (uint32_t)t.tm_hour * 3600UL +
                          (uint32_t)t.tm_min * 60UL + (uint32_t)t.tm_sec;
    uint32_t limiar = IonizadorConfig::AGENDA_HISTERESE_S;
    int melhorDia = -1, melhorSlot = -1;
    uint32_t melhorDiff = 0xFFFFFFFFUL;
    for (int d = 0; d < 7; d++) {
        for (int s = 0; s < IonizadorConfig::MAX_JANELAS_POR_DIA; s++) {
            JanelaOperacao &j = agendaSemanal[d][s];
            if (!j.habilitada) continue;
            int ini = j.hora_inicio * 60 + j.minuto_inicio;
            int fim = j.hora_fim * 60 + j.minuto_fim;
            if (fim <= ini) continue;
            uint32_t win = (uint32_t)d * 86400UL + (uint32_t)ini * 60UL;
            uint32_t diff = (win >= nowWeekSec) ? (win - nowWeekSec)
                                                : (604800UL - (nowWeekSec - win));
            if (diff <= limiar && diff < melhorDiff) { melhorDiff = diff; melhorDia = d; melhorSlot = s; }
        }
    }
    if (melhorDia >= 0) {
        agendaJanelaConsumidaDia = (int8_t)melhorDia;
        agendaJanelaConsumidaSlot = (int8_t)melhorSlot;
        Serial.printf("[AGENDA] Histerese manual: proxima janela (dia %d, slot %d, em %us) suprimida.\n",
                      melhorDia, melhorSlot, (unsigned)melhorDiff);
    }
}

// Marca a janela atualmente aberta como "consumida" pelo override manual.
void registrarJanelaConsumidaAgora() {
    if (modoUsuario != ModoUsuario::AGENDADO) return;
    int d, s;
    if (agendaJanelaAberta(d, s)) {
        agendaJanelaConsumidaDia = (int8_t)d;
        agendaJanelaConsumidaSlot = (int8_t)s;
        Serial.printf("[AGENDA] Override manual assume a janela (dia %d, slot %d).\n", d, s);
    }
}

// Inicia a ionização de uma janela da agenda (usado pela agenda e pela troca de modo).
void iniciarJanelaAgenda(int dia, int slot) {
    JanelaOperacao &j = agendaSemanal[dia][slot];
    agendaDiaAtivo = (int8_t)dia;
    agendaJanelaAtiva = (int8_t)slot;
    correnteTargetPct = j.potencia_pwm;
    agendaRodando = true;
    modoManualAtivo = false;
    modoAtivo = ModoOperacao::SEMANAL;
    solicitarInicioIonizacao(configPerifericos.bomba_aux_ativa);
    if (purgaJanelaMin > 0 &&
        (purgaModo == 2 || (purgaModo == 1 && limpezaUltimoDia != (int8_t)dia))) {
        limpezaPendAgenda = true;
        limpezaUltimoDia = (int8_t)dia;
        Serial.printf("[AGENDA] Purga de eletrodos agendada: %u min no inicio da janela.\n",
                      (unsigned)purgaJanelaMin);
    }
    Serial.printf("[AGENDA] Janela iniciada (dia %d, slot %d, %u%% corrente).\n",
                  dia, slot, j.potencia_pwm);
}

// Aplica o modo de operação escolhido pelo usuário.
// noBoot=true: chamada no encerramento do BOOT_WAIT (Acompanha a Bomba aguarda os 5 min).
void aplicarModoUsuario(bool noBoot) {
    if (estadoSistema == SystemState::FAULT || modoLimpezaAtivo) return;

    if (modoUsuario == ModoUsuario::ACOMPANHA_BOMBA) {
        if (noBoot && estadoSistema == SystemState::BOOT_WAIT) return;
        modoAtivo = ModoOperacao::MANUAL; // rótulo de origem (acionamento local automático)
        modoManualAtivo = false;          // não bloqueia a limpeza de eletrodos
        correnteTargetPct = modoAcompanhaCorrentePct;
        solicitarInicioIonizacao(configPerifericos.bomba_aux_ativa);
        Serial.println("[MODO] Acompanha a Bomba: ionizacao automatica ativa.");
        return;
    }

    // Agendado: se houver janela aberta agora, assume-a imediatamente.
    if (modoUsuario == ModoUsuario::AGENDADO) {
        int d, s;
        if (agendaJanelaAberta(d, s)) { iniciarJanelaAgenda(d, s); return; }
    }

    // Sem comando automático: encerra a run em curso e aguarda (Manual/Agendado ocioso).
    if (estadoSistema != SystemState::OFF && estadoSistema != SystemState::BOOT_WAIT) {
        correnteTargetPct = 0;
        modoManualAtivo = false;
        estadoSistema = SystemState::RAMP_DOWN;
    }
    Serial.printf("[MODO] %s: aguardando %s.\n", nomeModoUsuario(modoUsuario),
                  (modoUsuario == ModoUsuario::AGENDADO) ? "janelas" : "comando manual");
}

// Limpeza periódica do modo "Acompanha a Bomba": dispara a sessão 1:2:1 (curta,
// termina na polaridade original) a cada N horas de ionização acumulada.
// [Fase A4] verificarLimpezaPeriodica movida para src/limpeza.cpp

// Agendador: verifica a cada segundo se há uma janela habilitada em curso.
void atualizarAgendaSemanal() {
    if (millis() - msUltimaChecagemAgenda < IonizadorConfig::AGENDA_CHECK_MS) return;
    msUltimaChecagemAgenda = millis();

    // A agenda só comanda no modo AGENDADO (escolha do usuário, persistida na NVS).
    if (modoUsuario != ModoUsuario::AGENDADO) {
        agendaRodando = false;
        agendaDiaAtivo = -1;
        agendaJanelaAtiva = -1;
        return;
    }

    // Não interfere durante falha, espera térmica, limpeza ou boot autônomo
    if (estadoSistema == SystemState::FAULT || estadoSistema == SystemState::OVERTEMP_HOLD ||
        estadoSistema == SystemState::BOOT_WAIT || modoLimpezaAtivo) {
        return;
    }
    if (!horaValida()) return; // sem relógio confiável: não opera por horário

    struct tm t;
    if (!getLocalTime(&t, 5)) return;
    int minutos = t.tm_hour * 60 + t.tm_min;
    int dia = t.tm_wday; // 0=Domingo .. 6=Sábado

    // Procura uma janela habilitada ativa agora (janelas não cruzam meia-noite)
    int achou = -1;
    for (int i = 0; i < IonizadorConfig::MAX_JANELAS_POR_DIA; i++) {
        JanelaOperacao &j = agendaSemanal[dia][i];
        if (!j.habilitada) continue;
        int ini = j.hora_inicio * 60 + j.minuto_inicio;
        int fim = j.hora_fim * 60 + j.minuto_fim;
        if (fim <= ini) continue;
        if (minutos >= ini && minutos < fim) { achou = i; break; }
    }

    if (achou >= 0) {
        // Prioridade: o comando MANUAL prevalece enquanto ativo (override da janela
        // atual). Ao cessar, a agenda NÃO retoma esta janela: ela fica "consumida" e
        // a programação retoma na PRÓXIMA janela (com histerese de AGENDA_HISTERESE_S).
        bool agendaJaIniciou = agendaRodando && agendaDiaAtivo == dia && agendaJanelaAtiva == achou;
        bool consumida = (agendaJanelaConsumidaDia == dia && agendaJanelaConsumidaSlot == achou);
        if (!agendaJaIniciou && consumida) {
            agendaRodando = false; // janela suprimida: aguarda a próxima
        } else if (!agendaJaIniciou && estadoSistema == SystemState::OFF) {
            iniciarJanelaAgenda(dia, achou);
        } else if (!agendaJaIniciou) {
            agendaRodando = false; // sistema ocupado por comando manual: agenda aguarda
        }
    } else {
        if (agendaRodando) {
            correnteTargetPct = 0;
            if (estadoSistema != SystemState::FAULT) estadoSistema = SystemState::RAMP_DOWN;
            Serial.println("[AGENDA] Janela encerrada. Desligando ionizacao.");
        }
        agendaRodando = false;
        agendaDiaAtivo = -1;
        agendaJanelaAtiva = -1;
        // Nenhuma janela aberta: libera a marca de "consumida" (uma vez por ocorrência)
        agendaJanelaConsumidaDia = -1;
        agendaJanelaConsumidaSlot = -1;
    }
}

// Parser TOLERANTE do JSON da agenda: {"agenda":[[{hab,ini,fim,pwm} x6] x7}]
// Independente de ordem de campos, espaços extras e valores negativos.
bool parsearAgendaJSON(const char* corpo) {
    const char* p = strstr(corpo, "\"agenda\"");
    if (!p) return false;

    int dia = 0, jan = 0;
    for (int n = 0; n < 42; n++) {
        const char* ab = strchr(p, '{');
        if (!ab) return false;
        const char* fe = strchr(ab, '}');
        if (!fe) return false;

        // Copia o objeto da janela para um buffer e parseia por chave (sem depender de ordem)
        char obj[128];
        size_t len = (size_t)(fe - ab) + 1;
        if (len > sizeof(obj) - 1) len = sizeof(obj) - 1;
        memcpy(obj, ab, len);
        obj[len] = '\0';

        if (dia < 7) {
            JanelaOperacao &j = agendaSemanal[dia][jan];
            j.habilitada = (jsonBooleano(obj, "hab") == 1);

            char ini[8] = "00:00", fim[8] = "00:00";
            if (jsonTexto(obj, "ini", ini, sizeof(ini))) {
                j.hora_inicio = (uint8_t)constrain(atoi(ini), 0, 23);
                const char* c = strchr(ini, ':');
                j.minuto_inicio = (uint8_t)constrain(c ? atoi(c + 1) : 0, 0, 59);
            }
            if (jsonTexto(obj, "fim", fim, sizeof(fim))) {
                j.hora_fim = (uint8_t)constrain(atoi(fim), 0, 23);
                const char* c = strchr(fim, ':');
                j.minuto_fim = (uint8_t)constrain(c ? atoi(c + 1) : 0, 0, 59);
            }
            j.potencia_pwm = (uint8_t)constrain(jsonInteiro(obj, "pwm", 100), 0, 100);
        }
        p = fe + 1;
        if (++jan >= IonizadorConfig::MAX_JANELAS_POR_DIA) { jan = 0; dia++; }
    }
    return (dia >= 7);
}

// ============================================================================
// STROBE DE LEDs (FIRMWARE DE ENGENHARIA) — teste visual das saídas GPIO 23/4.
// Roda no fim do loop(): sobrepõe visualmente os LED por 250ms em cada fase;
// ao desativar, os gerenciadores normais restauram o estado correto sozinhos.
// ============================================================================
#if FIRMWARE_ENGENHARIA
void atualizarStrobeLeds() {
    if (!engStrobeAtivo) return;
    if (millis() - msUltimoStrobe < 250) return; // 4 Hz alternado
    msUltimoStrobe = millis();
    engStrobeFase = !engStrobeFase;
    digitalWrite(IonizadorConfig::PIN_LED_STATUS, engStrobeFase ? HIGH : LOW);
    digitalWrite(IonizadorConfig::PIN_LED_FALHA, engStrobeFase ? LOW : HIGH); // alternados
}
#endif

// ============================================================================
// ENDPOINTS REST DA API (BUFFERS ESTÁTICOS / ZERO FRAGMENTAÇÃO)
// ============================================================================

void setupServidorWeb() {
    // Coleta o cabeçalho Origin (proteção anti-CSRF nas rotas POST)
    static const char* hdrsCSRF[] = {"Origin"};
    server.collectHeaders(hdrsCSRF, 1);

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

        int nJson = snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"estado\":\"%s\",\"tensao_v\":%.2f,\"corrente_a\":%.3f,\"temperatura_c\":%.1f,"
            "\"corrente_target_pct\":%d,\"corrente_atual_pct\":%d,"
            "\"resistividade_ohm\":%.1f,\"resistividade_media_ohm\":%.1f,\"divergencia_pct\":%.1f,\"alarme_divergencia\":%s,"
            "\"falha_codigo\":\"%s\",\"falha_msg\":\"%s\",\"potencia_habilitada\":%s,"
            "\"horas_ativas\":%.2f,\"volume_litros\":%u,"
            "\"sensor_temp_hab\":%s,"
            "\"bomba_ligada\":%s,\"polaridade_direta\":%s,\"rede_historico_sta\":%s,\"watchdog_suspenso\":%s,"
            "\"i2c_falhas\":%d,\"modo_choque\":%s,\"choque_restante_s\":%u,"
            "\"bomba_hab\":%s,\"manual_ativo\":%s,"
            "\"wifi_conectado\":%s,\"wifi_ssid\":\"%s\",\"wifi_ip\":\"%s\","
            "\"rssi_dbm\":%d,\"ap_ativo\":%s,\"modo\":\"%s\",\"modo_acompanha_pct\":%u,"
            "\"volume_definido\":%s}",
            stNome,
            sensorTensaoV,
            sensorCorrenteA,
            sensorTemperaturaC,
            correnteTargetPct,
            correnteAtualPct,
            resistividadeOhm,
            resistividadeMediaOhm,
            divergenciaResistividadePct,
            alarmeResistividadeDivergente ? "true" : "false",
            codigoFalhaAtiva ? codigoFalhaAtiva : "",
            mensagemFalhaAtiva ? mensagemFalhaAtiva : "",
            saidaPotenciaHabilitada ? "true" : "false",
            horasAtivasIonizacao,
            (unsigned)volumePiscinaLitros,
            sensorTempHabilitado ? "true" : "false",
            bombaLigada ? "true" : "false",
            polaridadeDireta ? "true" : "false",
            jaConectouRoteadorAlgumaVez ? "true" : "false",
            watchdogSuspensoPorTempo ? "true" : "false",
            falhasConsecutivasI2C,
            modoLimpezaAtivo ? "true" : "false",
            (unsigned)restanteChoqueS,
            configPerifericos.bomba_aux_ativa ? "true" : "false",
            modoManualAtivo ? "true" : "false",
            (WiFi.status() == WL_CONNECTED) ? "true" : "false",
            WiFi.SSID().c_str(),
            WiFi.localIP().toString().c_str(),
            (WiFi.status() == WL_CONNECTED) ? (int)WiFi.RSSI() : 0,
            apLigado ? "true" : "false",
            nomeModoUsuario(modoUsuario),
            (unsigned)modoAcompanhaCorrentePct,
            volumeDefinido ? "true" : "false"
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
                    configPerifericos.sensor_temp_ativo = false;
                    prefs.putBool("per_temp", false);
                }
            } else if (tp == 1) { configPerifericos.sensor_temp_ativo = true; prefs.putBool("per_temp", true); }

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

    // 5. Botão Dedicado para Salvar Volume da Piscina com Persistência Imediata na NVS
    server.on("/api/volume", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            const char* corpo = corpoStr.c_str();
            long novoVol = jsonInteiro(corpo, "volume_litros", -1);
            if (novoVol >= 1000 && novoVol <= 1000000) {
                volumePiscinaLitros = (uint32_t)novoVol;
                volumeDefinido = true;
                prefs.putUInt("vol_piscina", volumePiscinaLitros);
                prefs.putBool("vol_set", true);
                Serial.printf("[NVS] Volume da piscina salvo com sucesso: %u litros.\n", (unsigned)volumePiscinaLitros);
            }
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"volume_litros\":%u}", (unsigned)volumePiscinaLitros);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 6. Controle da LIMPEZA DE ELETRODOS (substitui o antigo Modo Choque):
    //    corrente regulada pelo PID em LIMPEZA_INOM_A, polaridade 1:2:1.
    //    Compatibilidade: "duracao_horas"/"duracao_h" legados são tratados como
    //    MINUTOS (1-30) — clientes antigos continuam funcionando.
    server.on("/api/choque", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            const char* corpo = corpoStr.c_str();
            bool ativar = (jsonBooleano(corpo, "ativo") == 1);
            if (ativar) {
                long durMin = jsonInteiro(corpo, "duracao_min", -1);
                if (durMin < 0) {
                    durMin = jsonInteiro(corpo, "duracao_horas",
                           jsonInteiro(corpo, "duracao_h", IonizadorConfig::LIMPEZA_DURACAO_PADRAO_MIN));
                }
                durMin = constrain(durMin, (long)IonizadorConfig::LIMPEZA_DURACAO_MIN_MIN,
                                   (long)IonizadorConfig::LIMPEZA_DURACAO_MAX_MIN);
                limpezaDuracaoMin = (uint8_t)durMin;
                prefs.putUChar("lim_min", limpezaDuracaoMin);
                char origemStr[16];
                ModoOperacao orig = (jsonTexto(corpo, "origem", origemStr, sizeof(origemStr)) && strcmp(origemStr, "semanal") == 0)
                                    ? ModoOperacao::SEMANAL : ModoOperacao::MANUAL;
                iniciarLimpeza(orig);
            } else {
                cancelarLimpeza(true);
            }
        }
        bool limpezaEmCurso = (modoLimpezaAtivo || limpezaSessaoAtiva);
        uint32_t restanteS = 0;
        if (modoLimpezaAtivo) {
            unsigned long decorridoS = (millis() - msInicioLimpeza) / 1000UL;
            unsigned long totalS = (unsigned long)limpezaDuracaoMin * 60UL;
            restanteS = (totalS > decorridoS) ? (totalS - decorridoS) : 0;
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"choque_ativo\":%s,\"limpeza_ativa\":%s,\"duracao_min\":%u,\"tempo_restante_s\":%u}",
            limpezaEmCurso ? "true" : "false", limpezaEmCurso ? "true" : "false",
            (unsigned)limpezaDuracaoMin, (unsigned)restanteS);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 7. Periféricos COMUNS aos modos Manual e Semanal (aba Configuração)
    server.on("/api/perifericos", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            const char* corpo = corpoStr.c_str();
            int tp = jsonBooleano(corpo, "temp");       if (tp >= 0) configPerifericos.sensor_temp_ativo = (tp == 1);
            int bm = jsonBooleano(corpo, "bomba");      if (bm >= 0) configPerifericos.bomba_aux_ativa = (bm == 1);

            prefs.putBool("per_temp", configPerifericos.sensor_temp_ativo);
            prefs.putBool("per_bomba", configPerifericos.bomba_aux_ativa);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"temp\":%s,\"bomba\":%s}",
            configPerifericos.sensor_temp_ativo ? "true" : "false",
            configPerifericos.bomba_aux_ativa ? "true" : "false");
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
#if FIRMWARE_ENGENHARIA
    server.on("/api/i2c/reset", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        recoverI2CBus();
        falhasConsecutivasI2C = 0;
        server.send(200, "application/json", "{\"status\":\"ok\",\"mensagem\":\"Barramento I2C reinicializado via firmware com 9 pulsos em SCL\"}");
    });
#endif

    // 11. Ajuste de Corrente Manual com Rampa
    server.on("/api/manual/pwm", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        // Não permite sair do estado de FAULT por este caminho: exige /api/reset
        if (estadoSistema == SystemState::FAULT) {
            server.send(409, "application/json",
                        "{\"status\":\"erro\",\"mensagem\":\"Falha ativa: use /api/reset\"}");
            return;
        }
        // Limpeza em curso: manual indisponível (modos mutuamente exclusivos)
        if (modoLimpezaAtivo) {
            server.send(409, "application/json",
                        "{\"status\":\"erro\",\"mensagem\":\"Limpeza de eletrodos em andamento: aguarde o término para usar o manual\"}");
            return;
        }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            const char* corpo = corpoStr.c_str();
            long pwmLido = jsonInteiro(corpo, "pwm", -1);
            if (pwmLido >= 0) {
                int novoPwm = (int)pwmLido;
                if (novoPwm >= 0 && novoPwm <= 100) {
                    // Guarda a preferência manual do usuário (fonte de verdade)
                    potenciaManualPct = novoPwm;
                    // Comando manual assume o controle: a agenda deixa de comandar a
                    // run atual e marca a janela aberta como "consumida" (retomada só
                    // na próxima janela).
                    modoAtivo = ModoOperacao::MANUAL;
                    agendaRodando = false;
                    correnteTargetPct = novoPwm;
                    if (novoPwm > 0) {
                        modoManualAtivo = true;
                        registrarJanelaConsumidaAgora();
                        solicitarInicioIonizacao(obterPerifericosAtivos().bomba_aux_ativa);
                    } else {
                        modoManualAtivo = false;
                        registrarHistereseManual();
                        estadoSistema = SystemState::RAMP_DOWN;
                    }
                }
            }
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"pwm_alvo\":%d,\"pwm_manual\":%d,\"manual_ativo\":%s}",
                 correnteTargetPct, potenciaManualPct, modoManualAtivo ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 11b. Seleção do Modo de Operação do Usuário (Acompanha a Bomba / Agendado / Manual)
    server.on("/api/modo", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (estadoSistema == SystemState::FAULT) {
            server.send(409, "application/json",
                        "{\"status\":\"erro\",\"mensagem\":\"Falha ativa: use /api/reset\"}");
            return;
        }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            char m[24];
            if (jsonTexto(corpoStr.c_str(), "modo", m, sizeof(m))) {
                if (strcmp(m, "ACOMPANHA_BOMBA") == 0) modoUsuario = ModoUsuario::ACOMPANHA_BOMBA;
                else if (strcmp(m, "AGENDADO") == 0) modoUsuario = ModoUsuario::AGENDADO;
                else if (strcmp(m, "MANUAL") == 0) modoUsuario = ModoUsuario::MANUAL;
                prefs.putUChar("modo_user", (uint8_t)modoUsuario);
                aplicarModoUsuario(false);
                Serial.printf("[MODO] Usuario selecionou: %s.\n", nomeModoUsuario(modoUsuario));
            }
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"modo\":\"%s\"}",
                 nomeModoUsuario(modoUsuario));
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 12. Inversão de Polaridade e intervalo automático (rota de ENGENHARIA)
#if FIRMWARE_ENGENHARIA
    server.on("/api/manual/polaridade", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        emDeadTimeInversao = true;
        msInicioDeadTime = millis();
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"inversao_iniciada\":true,\"polaridade_direta\":%s}", (!polaridadeDireta) ? "true" : "false");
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
#endif

    // 13. Toggle Bomba Auxiliar (Controle Seguro com Lógica Active-Low)
    server.on("/api/manual/bomba", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        bombaLigada = !bombaLigada;
        digitalWrite(IonizadorConfig::PIN_RELE_BOMBA, bombaLigada ? IonizadorConfig::RELE_BOMBA_NIVEL_LIGADO : IonizadorConfig::RELE_BOMBA_NIVEL_DESLIGADO);
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"bomba_ligada\":%s}", bombaLigada ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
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

    // 16. Programação Semanal: GET devolve a agenda salva; POST valida e persiste na NVS
    server.on("/api/semanal", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "application/json", "");
        server.sendContent("{\"agenda\":[");
        char bufJanela[160];
        for (int d = 0; d < 7; d++) {
            if (d) server.sendContent(",");
            server.sendContent("[");
            for (int i = 0; i < IonizadorConfig::MAX_JANELAS_POR_DIA; i++) {
                JanelaOperacao &j = agendaSemanal[d][i];
                if (i) server.sendContent(",");
                snprintf(bufJanela, sizeof(bufJanela),
                    "{\"hab\":%s,\"ini\":\"%02u:%02u\",\"fim\":\"%02u:%02u\",\"pwm\":%u}",
                    j.habilitada ? "true" : "false", j.hora_inicio, j.minuto_inicio, j.hora_fim, j.minuto_fim,
                    j.potencia_pwm);
                server.sendContent(bufJanela);
            }
            server.sendContent("]");
        }
        server.sendContent("]}");
    });

    server.on("/api/semanal", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (!server.hasArg("plain")) {
            server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Corpo da requisicao vazio\"}");
            return;
        }

        String corpoStr = server.arg("plain");
        const char* corpo = corpoStr.c_str();
        if (parsearAgendaJSON(corpo)) {
            prefs.putBytes("agenda", agendaSemanal, sizeof(agendaSemanal));
            server.send(200, "application/json", "{\"status\":\"ok\",\"mensagem\":\"Programacao salva na NVS\"}");
        } else {
            server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"JSON da agenda invalido\"}");
        }
    });

    // 17. Comissionamento de Bancada: Habilitar Potência Física (rota de ENGENHARIA)
#if FIRMWARE_ENGENHARIA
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
                saidaPotenciaHabilitada = true;
                registrarEventoAuditoria("POTENCIA_HAB", "Potencia fisica LIBERADA via rota de engenharia");
            } else if (hab == 0) {
                saidaPotenciaHabilitada = false;
                aplicarSaidaPotencia(0);
                registrarEventoAuditoria("POTENCIA_HAB", "Potencia fisica BLOQUEADA via rota de engenharia");
            }
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"potencia_habilitada\":%s}", saidaPotenciaHabilitada ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });
#endif

    // 18. Reset Manual de Falha
    server.on("/api/reset", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        aplicarResetFalha();
        server.send(200, "application/json", "{\"status\":\"reset_processado\"}");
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
#if FIRMWARE_ENGENHARIA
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
#endif

#if FIRMWARE_ENGENHARIA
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
            if (ligar == 1) ligarBombaAux();
            else if (ligar == 0) desligarBombaAux();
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
            if (ativar == 1) {
                engStrobeAtivo = true;
                engStrobeFase = true;
                msUltimoStrobe = millis();
            } else if (ativar == 0) {
                engStrobeAtivo = false;
                // Restaura estado base; os gerenciadores do loop corrigem em seguida
                digitalWrite(IonizadorConfig::PIN_LED_STATUS, LOW);
                digitalWrite(IonizadorConfig::PIN_LED_FALHA, (estadoSistema == SystemState::FAULT) ? HIGH : LOW);
            }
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
        // Corte seguro de saídas antes de reiniciar (mesmo padrão do watchdog)
        correnteTargetPct = 0;
        correnteAtualPct = 0;
        aplicarSaidaPotencia(0);
        desligarBombaAux();
        engStrobeAtivo = false;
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
                    correnteTargetPct = (uint8_t)constrain(pctSp, 0, 100);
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
            if (jsonBooleano(corpo, "iniciar") == 1) {
                iniciarLimpeza(ModoOperacao::MANUAL); // recusa internamente se já em andamento
            }
            if (jsonBooleano(corpo, "cancelar") == 1) {
                cancelarLimpeza(true);
            }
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

    // 27b. Modo "Acompanha a Bomba": corrente alvo (ajustável na Engenharia)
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
                modoAcompanhaCorrentePct = (uint8_t)constrain(v, 0L, 100L);
                prefs.putUChar("modo_ac_pct", modoAcompanhaCorrentePct);
                // Se o modo ativo é Acompanha a Bomba, aplica o novo alvo em regime
                if (modoUsuario == ModoUsuario::ACOMPANHA_BOMBA &&
                    (estadoSistema == SystemState::RUNNING || estadoSistema == SystemState::RAMP_UP)) {
                    correnteTargetPct = modoAcompanhaCorrentePct;
                }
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
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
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

// ============================================================================
// SETUP & LOOP PRINCIPAL (ZERO DELAY)
// ============================================================================

// Reset de fábrica: se o botão estiver pressionado no boot pelo tempo definido,
// apaga toda a NVS (Wi-Fi, senhas, agenda, volume) e reinicia com os padrões.
void verificarResetFabrica() {
    pinMode(IonizadorConfig::PIN_RESET_FABRICA, INPUT_PULLUP);
    if (digitalRead(IonizadorConfig::PIN_RESET_FABRICA) != LOW) return; // não pressionado

    Serial.printf("[RESET] Botao de fabrica pressionado. Mantenha por %us...\n",
                  (unsigned)(IonizadorConfig::RESET_FABRICA_HOLD_MS / 1000));
    unsigned long inicio = millis();
    while (millis() - inicio < IonizadorConfig::RESET_FABRICA_HOLD_MS) {
        digitalWrite(IonizadorConfig::PIN_LED_FALHA, !digitalRead(IonizadorConfig::PIN_LED_FALHA));
        delay(120);
        if (digitalRead(IonizadorConfig::PIN_RESET_FABRICA) != LOW) {
            digitalWrite(IonizadorConfig::PIN_LED_FALHA, LOW);
            Serial.println("[RESET] Cancelado (botao solto).");
            return;
        }
    }
    Serial.println("[RESET] RESET DE FABRICA: apagando NVS...");
    digitalWrite(IonizadorConfig::PIN_LED_FALHA, HIGH);
    prefs.clear();
    delay(400);
    ESP.restart();
}

void setup() {
    Serial.begin(IonizadorConfig::SERIAL_BAUD);

    inicializarHardware();
    inicializarLEDC();
    inicializarINA226();

    // Leitura das configurações salvas na NVS
    prefs.begin("ionizador", false);

    // Reset de fábrica por botão (segurar no boot) — apaga a NVS e reinicia
    verificarResetFabrica();
    horasAtivasIonizacao = prefs.getFloat("hr_ativas", 0.0f);
    resistividadeMediaOhm = prefs.getFloat("r_med", 24.0f);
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
    if ((uint8_t)modoUsuario > (uint8_t)ModoUsuario::MANUAL)
        modoUsuario = ModoUsuario::ACOMPANHA_BOMBA;
    modoAcompanhaCorrentePct = prefs.getUChar("modo_ac_pct", IonizadorConfig::MODO_ACOMPANHA_CORRENTE_PCT_PADRAO);
    if (modoAcompanhaCorrentePct > 100) modoAcompanhaCorrentePct = 100;
    limpezaIntervaloHoras = prefs.getFloat("lim_int_h", IonizadorConfig::LIMPEZA_INTERVALO_HORAS_PADRAO);
    limpezaIntervaloHoras = constrain(limpezaIntervaloHoras,
        IonizadorConfig::LIMPEZA_INTERVALO_HORAS_MIN, IonizadorConfig::LIMPEZA_INTERVALO_HORAS_MAX);
    horasDesdeLimpeza = prefs.getFloat("lim_h_acum", 0.0f);

    // Dosagem de Cobre: modelo + histórico de medições (NVS)
    massaCuAcumuladaG = prefs.getFloat("cu_massa", 0.0f);
    cuCargaDesdeMedidaAh = prefs.getFloat("cu_carga", 0.0f);
    cuEficiencia = prefs.getFloat("cu_ef", IonizadorConfig::CU_EFICIENCIA_PADRAO);
    cuEficiencia = constrain(cuEficiencia, IonizadorConfig::CU_EFICIENCIA_MIN, IonizadorConfig::CU_EFICIENCIA_MAX);
    cuDecaimentoPctDia = prefs.getFloat("cu_dec", IonizadorConfig::CU_DECAY_PADRAO_PCT_DIA);
    cuDecaimentoPctDia = constrain(cuDecaimentoPctDia, IonizadorConfig::CU_DECAY_MIN_PCT, IonizadorConfig::CU_DECAY_MAX_PCT);
    ppmUltimaMedida = prefs.getFloat("cu_med_ppm", -1.0f);
    cuMedidaEpoch = prefs.getUInt("cu_med_ep", 0);
    cuMedidaUptime = prefs.getUInt("cu_med_up", 0);
    if (prefs.getBytesLength("cu_hist") == sizeof(historicoCobre)) {
        prefs.getBytes("cu_hist", historicoCobre, sizeof(historicoCobre));
    }

    // Relógio: aplica o fuso e restaura a última hora conhecida (fallback offline)
    setenv("TZ", IonizadorConfig::TZ_LOCAL, 1);
    tzset();
    uint32_t epochSalvo = prefs.getULong("epoch", 0);
    if (epochSalvo > 1700000000UL) {
        struct timeval tv;
        tv.tv_sec = (time_t)epochSalvo;
        tv.tv_usec = 0;
        settimeofday(&tv, nullptr);
        Serial.printf("[HORARIO] Relogio interno restaurado da NVS (epoch=%u).\n", (unsigned)epochSalvo);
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
    WiFi.softAP(IonizadorConfig::AP_SSID_DEFAULT, apSenha);
    apLigado = true;

    if (MDNS.begin(IonizadorConfig::MDNS_HOSTNAME)) {
        Serial.println("[MDNS] Respondedor mDNS ativo: http://ionizador.local");
    }

    setupServidorWeb();

#if WATCHDOG_HARDWARE_ENABLED
  #if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    esp_task_wdt_config_t wdtConfig = { .timeout_ms = IonizadorConfig::WATCHDOG_HW_TIMEOUT_S * 1000UL, .idle_core_mask = 0, .trigger_panic = true };
    esp_task_wdt_init(&wdtConfig);
  #else
    esp_task_wdt_init(IonizadorConfig::WATCHDOG_HW_TIMEOUT_S, true);
  #endif
    esp_task_wdt_add(NULL);
    Serial.println("[WDT] Task Watchdog de hardware habilitado.");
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
    Serial.println("Strapping Pins: GPIO 2, 0, 12, 15 mantidos livres");
    Serial.println("Resistividade: R = V / I com alarme de desvio >50%");
    Serial.printf("Watchdog Wi-Fi: %s (Reseta 15m a 48h, cessa >48h)\n",
                  jaConectouRoteadorAlgumaVez ? "ARMADO (STA anterior detectado)" : "DESARMADO (Modo AP puro)");
    Serial.println("==================================================");
}

void loop() {
    // 1. Servidor Web HTTP
    server.handleClient();

    // 2. Leitura dos Sensores Digitais e Analógicos
    atualizarLeiturasSensores();

    // 3. Acúmulo do tempo de ionização e Rampa Suave de Corrente / Inversão da Ponte H
    atualizarTempoIonizacao();
    atualizarRampaCorrente();

    // 4. Verificação Não-Bloqueante de Proteções Elétricas e Térmicas
    verificarProtecoes();

    // 5. Gerencia a sessão de Limpeza de Eletrodos (1:2:1) e disparos pendentes
    atualizarLimpeza();

    // 5b. Limpeza periódica do modo "Acompanha a Bomba" (a cada N horas ionizadas)
    verificarLimpezaPeriodica();

    // 6. Acúmulo do Horímetro de Operação Efetiva
    acumularHorimetro();

    // 7. Gerenciamento de Rede, Watchdog e Ponto de Acesso
    gerenciarConectividadeRede();
    gerenciarAP();

    // 8. Horário (NTP + relógio interno) e Agenda Semanal
    gerenciarHorario();
    atualizarAgendaSemanal();

#if FIRMWARE_ENGENHARIA
    // 9. Strobe de LEDs de bancada (por último: sobrepõe visualmente os gerenciadores)
    atualizarStrobeLeds();
#endif

    // Finalização da janela inicial de boot autônomo (5 minutos)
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

#if WATCHDOG_HARDWARE_ENABLED
    esp_task_wdt_reset(); // alimenta o watchdog de hardware
#endif
}
