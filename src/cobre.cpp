#include "cobre.h"
#include "estado.h"

#include <time.h>
#include <sys/time.h>
#include <math.h>
#include "tempo_ntp.h"

// ============================================================================
// Dosagem de cobre — Lei de Faraday, decaimento diário, duas fases.
// Auditoria completa conforme especificação v1.2 (revisão calculadora).
// ============================================================================

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

static float taxaEfetiva_g_Ah() {
    return IonizadorConfig::CU_RELEASE_RATE_G_PER_AH * cuEficiencia;
}

static float areaBarraCm2(float diamMm, float compMm) {
    float dCm = diamMm / 10.0f;
    float lCm = compMm / 10.0f;
    float lateral = (float)M_PI * dCm * lCm;
    float pontas  = 2.0f * (float)M_PI * (dCm / 2.0f) * (dCm / 2.0f);
    return lateral + pontas;
}

static float densidadeCorrente_mA_cm2(float correnteA, float areaCm2) {
    return (areaCm2 > 0.001f) ? correnteA * 1000.0f / areaCm2 : 0.0f;
}

// ============================================================================
// FASE 1 — DOSAGEM INICIAL
//   Massa necessária (Δppm × L/1000).
//   Tempo na corrente máxima configurada (pidINominalA, 100% PWM).
//   Margem configurável 10–15% aplicada uma única vez.
//   Sem decaimento diário. Verifica J e sinaliza J_EXCEDIDO (não limita).
// ============================================================================
PpmCalculoResultado calcularDosagemPpm(float ppmAtual, float ppmAlvo, bool faseInicial) {
    PpmCalculoResultado res = {};

    res.status = (uint8_t)DOSAGEM_ENTRADA_INVALIDA;
    res.ppm_atual = (ppmAtual >= 0.0f && ppmAtual <= 5.0f) ? ppmAtual : -1.0f;
    res.ppm_alvo = (ppmAlvo >= IonizadorConfig::PPM_MIN_TARGET && ppmAlvo <= IonizadorConfig::PPM_MAX_TARGET)
                   ? ppmAlvo : IonizadorConfig::PPM_DEFAULT_TARGET;
    res.fase_inicial = faseInicial;

    if (volumePiscinaLitros < 100) return res;
    if (res.ppm_atual < 0.0f) return res;
    if (pidINominalA <= 0.01f) return res;
    if (cuEficiencia <= 0.0f || cuEficiencia > 1.0f) return res;
    res.status = (uint8_t)DOSAGEM_OK;

    float deltaPpm = (res.ppm_alvo > res.ppm_atual) ? (res.ppm_alvo - res.ppm_atual) : 0.0f;
    res.massa_cu_g = deltaPpm * (float)volumePiscinaLitros / 1000.0f;

    if (faseInicial) {
        if (res.massa_cu_g <= 0.001f) {
            res.corrente_maxima_a = pidINominalA;
            res.pwm_considerado_pct = 0.0f;
            res.horas_teoricas = 0.0f;
            res.margem_pct = 0.0f;
            res.horas_estimadas = 0.0f;
            res.horas_recomendadas = 0.0f;
            res.eficiencia_adotada = cuEficiencia;
            res.j_max_ma_cm2 = 0.0f;
            res.j_limite_ma_cm2 = eletrodoJMaxMaCm2;
            res.j_ok = true;
            return res;
        }

        res.corrente_maxima_a = pidINominalA;
        res.pwm_considerado_pct = 100.0f;
        res.eficiencia_adotada = cuEficiencia;

        float taxa = taxaEfetiva_g_Ah();
        if (taxa <= 0.0f) { res.status = (uint8_t)DOSAGEM_ENTRADA_INVALIDA; return res; }

        res.horas_teoricas = res.massa_cu_g / (res.corrente_maxima_a * taxa);

        res.margem_pct = IonizadorConfig::CU_MARGEM_FASE_INICIAL_PADRAO_PCT;
        if (res.margem_pct < IonizadorConfig::CU_MARGEM_FASE_INICIAL_MIN_PCT)
            res.margem_pct = IonizadorConfig::CU_MARGEM_FASE_INICIAL_MIN_PCT;
        if (res.margem_pct > IonizadorConfig::CU_MARGEM_FASE_INICIAL_MAX_PCT)
            res.margem_pct = IonizadorConfig::CU_MARGEM_FASE_INICIAL_MAX_PCT;

        res.horas_estimadas = res.horas_teoricas * (1.0f + res.margem_pct / 100.0f);
        res.horas_recomendadas = res.horas_estimadas;

        res.j_limite_ma_cm2 = eletrodoJMaxMaCm2;
        float areaAnodoCm2 = areaBarraCm2(eletrodoDiamMm, eletrodoCompMm) * (float)eletrodoPares;
        res.j_max_ma_cm2 = densidadeCorrente_mA_cm2(res.corrente_maxima_a, areaAnodoCm2);
        res.j_ok = (res.j_max_ma_cm2 <= res.j_limite_ma_cm2 + 0.001f);
        if (!res.j_ok) res.status = (uint8_t)DOSAGEM_J_EXCEDIDO;
    } else {
        res.corrente_maxima_a = pidINominalA;
        res.pwm_considerado_pct = 0.0f;
        res.horas_teoricas = 0.0f;
        res.margem_pct = 0.0f;
        res.horas_estimadas = 0.0f;
        res.horas_recomendadas = 0.0f;
        res.eficiencia_adotada = cuEficiencia;
        res.j_max_ma_cm2 = 0.0f;
        res.j_limite_ma_cm2 = eletrodoJMaxMaCm2;
        res.j_ok = true;
    }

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

// ============================================================================
// ppmCobreEstimado — modelo exponencial contínuo
//   C_novo = C_ant × e^(-k×Δt)
//            + ΔC_dose × (1 - e^(-k×Δt)) / (k×Δt)   (k×Δt > 0)
//   Limite: (1 - e^(-x))/x → 1 quando x → 0
//   k = -ln(1 - decay_pct/100)
// ============================================================================
float ppmCobreEstimado() {
    if (ppmUltimaMedida < 0.0f) return 0.0f;
    if (volumePiscinaLitros < 100) return 0.0f;
    float dias = diasDesdeMedida();
    if (dias <= 0.0f) return ppmUltimaMedida;
    float decayPct = cuDecaimentoPctDia;
    float massaDoseG = cuCargaDesdeMedidaAh * IonizadorConfig::CU_RELEASE_RATE_G_PER_AH * cuEficiencia;
    float ppmDose = massaDoseG / ((float)volumePiscinaLitros / 1000.0f);
    if (decayPct <= 0.0f) return ppmUltimaMedida + ppmDose;
    float k = -logf(1.0f - decayPct / 100.0f);
    float kDt = k * dias;
    float ppmBase = ppmUltimaMedida * expf(-kDt);
    float ppmAdd;
    if (kDt < 0.001f) {
        ppmAdd = ppmDose;
    } else {
        ppmAdd = ppmDose * (1.0f - expf(-kDt)) / kDt;
    }
    return ppmBase + ppmAdd;
}

// ============================================================================
// registrarMedicaoCobre — registra medição, recalibra decaimento
//   ppm_esperado = ppmCobreEstimado() (já corrigido exponencial).
//   Auto-ajuste do decaimento via EMA (α=0,3), exige ≥1 dia, ppm > 0,
//   com clamps entre CU_DECAY_AUTO_MIN_PCT e CU_DECAY_AUTO_MAX_PCT.
// ============================================================================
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

    float dias = diasDesdeMedida();
    if (ppmUltimaMedida >= 0.0f && dias >= 1.0f && volumePiscinaLitros >= 1000) {
        float ppmEsperado = r.ppm_estimado;
        if (ppmEsperado > 0.05f && ppmMedido > 0.0f) {
            float decayObs = (ppmEsperado - ppmMedido) / ppmEsperado / dias * 100.0f;
            if (decayObs > IonizadorConfig::CU_DECAY_AUTO_MIN_PCT &&
                decayObs < IonizadorConfig::CU_DECAY_AUTO_MAX_PCT) {
                cuDecaimentoPctDia = 0.7f * cuDecaimentoPctDia + 0.3f * decayObs;
                decayAutoMedicoes++;
                prefs.putFloat("cu_dec", cuDecaimentoPctDia);
                Serial.printf("[CU] Decaimento auto-ajustado: %.2f%%/dia (medido %.2f%%, EMA).\n",
                              cuDecaimentoPctDia, decayObs);
            }
        }
    }

    ppmUltimaMedida = ppmMedido;
    cuMedidaEpoch = r.epoch;
    cuMedidaUptime = r.uptime_s;
    cuCargaDesdeMedidaAh = 0.0f;
    prefs.putBytes("cu_hist", historicoCobre, sizeof(historicoCobre));
    prefs.putFloat("cu_med_ppm", ppmUltimaMedida);
    prefs.putUInt("cu_med_ep", cuMedidaEpoch);
    prefs.putUInt("cu_med_up", cuMedidaUptime);
    prefs.putFloat("cu_carga", cuCargaDesdeMedidaAh);
    Serial.printf("[CU] Medição registrada: %.2f ppm (modelo estimava %.2f).\n", ppmMedido, r.ppm_estimado);
}

// ============================================================================
// CALCULADORA DE ELETRODOS — função pura (sem estado global).
//   FASE 1 (inicial): corrente máxima (100% PWM), sem decaimento,
//   verificação de densidade de corrente.
//   FASE 2 (manutenção): demanda diária por decaimento, corrente necessária
//   nas horas de bomba, três condições: OK / insuficiente / J excedido /
//   abaixo da faixa mínima controlável.
// ============================================================================
EletrodoDimensionamento calcularDimensionamentoEletrodo(
    float diamMm, float compMm, uint8_t pares, uint32_t volumeL,
    float decayPctDia, float ppmAlvo, float horasBombaDia, float ppmAtual) {

    EletrodoDimensionamento r = {};
    r.status = (uint8_t)DOSAGEM_ENTRADA_INVALIDA;

    float dCm = diamMm / 10.0f;
    float lCm = compMm / 10.0f;

    r.entrada_ok = (diamMm > 2.0f && diamMm <= 60.0f &&
                    compMm >= 50.0f && compMm <= 600.0f &&
                    pares >= 1 && pares <= 8 &&
                    volumeL >= 100 && horasBombaDia > 0.0f &&
                    decayPctDia >= 0.0f && decayPctDia < 99.9f &&
                    ppmAlvo >= IonizadorConfig::PPM_MIN_TARGET &&
                    ppmAlvo <= IonizadorConfig::PPM_MAX_TARGET);
    if (!r.entrada_ok) return r;

    r.area_barra_cm2 = areaBarraCm2(diamMm, compMm);
    float volumeBarraCm3 = (float)M_PI * (dCm / 2.0f) * (dCm / 2.0f) * lCm;
    r.massa_barra_g = volumeBarraCm3 * IonizadorConfig::ELETRODO_RHO_CU_G_CM3;
    r.area_anodo_cm2 = r.area_barra_cm2 * (float)pares;
    r.massa_util_g = 2.0f * (float)pares * r.massa_barra_g * IonizadorConfig::ELETRODO_MASSA_UTIL_FRAC;

    float correnteMaxDisponivelA = (pidINominalA < protCorrenteMaxA) ? pidINominalA : protCorrenteMaxA;
    r.corrente_maxima_a = correnteMaxDisponivelA;

    r.j_atual_ma_cm2 = densidadeCorrente_mA_cm2(pidINominalA, r.area_anodo_cm2);

    r.corrente_recomendada_a = eletrodoJAlvoMaCm2 * r.area_anodo_cm2 / 1000.0f;
    if (r.corrente_recomendada_a < IonizadorConfig::ELETRODO_I_MIN_A)
        r.corrente_recomendada_a = IonizadorConfig::ELETRODO_I_MIN_A;
    if (r.corrente_recomendada_a > correnteMaxDisponivelA)
        r.corrente_recomendada_a = correnteMaxDisponivelA;
    r.j_recomendado_ma_cm2 = densidadeCorrente_mA_cm2(r.corrente_recomendada_a, r.area_anodo_cm2);
    r.pwm_recomendado_pct = (pidINominalA > 0.01f)
                            ? constrain(r.corrente_recomendada_a / pidINominalA * 100.0f, 1.0f, 100.0f)
                            : 0.0f;
    // --- FASE 1 — DOSAGEM INICIAL ---
    r.ppm_atual = (ppmAtual > 0.0f) ? ppmAtual : 0.0f;
    float massaInicialG = (ppmAlvo > r.ppm_atual)
        ? (ppmAlvo - r.ppm_atual) * ((float)volumeL / 1000.0f)
        : 0.0f;
    float taxa = IonizadorConfig::CU_RELEASE_RATE_G_PER_AH * cuEficiencia;
    if (taxa <= 0.0f) { r.entrada_ok = false; return r; }
    float producaoInicialGh = correnteMaxDisponivelA * taxa;
    r.horas_fase_inicial = (producaoInicialGh > 0.01f && massaInicialG > 0.0f)
                           ? massaInicialG / producaoInicialGh
                           : 0.0f;

    // --- FASE 2 — MANUTENÇÃO ---
    float ppmDia = decayPctDia / 100.0f * ppmAlvo;
    r.demanda_g_dia = ppmDia * ((float)volumeL / 1000.0f);
    r.capacidade_g_dia = r.corrente_recomendada_a * horasBombaDia * taxa;

    r.corrente_demanda_a = (horasBombaDia > 0.01f && r.demanda_g_dia > 0.0f)
        ? r.demanda_g_dia / (horasBombaDia * taxa)
        : 0.0f;
    r.corrente_necessaria_a = r.corrente_demanda_a;

    r.capacidade_maxima_g_dia = correnteMaxDisponivelA * horasBombaDia * taxa;

    r.j_limite_ma_cm2 = eletrodoJMaxMaCm2;
    r.j_demanda_ma_cm2 = densidadeCorrente_mA_cm2(r.corrente_demanda_a, r.area_anodo_cm2);
    r.j_ok = (r.j_demanda_ma_cm2 <= r.j_limite_ma_cm2 + 0.001f);

    bool jDentroLimite = r.j_ok;
    bool correnteDentroCapacidade = (r.corrente_demanda_a <= correnteMaxDisponivelA + 0.001f);
    float correnteMinCtrlA = IonizadorConfig::CU_CORRENTE_MIN_CONTROLAVEL_A;
    bool acimaMinCtrl = (r.corrente_demanda_a >= correnteMinCtrlA || r.corrente_demanda_a <= 0.001f);

    r.diferenca_g_dia = (r.demanda_g_dia > r.capacidade_maxima_g_dia)
                        ? (r.demanda_g_dia - r.capacidade_maxima_g_dia) : 0.0f;

    if (r.demanda_g_dia <= 0.0f) {
        r.demanda_ok = true;
        r.status = (uint8_t)DOSAGEM_OK;
        r.corrente_demanda_a = 0.0f;
        r.pwm_demanda_pct = 0.0f;
        r.pwm_necessario_pct = 0.0f;
        r.j_demanda_ma_cm2 = 0.0f;
    } else if (!correnteDentroCapacidade) {
        r.demanda_ok = false;
        r.status = (uint8_t)DOSAGEM_CAPACIDADE_INSUFICIENTE;
        r.pwm_demanda_pct = 0.0f;
        r.pwm_necessario_pct = (pidINominalA > 0.01f)
                               ? (r.corrente_demanda_a / pidINominalA * 100.0f) : 0.0f;
    } else if (!jDentroLimite) {
        r.demanda_ok = false;
        r.status = (uint8_t)DOSAGEM_J_EXCEDIDO;
        r.pwm_demanda_pct = 0.0f;
        r.pwm_necessario_pct = (pidINominalA > 0.01f)
                               ? (r.corrente_demanda_a / pidINominalA * 100.0f) : 0.0f;
    } else if (!acimaMinCtrl) {
        r.demanda_ok = false;
        r.status = (uint8_t)DOSAGEM_ABAIXO_FAIXA_MINIMA;
        r.pwm_demanda_pct = 0.0f;
        r.pwm_necessario_pct = (pidINominalA > 0.01f)
                               ? (r.corrente_demanda_a / pidINominalA * 100.0f) : 0.0f;
    } else {
        r.demanda_ok = true;
        r.status = (uint8_t)DOSAGEM_OK;
        r.pwm_demanda_pct = (pidINominalA > 0.01f)
                            ? constrain(r.corrente_demanda_a / pidINominalA * 100.0f, 0.0f, 100.0f) : 0.0f;
        r.pwm_necessario_pct = r.pwm_demanda_pct;
    }

    r.j_demanda_ma_cm2 = densidadeCorrente_mA_cm2(r.corrente_demanda_a, r.area_anodo_cm2);

    float capPorHora = r.corrente_recomendada_a * taxa;
    r.horas_necessarias = (capPorHora > 0.01f) ? r.demanda_g_dia / capPorHora : 0.0f;

    float consumoDiaG = (r.demanda_ok) ? r.demanda_g_dia : r.capacidade_maxima_g_dia;
    r.vida_dias  = (consumoDiaG > 0.01f && r.massa_util_g > 0.01f) ? r.massa_util_g / consumoDiaG : 0.0f;
    r.vida_meses = (r.vida_dias > 0.0f) ? r.vida_dias / 30.44f : 0.0f;

    return r;
}
