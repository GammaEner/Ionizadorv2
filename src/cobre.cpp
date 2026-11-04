#include "cobre.h"
#include "estado.h"

#include <time.h>
#include <sys/time.h>
#include "tempo_ntp.h"

// ============================================================================
// Dosagem de cobre — movida de src/main.cpp na Fase A4 (mecânica).
// ============================================================================

// Cálculo e Dosagem de Cobre (PPM)
PpmCalculoResultado calcularDosagemPpm(float ppmAtual, float ppmAlvo, bool faseInicial) {
    PpmCalculoResultado res;
    res.ppm_atual = ppmAtual;
    res.ppm_alvo = (ppmAlvo >= IonizadorConfig::PPM_MIN_TARGET && ppmAlvo <= IonizadorConfig::PPM_MAX_TARGET)
                   ? ppmAlvo : IonizadorConfig::PPM_DEFAULT_TARGET;
    res.fase_inicial = faseInicial;

    float deltaPpm = (res.ppm_alvo > ppmAtual) ? (res.ppm_alvo - ppmAtual) : 0.0f;
    // 1 ppm = 1 mg/L = 1 g / 1000 L
    res.massa_cu_g = (deltaPpm * (float)volumePiscinaLitros) / 1000.0f;

    // Em 1.0A de corrente nominal, taxa teórica ~1.185 g/h
    float taxaGh = 1.0f * IonizadorConfig::CU_RELEASE_RATE_G_PER_AH;
    res.horas_recomendadas = (taxaGh > 0.01f && res.massa_cu_g > 0.0f) ? (res.massa_cu_g / taxaGh) : 0.0f;

    return res;
}

float diasDesdeMedida() {
    if (ppmUltimaMedida < 0.0f) return 0.0f;
    if (cuMedidaEpoch > 1700000000UL && horaValida()) {
        uint32_t agora = (uint32_t)time(nullptr);
        return (agora > cuMedidaEpoch) ? (float)(agora - cuMedidaEpoch) / 86400.0f : 0.0f;
    }
    unsigned long upAgora = millis() / 1000UL;
    return (float)((upAgora > cuMedidaUptime) ? (upAgora - cuMedidaUptime) : 0) / 86400.0f;
}

float ppmCobreEstimado() {
    if (ppmUltimaMedida < 0.0f) return 0.0f;
    float ppmBase = ppmUltimaMedida * powf(1.0f - cuDecaimentoPctDia / 100.0f, diasDesdeMedida());
    float massaG = cuCargaDesdeMedidaAh * IonizadorConfig::CU_RELEASE_RATE_G_PER_AH * cuEficiencia;
    float ppmAdd = massaG / ((float)volumePiscinaLitros / 1000.0f);
    return ppmBase + ppmAdd;
}

// Registra a medição do usuário no histórico e recalibra o modelo
void registrarMedicaoCobre(float ppmMedido) {
    RegistroCobre &r = historicoCobre[cuHistInd];
    r.epoch = horaValida() ? (uint32_t)time(nullptr) : 0;
    r.uptime_s = (uint32_t)(millis() / 1000);
    r.ppm_medido = ppmMedido;
    r.ppm_estimado = ppmCobreEstimado();
    r.massa_acum_g = massaCuAcumuladaG;
    r.corrente_a = sensorCorrenteA;
    cuHistInd = (cuHistInd + 1) % IonizadorConfig::CU_HISTORICO_MAX;
    if (cuHistTotal < IonizadorConfig::CU_HISTORICO_MAX) cuHistTotal++;
    ppmUltimaMedida = ppmMedido;
    cuMedidaEpoch = r.epoch;
    cuMedidaUptime = r.uptime_s;
    cuCargaDesdeMedidaAh = 0.0f;
    // Persistência imediata (medições são raras; o desgaste da NVS é desprezível)
    prefs.putBytes("cu_hist", historicoCobre, sizeof(historicoCobre));
    prefs.putFloat("cu_med_ppm", ppmUltimaMedida);
    prefs.putUInt("cu_med_ep", cuMedidaEpoch);
    prefs.putUInt("cu_med_up", cuMedidaUptime);
    prefs.putFloat("cu_carga", cuCargaDesdeMedidaAh);
    Serial.printf("[CU] Medição registrada: %.2f ppm (modelo estimava %.2f).\n", ppmMedido, r.ppm_estimado);
}
