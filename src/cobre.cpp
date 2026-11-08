#include "cobre.h"
#include "estado.h"

#include <time.h>
#include <sys/time.h>
#include <math.h>
#include "tempo_ntp.h"

// ============================================================================
// Dosagem de cobre — movida de src/main.cpp na Fase A4 (mecânica).
// ============================================================================

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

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

    // ------------------------------------------------------------------
    // AUTO-AJUSTE DO DECAIMENTO: compara o ppm esperado (última medição +
    // cobre dosado no intervalo, sem perdas) com o ppm medido agora. A
    // diferença, diluída pelos dias corridos, é o decaimento real da piscina.
    // EMA (α=0.3) sobre o valor anterior para filtrar erro de leitura do kit.
    // Exige >= 1 dia entre medições e massa esperada > 0.
    // ------------------------------------------------------------------
    float dias = diasDesdeMedida();
    if (ppmUltimaMedida >= 0.0f && dias >= 1.0f && volumePiscinaLitros >= 1000) {
        float massaDoseG = cuCargaDesdeMedidaAh * IonizadorConfig::CU_RELEASE_RATE_G_PER_AH * cuEficiencia;
        float ppmEsperado = ppmUltimaMedida + massaDoseG / ((float)volumePiscinaLitros / 1000.0f);
        if (ppmEsperado > 0.05f) {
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
    // Persistência imediata (medições são raras; o desgaste da NVS é desprezível)
    prefs.putBytes("cu_hist", historicoCobre, sizeof(historicoCobre));
    prefs.putFloat("cu_med_ppm", ppmUltimaMedida);
    prefs.putUInt("cu_med_ep", cuMedidaEpoch);
    prefs.putUInt("cu_med_up", cuMedidaUptime);
    prefs.putFloat("cu_carga", cuCargaDesdeMedidaAh);
    Serial.printf("[CU] Medição registrada: %.2f ppm (modelo estimava %.2f).\n", ppmMedido, r.ppm_estimado);
}

// ============================================================================
// CALCULADORA DE ELETRODOS — função pura: só matemática, sem estado global.
// Bitolas comerciais (mm): 6.35 (1/8"), 9.5 (3/8"), 12.7 (1/2"), 15.875 (5/8"),
// 19.1 (3/4"), 25.4 (1"). Ver docs/HARDWARE_PROTOTIPO.md seção 12.
// ============================================================================
EletrodoDimensionamento calcularDimensionamentoEletrodo(
    float diamMm, float compMm, uint8_t pares, uint32_t volumeL,
    float decayPctDia, float ppmAlvo, float horasBombaDia, float ppmAtual) {

    EletrodoDimensionamento r = {};
    float dCm = diamMm / 10.0f;      // diâmetro em cm
    float lCm = compMm / 10.0f;      // comprimento em cm

    r.entrada_ok = (diamMm > 2.0f && diamMm <= 60.0f &&
                    compMm >= 50.0f && compMm <= 600.0f &&
                    pares >= 1 && pares <= 8);
    if (!r.entrada_ok) return r;

    // Área da barra: lateral + 2 pontas
    r.area_barra_cm2 = (float)M_PI * dCm * lCm + 2.0f * (float)M_PI * (dCm / 2.0f) * (dCm / 2.0f);
    r.massa_barra_g  = (float)M_PI * (dCm / 2.0f) * (dCm / 2.0f) * lCm * IonizadorConfig::ELETRODO_RHO_CU_G_CM3;
    r.area_anodo_cm2 = r.area_barra_cm2 * pares;
    // Massa útil: todas as barras (2 por par) × fração utilizável (desgaste
    // radial até ~70% do raio + entalhe na linha d'água). Com a inversão de
    // polaridade as 2 barras de cada par desgastam igualmente.
    r.massa_util_g   = 2.0f * pares * r.massa_barra_g * IonizadorConfig::ELETRODO_MASSA_UTIL_FRAC;

    // Corrente na densidade alvo (faixa ideal de dissolução uniforme)
    r.corrente_recomendada_a = eletrodoJAlvoMaCm2 * r.area_anodo_cm2 / 1000.0f;
    if (r.corrente_recomendada_a < IonizadorConfig::ELETRODO_I_MIN_A) r.corrente_recomendada_a = IonizadorConfig::ELETRODO_I_MIN_A;
    if (r.corrente_recomendada_a > IonizadorConfig::ELETRODO_I_MAX_A) r.corrente_recomendada_a = IonizadorConfig::ELETRODO_I_MAX_A;
    r.j_recomendado_ma_cm2 = r.corrente_recomendada_a * 1000.0f / r.area_anodo_cm2;
    r.j_atual_ma_cm2 = (pidINominalA > 0.01f) ? pidINominalA * 1000.0f / r.area_anodo_cm2 : 0.0f;
    r.pwm_recomendado_pct = (pidINominalA > 0.01f)
                            ? constrain(r.corrente_recomendada_a / pidINominalA * 100.0f, 1.0f, 100.0f)
                            : 0.0f;
    r.ppm_atual = (ppmAtual > 0.0f) ? ppmAtual : 0.0f;
    float massaInicialG = (ppmAlvo > r.ppm_atual)
        ? (ppmAlvo - r.ppm_atual) * ((float)volumeL / 1000.0f)
        : 0.0f;
    float producaoInicialGh = r.corrente_recomendada_a *
        IonizadorConfig::CU_RELEASE_RATE_G_PER_AH * cuEficiencia;
    r.horas_fase_inicial = (producaoInicialGh > 0.01f)
        ? massaInicialG / producaoInicialGh
        : 0.0f;

    // Demanda de manutenção vs capacidade de dosagem diária
    float ppmDia = decayPctDia / 100.0f * ppmAlvo;
    r.demanda_g_dia    = ppmDia * ((float)volumeL / 1000.0f);
    r.capacidade_g_dia = r.corrente_recomendada_a * horasBombaDia *
                         IonizadorConfig::CU_RELEASE_RATE_G_PER_AH * cuEficiencia;
    r.demanda_ok = (r.demanda_g_dia <= 0.0f) || (r.capacidade_g_dia >= r.demanda_g_dia);

    // PONTO DE MANUTENÇÃO: corrente exata para repor a demanda diária dentro
    // das horas de bomba indicadas. O J resultante fica <= 8 mA/cm² (quimicamente
    // ainda mais suave). Limitada à corrente máxima do estágio de potência.
    r.corrente_demanda_a = (horasBombaDia > 0.01f)
        ? r.demanda_g_dia / (horasBombaDia * IonizadorConfig::CU_RELEASE_RATE_G_PER_AH * cuEficiencia)
        : 0.0f;
    if (r.corrente_demanda_a > IonizadorConfig::ELETRODO_I_MAX_A) r.corrente_demanda_a = IonizadorConfig::ELETRODO_I_MAX_A;
    r.j_demanda_ma_cm2 = r.corrente_demanda_a * 1000.0f / r.area_anodo_cm2;
    r.pwm_demanda_pct = (pidINominalA > 0.01f)
        ? constrain(r.corrente_demanda_a / pidINominalA * 100.0f, 0.0f, 100.0f)
        : 0.0f;

    // Horas de bomba necessárias para atender a demanda na corrente recomendada
    float capPorHora = r.corrente_recomendada_a * IonizadorConfig::CU_RELEASE_RATE_G_PER_AH * cuEficiencia;
    r.horas_necessarias = (capPorHora > 0.01f) ? r.demanda_g_dia / capPorHora : 0.0f;

    // Vida útil do conjunto na demanda real (o que a piscina consome), não na
    // capacidade teórica: o sistema dosa pela demanda (decay × residual).
    float consumoDiaG = (r.demanda_ok) ? r.demanda_g_dia : r.capacidade_g_dia;
    r.vida_dias  = (consumoDiaG > 0.01f) ? r.massa_util_g / consumoDiaG : 0.0f;
    r.vida_meses = r.vida_dias / 30.44f;
    return r;
}
