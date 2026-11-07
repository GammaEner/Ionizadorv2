#include "tempo_ntp.h"
#include "estado.h"
#include "cobre.h"

#include <time.h>
#include <sys/time.h>
#include <WiFi.h>
#include <esp_sntp.h>
#include <atomic>

// ============================================================================
// Tempo/NTP — movido de src/main.cpp na Fase A4 (mecânica).
// ============================================================================

namespace {
enum class OrigemHorario : uint8_t {
    DESCONHECIDA,
    RESTAURADA,
    DISPOSITIVO,
    NTP
};

OrigemHorario origemHorario = OrigemHorario::DESCONHECIDA;
uint32_t ultimaSincronizacaoEpoch = 0;
std::atomic<bool> sincronizacaoNtpPendente{false};

void notificarSincronizacaoNtp(struct timeval* tv) {
    if (tv && tv->tv_sec > 0) sincronizacaoNtpPendente.store(true);
}

bool persistirHorarioSincronizado(uint32_t epoch) {
    const bool epochSalvo = prefs.putULong("epoch", epoch) == sizeof(uint32_t);
    const bool sincronizacaoSalva =
        prefs.putULong("hora_sync", ultimaSincronizacaoEpoch) == sizeof(uint32_t);
    return epochSalvo && sincronizacaoSalva;
}

const char* nomeOrigemHorario(OrigemHorario origem) {
    switch (origem) {
        case OrigemHorario::RESTAURADA: return "restaurada";
        case OrigemHorario::DISPOSITIVO: return "dispositivo";
        case OrigemHorario::NTP: return "ntp";
        default: return "desconhecida";
    }
}
}

bool horaValida() {
    return (time(nullptr) > 1700000000); // > ~nov/2023
}

EstadoHorario obterEstadoHorario() {
    EstadoHorario estado{};
    estado.valido = horaValida();
    estado.epoch = estado.valido ? (uint32_t)time(nullptr) : 0;
    estado.ultimaSincronizacaoEpoch = ultimaSincronizacaoEpoch;
    estado.origem = estado.valido ? nomeOrigemHorario(origemHorario) : "nao_sincronizada";
    return estado;
}

void registrarHorarioRestaurado(uint32_t ultimoSync) {
    if (!horaValida()) return;
    origemHorario = OrigemHorario::RESTAURADA;
    ultimaSincronizacaoEpoch = ultimoSync;
}

bool ajustarHorario(uint32_t epoch, bool& persistido) {
    struct timeval tv;
    tv.tv_sec = (time_t)epoch;
    tv.tv_usec = 0;
    if (settimeofday(&tv, nullptr) != 0) return false;

    sincronizacaoNtpPendente.exchange(false);
    origemHorario = OrigemHorario::DISPOSITIVO;
    ultimaSincronizacaoEpoch = epoch;
    msUltimoSalvamentoHorario = millis();
    persistido = persistirHorarioSincronizado(epoch);
    if (!persistido) {
        Serial.println("[HORARIO] Relogio ajustado, mas houve falha ao persistir na NVS.");
    }
    return true;
}

void gerenciarHorario() {
    // NTP: sincroniza apenas quando há Wi-Fi. Uma vez sincronizado, o RTC interno
    // continua contando mesmo que a internet caia (operação offline).
    static bool ntpIniciado = false;
    if (!ntpIniciado && WiFi.status() == WL_CONNECTED) {
        sntp_set_time_sync_notification_cb(notificarSincronizacaoNtp);
        configTzTime(IonizadorConfig::TZ_LOCAL, "pool.ntp.org", "a.ntp.br", "time.google.com");
        ntpIniciado = true;
        Serial.println("[NTP] Sincronizacao de horario iniciada (pool.ntp.org / a.ntp.br).");
    }

    if (sincronizacaoNtpPendente.exchange(false) && horaValida()) {
        const uint32_t epochAtual = (uint32_t)time(nullptr);
        origemHorario = OrigemHorario::NTP;
        ultimaSincronizacaoEpoch = epochAtual;
        if (!persistirHorarioSincronizado(epochAtual)) {
            Serial.println("[HORARIO] NTP sincronizado, mas houve falha ao persistir na NVS.");
        } else {
            Serial.println("[HORARIO] Sincronizado por NTP.");
        }
    }

    // Persiste a hora atual na NVS para servir de base offline no próximo boot.
    if (horaValida() && (millis() - msUltimoSalvamentoHorario > IonizadorConfig::HORARIO_PERSIST_MS)) {
        msUltimoSalvamentoHorario = millis();
        if (prefs.putULong("epoch", (uint32_t)time(nullptr)) != sizeof(uint32_t)) {
            Serial.println("[HORARIO] Falha ao persistir epoch periodico na NVS.");
        }
    }
}
