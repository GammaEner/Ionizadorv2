#pragma once
// ============================================================================
// DOSAGEM DE COBRE — modelo Faraday (1,185 g/Ah) + decaimento diário + histórico
// de medições do usuário. Cálculo puro (calcularDosagemPpm) e estimativa
// acumulada com decaimento.
// ============================================================================
#include <Arduino.h>
#include "config.h"

// Status da dosagem — indica se o plano é executável, insuficiente ou inválido
enum DosagemStatus : uint8_t {
    DOSAGEM_OK                     = 0,  // capacidade suficiente, dentro dos limites
    DOSAGEM_CAPACIDADE_INSUFICIENTE,      // demanda ultrapassa a capacidade máxima
    DOSAGEM_ABAIXO_FAIXA_MINIMA,          // corrente necessária abaixo do mínimo controlável
    DOSAGEM_J_EXCEDIDO,                   // densidade de corrente ultrapassa o limite configurado
    DOSAGEM_ENTRADA_INVALIDA              // parâmetros de entrada inconsistentes
};

// Calculadora de 2 fases (inicial/manutenção): massa de Cu e horas recomendadas.
PpmCalculoResultado calcularDosagemPpm(float ppmAtual, float ppmAlvo, bool faseInicial);

// Dias decorridos desde a última medição do kit de teste.
float diasDesdeMedida();

// ppm estimado hoje = última medição decaída + massa acumulada / volume.
float ppmCobreEstimado();

// Registra uma medição do usuário e grava o registro no histórico (NVS).
void registrarMedicaoCobre(float ppmMedido, float ph = -1.0f,
                           float alcalinidadeMgL = -1.0f, float cloroLivreMgL = -1.0f,
                           float temperaturaAguaC = -1.0f, float durezaCalcioMgL = -1.0f);

// ============================================================================
// CALCULADORA DE ELETRODOS (Engenharia) — dimensionamento por densidade de
// corrente e verificação de demanda de manutenção. Função pura (testável).
// ============================================================================
struct EletrodoDimensionamento {
    bool entrada_ok;            // parâmetros coerentes (área/corrente > 0)
    float area_barra_cm2;       // área lateral + pontas de UMA barra
    float massa_barra_g;        // massa de UMA barra cheia
    float area_anodo_cm2;       // área anódica total (pares × barra)
    float area_efetiva_pct;     // fração da superfície imersa considerada eletroquimicamente ativa
    bool limite_corrente_simulado; // corrente de projeto foi informada, não é limite aplicado no hardware atual
    float massa_util_g;         // massa utilizável do conjunto (todas as barras)
    float j_atual_ma_cm2;       // J com a corrente nominal atual do PID
    float corrente_recomendada_a; // corrente na densidade alvo
    float pwm_recomendado_pct;  // % vs PID nominal; pode passar de 100% em simulação de projeto
    float j_recomendado_ma_cm2;
    float ppm_atual;             // PPM estimado usado como início da fase inicial
    float horas_fase_inicial;    // horas acumuladas de ionização para atingir o alvo
    float capacidade_g_dia;     // dosagem diária na corrente recomendada
    float demanda_g_dia;        // reposição necessária (decay × ppm_alvo × volume)
    bool demanda_ok;            // capacidade >= demanda
    float corrente_demanda_a;   // PONTO DE MANUTENÇÃO: corrente exata p/ repor a
                                // demanda nas horas de bomba indicadas
    float pwm_demanda_pct;      // PWM equivalente no modo Acompanha
    float j_demanda_ma_cm2;     // densidade resultante no ponto de manutenção
    float horas_necessarias;    // h/dia de bomba p/ atender a demanda na I recomendada
    float vida_dias;            // vida útil do conjunto na corrente recomendada
    float vida_meses;
    // --- novos campos (auditoria das condições de operação) ---
    float corrente_maxima_a;        // corrente realmente entregável após limite de corrente e tensão (A)
    float corrente_necessaria_a;    // corrente limpa para repor a demanda (sem silenciamento)
    float pwm_necessario_pct;       // PWM correspondente sem constrain silencioso
    float j_limite_ma_cm2;          // limite de densidade configurado
    bool   j_ok;                    // true se J_demanda ≤ J_limite
    float capacidade_maxima_g_dia;  // produção máxima possível nas horas de bomba
    float diferenca_g_dia;          // demanda - capacidade (positivo = déficit)
    // --- campos elétricos (PCB 2.0: fonte 24 V, gap 20 mm, viabilidade de tensão) ---
    float resistencia_estimada_ohm; // R da célula com pares em paralelo, R × fator envelhecimento
    float tensao_prevista_v;        // V necessária na corrente de manutenção (E0 + I×R envelhecido)
    float duty_previsto_pct;        // duty estimado na fonte selecionada, R envelhecido
    bool fonte_ok;                  // true se duty_previsto <= DUTY_FONTE_MAX_PCT (com envelhecimento)
    // Cenário eletrodo novo (sem fator de envelhecimento ×1,5)
    float resistencia_nova_ohm;     // R da célula eletrodo novo (sem ×1,5)
    float tensao_nova_v;            // V necessária na corrente de manutenção (eletrodo novo)
    float duty_novo_pct;            // duty estimado na fonte selecionada, R novo
    bool fonte_nova_ok;             // true se duty_novo <= DUTY_FONTE_MAX_PCT
    // --- NOVO: Fase Inicial (máximo PWM viável na fonte, eletrodo novo) ---
    float pwm_inicial_pct;          // PWM relativo ao PID nominal; pode passar de 100% na simulação
    float duty_inicial_pct;         // duty elétrico na fonte na corrente inicial (R novo)
    bool  fonte_inicial_ok;         // true se duty_inicial <= DUTY_FONTE_MAX_PCT (R novo)
    bool  inicial_horas_alerta;     // true se horas_fase_inicial > CALC_HORAS_INICIAIS_ALERTA_H
    // --- NOVO: Manutenção (viabilidade elétrica com R novo e envelhecido) ---
    float duty_manutencao_pct;      // duty elétrico na corrente de manutenção (R envelhecido ×1,5)
    bool  manutencao_fonte_ok;      // true se duty_manutencao <= DUTY_FONTE_MAX_PCT
    float corrente_manutencao_max_a;// corrente máxima viável na fonte (R envelhecido)
    float demanda_deficit_g_dia;    // déficit de dosagem se fonte insuficiente (g/dia)
    // --- Opção A: origem da resistência e polaridades ---
    float resistencia_base_ohm;     // R usado como ponto inicial (sem ×1,5): medido ou teórico
    float resistencia_direta_ohm;   // R medido da polaridade direta (ou base teórica se não houver)
    float resistencia_reversa_ohm;  // R medido da polaridade reversa (ou base teórica se não houver)
    char  fonte_resistencia[32];    // "medido_pior_caso" ou "teorico_fallback"
    char  polaridade_limitante[16]; // "direta", "reversa" ou "ambas"
    // compatibilidade com a tabela de venda (volume → pares/comp/bitola mínimos)
    bool config_ok;
    char  config_msg[96];           // mensagem legível p/ UI (ex.: \"180–250 m3: min 3 pares 5/8\" x 200 mm\")
    uint8_t pares_min;              // pares mínimos exigidos pela tabela para este volume
    float comp_min_mm;              // comprimento mínimo exigido
    float diam_min_mm;              // bitola mínima exigida
    uint8_t status;                 // DosagemStatus
};

EletrodoDimensionamento calcularDimensionamentoEletrodo(
    float diamMm, float compMm, uint8_t pares, uint32_t volumeL,
    float decayPctDia, float ppmAlvo, float horasBombaDia, float ppmAtual,
    float gapMm, float fonteV, float kappaS_cm,
    float rDiretaMedidaOhm = -1.0f, float rReversaMedidaOhm = -1.0f,
    bool rMedidoValido = false, float areaEfetivaPct = 100.0f,
    float correnteLimiteProjetoA = -1.0f,
    float e0CelulaV = IonizadorConfig::E0_CELULA_V);
