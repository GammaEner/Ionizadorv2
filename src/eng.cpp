#include "eng.h"
#include "estado.h"

// ============================================================================
// Strobe de bancada — movido de src/main.cpp na Fase A4 (mecânica).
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
