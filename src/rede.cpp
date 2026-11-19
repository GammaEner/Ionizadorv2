#include "rede.h"
#include "estado.h"

#include <WiFi.h>
#include "hw_potencia.h"

// ============================================================================
// Conectividade e AP — movidos de src/main.cpp na Fase A4 (mecânica).
// ============================================================================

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
        correnteRampaPct = 0;
        correnteAtualPct = 0;
        aplicarSaidaPotencia(0);
        desligarXL4015();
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
        const bool apIniciado = WiFi.softAP(IonizadorConfig::AP_SSID_DEFAULT, apSenha);
        apLigado = apIniciado;
        Serial.printf(
            "[WIFI] STA desconectado — AP solicitado='%s' iniciado=%s SSID_atual='%s'.\n",
            IonizadorConfig::AP_SSID_DEFAULT, apIniciado ? "sim" : "nao",
            WiFi.softAPSSID().c_str());
    } else if (staOk && apLigado && (millis() - msStaConectadoDesde >= 20000UL)) {
        const bool modoStaAtivado = WiFi.mode(WIFI_STA);
        const bool apAindaAtivo = (WiFi.getMode() & WIFI_MODE_AP) != 0;
        apLigado = apAindaAtivo;
        Serial.printf(
            "[WIFI] STA conectado estavel — AP %s; modo=%u ap_ativo=%s.\n",
            (!apAindaAtivo && modoStaAtivado) ? "desligado" : "ERRO ao desligar",
            (unsigned)WiFi.getMode(), apAindaAtivo ? "sim" : "nao");
    }
}
