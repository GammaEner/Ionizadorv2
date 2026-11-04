#include "hw_ntc.h"
#include "estado.h"

// ============================================================================
// Conversão do NTC — movida de src/main.cpp na Fase A2 (mudança mecânica).
// ============================================================================

// ============================================================================
// SENSOR DE TEMPERATURA - NTC 10k (GPIO 32, ADC1_CH4)
// Divisor: NTC ao +3.3V, resistor fixo 10k ao GND. Conversao ratiometrica: a
// razao de tensao do ADC cancela a referencia => R_ntc = R_fixo * (1-x)/x,
// com x = raw/4095. Temperatura pelo modelo Beta: T = 1/(1/T0 + ln(R/R25)/B).
// O valor de B (3950 K) e a orientacao do divisor DEVEM ser validados em
// bancada (banho quente comparado a termometro) antes de confiar na protecao.
// ============================================================================
static float calcularTempNTC_C(int rawTemp, bool &valido) {
    valido = (rawTemp > IonizadorConfig::TEMP_ADC_MIN_PLAUSIVEL &&
              rawTemp < IonizadorConfig::TEMP_ADC_MAX_PLAUSIVEL);
    if (!valido) return IonizadorConfig::TEMP_FALLBACK_PADRAO_C;

    float x = (float)rawTemp / 4095.0f;
    if (x <= 0.0f || x >= 1.0f) { valido = false; return IonizadorConfig::TEMP_FALLBACK_PADRAO_C; }
    float rNtc = IonizadorConfig::NTC_R_FIXO_OHM * (1.0f - x) / x;
    if (rNtc <= 0.0f) { valido = false; return IonizadorConfig::TEMP_FALLBACK_PADRAO_C; }
    float tempK = 1.0f / (1.0f / IonizadorConfig::NTC_T0_K +
                          logf(rNtc / IonizadorConfig::NTC_R25_OHM) / IonizadorConfig::NTC_BETA_K);
    float tempC = tempK - 273.15f;
    if (tempC < IonizadorConfig::TEMP_CALC_MIN_C || tempC > IonizadorConfig::TEMP_CALC_MAX_C) {
        valido = false;
        return IonizadorConfig::TEMP_FALLBACK_PADRAO_C;
    }
    return tempC;
}
