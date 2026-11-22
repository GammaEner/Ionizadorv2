#pragma once

// ============================================================================
// FIRMWARE DE ENGENHARIA / TESTE
// Defina como 0 no firmware de PRODUÇÃO: remove a página de Engenharia e todas
// as rotas de bancada (economiza flash e não expõe controles de teste).
// ============================================================================
#ifndef FIRMWARE_ENGENHARIA
#define FIRMWARE_ENGENHARIA 1
#endif

// ============================================================================
// WATCHDOG DE HARDWARE (Task WDT): reinicia o ESP32 se o loop() travar.
// Defina como 0 para desabilitar.
// ============================================================================
#ifndef WATCHDOG_HARDWARE_ENABLED
#define WATCHDOG_HARDWARE_ENABLED 1
#endif


// ============================================================================
// IONIZADOR SMART V1 — CONFIGURAÇÕES DE HARDWARE & PRODUÇÃO ESP32
// Hardware: Módulo LD24AJTA (Protótipo) / Driver Buck (Final) + DRV8871 + INA226
// Topologia: Corrente Contínua Pura + Inversão Estática (0 Hz) na Ponte H
// Imunidade a Ruídos: Pinagem blindada contra travamento no boot (Strapping Pins)
// ============================================================================

#include <Arduino.h>

namespace IonizadorConfig {
    // Comunicação Serial
    constexpr unsigned long SERIAL_BAUD = 115200;

    // ========================================================================
    // VERSÃO DO FIRMWARE (exibida na página de Engenharia e no relatório
    // de comissionamento; incremente a cada build liberada)
    // ========================================================================
    constexpr const char* FIRMWARE_VERSION = "1.1.2"; // Caracterizacao de celula

    // Variante de caracterizacao: corrente ajustada manualmente no XL4015;
    // a agenda/FSM continuam controlando a janela e a ponte H.
    constexpr bool MODO_CARACTERIZACAO_CELULA = true;

    // ========================================================================
    // LIMITES DE AJUSTE EM BANCADA DOS PARÂMETROS DE TEMPO (NVS)
    // No firmware de Engenharia (FIRMWARE_ENGENHARIA=1) estes valores são
    // variáveis ajustáveis via web/NVS; os constexpr *_PADRAO abaixo continuam
    // sendo os PADRÕES DE FÁBRICA usados no firmware de produção.
    // ========================================================================
    constexpr uint32_t TEMPO_PRE_FLUXO_MIN_S   = 0;      // pré-fluxo pode ser 0 (bancada)
    constexpr uint32_t TEMPO_PRE_FLUXO_MAX_S   = 600;    // 10 minutos
    constexpr uint32_t TEMPO_POS_PURGA_MIN_S   = 0;      // purga pode ser 0 (bancada)
    constexpr uint32_t TEMPO_POS_PURGA_MAX_S   = 600;    // 10 minutos
    constexpr uint32_t SONDAGEM_MIN_MS         = 200;    // sondagem mínima p/ detectar curto
    constexpr uint32_t SONDAGEM_MAX_MS         = 30000;
    constexpr uint32_t ESTABILIZACAO_MIN_MS    = 200;
    constexpr uint32_t ESTABILIZACAO_MAX_MS    = 30000;
    constexpr uint32_t DEAD_TIME_MIN_MS        = 50;     // mínimo seguro p/ DRV8871
    constexpr uint32_t DEAD_TIME_MAX_MS        = 5000;

    // ========================================================================
    // 1. PINAGEM DE POTÊNCIA E INVERSOR DE ESTADO SÓLIDO (DRV8871)
    // Proteção de Hardware Obrigatória: Pull-down externo de 10kΩ ao GND
    // Garante que a ponte H permaneça em alta impedância (desligada) durante o boot/reset
    // ========================================================================
    constexpr uint8_t PIN_DRV8871_IN1          = 18; // Entrada IN1 da Ponte H (GPIO 18) - Pull-down 10k ao GND
    constexpr uint8_t PIN_DRV8871_IN2          = 19; // Entrada IN2 da Ponte H (GPIO 19) - Pull-down 10k ao GND

    // ========================================================================
    // 2. CONTROLE DE CORRENTE CONTÍNUA — PROTÓTIPO VS CIRCUITO FINAL
    // Proteção de Hardware Obrigatória: Pull-down externo de 10kΩ ao GND
    // Garante 0% duty cycle / 0A de corrente durante a energização inicial do ESP32
    // ========================================================================
    // Protótipo: Pino VI / ADJ do módulo LD24AJTA (PWM 20 kHz sem ruído audível)
    constexpr uint8_t PIN_BUCK_CORRENTE_CTRL   = 25; // GPIO 25 (DAC1 / LEDC Ch 2)
    // Circuito Final: Pino reservado para PWM filtrado (RC) injetando offset no FB do Buck futuro
    constexpr uint8_t PIN_BUCK_FUTURO_CTRL     = 27; // GPIO 27 (LEDC Ch 3 / 50 kHz) - Reservado

    // Divisor externo proposto para limitar DAC1/GPIO25 ao nó de controle:
    // 47 kOhm entre GPIO25 e nó; 4,7 kOhm entre nó e GND.
    // Mantidos como parâmetros de Engenharia; estimativa ideal, sem carga.
    constexpr float DAC_DIVISOR_R_SUPERIOR_OHM = 47000.0f;
    constexpr float DAC_DIVISOR_R_INFERIOR_OHM = 4700.0f;
    // Escala ajustada pela varredura de bancada: código 255 medido em ~0,273 V
    // após o divisor equivale a ~3,0 V no pino DAC (estimativa linear).
    constexpr float DAC_TENSAO_MAX_ESTIMADA_V = 3.0f;

    // ========================================================================
    // 3. BARRAMENTO I2C — SENSOR DIGITAL DE ALTA PRECISÃO (INA226)
    // Proteção de Hardware Obrigatória: Resistores de Pull-up externos de 4.7kΩ ao +3.3V
    // (Não confiar nos pull-ups fracos internos de ~45kΩ perto de circuitos comutados)
    // ========================================================================
    constexpr uint8_t PIN_I2C_SDA              = 21; // Barramento I2C Dados
    constexpr uint8_t PIN_I2C_SCL              = 22; // Barramento I2C Clock
    constexpr uint8_t INA226_I2C_ADDR          = 0x40;   // Endereço I2C padrão do INA226
    constexpr float   INA226_SHUNT_OHM         = 0.100f; // Módulo INA226 com shunt R100 = 100 mΩ

    // ========================================================================
    // 4. ENTRADAS E SENSORES (ADC1 / RTC GPIO — 100% SEGURO COM WI-FI)
    // Proteção de Hardware:
    // - Sensor Temp: Divisor 10k NTC + Capacitor cerâmico 100nF anti-ripple
    //   (OPCIONAL: desativável via aba Configuração → fallback neutro 25 °C)
    // NOTA: o FLUXOSTATO foi REMOVIDO do projeto (instalação invasiva). O
    // intertravamento de célula é agora ELÉTRICO: corrente ≈ 0 na sondagem
    // (com potência liberada) → E_CELULA_SEMA_AGUA. GPIO 33 ficou LIVRE
    // (reserva para NTC do terminal, lado seco — fase futura).
    // ========================================================================
    constexpr uint8_t PIN_SENSOR_TEMP          = 32; // ADC1_CH4 (NTC 10k / LM35 / Sensor de Temperatura)
    // Conversao do sensor de temperatura: divisor com NTC 10k ao +3.3V e resistor
    // fixo 10k ao GND (conforme HARDWARE_PROTOTIPO.md). Conversao ratiometrica
    // (modelo Beta): a razao de tensao do ADC cancela a referencia de 3.3V.
    // BETA=3950K e o valor tipico de NTC 10k - NAO CONFIRMADO com o componente
    // montado. VALIDAR EM BANCADA (banho quente comparado a termometro) antes de
    // confiar na protecao termica (corte 60 C / rearme 50 C).
    constexpr float NTC_BETA_K     = 3950.0f;  // constante Beta do termistor [K]
    constexpr float NTC_R25_OHM    = 10000.0f; // resistencia nominal do NTC a 25 C [ohm]
    constexpr float NTC_R_FIXO_OHM = 10000.0f; // resistor fixo do divisor (ao GND) [ohm]
    constexpr float NTC_T0_K       = 298.15f;  // 25 C em Kelvin
    // Faixa plausivel da temperatura CALCULADA (fora -> leitura invalida)
    constexpr float TEMP_CALC_MIN_C = -10.0f;
    constexpr float TEMP_CALC_MAX_C = 110.0f;

    // Canais Analógicos Backup Opcionais (ADC1 dedicada)
    // GPIO 34 repurposeado: NTC do terminal do eletrodo (fluxo indireto, lado seco)
    constexpr uint8_t PIN_SENSOR_TERM_NTC        = 34; // ADC1_CH6 (NTC 10k lado seco — fluxo indireto)
    constexpr uint8_t PIN_SENSOR_CORRENTE_BACKUP = 35; // ADC1_CH7 (Sensor Hall/Shunt de backup)

    // ========================================================================
    // 5. SINALIZAÇÃO VISUAL E ACIONAMENTO DE RELÉ AUXILIAR
    // - GPIO 23: LED Status Operacional (Pino 100% livre de strapping pins)
    // - GPIO 4:  LED Falha / Alarme (Saída digital segura)
    // - GPIO 26: Relé Bomba (Active-Low) com Pull-up de 10kΩ ao +3.3V
    // - GPIO 14: Relé XL4015 (Active-Low) com Pull-up de 10kΩ ao +3.3V
    // NOTA DE SEGURANÇA: GPIO 2, GPIO 0, GPIO 12 e GPIO 15 estão INTENCIONALMENTE
    // DESCONECTADOS para evitar que o ESP32 trave em modo bootloader/UART download!
    // ========================================================================
    constexpr uint8_t PIN_LED_STATUS           = 23; // LED Status Operacional (Verde) - Pino limpo sem strapping
    constexpr uint8_t PIN_LED_FALHA            = 4;  // LED Alarme / Falha (Vermelho)
    constexpr uint8_t PIN_RELE_BOMBA           = 26; // Relé da Motobomba (Módulo Optoisolado Active-Low)
    constexpr uint8_t PIN_RELE_XL4015          = 14; // Relé independente de habilitação do XL4015 (Active-Low)

    // Lógica do Relé Optoisolado (Active-Low)
    constexpr uint8_t RELE_BOMBA_NIVEL_LIGADO    = LOW;  // Conduz fotoacoplador (0V aciona relé)
    constexpr uint8_t RELE_BOMBA_NIVEL_DESLIGADO = HIGH; // Corta fotoacoplador (+3.3V desliga relé)
    constexpr uint8_t RELE_XL4015_NIVEL_LIGADO   = LOW;
    constexpr uint8_t RELE_XL4015_NIVEL_DESLIGADO = HIGH;

    // ========================================================================
    // 2b. DETECÇÃO DA BOMBA EXTERNA (110/220 VAC) — PC817 sentido único, GPIO 33
    // Lado AC: 2x33k/1W em série + 1N4007 em antiparalelo com o LED do opto.
    // Lado lógico: pull-up 10k + filtro 10 µF (tau ~100 ms contra o ripple de
    // 50 Hz da condução em meio ciclo) + debounce digital com exigência de
    // estabilidade. Firmware só aceita nível ativo depois de confirmar nível
    // inativo estável após boot (entrada aberta permanece inativa pelo pull-up).
    // Papel: ACOMPANHA_BOMBA = fonte de verdade (bomba energizada
    // externamente); MANUAL/AGENDADO com bomba_aux_ativa = feedback da saída do
    // relé (sem confirmação de AC no prazo -> E_BOMBA_SEM_TENSAO).
    // ========================================================================
    constexpr uint8_t PIN_BOMBA_SENSE            = 33;  // Coletor do PC817 (LOW = AC presente)
    constexpr uint8_t BOMBA_SENSE_NIVEL_LIGADO   = LOW; // Nível lógico com a bomba energizada
    constexpr uint32_t BOMBA_SENSE_DEBOUNCE_MS   = 400; // Estabilidade exigida p/ mudar o estado filtrado
    constexpr uint32_t BOMBA_FEEDBACK_TIMEOUT_S  = 10;  // Relé ligado sem AC confirmada -> E_BOMBA_SEM_TENSAO

    // ========================================================================
    // RESET DE FÁBRICA POR BOTÃO (segurar no boot apaga a NVS: Wi-Fi/senhas/agenda/volume)
    // Use um GPIO LIVRE. Evite 0/2/12/15 (strapping), 6-11 (flash) e 34-39 (só entrada sem pull-up).
    // ========================================================================
    constexpr uint8_t  PIN_RESET_FABRICA     = 13;   // AJUSTE conforme a sua fiacao
    constexpr uint32_t RESET_FABRICA_HOLD_MS = 3000; // Tempo pressionado para efetivar o reset

    // ========================================================================
    // PARÂMETROS DO PWM / LEDC ESP32
    // ========================================================================
    constexpr uint8_t  LEDC_CH_IN1             = 0;
    constexpr uint8_t  LEDC_CH_IN2             = 1;
    constexpr uint8_t  LEDC_CH_BUCK_CTRL       = 2;  // Canal LEDC para pino DIM do LD24AJTA (Protótipo)
    constexpr uint8_t  LEDC_CH_BUCK_FUTURO     = 3;  // Canal LEDC dedicado para o futuro Buck (Circuito Final)
    constexpr uint32_t PWM_FREQ_HZ             = 5000;  // 5 kHz para comutação
    constexpr uint32_t PWM_BUCK_FREQ_HZ        = 20000; // 20 kHz para LD24AJTA (sem ruído audível)
    constexpr uint32_t PWM_BUCK_FUTURO_FREQ_HZ = 50000; // 50 kHz para filtro RC rápido no FB do Buck futuro
    constexpr uint8_t  PWM_RESOLUTION          = 8;     // Resolução de 8 bits (0 a 255)

    // Variante de caracterização: potência física liberada por padrão.
    // A aplicação de corrente ainda depende da agenda/FSM e dos intertravamentos.
    constexpr bool POWER_STAGE_ENABLED_DEFAULT = true;

    // Rampa Suave de Corrente (1% a cada 50ms = 5,0 segundos de 0 a 100%)
    // (valores de FÁBRICA; em firmware de Engenharia são ajustáveis via NVS:
    //  subida/descida separados e passo de tempo)
    constexpr uint16_t RAMP_STEP_MS            = 50;  // Atualização a cada 50ms
    constexpr uint8_t  RAMP_INC_PERCENT        = 1;   // 1% a cada passo
    constexpr uint16_t RAMP_STEPS_TOTAL        = 160;

    // Limites de ajuste em bancada da rampa (NVS, firmware de Engenharia)
    constexpr uint8_t  RAMPA_INC_MIN_PCT       = 1;    // mínimo 1% por passo
    constexpr uint8_t  RAMPA_INC_MAX_PCT       = 25;   // máximo 25% por passo
    constexpr uint16_t RAMPA_PASSO_MIN_MS      = 10;
    constexpr uint16_t RAMPA_PASSO_MAX_MS      = 1000;

    // ========================================================================
    // CONTROLADOR PID DE CORRENTE (MALHA FECHADA) — LOOP DE CONTROLE NORMAL
    // É o MESMO controlador e os MESMOS parâmetros usados pela aplicação geral
    // (Manual/Semanal) e pela página de Engenharia (persistidos na NVS).
    // O setpoint deriva do alvo percentual da FSM: sp_A = alvo% × I_NOMINAL.
    // Saída em % de duty: u = Kp*e + Ki*∫e + Kd*de/dt (e em A). As proteções
    // de sobrecorrente/tensão/temperatura CONTINUAM ativas.
    // ========================================================================
    constexpr float    PID_KP_PADRAO          = 40.0f;  // %/A (proporcional)
    constexpr float    PID_KI_PADRAO          = 10.0f;  // %/(A·s) (integral)
    constexpr float    PID_KD_PADRAO          = 0.0f;   // %/(A/s) (derivativo)
    constexpr uint16_t PID_UPDATE_MS           = 100;   // acompanha a taxa nominal de atualização do INA226 (10 Hz)
    constexpr float    PID_INOMINAL_PADRAO_A  = 1.20f;  // corrente real a 100% duty (calibração)
    constexpr float    PID_INOMINAL_MIN_A     = 0.10f;
    constexpr float    PID_INOMINAL_MAX_A     = 1.50f;  // teto = proteção de sobrecorrente
    constexpr float    PID_KP_MAX             = 200.0f;
    constexpr float    PID_KI_MAX             = 100.0f;
    constexpr float    PID_KD_MAX             = 100.0f;

    // Dead-Time Seguro para Inversão da Ponte H DRV8871 (Sem Centelhamento)
    // (valor de FÁBRICA; em firmware de Engenharia é ajustável via NVS)
    constexpr uint32_t DRV8871_DEAD_TIME_MS    = 2000; // 2000ms com LD24AJTA em zero antes de inverter

    // Monitoramento Dinâmico de Resistência da Célula (R = V / I)
    // Calculado separadamente por polaridade (direta/reversa) para detectar
    // desgaste/incrustação assimétrica dos eletrodos.
    constexpr float RESISTIVIDADE_DIVERGENCIA_LIMIAR_PCT = 50.0f; // Alerta se desvio absoluto > 50% da média móvel
    constexpr float RESISTIVIDADE_DELTA_POLARIDADE_LIMIAR_PCT = 25.0f; // Alerta se delta entre polaridades > 25%
    constexpr float RESISTIVIDADE_CORRENTE_MIN_A        = 0.10f;  // Corrente mínima para cálculo válido de R
    constexpr float RESISTIVIDADE_TENSAO_MIN_V          = 3.0f;   // Tensão mínima para cálculo válido de R
    constexpr float RESISTIVIDADE_ALPHA_MEDIA           = 0.05f;  // Fator de suavização exponencial (EMA)

    // Calibração automática na primeira inicialização:
    // aguarda este tempo (em horas) de ionização válida antes de travar a
    // linha de tendência como referência. Ajustável apenas em Engenharia.
    constexpr float RESISTIVIDADE_CALIBRACAO_MIN_H      = 1.0f;   // 1 hora de ionização válida

    // Fallback de Temperatura quando Desativada
    constexpr float TEMP_FALLBACK_PADRAO_C     = 25.0f; // Temperatura de referência neutra

    // Current and temperature safety limits (factory defaults; adjustable in Engineering/NVS).
    constexpr float CORRENTE_MAX_A_PADRAO      = 1.80f; // Teto com margem sobre limpeza 1,2 A (PCB 2.0, fonte 24 V)
    constexpr float TEMP_MAX_OPERA_C_PADRAO    = 60.0f; // Corte térmico por sobretemperatura
    constexpr float TEMP_AUTO_RESET_C_PADRAO   = 50.0f; // Histerese para rearme térmico automático
    // Limites de ajuste (Engenharia) — não permitir valores inseguros
    constexpr float PROT_I_MAX_LIMIT_A    = 5.0f;
    constexpr float PROT_TEMP_MAX_LIMIT_C = 95.0f;
    constexpr float PROT_TEMP_RESET_MAX_C = 90.0f;

    // Intertravamento Hidráulico da Bomba Auxiliar (GPIO 26)
    // (valores de FÁBRICA; em firmware de Engenharia são ajustáveis via NVS)
    constexpr uint32_t BOMBA_ATRASO_PRE_FLUXO_PADRAO_S = 30; // Aguarda água fluir antes da ionização
    constexpr uint32_t BOMBA_ATRASO_POS_PURGA_PADRAO_S = 30; // Mantém bomba ligada para purga de gases

    // Sondagem de sobrecorrente e estabilização da tensão na partida
    // Aplica uma corrente baixa antes de rampar, detectando curto-circuito na célula,
    // e aguarda a estabilização do barramento antes da rampa completa.
    // (valores de FÁBRICA; em firmware de Engenharia são ajustáveis via NVS)
    constexpr uint8_t  PROBE_PWM_PERCENT   = 5;    // nível baixo de sondagem (0-100%)
    constexpr uint32_t PROBE_DURATION_MS   = 3000; // 3s monitorando sobrecorrente/curto
    constexpr uint32_t STABILIZATION_MS    = 2000; // 2s de estabilização antes da rampa
    // Detecao de celula sem agua: limiar RELATIVO a corrente ESPERADA na sondagem
    // (minimo entre o modelo calibrado duty x I nominal e o modelo resistivo
    // duty x V/R media), em vez de um valor absoluto fixo que disparava falso
    // positivo com celulas de alta resistencia. Se o limiar resultante cair
    // abaixo de PROBE_FALHA_LIMIAR_MIN_A, a deteccao e suspensa (fail-safe:
    // nunca dispara falso positivo; curto-circuito continua detectado).
    constexpr float PROBE_FALHA_FRACAO_ESPERADA = 0.5f; // dispara se I < 50% da esperada
    constexpr float PROBE_FALHA_LIMIAR_MIN_A    = 0.002f; // so detecta se o limiar for >= 2 mA

    // Inversão Periódica de Polaridade do DRV8871 (0 Hz estático durante o ciclo)
    constexpr uint32_t INVERSAO_INTERVALO_PADRAO_S     = 3600; // Tempo MÁXIMO entre inversões (s)
    constexpr float    INVERSAO_CARGA_ALVO_AH          = 1.0f; // Carga alvo por sentido (Ah) ~1h a 1A

    // Dimensionamento da Piscina (Volume em Litros)
    constexpr uint32_t VOLUME_PISCINA_PADRAO_L = 40000; // 40.000 Litros (40 m³)

    // Programação Semanal (Até 6 janelas horárias por dia)
    constexpr uint8_t MAX_JANELAS_POR_DIA      = 6;

    // Auditoria e Histórico Circular de Falhas na Memória
    constexpr uint8_t MAX_HISTORICO_FALHAS     = 50; // 50 últimas ocorrências em SRAM estática (~4.6 KB sem desgaste de flash)

    // ========================================================================
    // 6. I2C HEARTBEAT & RECUPERAÇÃO DE BARRAMENTO (INA226)
    // INA226 habilitado para o protótipo; defina true apenas ao testar sem o módulo.
    constexpr bool DESATIVAR_INA_TEMPORARIAMENTE = false;
    // Se habilitado, o INA não é inicializado, consultado nem recuperado via I2C.
    // ========================================================================
    constexpr uint8_t I2C_HEARTBEAT_MAX_FAILURES = 5;
    // Janela deslizante para detectar falha I2C INTERMITENTE (sucessos esporádicos
    // não podem mascarar um barramento instável fazendo o contador consecutivo zerar).
    constexpr unsigned long I2C_JANELA_DIAGNOSTICO_MS   = 10000; // 10 s de janela
    constexpr uint8_t       I2C_TAXA_FALHA_LIMIAR_PCT   = 25;    // >=25% de falhas na janela = barramento instável
    // Tempo máximo sem nenhuma leitura válida antes de forçar recuperação/latch
    constexpr unsigned long I2C_DADOS_OBSOLETOS_MS      = 2000;
    // Detecção de leitura CONGELADA: par V/I bit-exato sem variação com potência aplicada
    constexpr unsigned long SENSOR_FREEZE_TIMEOUT_MS    = 30000; // 30 s

    // Faixa de plausibilidade do ADC do sensor de temperatura (0..4095)
    // Valores nos extremos indicam sensor desconectado / curto-circuito
    constexpr int TEMP_ADC_MIN_PLAUSIVEL = 3;
    constexpr int TEMP_ADC_MAX_PLAUSIVEL = 4092;

    // Fluxo indireto — NTC no terminal do eletrodo, lado seco (GPIO 34).
    // Física: sem fluxo, o calor da célula sobe pelo cobre e a temperatura do
    // terminal sobe de forma sustentada. LIMIARES A VALIDAR EM BANCADA
    // (simulação: bomba ligada com válvula fechada).
    constexpr float TERM_RATE_LIMITE_C_MIN           = 0.8f;       // subida sustentada (°C/min)
    constexpr float TERM_ABS_ALARME_C                = 50.0f;      // limiar absoluto do lado seco
    constexpr float TERM_CORRENTE_MIN_A              = 0.3f;       // só avalia com corrente real
    constexpr float TERM_BASELINE_MARGEM_C           = 3.0f;       // margem sobre a temp. do controlador
    constexpr unsigned long TERM_JANELA_SUSTENTADA_MS = 180000UL;  // 3 min de subida sustentada

    // ========================================================================
    // 7. LIMPEZA DE ELETRODOS (substitui o antigo "Modo Choque")
    // Corrente ELEVADA e REGULADA pelo PID por tempo CURTO, com esquema de
    // polaridade 1:2:1 (25% polo atual → 50% invertido → 25% polo atual),
    // terminando SEMPRE na polaridade original. Objetivo: desincrustar os
    // eletrodos (frente ácida dissolve o CaCO3 do cátodo; frente alcalina + H2
    // reduz/exfolia o filme de óxido do ânodo) sem desgaste excessivo.
    // ========================================================================
    constexpr uint16_t LIMPEZA_DURACAO_PADRAO_MIN = 15;   // duração padrão (min) — mais carga p/ menos corrente
    constexpr uint16_t LIMPEZA_DURACAO_MIN_MIN    = 1;
    constexpr uint16_t LIMPEZA_DURACAO_MAX_MIN    = 30;
    constexpr float    LIMPEZA_INOM_PADRAO_A      = 1.20f; // corrente nominal da limpeza (PCB 2.0: menos corrente, mais tempo)
    constexpr float    LIMPEZA_INOM_MIN_A         = 0.80f;
    constexpr float    LIMPEZA_INOM_MAX_A         = 1.80f; // teto = proteção de sobrecorrente
    constexpr uint8_t  PURGA_JANELA_PADRAO_MIN    = 5;     // purga no início da janela semanal
    constexpr uint8_t  PURGA_JANELA_MIN_MIN       = 0;     // 0 = purga semanal desativada
    constexpr uint8_t  PURGA_JANELA_MAX_MIN       = 15;
    constexpr uint8_t  PURGA_MODO_PADRAO          = 1;     // 0=off 1=primeira janela do dia 2=todas as janelas
    constexpr uint8_t  PURGA_MODO_MAX             = 2;

    // ========================================================================
    // 7b. MODO DE OPERAÇÃO DO USUÁRIO (Acompanha a Bomba / Agendado / Manual)
    // Corrente do modo "Acompanha a Bomba" (ajustável na página de Engenharia) e
    // intervalo da limpeza periódica disparada por horas de ionização acumulada.
    // ========================================================================
    constexpr uint8_t  MODO_ACOMPANHA_CORRENTE_PCT_PADRAO = 100; // % do alvo nominal
    constexpr float    LIMPEZA_INTERVALO_HORAS_PADRAO     = 10.0f; // limpeza a cada N horas ionizadas
    constexpr float    LIMPEZA_INTERVALO_HORAS_MIN        = 0.0f;  // 0 = limpeza periódica desativada
    constexpr float    LIMPEZA_INTERVALO_HORAS_MAX        = 100.0f;

    // Histerese da agenda: se o override manual terminar a menos deste tempo do
    // início da próxima janela, essa janela é suprimida (evita reinício imediato).
    constexpr uint32_t AGENDA_HISTERESE_S = 30; // 30 segundos
    constexpr uint8_t  LIMPEZA_FASE1_PCT          = 25;    // sanduíche 1:2:1 (fixo de fábrica)
    constexpr uint8_t  LIMPEZA_FASE2_PCT          = 50;

    // ========================================================================
    // 8. DOSAGEM DE COBRE — MODELO FARADAY + DECAIMENTO + HISTÓRICO
    // massa (g) = carga (Ah) × 1,185 × eficiência faradaica real;
    // ppm estimado = última medição × (1 - decaimento)^dias + massa adicionada.
    // O usuário registra a medição do kit de teste e o modelo se autocalibra.
    // ========================================================================
    constexpr float    CU_EFICIENCIA_PADRAO     = 0.90f;  // fração real da carga que vira Cu2+ dissolvido
    constexpr float    CU_EFICIENCIA_MIN        = 0.80f;
    constexpr float    CU_EFICIENCIA_MAX        = 1.00f;
    constexpr float    CU_DECAY_PADRAO_PCT_DIA  = 5.0f;   // perda diária (auto-ajustada pelas medições PPM)
    constexpr float    CU_DECAY_MIN_PCT         = 0.0f;
    constexpr float    CU_DECAY_MAX_PCT         = 50.0f;
    constexpr float    CU_DECAY_AUTO_MIN_PCT    = 0.5f;   // clamp do auto-ajuste pelas medições
    constexpr float    CU_DECAY_AUTO_MAX_PCT    = 15.0f;
    constexpr uint8_t  CU_HISTORICO_MAX         = 60;     // registros de medição do usuário (NVS)
    constexpr float    CU_MARGEM_FASE_INICIAL_PADRAO_PCT = 12.0f; // margem de segurança adicional (10–15%)
    constexpr float    CU_MARGEM_FASE_INICIAL_MIN_PCT    = 10.0f;
    constexpr float    CU_MARGEM_FASE_INICIAL_MAX_PCT    = 15.0f;
    constexpr float    CU_CORRENTE_MIN_CONTROLAVEL_A     = 0.05f; // menor corrente que o controlador regula com estabilidade

    // Dimensionamento de eletrodos (calculadora da Engenharia) — ver docs/
    // HARDWARE_PROTOTIPO.md seção 12. Cob 99,9%, barras cilíndricas.
    constexpr float    ELETRODO_J_ALVO_MA_CM2   = 8.0f;   // densidade alvo (faixa ideal 5-10)
    constexpr float    ELETRODO_J_MAX_MA_CM2    = 10.0f;  // teto saudável (pitting >15) — ajustável na Engenharia
    constexpr float    ELETRODO_J_MAX_LIMIT     = 25.0f;  // limite de ajuste
    constexpr float    ELETRODO_RHO_CU_G_CM3    = 8.96f;  // densidade do cobre
    constexpr float    ELETRODO_MASSA_UTIL_FRAC = 0.50f;  // Base: até restar ~70% do raio (1 - 0,7²); linha d'água ainda será calibrada
    constexpr float    ELETRODO_I_MIN_A         = 0.3f;
    constexpr float    ELETRODO_I_MAX_A         = 3.0f;   // compatível com TPS5450/DRV8874 (v2.0)

    // --- Premissas elétricas da PCB 2.0 (estudo fonte × eletrodo × água) ---
    constexpr float    ELETRODO_GAP_MM           = 20.0f;  // espaçamento mecânico fixo entre eletrodos
    constexpr float    FONTE_NOMINAL_V           = 12.0f;  // padrão da estimativa na calculadora de engenharia; editável na interface
    constexpr float    E0_CELULA_V               = 1.0f;   // hipótese ajustável da calculadora para a tensão fixa da célula
    constexpr float    FATOR_ENVELHECIMENTO_R    = 1.5f;   // margem de R p/ incrustação/desgaste (pior caso)
    constexpr float    CONDUTIVIDADE_REF_S_CM    = 0.0015f; // 1.500 µS/cm — referência inicial editável na calculadora
    constexpr float    DUTY_FONTE_MAX_PCT        = 90.0f;  // folga mínima de duty do buck p/ o PID regular
    constexpr float    CALC_HORAS_INICIAIS_ALERTA_H = 84.0f;  // alerta se fase inicial > 2 semanas @ 6 h/dia
    // Tabela de venda — montagem mínima por volume (pares em paralelo elétrico)
    struct FaixaPiscinaEletrodo { float vol_max_m3; uint8_t pares_min; float comp_min_mm; float diam_min_mm; };
    constexpr FaixaPiscinaEletrodo TABELA_ELETRODO_VOLUME[] = {
        {  60.0f, 1, 150.0f, 12.700f },  // <60 m3: 1 par 1/2\" x 150 mm
        { 100.0f, 2, 150.0f, 12.700f },  // 60–100 m3: 2 pares 1/2\" (ou 5/8\") x 150 mm
        { 180.0f, 2, 200.0f, 15.875f },  // 100–180 m3: 2 pares >=5/8\" x >=200 mm
        { 250.0f, 3, 200.0f, 15.875f },  // 180–250 m3: 3 pares >=5/8\" x >=200 mm
        { 350.0f, 4, 200.0f, 15.875f }   // 250–350 m3: 4 pares >=5/8\" x >=200 mm
    };
    constexpr uint8_t TABELA_ELETRODO_VOLUME_N = 5;

    // ========================================================================
    // 8. MONITORAMENTO MANUAL & DOSAGEM DE COBRE (PPM)
    // Faixa segura: 0.20 a 0.40 ppm (Alvo ideal: 0.30 ppm)
    // Taxa teórica de dissolução do cobre pela Lei de Faraday: ~1.185 g/Ah
    // ========================================================================
    constexpr float    PPM_MIN_TARGET           = 0.20f;
    constexpr float    PPM_DEFAULT_TARGET       = 0.30f;
    constexpr float    PPM_MAX_TARGET           = 0.40f;
    constexpr float    CU_RELEASE_RATE_G_PER_AH = 1.185f; // Gramas de Cu liberadas por Ampere-hora

    // Inicialização Autônoma (Plug & Play sem Internet)
    constexpr uint32_t BOOT_DELAY_AUTONOMO_MS  = 300000; // 5 minutos (300 segundos)

    // ========================================================================
    // HORÁRIO E AGENDA SEMANAL (opera ONLINE via NTP e OFFLINE via relógio interno)
    // ========================================================================
    constexpr const char* TZ_LOCAL = "BRT3"; // Fuso de Brasília (UTC-3, sem horário de verão)
    constexpr uint32_t HORARIO_PERSIST_MS = 600000; // Grava a hora atual na NVS a cada 10 min (fallback offline)
    constexpr uint32_t AGENDA_CHECK_MS    = 1000;   // Avaliação do agendador a cada 1s

    // Watchdog de Hardware (Task WDT) — reinicia em caso de travamento do loop()
    constexpr uint32_t WATCHDOG_HW_TIMEOUT_S = 30;

    // Watchdog de Rede Refinado
    // 1. Só reseta se já tiver sido conectado anteriormente em STA ao roteador
    // 2. Em modo AP nunca reseta
    // 3. Reseta apenas se desconectado entre 15 minutos e 48 horas
    // 4. Se desconectado por mais de 48 horas contínuas, CESSA os resets e opera indefinidamente
    constexpr unsigned long WATCHDOG_NET_RESET_MIN_MS  = 15UL * 60UL * 1000UL;   // 15 minutos
    constexpr unsigned long WATCHDOG_NET_RESET_MAX_MS  = 48UL * 3600UL * 1000UL; // 48 horas
    constexpr unsigned long RECONNECT_INTERVAL_FAST_MS = 15000;                  // 15s nas primeiras horas
    constexpr unsigned long RECONNECT_INTERVAL_SLOW_MS = 300000;                 // 5min após 48h

    // Configurações Wi-Fi e mDNS Local
    constexpr const char* AP_SSID_DEFAULT      = "IONIZADOR-SMART-AP";
    constexpr const char* AP_PASS_DEFAULT      = "12345678";
    constexpr const char* MDNS_HOSTNAME        = "ionizador"; // http://ionizador.local

    // Autenticação da API (HTTP Basic). Usuário fixo; a senha é persistida na NVS
    // e pode ser trocada em POST /api/auth/senha. TROQUE A SENHA PADRÃO no 1º uso.
    constexpr const char* API_USER        = "admin";
    constexpr const char* API_PASS_PADRAO = "ionizador";

    // Tamanho dos Buffers Estáticos para Zero Fragmentação de Heap
    constexpr size_t BUFFER_JSON_ESTATICO_BYTES = 2304; // margem p/ /api/estado (bomba_sense, temp_terminal, decay, eletrodo, falhas)
    constexpr size_t BUFFER_CSV_LINHA_BYTES     = 160;
}

// Configuração Independente de Periféricos (Manual vs Semanal)
struct PerifericosConfig {
    bool sensor_temp_ativo;
    bool bomba_aux_ativa;
};

// Estrutura de cada janela horária de operação com controle de corrente e periféricos individuais
struct JanelaOperacao {
    bool habilitada;
    bool bomba_sem_ionizacao;   // true: aciona somente a bomba, sem ionização
    uint8_t hora_inicio;
    uint8_t minuto_inicio;
    uint8_t hora_fim;
    uint8_t minuto_fim;
    uint8_t potencia_pwm;   // 0% a 100% (referência para o LD24AJTA / Buck driver)
};

// Registro de Falha para Auditoria (50 últimas em SRAM com snapshot completo dos sensores e periféricos)
struct RegistroFalhaAuditoria {
    uint32_t timestamp_s;
    char codigo[20];
    char motivo[48];
    float tensao_v;
    float corrente_a;
    float temperatura_c;
    float resistividade_ohm;
    bool fluxo_detectado;      // true="Com Fluxo", false="Sem Fluxo"
    uint8_t modo_operacao;     // 0=Manual, 1=Semanal, 2=Choque
};

// Resultado do cálculo de dosagem de cobre (PPM)
struct PpmCalculoResultado {
    float ppm_atual;
    float ppm_alvo;
    float massa_cu_g;
    float horas_recomendadas;
    bool fase_inicial;
    // --- novos campos (Fase 1 + validação eletroquímica) ---
    float corrente_maxima_a;        // corrente máxima configurada (A)
    float pwm_considerado_pct;      // PWM usado no cálculo (100% na fase inicial)
    float horas_teoricas;           // tempo sem margem (h)
    float margem_pct;               // margem de segurança aplicada (%)
    float horas_estimadas;          // tempo com margem (h)
    float eficiencia_adotada;       // eficiência faradaica usada
    float j_max_ma_cm2;             // densidade resultante na corrente máxima (mA/cm²)
    float j_limite_ma_cm2;          // limite configurado (mA/cm²)
    bool   j_ok;                    // true se J ≤ J_limite
    uint8_t status;                 // DosagemStatus
};

// Registro do histórico de dosagem de cobre (medição do usuário via kit de teste)
struct RegistroCobre {
    uint32_t epoch;      // time(nullptr) no registro (0 se relógio inválido)
    uint32_t uptime_s;   // uptime no registro
    float ppm_medido;    // ppm lido pelo usuário
    float ppm_estimado;  // estimativa do modelo no instante
    float massa_acum_g;  // massa total de Cu dissolvida até o registro
    float corrente_a;    // corrente no instante
    // Contexto opcional medido pelo usuário no mesmo momento. Bit 0 pH,
    // bit 1 alcalinidade (mg/L CaCO3), bit 2 cloro livre (mg/L),
    // bit 3 temperatura da água (°C), bit 4 dureza cálcica (mg/L como CaCO3).
    uint8_t contexto_flags;
    float ph;
    float alcalinidade_mg_l;
    float cloro_livre_mg_l;
    float temperatura_agua_c;
    float dureza_calcio_mg_l;
    uint32_t volume_litros;
};
