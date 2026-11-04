#include "persistencia.h"
#include "estado.h"

// ============================================================================
// Persistência — movida de src/main.cpp na Fase A4 (mecânica).
// ============================================================================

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
