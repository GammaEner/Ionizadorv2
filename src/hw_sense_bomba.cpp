#include "hw_sense_bomba.h"
#include "estado.h"

// ============================================================================
// Estado interno do debounce (modulo de dono unico, chamado so no core 1)
// ============================================================================
static unsigned long msSenseCandidato = 0;
static bool senseEstadoCandidato = false;
static bool sensePronto = false;

void inicializarSenseBomba() {
    pinMode(IonizadorConfig::PIN_BOMBA_SENSE, INPUT_PULLUP);
    bombaSenseBruta = false;
    bombaExternaLigada = false;
    msSenseCandidato = millis();
    senseEstadoCandidato = false;
    sensePronto = false;
}

void atualizarSenseBomba() {
    // Nivel logico: com AC presente o PC817 conduz (meio ciclo) e puxa o coletor
    // a LOW; com C1 10uF o nivel permanece LOW entre os semiciclos. Sem AC:
    // o pull-up mantem HIGH.
    bool bruta = (digitalRead(IonizadorConfig::PIN_BOMBA_SENSE) == IonizadorConfig::BOMBA_SENSE_NIVEL_LIGADO);
    bombaSenseBruta = bruta;

    unsigned long agora = millis();
    if (bruta != senseEstadoCandidato) {
        senseEstadoCandidato = bruta;
        msSenseCandidato = agora;
    } else if ((agora - msSenseCandidato) >= IonizadorConfig::BOMBA_SENSE_DEBOUNCE_MS) {
        if (!bruta && !sensePronto) {
            sensePronto = true;
            Serial.printf("[BOMBA-SENSE] Entrada inativa confirmada; detector habilitado (GPIO %d).\n",
                          IonizadorConfig::PIN_BOMBA_SENSE);
        }
        if (bruta != bombaExternaLigada && (!bruta || sensePronto)) {
            bombaExternaLigada = bruta;
            Serial.printf("[BOMBA-SENSE] Bomba externa %s (GPIO %d).\n",
                          bruta ? "ENERGIZADA" : "DESENERGIZADA", IonizadorConfig::PIN_BOMBA_SENSE);
        }
    }
}
