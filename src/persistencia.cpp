#include "persistencia.h"
#include "estado.h"

// ============================================================================
// NVS com dono único (Nível 1). Escrita em flash trava o cache dos dois cores
// por dezenas de ms e não é reentrante entre tasks: por isso só a task de REDE
// grava. O controle apenas marca o estado como sujo.
// ============================================================================
namespace {
volatile bool nvsSujo = false;
}

void nvsMarcarSujo() {
    nvsSujo = true;
}

bool nvsFlushSeSujo() {
    if (!nvsSujo) return false;
    nvsSujo = false;
    prefs.putFloat("hr_ativas", horasAtivasIonizacao);
    prefs.putFloat("r_med", resistividadeMediaOhm);
    prefs.putFloat("cu_massa", massaCuAcumuladaG);       // contabilidade de cobre
    prefs.putFloat("cu_carga", cuCargaDesdeMedidaAh);
    prefs.putFloat("lim_h_acum", horasDesdeLimpeza);     // intervalo da limpeza periódica
    prefs.putBool("lim_pol_dir", proximoEletrodoLimpezaDireta); // eletrodo devido (balanceamento)
    prefs.putBool("res_calibrado", resistividadeCalibrado);
    prefs.putULong("res_calib_ms", msIonizacaoParaCalibracao);
    return true;
}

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
