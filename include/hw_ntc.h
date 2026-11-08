#pragma once
// ============================================================================
// NTC 10k (GPIO 32, ADC1_CH4) — conversão ratiométrica pelo modelo Beta.
// Função pura: depende apenas do valor bruto do ADC.
// ============================================================================
#include <Arduino.h>

// Converte o raw do ADC em °C. 'valido' retorna false quando o raw está nos
// extremos plausíveis ou a temperatura calculada sai da faixa permitida
// (nesse caso devolve TEMP_FALLBACK_PADRAO_C). betaK: constante do NTC
// (ntcBetaK, ajustável na Engenharia — pendente de validação em bancada).
float calcularTempNTC_C(int rawTemp, bool &valido, float betaK);
