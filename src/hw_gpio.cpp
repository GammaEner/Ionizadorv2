#include "hw_gpio.h"
#include "estado.h"

// ============================================================================
// Inicialização de GPIO — movida de src/main.cpp na Fase A2 (mecânica).
// ============================================================================

void inicializarHardware() {
    // 1. Relé da Bomba (Active-Low): define estado DESLIGADO antes de habilitar como saída
    // para eliminar qualquer repique ou acionamento transitório no boot
    digitalWrite(IonizadorConfig::PIN_RELE_BOMBA, IonizadorConfig::RELE_BOMBA_NIVEL_DESLIGADO);
    pinMode(IonizadorConfig::PIN_RELE_BOMBA, OUTPUT);

    // 2. Sinalização Visual (LEDs)
    // GPIO 23: LED Status Verde (Livre de strapping pins)
    digitalWrite(IonizadorConfig::PIN_LED_STATUS, LOW);
    pinMode(IonizadorConfig::PIN_LED_STATUS, OUTPUT);

    // GPIO 4: LED Alarme Vermelho
    digitalWrite(IonizadorConfig::PIN_LED_FALHA, LOW);
    pinMode(IonizadorConfig::PIN_LED_FALHA, OUTPUT);

    // 3. Entrada de Sensor (temperatura — OPCIONAL via aba Configuração)
    pinMode(IonizadorConfig::PIN_SENSOR_TEMP, INPUT);
    // 4. Conversor analogico explicito: resolucao 12 bits + atencao de 11 dB
    // (faixa util ~0-3,1 V) - configuracao deterministica para a conversao
    // ratiometrica do NTC (nao depender do default do core)
    analogReadResolution(12);
    analogSetPinAttenuation(IonizadorConfig::PIN_SENSOR_TEMP, ADC_11db);
}
