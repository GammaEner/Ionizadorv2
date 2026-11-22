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
    digitalWrite(IonizadorConfig::PIN_LED_STATUS, (millis() / 500) % 2);
    // Falha de STA nunca reinicia o controlador; o AP continua servindo acesso local.
    if (millis() - msUltimaTentativaReconexao >= IonizadorConfig::RECONNECT_INTERVAL_FAST_MS) {
        msUltimaTentativaReconexao = millis();
        Serial.println("[WIFI] Tentando reconexao STA em segundo plano...");
        WiFi.reconnect();
    }
}
// ============================================================================
// GESTÃO DO PONTO DE ACESSO (AP)
// Mantém o AP disponível para acesso direto, mesmo com STA conectado.
// ============================================================================
void gerenciarAP() {
    if ((WiFi.getMode() & WIFI_MODE_AP) == 0) {
        WiFi.mode(WIFI_AP_STA);
    }
    if (!apLigado || WiFi.softAPSSID().length() == 0) {
        const bool apIniciado = WiFi.softAP(IonizadorConfig::AP_SSID_DEFAULT, apSenha);
        apLigado = apIniciado;
        Serial.printf("[WIFI] AP solicitado='%s' iniciado=%s SSID_atual='%s'.\n",
            IonizadorConfig::AP_SSID_DEFAULT, apIniciado ? "sim" : "nao",
            WiFi.softAPSSID().c_str());
    }
}
