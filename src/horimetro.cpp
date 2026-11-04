#include "horimetro.h"
#include "estado.h"

// ============================================================================
// Horímetro — movido de src/main.cpp na Fase A4 (mecânica).
// ============================================================================

void acumularHorimetro() {
    if (millis() - msUltimoAcumuloHorimetro < 1000) return; // 1s
    msUltimoAcumuloHorimetro = millis();

    if (estadoSistema == SystemState::RUNNING && sensorCorrenteA >= IonizadorConfig::RESISTIVIDADE_CORRENTE_MIN_A) {
        horasAtivasIonizacao += (1.0f / 3600.0f); // 1 segundo em horas
    }

    // Salva na NVS a cada 10 minutos (evita desgaste da flash)
    if (millis() - msUltimoSalvamentoNVS > 600000) {
        msUltimoSalvamentoNVS = millis();
        prefs.putFloat("hr_ativas", horasAtivasIonizacao);
        prefs.putFloat("r_med", resistividadeMediaOhm);
        prefs.putFloat("cu_massa", massaCuAcumuladaG);       // contabilidade de cobre (NVS)
        prefs.putFloat("cu_carga", cuCargaDesdeMedidaAh);
        prefs.putFloat("lim_h_acum", horasDesdeLimpeza);     // intervalo da limpeza periódica
    }
}
