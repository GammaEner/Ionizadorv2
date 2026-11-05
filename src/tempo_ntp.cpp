#include "tempo_ntp.h"
#include "estado.h"
#include "cobre.h"

#include <time.h>
#include <sys/time.h>
#include <WiFi.h>

// ============================================================================
// Tempo/NTP — movido de src/main.cpp na Fase A4 (mecânica).
// ============================================================================

bool horaValida() {
    return (time(nullptr) > 1700000000); // > ~nov/2023
}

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
