#include "horimetro.h"
#include "estado.h"
#include "persistencia.h"

// ============================================================================
// Horímetro — movido de src/main.cpp na Fase A4 (mecânica).
// ============================================================================

void acumularHorimetro() {
    if (millis() - msUltimoAcumuloHorimetro < 1000) return; // 1s
    msUltimoAcumuloHorimetro = millis();

    if (estadoSistema == SystemState::RUNNING && sensorCorrenteA >= IonizadorConfig::RESISTIVIDADE_CORRENTE_MIN_A) {
        horasAtivasIonizacao += (1.0f / 3600.0f); // 1 segundo em horas
    }

    // A cada 10 minutos marca para gravação. A escrita em si é feita pela task de
    // rede (Nível 1): flash não roda no caminho do controle.
    if (millis() - msUltimoSalvamentoNVS > 600000) {
        msUltimoSalvamentoNVS = millis();
        nvsMarcarSujo();
    }
}
