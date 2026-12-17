// ============================================================================
// DEFINIÇÕES DO ESTADO GLOBAL — Ionizador Smart V1
// Um único ponto de definição para todo o estado mutável da aplicação.
// A lógica que manipula este estado vive nos módulos (fsm.cpp, limpeza.cpp,
// protecoes.cpp, ...); este arquivo não contém comportamento.
// ============================================================================

#include "estado.h"

Preferences prefs;
String apiSenha; // senha da API (HTTP Basic), carregada da NVS
char apSenha[64] = ""; // senha do Ponto de Acesso (AP)
bool apLigado = false;  // estado do Ponto de Acesso

SystemState estadoSistema = SystemState::BOOT_WAIT;
ModoOperacao modoAtivo = ModoOperacao::MANUAL;
ModoUsuario modoUsuario = ModoUsuario::ACOMPANHA_BOMBA; // default de fábrica

// Sanidade dos canais LEDC de potencia (IN1/IN2/Buck): false se algum falhou no
// attach no boot - bloqueia a aplicacao de potencia (nunca operar com canal morto)
bool ledcPotenciaOk = true;

volatile bool manutencaoOtaAtiva = false;

// Flag de Saída Física de Potência (Dry-Run Seguro Inicial)
bool saidaPotenciaHabilitada = IonizadorConfig::POWER_STAGE_ENABLED_DEFAULT;

// Variáveis dos Sensores
float sensorTensaoV = 12.0f;
float sensorCorrenteA = 0.0f;
float sensorTemperaturaC = 25.0f;
float resistividadeOhm = 0.0f;
float resistividadeMediaOhm = 24.0f; // Linha de base de referência (~12V / 0.5A)
float divergenciaResistividadePct = 0.0f;
bool alarmeResistividadeDivergente = false;

// Resistência por polaridade (EMA independente por lado do eletrodo)
float resistividadeMediaDiretaOhm = 24.0f;
float resistividadeMediaReversaOhm = 24.0f;
float deltaPolaridadePct = 0.0f;
bool alarmePolaridadeDivergente = false;

// Calibração automática da linha de tendência (primeira inicialização)
bool resistividadeCalibrado = false;
unsigned long msIonizacaoParaCalibracao = 0;

bool leituraSensorValida = true; // false enquanto INA226 estiver com leitura não confiável

// Detecção de dados obsoletos / leitura congelada do INA226
float ultimaTensaoConfiavel = -1.0e9f;   // último par V/I lido com sucesso (bit-exato)
float ultimaCorrenteConfiavel = -1.0e9f;
unsigned long msUltimaMudancaSensor = 0;   // instante da última variação real dos sensores
unsigned long msUltimaLeituraValida = 0;   // instante da última leitura I2C confirmada
bool potenciaEstavaAtiva = false;          // baseline para detecção de congelamento

// Diagnóstico de barramento I2C instável (janela deslizante)
uint16_t amostrasJanelaI2C = 0;
uint16_t falhasJanelaI2C = 0;
unsigned long msInicioJanelaI2C = 0;

// Flags de Sensores Opcionais e Periféricos Independentes (Manual vs Semanal)
bool sensorTempHabilitado = true;
bool sensorTempInvalido = false; // leitura de temperatura fora da faixa plausível (sensor aberto/curto)

// Configuração de periféricos COMUM aos modos Manual e Semanal (selecionada na aba Configuração)
PerifericosConfig configPerifericos = { true, false };

// I2C Heartbeat (INA226) & Recuperação de Barramento
uint8_t falhasConsecutivasI2C = 0;

// Identidade do INA226 lida no boot (diagnóstico da página de Engenharia)
uint16_t inaManufacturerId = 0;    // ex.: 0x5449 ("TI")
bool inaIdentificadoNoBoot = false;

// Parâmetros de tempo ajustáveis na bancada (persistidos na NVS apenas no
// firmware de Engenharia; no firmware de produção ficam nos padrões de fábrica)
uint32_t tempoPreFluxoS       = IonizadorConfig::BOMBA_ATRASO_PRE_FLUXO_PADRAO_S;
uint32_t tempoPospurgaS       = IonizadorConfig::BOMBA_ATRASO_POS_PURGA_PADRAO_S;
uint32_t duracaoSondagemMs    = IonizadorConfig::PROBE_DURATION_MS;
uint32_t tempoEstabilizacaoMs = IonizadorConfig::STABILIZATION_MS;
uint32_t deadTimeInversaoMs   = IonizadorConfig::DRV8871_DEAD_TIME_MS;

// Parâmetros de rampa ajustáveis na bancada (NVS no firmware de Engenharia;
// no firmware de produção ficam nos padrões de fábrica de config.h)
// Parâmetros de resistência da célula (ajustáveis em Engenharia, NVS)
float resistenciaAlphaMedia        = IonizadorConfig::RESISTIVIDADE_ALPHA_MEDIA;
float resistenciaAlphaDireta       = IonizadorConfig::RESISTIVIDADE_ALPHA_MEDIA;
float resistenciaAlphaReversa      = IonizadorConfig::RESISTIVIDADE_ALPHA_MEDIA;
float resistenciaLimiarDivPct      = IonizadorConfig::RESISTIVIDADE_DIVERGENCIA_LIMIAR_PCT;
float resistenciaLimiarDeltaPolPct = IonizadorConfig::RESISTIVIDADE_DELTA_POLARIDADE_LIMIAR_PCT;
float resistenciaTempoCalibH       = IonizadorConfig::RESISTIVIDADE_CALIBRACAO_MIN_H;

// Proteções e limites (Engenharia, NVS)
float protCorrenteMaxA    = IonizadorConfig::CORRENTE_MAX_A_PADRAO;
float protTempMaxC        = IonizadorConfig::TEMP_MAX_OPERA_C_PADRAO;
float protTempAutoResetC  = IonizadorConfig::TEMP_AUTO_RESET_C_PADRAO;
uint32_t protSensorFreezeMs = IonizadorConfig::SENSOR_FREEZE_TIMEOUT_MS;
uint32_t protBombaFeedbackS = IonizadorConfig::BOMBA_FEEDBACK_TIMEOUT_S;

// Fluxo térmico (Engenharia, NVS)
float termRateLimiteCMin   = IonizadorConfig::TERM_RATE_LIMITE_C_MIN;
float termAbsAlarmeC       = IonizadorConfig::TERM_ABS_ALARME_C;
float termBaselineMargemC  = IonizadorConfig::TERM_BASELINE_MARGEM_C;
float termCorrenteMinA     = IonizadorConfig::TERM_CORRENTE_MIN_A;

// Calculadora de eletrodos (Engenharia, NVS)
float eletrodoJAlvoMaCm2 = IonizadorConfig::ELETRODO_J_ALVO_MA_CM2;
float eletrodoJMaxMaCm2  = IonizadorConfig::ELETRODO_J_MAX_MA_CM2;

// Sensor NTC (Engenharia, NVS)
float ntcBetaK = IonizadorConfig::NTC_BETA_K;

uint8_t  rampaIncSubidaPct  = IonizadorConfig::RAMP_INC_PERCENT;
uint8_t  rampaIncDescidaPct = IonizadorConfig::RAMP_INC_PERCENT;
uint16_t rampaPassoMs       = IonizadorConfig::RAMP_STEP_MS;

// Corrente estimada pelo modelo da célula (I = duty% × V/R) — card de Engenharia
float correnteEstimadaA = 0.0f;

// --- Controlador PID de corrente (malha fechada) ---
// É o loop de controle NORMAL da aplicação: produção e bancada usam o MESMO
// controlador e os MESMOS parâmetros da NVS. O setpoint em ampères deriva do
// alvo percentual da FSM: sp_A = correnteTargetPct/100 × pidINominalA.
// As proteções de sobrecorrente/tensão/temperatura permanecem inalteradas.
float pidKp        = IonizadorConfig::PID_KP_PADRAO;
float pidKi        = IonizadorConfig::PID_KI_PADRAO;
float pidKd        = IonizadorConfig::PID_KD_PADRAO;
float pidINominalA = IonizadorConfig::PID_INOMINAL_PADRAO_A;
float pidIntegral = 0.0f;
unsigned long msUltimoPid = 0;

#if FIRMWARE_ENGENHARIA
// Teste A/B de bancada: suspende o PID (malha aberta) sem tocar nos ganhos.
// Carregado da NVS APENAS em firmware de Engenharia; produção é sempre malha fechada.
bool pidMalhaAbertaTeste = false;

// Strobe dos LEDs de status/falha (teste de saídas na bancada, não-bloqueante)
bool engStrobeAtivo = false;
bool engStrobeFase = false;
unsigned long msUltimoStrobe = 0;
#endif

// ============================================================================
// LIMPEZA DE ELETRODOS (substitui o antigo "Modo Choque")
// Corrente elevada REGULADA pelo PID (LIMPEZA_INOM_A) por tempo curto, com
// esquema de polaridade 1:2:1: 25% no polo atual → 50% invertido → 25% no polo
// atual, terminando SEMPRE na polaridade original (sessão "transparente" para
// a contabilidade anti-desgaste). Frente ácida dissolve o CaCO3 do cátodo;
// frente alcalina + H2 reduz/exfolia o filme de óxido do ânodo.
// ============================================================================
bool modoLimpezaAtivo = false;  // limpeza única (manual/agenda) solicitada/em curso
bool modoManualFuncaoAtiva = false;   // Função Manual (ionizador) ativada em qualquer modo principal
uint8_t limpezaDuracaoMin = IonizadorConfig::LIMPEZA_DURACAO_PADRAO_MIN;
unsigned long msInicioLimpeza = 0;
ModoOperacao modoOrigemLimpeza = ModoOperacao::MANUAL;
float limpezaInomA = IonizadorConfig::LIMPEZA_INOM_PADRAO_A;
uint8_t purgaJanelaMin = IonizadorConfig::PURGA_JANELA_PADRAO_MIN;
uint8_t purgaModo = IonizadorConfig::PURGA_MODO_PADRAO;

// Sessão efetiva 1:2:1 (inicia quando o sistema entra em RUNNING)
// Balanceamento de limpeza: eletrodo devido na próxima execução bem-sucedida.
// Default: eletrodo A (direta). Carregado da NVS no setup().
bool proximoEletrodoLimpezaDireta = true;

bool limpezaSessaoAtiva = false;
uint8_t limpezaFase = 0;              // 1, 2 ou 3 (0 = inativa)
uint8_t limpezaFasePendente = 0;      // fase a assumir após o dead-time em curso
bool limpezaAguardandoFlip = false;   // dead-time de inversão em curso pela sessão
bool limpezaPolaridadeInicial = true; // polaridade no início da sessão
bool limpezaOrigemManual = false;     // sessão iniciada pelo botão/API manual
bool limpezaPararAoTerminar = false;  // (manual a partir do repouso) desliga ao final
bool limpezaRestaurarAposFlip = false;
uint32_t limpezaFase1Ms = 0, limpezaFase2Ms = 0, limpezaFase3Ms = 0;
uint32_t limpezaSessaoTotalMs = 0;
unsigned long msInicioFaseLimpeza = 0;
bool limpezaPendAgenda = false;       // purga pedida pela agenda semanal
bool limpezaPendManual = false;       // limpeza pedida manualmente
int8_t limpezaUltimoDia = -1;         // último dia da semana com purga (PURGA_MODO 1)

// --- Modo "Acompanha a Bomba" e limpeza periódica (persistidos na NVS) ---
uint8_t modoAcompanhaCorrentePct = IonizadorConfig::MODO_ACOMPANHA_CORRENTE_PCT_PADRAO;
float limpezaIntervaloHoras = IonizadorConfig::LIMPEZA_INTERVALO_HORAS_PADRAO;
float horasDesdeLimpeza = 0.0f;   // horas de ionização acumuladas desde a última limpeza

// --- Histerese da agenda: janela "consumida" por override manual ---
int8_t agendaJanelaConsumidaDia = -1;
int8_t agendaJanelaConsumidaSlot = -1;
bool bombaLigadaPorAgenda = false;   // bomba ligada por janela "somente bomba" da agenda
bool modoTransicaoPendente = false;
ModoUsuario modoTransicaoDestino = ModoUsuario::ACOMPANHA_BOMBA;
bool modoTransicaoPurgaPendente = false;

// Controle de Corrente Contínua (LD24AJTA / Buck Driver) e DRV8871
bool polaridadeDireta = true; // true = IN1 ativo (100%), false = IN2 ativo (100%)
bool emDeadTimeInversao = false;
unsigned long msInicioDeadTime = 0;

// Inversão automática anti-desgaste: baseada em TEMPO DE IONIZAÇÃO acumulado
uint32_t inversaoIntervaloSeg = IonizadorConfig::INVERSAO_INTERVALO_PADRAO_S; // tempo máximo (NVS)
float alvoCargaAh = IonizadorConfig::INVERSAO_CARGA_ALVO_AH;                 // carga alvo por sentido (NVS)
float cargaAcumuladaAh = 0.0f;           // carga transferida no sentido atual (Ah)
unsigned long msIonizacaoAcumulada = 0;  // tempo ionizando desde a última inversão
unsigned long msUltimoTickIonizacao = 0;

uint8_t correnteTargetPct = 0; // 0% a 100% de corrente contínua
uint8_t correnteRampaPct = 0;  // setpoint interpolado da FSM; separado da saída PWM
uint8_t correnteAtualPct = 0;
uint8_t potenciaManualPct = 100;

// Horímetro e Dimensionamento
float horasAtivasIonizacao = 0.0f;
uint32_t volumePiscinaLitros = IonizadorConfig::VOLUME_PISCINA_PADRAO_L;
bool volumeDefinido = false; // true depois que o usuário salvou o volume explicitamente
unsigned long msUltimoAcumuloHorimetro = 0;

// ---- Dosagem de Cobre: modelo Faraday + decaimento + histórico de medições ----
float cuEficiencia = IonizadorConfig::CU_EFICIENCIA_PADRAO;      // fração da carga que vira Cu2+ dissolvido
float cuDecaimentoPctDia = IonizadorConfig::CU_DECAY_PADRAO_PCT_DIA; // perda diária estimada (auto-ajustada)
uint8_t decayAutoMedicoes = 0;         // nº de auto-ajustes de decaimento aplicados
float massaCuAcumuladaG = 0.0f;        // massa total de Cu dissolvida (vida útil)
float cuCargaDesdeMedidaAh = 0.0f;     // carga integrada desde a última medição do usuário
float ppmUltimaMedida = -1.0f;         // última medição do kit de teste (-1 = nenhuma)
uint32_t cuMedidaEpoch = 0;            // epoch da última medição (0 = inválido)
uint32_t cuMedidaUptime = 0;           // uptime da última medição
RegistroCobre historicoCobre[IonizadorConfig::CU_HISTORICO_MAX];
uint8_t cuHistInd = 0, cuHistTotal = 0;

// Intertravamento de Bomba Auxiliar (GPIO 26 - Active-Low)
bool bombaLigada = false;
unsigned long msInicioFaseBomba = 0; // início das fases WAIT_PUMP_PRE / WAIT_PUMP_POST
unsigned long msInicioProbe = 0;     // início das fases PROBING_OVERCURRENT / WAIT_VOLTAGE_STABILIZATION

// Detecção da bomba externa (opto PC817, GPIO 33) e feedback do relé
bool bombaSenseBruta = false;        // leitura instantânea (LOW = 110/220VAC presente)
bool bombaExternaLigada = false;     // estado filtrado pelo debounce de 400 ms
unsigned long msReleSemConfirmacao = 0;

// Sensor térmico do terminal (fluxo indireto, NTC lado seco GPIO 34)
float sensorTempTerminalC = 25.0f;
float taxaTempTerminalCMin = 0.0f;
bool fluxoTermicoInvalido = false;
bool sensorTermHabilitado = true;    // efetivado a cada ciclo por configPerifericos.sensor_temp_ativo

// Temporizações Não-Bloqueantes
unsigned long msInicioBoot = 0;
unsigned long msUltimaRampa = 0;
unsigned long msUltimaLeituraSensores = 0;
unsigned long msUltimoLoopProtecoes = 0;
unsigned long msUltimoSalvamentoNVS = 0;

// Watchdog de Rede Refinado
bool jaConectouRoteadorAlgumaVez = false;
unsigned long msUltimaConexaoOk = 0;
unsigned long msInicioDesconexao = 0;
unsigned long msQuedaAcumulada = 0; // tempo total sem rede acumulado entre reboots (persistido na NVS)

// ============================================================================
// HORÁRIO E AGENDA SEMANAL (NTP + relógio interno, agendador de janelas)
// ============================================================================
unsigned long msUltimoSalvamentoHorario = 0;
unsigned long msUltimaChecagemAgenda = 0;
int8_t agendaDiaAtivo = -1;    // dia da semana da janela em curso (-1 = nenhuma)
int8_t agendaJanelaAtiva = -1; // índice da janela em curso (-1 = nenhuma)
bool agendaRodando = false;    // true quando a AGENDA iniciou a ionização atual
unsigned long msUltimaTentativaReconexao = 0;
bool watchdogSuspensoPorTempo = false;

// Configuração do eletrodo (calculadora de Engenharia, persistida NVS)
float eletrodoDiamMm = 15.875f;  // 5/8" (bitola comercial recomendada p/ grandes volumes)
float eletrodoCompMm = 150.0f;   // comprimento imerso
uint8_t eletrodoPares = 1;

// Registro de Falha Ativa
const char* codigoFalhaAtiva = nullptr;
const char* mensagemFalhaAtiva = nullptr;

// Histórico Circular de Falhas para Auditoria (20 registros)
RegistroFalhaAuditoria historicoFalhas[IonizadorConfig::MAX_HISTORICO_FALHAS];
uint8_t indiceHistoricoFalhas = 0;
uint8_t totalFalhasRegistradas = 0;

// Programação Semanal: 7 Dias x 6 Janelas
JanelaOperacao agendaSemanal[7][IonizadorConfig::MAX_JANELAS_POR_DIA];
