#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <Wire.h>
#include <time.h>
#include <sys/time.h>
#include <string.h>
#include <stdlib.h>
#include <esp_task_wdt.h>
#include <esp_arduino_version.h>
#include "config.h"
#include "web_pages.h"

// ============================================================================
// IONIZADOR SMART V1 — FIRMWARE DE PRODUÇÃO ESP32
// Hardware: Módulo LD24AJTA (Protótipo) / Driver Buck + DRV8871 + INA226
// Topologia: Corrente Contínua Pura (sem PWM na água) + Reversão 0 Hz na Ponte H
// Segurança Elétrica: Zero strapping pins em periféricos de acionamento
// Conectividade: Watchdog Inteligente (15m a 48h pós-STA, inativo em AP, cessa >48h)
// ============================================================================

enum class ModoOperacao {
    MANUAL,
    SEMANAL,
    CHOQUE
};

// Modo de operação escolhido pelo usuário (persistido na NVS). É separado de
// ModoOperacao, que é apenas o rótulo da ORIGEM da run atual (auditoria/limpeza).
enum class ModoUsuario {
    ACOMPANHA_BOMBA, // default: segue a energização (timer externo em paralelo)
    AGENDADO,        // opera apenas nas janelas semanais habilitadas
    MANUAL           // opera somente por comando manual explícito
};

enum class SystemState {
    BOOT_WAIT,
    OFF,
    WAIT_PUMP_PRE,
    RUNNING,
    RAMP_UP,
    RAMP_DOWN,
    WAIT_PUMP_POST,
    OVERTEMP_HOLD,
    PROBING_OVERCURRENT,
    WAIT_VOLTAGE_STABILIZATION,
    FAULT
};

// ============================================================================
// VARIÁVEIS GLOBAIS DE ESTADO E PERIFÉRICOS
// ============================================================================

WebServer server(80);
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
float pidErroAnterior = 0.0f;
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
bool modoManualAtivo = false;   // controle manual ligado (mutuamente exclusivo com a Limpeza)
uint8_t limpezaDuracaoMin = IonizadorConfig::LIMPEZA_DURACAO_PADRAO_MIN;
unsigned long msInicioLimpeza = 0;
ModoOperacao modoOrigemLimpeza = ModoOperacao::MANUAL;
float limpezaInomA = IonizadorConfig::LIMPEZA_INOM_PADRAO_A;
uint8_t purgaJanelaMin = IonizadorConfig::PURGA_JANELA_PADRAO_MIN;
uint8_t purgaModo = IonizadorConfig::PURGA_MODO_PADRAO;

// Sessão efetiva 1:2:1 (inicia quando o sistema entra em RUNNING)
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
uint8_t correnteAtualPct = 0;
uint8_t potenciaManualPct = 100;

// Horímetro e Dimensionamento
float horasAtivasIonizacao = 0.0f;
uint32_t volumePiscinaLitros = IonizadorConfig::VOLUME_PISCINA_PADRAO_L;
bool volumeDefinido = false; // true depois que o usuário salvou o volume explicitamente
unsigned long msUltimoAcumuloHorimetro = 0;

// ---- Dosagem de Cobre: modelo Faraday + decaimento + histórico de medições ----
float cuEficiencia = IonizadorConfig::CU_EFICIENCIA_PADRAO;      // fração da carga que vira Cu2+ dissolvido
float cuDecaimentoPctDia = IonizadorConfig::CU_DECAY_PADRAO_PCT_DIA; // perda diária estimada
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

// Registro de Falha Ativa
const char* codigoFalhaAtiva = nullptr;
const char* mensagemFalhaAtiva = nullptr;

// Histórico Circular de Falhas para Auditoria (20 registros)
RegistroFalhaAuditoria historicoFalhas[IonizadorConfig::MAX_HISTORICO_FALHAS];
uint8_t indiceHistoricoFalhas = 0;
uint8_t totalFalhasRegistradas = 0;

// Programação Semanal: 7 Dias x 6 Janelas
JanelaOperacao agendaSemanal[7][IonizadorConfig::MAX_JANELAS_POR_DIA];

// Buffer Estático Global para Respostas JSON (Zero Fragmentação de Heap)
char jsonBufferEstatico[IonizadorConfig::BUFFER_JSON_ESTATICO_BYTES];

// ============================================================================
// PARSING JSON TOLERANTE (buffers fixos — sem uso de String, evita fragmentação)
// ============================================================================

// Localiza o valor de uma chave (após ':'), pulando espaços. Retorna nullptr se ausente.
static const char* jsonLocalizar(const char* corpo, const char* chave) {
    if (!corpo || !chave) return nullptr;
    char alvo[48];
    snprintf(alvo, sizeof(alvo), "\"%s\"", chave);
    const char* p = strstr(corpo, alvo);
    if (!p) return nullptr;
    p += strlen(alvo);
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (*p != ':') return nullptr;
    p++;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    return p;
}

static long jsonInteiro(const char* corpo, const char* chave, long padrao) {
    const char* v = jsonLocalizar(corpo, chave);
    if (!v) return padrao;
    char* fim = nullptr;
    long r = strtol(v, &fim, 10);
    return (fim == v) ? padrao : r;
}

static float jsonDecimal(const char* corpo, const char* chave, float padrao) {
    const char* v = jsonLocalizar(corpo, chave);
    if (!v) return padrao;
    char* fim = nullptr;
    float r = strtof(v, &fim);
    return (fim == v) ? padrao : r;
}

// Booleano: -1 = ausente, 0 = falso, 1 = verdadeiro (aceita true/false e 1/0).
static int jsonBooleano(const char* corpo, const char* chave) {
    const char* v = jsonLocalizar(corpo, chave);
    if (!v) return -1;
    if (strncmp(v, "true", 4) == 0) return 1;
    if (strncmp(v, "false", 5) == 0) return 0;
    if (*v == '1') return 1;
    if (*v == '0') return 0;
    return -1;
}

// Copia o valor de texto (entre aspas) para 'out'. Retorna true se encontrou.
static bool jsonTexto(const char* corpo, const char* chave, char* out, size_t outSize) {
    const char* v = jsonLocalizar(corpo, chave);
    if (!v || *v != '"') return false;
    v++;
    size_t i = 0;
    while (*v && *v != '"' && i < outSize - 1) out[i++] = *v++;
    out[i] = '\0';
    return true;
}

// ============================================================================
// SEGURANÇA DA API: autenticação básica (S1) + verificação de origem anti-CSRF (S4)
// ============================================================================

// Exige autenticação HTTP Basic. Se falhar, envia o desafio 401 e retorna false.
static bool autenticado() {
    if (server.authenticate(IonizadorConfig::API_USER, apiSenha.c_str())) return true;
    server.requestAuthentication();
    return false;
}

// Bloqueia requisições cross-site. Se houver cabeçalho Origin, ele deve casar com o host.
// Navegadores enviam Origin em requisições POST (inclusive cross-site/CSRF); clientes
// diretos não enviam e ficam cobertos pela autenticação.
static bool origemConfiavel() {
    String origem = server.header("Origin");
    if (origem.length() == 0) return true;
    return origem.indexOf(server.hostHeader()) >= 0;
}

// ============================================================================
// PROTÓTIPOS DE FUNÇÕES
// ============================================================================
void inicializarHardware();
void inicializarLEDC();
void inicializarINA226();
void lerINA226(float &tensao, float &corrente);
bool verificarTaxaFalhasI2C();
void atualizarLeiturasSensores();
void atualizarRampaCorrente();
void atualizarTempoIonizacao();
void aplicarSaidaPotencia(uint8_t nivelPct);
void verificarProtecoes();
void registrarFalha(const char* codigo, const char* motivo);
void aplicarResetFalha();
void ligarBombaAux();
void desligarBombaAux();
void solicitarInicioIonizacao(bool bombaAuxAtiva);
bool horaValida();
void gerenciarHorario();
void atualizarAgendaSemanal();
const char* nomeModoUsuario(ModoUsuario m);
bool agendaJanelaAberta(int &diaOut, int &slotOut);
void aplicarModoUsuario(bool noBoot);
void verificarLimpezaPeriodica();
bool parsearAgendaJSON(const char* corpo);
void acumularHorimetro();
void gerenciarConectividadeRede();
void gerenciarAP();
void verificarResetFabrica();
void setupServidorWeb();
static void pidResetar(); // zera o integral/derivada do PID (definida na seção do controlador)
#if FIRMWARE_ENGENHARIA
void atualizarStrobeLeds();
#endif

// ============================================================================
// INICIALIZAÇÃO E HARDWARE SEGURO
// ============================================================================

void inicializarHardware() {
    // 1. Relé da Bomba (Active-Low): define estado DESLIGADO antes de habilitar como saída
    // para eliminar qualquer repique ou acionamento transitório no boot
    digitalWrite(IonizadorConfig::PIN_RELE_BOMBA, IonizadorConfig::RELE_BOMBA_NIVEL_DESLIGADO);
    pinMode(IonizadorConfig::PIN_RELE_BOMBA, OUTPUT);

    // 2. Sinalização Visual (LEDs)
    // GPIO 23: LED Status Verde (Livre de strapping pins)
    digitalWrite(IonizadorConfig::PIN_LED_STATUS, LOW);
    pinMode(IonizadorConfig::PIN_LED_STATUS, OUTPUT);

    // GPIO 4: LED Alarme Vermelho
    digitalWrite(IonizadorConfig::PIN_LED_FALHA, LOW);
    pinMode(IonizadorConfig::PIN_LED_FALHA, OUTPUT);

    // 3. Entrada de Sensor (temperatura — OPCIONAL via aba Configuração)
    pinMode(IonizadorConfig::PIN_SENSOR_TEMP, INPUT);
    // 4. Conversor analogico explicito: resolucao 12 bits + atencao de 11 dB
    // (faixa util ~0-3,1 V) - configuracao deterministica para a conversao
    // ratiometrica do NTC (nao depender do default do core)
    analogReadResolution(12);
    analogSetPinAttenuation(IonizadorConfig::PIN_SENSOR_TEMP, ADC_11db);
}

void inicializarLEDC() {
    // 0. Estado seguro definido pelo FIRMWARE antes do attach (mesma convencao do
    // rele: nivel DESLIGADO antes de OUTPUT) - complementa os pull-downs externos
    // de 10 kOhm, que sao a protecao primaria durante boot/reset do SoC.
    // GPIO 18/19: ponte H em coast; GPIO 25: buck em 0%; GPIO 27: reservado.
    digitalWrite(IonizadorConfig::PIN_DRV8871_IN1, LOW);
    pinMode(IonizadorConfig::PIN_DRV8871_IN1, OUTPUT);
    digitalWrite(IonizadorConfig::PIN_DRV8871_IN2, LOW);
    pinMode(IonizadorConfig::PIN_DRV8871_IN2, OUTPUT);
    digitalWrite(IonizadorConfig::PIN_BUCK_CORRENTE_CTRL, LOW);
    pinMode(IonizadorConfig::PIN_BUCK_CORRENTE_CTRL, OUTPUT);
    digitalWrite(IonizadorConfig::PIN_BUCK_FUTURO_CTRL, LOW);
    pinMode(IonizadorConfig::PIN_BUCK_FUTURO_CTRL, OUTPUT);

    // API LEDC do Arduino-ESP32 3.x: ledcSetup/ledcAttachPin foram REMOVIDOS.
    // ledcAttachChannel(pino, freq, resolucao, canal) configura timer+canal e anexa o pino.
    // 1. Canais LEDC para as entradas da Ponte H DRV8871 (Comutação Estática a 0 Hz)
    bool canalPotenciaOk = true;
    if (!ledcAttachChannel(IonizadorConfig::PIN_DRV8871_IN1, IonizadorConfig::PWM_FREQ_HZ,
                           IonizadorConfig::PWM_RESOLUTION, IonizadorConfig::LEDC_CH_IN1)) {
        canalPotenciaOk = false;
        Serial.println("[LEDC] FALHA: nao anexou PIN_DRV8871_IN1 (canal IN1).");
    }
    if (!ledcAttachChannel(IonizadorConfig::PIN_DRV8871_IN2, IonizadorConfig::PWM_FREQ_HZ,
                           IonizadorConfig::PWM_RESOLUTION, IonizadorConfig::LEDC_CH_IN2)) {
        canalPotenciaOk = false;
        Serial.println("[LEDC] FALHA: nao anexou PIN_DRV8871_IN2 (canal IN2).");
    }

    // 2. Canal LEDC de 20 kHz para o pino DIM do módulo LD24AJTA / Driver Buck (Protótipo)
    if (!ledcAttachChannel(IonizadorConfig::PIN_BUCK_CORRENTE_CTRL, IonizadorConfig::PWM_BUCK_FREQ_HZ,
                           IonizadorConfig::PWM_RESOLUTION, IonizadorConfig::LEDC_CH_BUCK_CTRL)) {
        canalPotenciaOk = false;
        Serial.println("[LEDC] FALHA: nao anexou PIN_BUCK_CORRENTE_CTRL (canal BUCK_CTRL).");
    }

    // 3. Canal LEDC de 50 kHz reservado para o conversor Buck dedicado (Circuito Final)
    if (!ledcAttachChannel(IonizadorConfig::PIN_BUCK_FUTURO_CTRL, IonizadorConfig::PWM_BUCK_FUTURO_FREQ_HZ,
                           IonizadorConfig::PWM_RESOLUTION, IonizadorConfig::LEDC_CH_BUCK_FUTURO)) {
        Serial.println("[LEDC] AVISO: nao anexou PIN_BUCK_FUTURO_CTRL (canal reservado BUCK_FUTURO).");
    }

    if (!canalPotenciaOk) {
        // Nenhum comando de potencia pode ser emitido com canal de comando morto:
        // latch FAULT visivel na UI/auditoria e bloqueio permanente da saida.
        ledcPotenciaOk = false;
        Serial.println("[LEDC] ESTAGIO DE POTENCIA BLOQUEADO: falha de inicializacao LEDC.");
        registrarFalha("E_LEDC_INIT", "Canal LEDC de potencia (IN1/IN2/Buck) nao anexado");
        return;
    }

    // Inicializa todas as saídas de comutação em 0 (Nível baixo garantido pelos pull-downs de 10k)
    // ledcWrite no core 3.x atua por PINO; para escrever por CANAL use ledcWriteChannel.
    ledcWriteChannel(IonizadorConfig::LEDC_CH_IN1, 0);
    ledcWriteChannel(IonizadorConfig::LEDC_CH_IN2, 0);
    ledcWriteChannel(IonizadorConfig::LEDC_CH_BUCK_CTRL, 0);
    ledcWriteChannel(IonizadorConfig::LEDC_CH_BUCK_FUTURO, 0);
}

void recoverI2CBus() {
    Wire.end();
    pinMode(IonizadorConfig::PIN_I2C_SDA, INPUT_PULLUP);
    pinMode(IonizadorConfig::PIN_I2C_SCL, OUTPUT);

    // 9 pulsos no pino SCL para liberar qualquer periférico que esteja retendo a linha SDA em nível baixo
    for (uint8_t i = 0; i < 9; i++) {
        digitalWrite(IonizadorConfig::PIN_I2C_SCL, HIGH);
        delayMicroseconds(10);
        digitalWrite(IonizadorConfig::PIN_I2C_SCL, LOW);
        delayMicroseconds(10);
    }

    // Condição de STOP I2C: transição de LOW para HIGH em SDA com SCL em nível alto
    pinMode(IonizadorConfig::PIN_I2C_SDA, OUTPUT);
    digitalWrite(IonizadorConfig::PIN_I2C_SDA, LOW);
    digitalWrite(IonizadorConfig::PIN_I2C_SCL, HIGH);
    delayMicroseconds(10);
    digitalWrite(IonizadorConfig::PIN_I2C_SDA, HIGH);
    delayMicroseconds(10);

    // Reconfigura pinos para modo I2C nativo
    Wire.begin(IonizadorConfig::PIN_I2C_SDA, IonizadorConfig::PIN_I2C_SCL);
    Wire.setClock(400000);
    Serial.println("[I2C HEARTBEAT] Procedimento de recuperação de barramento concluído (9 pulsos de clock em SCL).");
}

void inicializarINA226() {
    Wire.begin(IonizadorConfig::PIN_I2C_SDA, IonizadorConfig::PIN_I2C_SCL);
    Wire.setClock(400000); // Fast Mode 400 kHz

    // Configura o INA226 (0x4527): média de 16 amostras, conversão 1,1 ms no
    // shunt e 332 µs no bus - tempo total de conversão ~23 ms (adequado a 10 Hz)
    Wire.beginTransmission(IonizadorConfig::INA226_I2C_ADDR);
    Wire.write(0x00); // Configuration Register
    Wire.write(0x45); // MSB
    Wire.write(0x27); // LSB
    Wire.endTransmission();

    // Verificação de identidade do dispositivo (Manufacturer ID = 0x5449 "TI")
    // Evita aceitar dados de um dispositivo errado que responda em 0x40.
    Wire.beginTransmission(IonizadorConfig::INA226_I2C_ADDR);
    Wire.write(0xFE); // Manufacturer ID
    if (Wire.endTransmission(false) == 0 &&
        Wire.requestFrom((uint8_t)IonizadorConfig::INA226_I2C_ADDR, (uint8_t)2) == 2) {
        uint16_t mfg = (Wire.read() << 8) | Wire.read();
        inaManufacturerId = mfg; // guardado para diagnóstico da página de Engenharia
        if (mfg != 0x5449) {
            Serial.printf("[I2C] AVISO: Manufacturer ID inesperado (0x%04X) no endereco 0x40.\n", mfg);
        } else {
            inaIdentificadoNoBoot = true;
            Serial.println("[I2C] INA226 identificado com sucesso (Manufacturer ID 0x5449).");
        }
    } else {
        Serial.println("[I2C] AVISO: INA226 nao respondeu a leitura de identidade no boot.");
    }
}

bool tentarLeituraBrutaINA226(float &tensao, float &corrente) {
    // 1. Leitura do Bus Voltage (Registrador 0x02, LSB = 1.25 mV)
    Wire.beginTransmission(IonizadorConfig::INA226_I2C_ADDR);
    Wire.write(0x02);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom((uint8_t)IonizadorConfig::INA226_I2C_ADDR, (uint8_t)2) != 2) return false;

    int16_t rawBus = (Wire.read() << 8) | Wire.read();
    tensao = rawBus * 0.00125f;

    // 2. Leitura do Shunt Voltage (Registrador 0x01, LSB = 2.5 uV)
    Wire.beginTransmission(IonizadorConfig::INA226_I2C_ADDR);
    Wire.write(0x01);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom((uint8_t)IonizadorConfig::INA226_I2C_ADDR, (uint8_t)2) != 2) return false;

    int16_t rawShunt = (Wire.read() << 8) | Wire.read();
    float vShunt = rawShunt * 0.0000025f;
    corrente = fabsf(vShunt / IonizadorConfig::INA226_SHUNT_OHM);

    return true;
}

// Registra uma leitura I2C bem-sucedida e atualiza os marcadores de frescor/variação.
static void confirmarLeituraSensorValida(float tensao, float corrente) {
    leituraSensorValida = true;
    msUltimaLeituraValida = millis();

    // Detecção de leitura CONGELADA: se o par V/I vier bit-exato e repetido com
    // potência aplicada por tempo excessivo, o registrador do INA226 está travado.
    if (tensao != ultimaTensaoConfiavel || corrente != ultimaCorrenteConfiavel) {
        ultimaTensaoConfiavel = tensao;
        ultimaCorrenteConfiavel = corrente;
        msUltimaMudancaSensor = millis();
    }
}

void lerINA226(float &tensao, float &corrente) {
    // Registra a amostra (sucesso ou falha) na janela deslizante de diagnóstico
    amostrasJanelaI2C++;

    if (tentarLeituraBrutaINA226(tensao, corrente)) {
        falhasConsecutivasI2C = 0;
        confirmarLeituraSensorValida(tensao, corrente);
        verificarTaxaFalhasI2C();
        return;
    }

    // Leitura falhou: incrementa o heartbeat de falhas consecutivas e a janela
    falhasConsecutivasI2C++;
    falhasJanelaI2C++;
    leituraSensorValida = false;
    Serial.printf("[I2C HEARTBEAT] Falha na comunicacao com o INA226 (%d/%d falhas consecutivas)\n",
                  falhasConsecutivasI2C, IonizadorConfig::I2C_HEARTBEAT_MAX_FAILURES);

    // Mantém os últimos valores válidos (tensao/corrente são referências para
    // sensorTensaoV/sensorCorrenteA — não sobrescrever evita inserir dados falsos)
    tensao = sensorTensaoV;
    corrente = sensorCorrenteA;

    // Condições de bloqueio: falhas consecutivas, barramento instável na janela
    // ou dados obsoletos por tempo excessivo (cobre falha intermitente).
    bool dadosObsoletos = (millis() - msUltimaLeituraValida > IonizadorConfig::I2C_DADOS_OBSOLETOS_MS);
    bool instavel = verificarTaxaFalhasI2C();

    if (falhasConsecutivasI2C >= IonizadorConfig::I2C_HEARTBEAT_MAX_FAILURES || dadosObsoletos || instavel) {
        // Tenta recuperar o barramento via firmware disparando 9 pulsos de clock
        recoverI2CBus();

        // Tenta nova leitura após recuperação
        if (tentarLeituraBrutaINA226(tensao, corrente)) {
            falhasConsecutivasI2C = 0;
            confirmarLeituraSensorValida(tensao, corrente);
            Serial.println("[I2C HEARTBEAT] Comunicacao restabelecida com sucesso apos recuperacao de clock!");
            return;
        }

        // Se persistir com falha, bloqueia o sistema em E_I2C_FAILURE com corte de potência imediato
        registrarFalha("E_I2C_FAILURE", "Falha de comunicacao I2C persistente no INA226");
    }
}

// Avalia a janela deslizante de amostras I2C. Retorna true se a taxa de falhas
// ultrapassar o limiar (barramento instável, mesmo com sucessos esporádicos).
bool verificarTaxaFalhasI2C() {
    unsigned long agora = millis();
    if (msInicioJanelaI2C == 0) msInicioJanelaI2C = agora;
    if (agora - msInicioJanelaI2C < IonizadorConfig::I2C_JANELA_DIAGNOSTICO_MS) {
        return false;
    }

    bool instavel = (amostrasJanelaI2C > 0) &&
                    ((uint32_t)falhasJanelaI2C * 100U / amostrasJanelaI2C >= IonizadorConfig::I2C_TAXA_FALHA_LIMIAR_PCT);

    msInicioJanelaI2C = agora;
    amostrasJanelaI2C = 0;
    falhasJanelaI2C = 0;
    return instavel;
}

// ============================================================================
// MÁQUINAS DE ESTADO NÃO-BLOQUEANTES
// ============================================================================

PerifericosConfig obterPerifericosAtivos() {
    return configPerifericos; // mesma configuração para Manual e Semanal
}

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

void atualizarLeiturasSensores() {
    if (millis() - msUltimaLeituraSensores < 100) return; // 10 Hz
    msUltimaLeituraSensores = millis();

    lerINA226(sensorTensaoV, sensorCorrenteA);

    // Detecção de leitura congelada: com potência aplicada, um par V/I bit-exato
    // sem variação por tempo excessivo indica registrador travado do INA226.
    // O baseline é reiniciado no instante em que a potência passa a ser aplicada.
    bool potenciaAtiva = saidaPotenciaHabilitada && correnteAtualPct > 0;
    if (potenciaAtiva && !potenciaEstavaAtiva) {
        msUltimaMudancaSensor = millis();
    }
    potenciaEstavaAtiva = potenciaAtiva;

    if (leituraSensorValida && potenciaAtiva &&
        (millis() - msUltimaMudancaSensor >= IonizadorConfig::SENSOR_FREEZE_TIMEOUT_MS)) {
        leituraSensorValida = false;
        registrarFalha("E_SENSOR_FREEZE", "Leitura do INA226 congelada com potencia aplicada");
        return; // não propaga dados suspeitos para os cálculos
    }

    // Consulta configuração do modo ativo (Manual vs Semanal)
    PerifericosConfig per = obterPerifericosAtivos();
    sensorTempHabilitado = per.sensor_temp_ativo;

    // Leitura da Temperatura (Opcional com Fallback Neutro a 25.0 °C)
    if (sensorTempHabilitado) {
        int rawTemp = analogRead(IonizadorConfig::PIN_SENSOR_TEMP);
        bool tempPlausivel = false;
        sensorTemperaturaC = calcularTempNTC_C(rawTemp, tempPlausivel);
        // Plausibilidade: leitura nos extremos indica sensor aberto/curto-circuito
        sensorTempInvalido = !tempPlausivel; // extremos do ADC ou T fora da faixa calculada
    } else {
        sensorTemperaturaC = IonizadorConfig::TEMP_FALLBACK_PADRAO_C;
        sensorTempInvalido = false;
    }

    // Monitoramento da Resistividade da Célula (R = V / I)
    if (sensorCorrenteA >= IonizadorConfig::RESISTIVIDADE_CORRENTE_MIN_A && sensorTensaoV > 3.0f) {
        resistividadeOhm = sensorTensaoV / sensorCorrenteA;

        // Atualização da Média Móvel Exponencial (EMA)
        resistividadeMediaOhm = (resistividadeMediaOhm * (1.0f - IonizadorConfig::RESISTIVIDADE_ALPHA_MEDIA)) +
                                (resistividadeOhm * IonizadorConfig::RESISTIVIDADE_ALPHA_MEDIA);

        // Desvio percentual em relação à média de referência
        if (resistividadeMediaOhm > 0.01f) {
            divergenciaResistividadePct = (fabsf(resistividadeOhm - resistividadeMediaOhm) / resistividadeMediaOhm) * 100.0f;
            alarmeResistividadeDivergente = (divergenciaResistividadePct > IonizadorConfig::RESISTIVIDADE_DIVERGENCIA_LIMIAR_PCT);
        }
    } else {
        resistividadeOhm = 0.0f;
        divergenciaResistividadePct = 0.0f;
    }
}

// Funções do Modo Choque
// ============================================================================
// SEQUENCIAMENTO DA BOMBA AUXILIAR
// Ligar: bomba ON -> aguarda pré-fluxo -> ionização ON.
// Parar: ionização a zero -> aguarda purga -> bomba OFF.
// ============================================================================
void ligarBombaAux() {
    bombaLigada = true;
    digitalWrite(IonizadorConfig::PIN_RELE_BOMBA, IonizadorConfig::RELE_BOMBA_NIVEL_LIGADO);
}

void desligarBombaAux() {
    bombaLigada = false;
    digitalWrite(IonizadorConfig::PIN_RELE_BOMBA, IonizadorConfig::RELE_BOMBA_NIVEL_DESLIGADO);
}

// Inicia a ionização respeitando o atraso de pré-fluxo da bomba.
// Se a bomba já estiver ligada / o sistema já em operação, apenas ajusta o alvo.
void solicitarInicioIonizacao(bool bombaAuxAtiva) {
    // Já em sequência de partida ou em espera térmica: não reiniciar
    if (estadoSistema == SystemState::WAIT_PUMP_PRE ||
        estadoSistema == SystemState::PROBING_OVERCURRENT ||
        estadoSistema == SystemState::WAIT_VOLTAGE_STABILIZATION ||
        estadoSistema == SystemState::OVERTEMP_HOLD) {
        return;
    }

    bool jaEmOperacao = bombaLigada ||
                        estadoSistema == SystemState::RUNNING ||
                        estadoSistema == SystemState::RAMP_UP ||
                        estadoSistema == SystemState::RAMP_DOWN;
    if (jaEmOperacao) {
        estadoSistema = SystemState::RAMP_UP; // apenas ajuste de nível
        return;
    }

    // Nova sessão de ionização: reinicia o ciclo de inversão de polaridade
    msIonizacaoAcumulada = 0;
    cargaAcumuladaAh = 0.0f;

    if (bombaAuxAtiva) {
        ligarBombaAux();
        msInicioFaseBomba = millis();
        estadoSistema = SystemState::WAIT_PUMP_PRE;
        Serial.printf("[SEQ] Bomba ligada. Aguardando %us antes de ionizar...\n",
                      (unsigned)tempoPreFluxoS);
    } else {
        // Sem bomba auxiliar: inicia direto pela sondagem de sobrecorrente
        correnteAtualPct = IonizadorConfig::PROBE_PWM_PERCENT;
        msInicioProbe = millis();
        estadoSistema = SystemState::PROBING_OVERCURRENT;
    }
}

// Registra evento informativo no histórico circular de auditoria (SEM alterar o estado;
// ao contrário de registrarFalha, não latcheia FAULT nem corta potência)
void registrarEventoAuditoria(const char* codigo, const char* motivo) {
    RegistroFalhaAuditoria &reg = historicoFalhas[indiceHistoricoFalhas];
    reg.timestamp_s = (uint32_t)(millis() / 1000);
    snprintf(reg.codigo, sizeof(reg.codigo), "%s", codigo);
    snprintf(reg.motivo, sizeof(reg.motivo), "%s", motivo);
    reg.tensao_v = sensorTensaoV;
    reg.corrente_a = sensorCorrenteA;
    reg.temperatura_c = sensorTemperaturaC;
    reg.resistividade_ohm = resistividadeOhm;
    reg.fluxo_detectado = true; // fluxostato removido: campo mantido por compatibilidade
    reg.modo_operacao = (uint8_t)modoAtivo;
    indiceHistoricoFalhas = (indiceHistoricoFalhas + 1) % IonizadorConfig::MAX_HISTORICO_FALHAS;
    if (totalFalhasRegistradas < IonizadorConfig::MAX_HISTORICO_FALHAS) totalFalhasRegistradas++;
}

// Inicia a sessão efetiva 1:2:1 (chamada quando o sistema está em RUNNING)
void iniciarSessaoLimpeza(bool origemManual, uint16_t duracaoMin) {
    if (limpezaSessaoAtiva) return;
    duracaoMin = (uint16_t)constrain((unsigned)duracaoMin,
                  (unsigned)IonizadorConfig::LIMPEZA_DURACAO_MIN_MIN,
                  (unsigned)IonizadorConfig::LIMPEZA_DURACAO_MAX_MIN);
    limpezaSessaoAtiva = true;
    limpezaFase = 1;
    limpezaFasePendente = 0;
    limpezaAguardandoFlip = false;
    limpezaPolaridadeInicial = polaridadeDireta;
    limpezaOrigemManual = origemManual;
    limpezaSessaoTotalMs = (uint32_t)duracaoMin * 60000UL;
    limpezaFase1Ms = limpezaSessaoTotalMs * IonizadorConfig::LIMPEZA_FASE1_PCT / 100;
    limpezaFase2Ms = limpezaSessaoTotalMs * IonizadorConfig::LIMPEZA_FASE2_PCT / 100;
    limpezaFase3Ms = limpezaSessaoTotalMs - limpezaFase1Ms - limpezaFase2Ms;
    msInicioFaseLimpeza = millis();
    pidResetar(); // integral reinicia para o novo setpoint (corrente de limpeza)
    char motivo[64];
    snprintf(motivo, sizeof(motivo), "Limpeza 1:2:1 iniciada: %u min a %.2f A (%s)",
             (unsigned)duracaoMin, limpezaInomA, origemManual ? "manual" : "purga semanal");
    registrarEventoAuditoria("LIMPEZA_ELETRODOS", motivo);
    Serial.println(motivo);
}

// Encerra a sessão; garante retorno à polaridade original (potência cai no dead-time)
void encerrarSessaoLimpeza(bool abortada) {
    if (!limpezaSessaoAtiva) { limpezaPendAgenda = false; return; }
    limpezaSessaoAtiva = false;
    limpezaFase = 0;
    limpezaAguardandoFlip = false;
    if (emDeadTimeInversao) {
        limpezaRestaurarAposFlip = true; // flip em curso: confere a polaridade ao completar
    } else if (polaridadeDireta != limpezaPolaridadeInicial) {
        // aborto no meio da fase invertida: volta à polaridade original
        emDeadTimeInversao = true;
        msInicioDeadTime = millis();
        limpezaRestaurarAposFlip = true;
    }
    pidResetar();
    registrarEventoAuditoria("LIMPEZA_ELETRODOS",
        abortada ? "Limpeza interrompida (intertravamento)" : "Limpeza concluída (1:2:1, polaridade restaurada)");
    horasDesdeLimpeza = 0.0f; // reinicia o intervalo da limpeza periódica
    prefs.putFloat("lim_h_acum", 0.0f);
}

// Inicia a Limpeza de Eletrodos (substitui o antigo "Modo Choque").
// Duração em minutos (NVS); corrente regulada pelo PID em LIMPEZA_INOM_A;
// polaridade 1:2:1. A partir do REPOUSO: sequência segura (bomba → sondagem →
// estabilização → rampa) e desliga ao final; em operação: injetada e a corrente
// normal da janela/manual é retomada ao terminar.
void iniciarLimpeza(ModoOperacao origem) {
    if (estadoSistema == SystemState::FAULT) {
        Serial.println("[LIMPEZA] Recusado: sistema com falha ativa.");
        return;
    }
    if (limpezaSessaoAtiva || modoLimpezaAtivo) {
        Serial.println("[LIMPEZA] Recusado: limpeza já em andamento.");
        return;
    }
    if (modoManualAtivo) {
        Serial.println("[LIMPEZA] Recusado: controle Manual ativo. Desligue o manual antes.");
        return;
    }
    modoLimpezaAtivo = true;
    modoManualAtivo = false;
    modoOrigemLimpeza = origem;
    modoAtivo = ModoOperacao::CHOQUE;
    msInicioLimpeza = millis();

    bool emRepouso = (estadoSistema == SystemState::OFF || estadoSistema == SystemState::BOOT_WAIT);
    limpezaPararAoTerminar = emRepouso;
    limpezaPendManual = true; // sessão dispara ao atingir RUNNING
    if (emRepouso) {
        correnteTargetPct = 100; // o PID limita o duty real ao setpoint da limpeza
        solicitarInicioIonizacao(configPerifericos.bomba_aux_ativa);
    }
    Serial.printf("[LIMPEZA] Solicitada (%s): até %u min a %.2f A quando em regime.\n",
                  (origem == ModoOperacao::MANUAL) ? "manual" : "agenda",
                  (unsigned)limpezaDuracaoMin, limpezaInomA);
}

// Cancela a limpeza única (não interfere na purga automática da agenda)
void cancelarLimpeza(bool encerrarSessao) {
    if (!modoLimpezaAtivo && !limpezaSessaoAtiva) return;
    modoLimpezaAtivo = false;
    limpezaPendManual = false;
    modoAtivo = modoOrigemLimpeza;
    msInicioLimpeza = 0;
    if (limpezaSessaoAtiva && encerrarSessao) encerrarSessaoLimpeza(true);
    // NUNCA sobrescrever um estado de FAULT: o latch de falha só pode ser
    // liberado por aplicarResetFalha() com confirmação real de segurança.
    if (estadoSistema != SystemState::FAULT) {
        if (modoUsuario == ModoUsuario::ACOMPANHA_BOMBA) {
            correnteTargetPct = modoAcompanhaCorrentePct;
        } else {
            correnteTargetPct = (modoAtivo == ModoOperacao::MANUAL) ? potenciaManualPct : 0;
        }
        if (correnteTargetPct == 0) estadoSistema = SystemState::RAMP_DOWN;
    }
    Serial.println("[LIMPEZA] Limpeza finalizada/cancelada. Retornando ao estado anterior.");
}

// Máquina da sessão de Limpeza: disparos pendentes, fases 1:2:1 e intertravamentos.
// Fases: 1 (25% polo atual) → dead-time → 2 (50% invertido) → dead-time →
// 3 (25% polo atual) → encerra na polaridade original.
void atualizarLimpeza() {
    if (!limpezaSessaoAtiva) {
        // Restauração de polaridade pendente (aborto durante flip)
        if (limpezaRestaurarAposFlip && !emDeadTimeInversao) {
            limpezaRestaurarAposFlip = false;
            if (polaridadeDireta != limpezaPolaridadeInicial) {
                emDeadTimeInversao = true;
                msInicioDeadTime = millis();
                limpezaRestaurarAposFlip = true;
            }
        }
        // Dispara sessões pendentes ao entrar em regime
        bool condicOkey = saidaPotenciaHabilitada && leituraSensorValida &&
                          estadoSistema == SystemState::RUNNING && correnteTargetPct > 0;
        if (condicOkey && limpezaPendManual) {
            limpezaPendManual = false;
            iniciarSessaoLimpeza(true, limpezaDuracaoMin);
        } else if (condicOkey && limpezaPendAgenda && purgaJanelaMin > 0) {
            limpezaPendAgenda = false;
            iniciarSessaoLimpeza(false, purgaJanelaMin);
        }
        return;
    }

    // Intertravamento: falha do sistema aborta a sessão imediatamente
    if (estadoSistema == SystemState::FAULT) {
        Serial.println("[LIMPEZA INTERTRAVAMENTO] Abortando sessão de limpeza por segurança.");
        encerrarSessaoLimpeza(true);
        if (estadoSistema != SystemState::FAULT && modoLimpezaAtivo) {
            correnteTargetPct = 0;
            estadoSistema = SystemState::RAMP_DOWN;
        }
        return;
    }

    // Avança a fase quando o dead-time de inversão completa
    if (limpezaAguardandoFlip && !emDeadTimeInversao) {
        limpezaAguardandoFlip = false;
        limpezaFase = limpezaFasePendente;
        msInicioFaseLimpeza = millis();
        Serial.printf("[LIMPEZA] Fase %u iniciada (polaridade %s).\n",
                      (unsigned)limpezaFase,
                      ((limpezaFase == 2) != limpezaPolaridadeInicial) ? "invertida" : "original");
    }
    if (emDeadTimeInversao) return; // transição em curso (potência a zero)

    unsigned long decorrido = millis() - msInicioFaseLimpeza;
    if (limpezaFase == 1 && decorrido >= limpezaFase1Ms) {
        limpezaFasePendente = 2;
        emDeadTimeInversao = true;
        msInicioDeadTime = millis();
        limpezaAguardandoFlip = true;
    } else if (limpezaFase == 2 && decorrido >= limpezaFase2Ms) {
        limpezaFasePendente = 3;
        emDeadTimeInversao = true;
        msInicioDeadTime = millis();
        limpezaAguardandoFlip = true;
    } else if (limpezaFase == 3 && decorrido >= limpezaFase3Ms) {
        encerrarSessaoLimpeza(false);
        if (modoLimpezaAtivo) {
            modoLimpezaAtivo = false;
            modoAtivo = modoOrigemLimpeza;
            if (limpezaPararAoTerminar && estadoSistema != SystemState::FAULT) {
                correnteTargetPct = 0;
                estadoSistema = SystemState::RAMP_DOWN;
                Serial.println("[LIMPEZA] Sessão concluída. Ionização desligada (partida a partir do repouso).");
            } else {
                Serial.println("[LIMPEZA] Sessão concluída. Corrente normal retomada.");
            }
        }
    }
}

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

// Acumula tempo de ionização efetiva (para o ciclo de inversão de polaridade).
void atualizarTempoIonizacao() {
    unsigned long agora = millis();
    unsigned long delta = agora - msUltimoTickIonizacao;
    msUltimoTickIonizacao = agora;
    if (estadoSistema == SystemState::RUNNING && correnteAtualPct > 0 &&
        !emDeadTimeInversao && delta < 2000) {
        msIonizacaoAcumulada += delta;
        // Carga transferida (Ah) no sentido atual: I * dt(h)
        float cargaAh = sensorCorrenteA * (delta / 3600000.0f);
        cargaAcumuladaAh += cargaAh;
        // Contabilidade de cobre (Faraday): massa dissolvida real, com eficiência ajustável
        massaCuAcumuladaG += cargaAh * IonizadorConfig::CU_RELEASE_RATE_G_PER_AH * cuEficiencia;
        cuCargaDesdeMedidaAh += cargaAh;
        // Intervalo da limpeza periódica (modo Acompanha a Bomba): horas ionizadas
        horasDesdeLimpeza += delta / 3600000.0f;
    }
}

// ============================================================================
// PID DE CORRENTE — loop de controle NORMAL da aplicação (produção + bancada).
// O setpoint deriva do alvo percentual: sp_A = alvo% × I nominal. Durante a
// sessão de Limpeza de Eletrodos, o setpoint passa a LIMPEZA_INOM_A.
// Atua somente com potência liberada, leitura INA válida, alvo > 0, sem falha,
// sem inversão pendente.
// ============================================================================
static void pidResetar() {
    pidIntegral = 0.0f;
    pidErroAnterior = 0.0f;
    msUltimoPid = 0;
}

// Setpoint efetivo do PID em ampères (derivado do alvo percentual da FSM)
static float pidSetpointEfetivoA() {
    if (limpezaSessaoAtiva) return limpezaInomA; // sessão de limpeza: corrente elevada
    return ((float)correnteTargetPct / 100.0f) * pidINominalA;
}

// Um passo do PID (chamado a cada rampaPassoMs). Retorna o duty 0-100%.
static uint8_t pidPasso() {
    unsigned long agora = millis();
    if (msUltimoPid == 0) msUltimoPid = agora;
    float dt = (agora - msUltimoPid) / 1000.0f;
    if (dt <= 0.0001f) dt = 0.05f;
    msUltimoPid = agora;

    float erro = pidSetpointEfetivoA() - sensorCorrenteA;
    float dErro = (erro - pidErroAnterior) / dt;
    pidErroAnterior = erro;

    // Anti-windup: limita o termo integral ao que satura a saída sozinho
    pidIntegral += erro * dt;
    float limIntegral = (pidKi > 0.01f) ? (100.0f / pidKi) : 1000.0f;
    if (pidIntegral > limIntegral) pidIntegral = limIntegral;
    if (pidIntegral < -limIntegral) pidIntegral = -limIntegral;

    float u = pidKp * erro + pidKi * pidIntegral + pidKd * dErro;
    if (u < 0.0f) u = 0.0f;
    if (u > 100.0f) u = 100.0f;
    return (uint8_t)u;
}

static bool pidPodeAtuar() {
#if FIRMWARE_ENGENHARIA
    if (pidMalhaAbertaTeste) return false; // teste A/B de bancada: malha aberta
#endif
    return saidaPotenciaHabilitada && leituraSensorValida &&
           correnteTargetPct > 0 && !emDeadTimeInversao &&
           estadoSistema == SystemState::RUNNING;
}

void atualizarRampaCorrente() {
    if (millis() - msUltimaRampa < rampaPassoMs) return;
    msUltimaRampa = millis();

    // --- Fases de sequenciamento da bomba (ionização sempre em zero) ---
    if (estadoSistema == SystemState::WAIT_PUMP_PRE) {
        aplicarSaidaPotencia(0);
        if (millis() - msInicioFaseBomba >= tempoPreFluxoS * 1000UL) {
            Serial.println("[SEQ] Atraso pre-ionizacao concluido. Sondando celula...");
            correnteAtualPct = IonizadorConfig::PROBE_PWM_PERCENT;
            msInicioProbe = millis();
            estadoSistema = SystemState::PROBING_OVERCURRENT;
        }
        return;
    }
    if (estadoSistema == SystemState::WAIT_PUMP_POST) {
        aplicarSaidaPotencia(0);
        if (millis() - msInicioFaseBomba >= tempoPospurgaS * 1000UL) {
            desligarBombaAux();
            estadoSistema = SystemState::OFF;
            Serial.println("[SEQ] Purga concluida. Bomba desligada. Sistema em Standby.");
        }
        return;
    }

    // --- Sondagem: corrente baixa antes de rampar (detecta curto E célula sem água) ---
    if (estadoSistema == SystemState::PROBING_OVERCURRENT) {
        correnteAtualPct = IonizadorConfig::PROBE_PWM_PERCENT;
        aplicarSaidaPotencia(correnteAtualPct);
        // Deteccao eletrica (SUBSTITUI O FLUXOSTATO): com potencia liberada e duty
        // de sondagem aplicado, compara a corrente medida com a ESPERADA - o menor
        // dos dois modelos disponiveis: (1) cadeia calibrada duty x pidINominalA
        // e (2) modelo resistivo duty x V/resistividadeMedia. Dispara
        // E_CELULA_SEMA_AGUA se a medida cair abaixo de 50% da esperada (celula
        // fora d'agua / circuito aberto). O limiar relativo nao dispara falso
        // positivo com celulas de alta resistencia; sem modelo confiavel
        // (limiar < 2 mA) a deteccao e simplesmente suspensa (fail-safe).
        if (saidaPotenciaHabilitada && leituraSensorValida &&
            (millis() - msInicioProbe > 1000)) {
            float esperadaDutyA = ((float)IonizadorConfig::PROBE_PWM_PERCENT / 100.0f) * pidINominalA;
            float esperadaResistivaA = 0.0f;
            if (resistividadeMediaOhm > 0.5f && sensorTensaoV > 1.0f) {
                esperadaResistivaA = ((float)IonizadorConfig::PROBE_PWM_PERCENT / 100.0f) *
                                     (sensorTensaoV / resistividadeMediaOhm);
            }
            float esperadaProbeA = (esperadaResistivaA > 0.0f) ?
                                   ((esperadaDutyA < esperadaResistivaA) ? esperadaDutyA : esperadaResistivaA) :
                                   esperadaDutyA;
            float limiarProbeA = IonizadorConfig::PROBE_FALHA_FRACAO_ESPERADA * esperadaProbeA;
            if (limiarProbeA >= IonizadorConfig::PROBE_FALHA_LIMIAR_MIN_A &&
                sensorCorrenteA < limiarProbeA) {
                registrarFalha("E_CELULA_SEMA_AGUA", "Corrente muito abaixo da esperada na sondagem: celula sem agua ou circuito aberto");
                return;
            }
        }
        if (leituraSensorValida && sensorCorrenteA > IonizadorConfig::CORRENTE_MAX_A_PADRAO) {
            registrarFalha("E_SHORT_CIRCUIT", "Sobrecorrente na sondagem inicial (possivel curto-circuito)");
            return;
        }
        if (millis() - msInicioProbe >= duracaoSondagemMs) {
            msInicioProbe = millis();
            estadoSistema = SystemState::WAIT_VOLTAGE_STABILIZATION;
        }
        return;
    }

    // --- Estabilização da tensão/corrente antes da rampa completa ---
    if (estadoSistema == SystemState::WAIT_VOLTAGE_STABILIZATION) {
        correnteAtualPct = IonizadorConfig::PROBE_PWM_PERCENT;
        aplicarSaidaPotencia(correnteAtualPct);
        if (millis() - msInicioProbe >= tempoEstabilizacaoMs) {
            Serial.println("[SEQ] Estabilizacao concluida. Iniciando rampa de ionizacao.");
            estadoSistema = SystemState::RAMP_UP;
        }
        return;
    }

    // --- Espera térmica: potência em zero até esfriar (rearme automático) ---
    if (estadoSistema == SystemState::OVERTEMP_HOLD) {
        correnteAtualPct = 0;
        aplicarSaidaPotencia(0);
        if (sensorTemperaturaC < IonizadorConfig::TEMP_AUTO_RESET_C_PADRAO) {
            Serial.println("[TEMP] Temperatura abaixo do limiar de rearme. Retomando ionizacao.");
            digitalWrite(IonizadorConfig::PIN_LED_FALHA, LOW);
            estadoSistema = SystemState::RAMP_UP;
        }
        return;
    }

    uint8_t alvoReal = correnteTargetPct;

    // Inversão anti-desgaste: dispara ao atingir a CARGA ALVO (Ah) por sentido OU
    // o tempo máximo de ionização, o que vier primeiro — sempre com corrente efetiva
    // (não inverte com corrente em zero / intertravamento de fluxo).
    if (estadoSistema == SystemState::RUNNING && !emDeadTimeInversao && correnteAtualPct > 0 &&
        !limpezaSessaoAtiva &&
        (cargaAcumuladaAh >= alvoCargaAh || msIonizacaoAcumulada >= inversaoIntervaloSeg * 1000UL)) {
        emDeadTimeInversao = true;
        msInicioDeadTime = millis();
    }

    // Tratamento de Dead-Time de Inversão da Ponte H DRV8871
    if (emDeadTimeInversao) {
        // Reduz corrente a zero no LD24AJTA e desliga ambos os lados da ponte H
        correnteAtualPct = 0;
        aplicarSaidaPotencia(0);

        if (millis() - msInicioDeadTime >= deadTimeInversaoMs) {
            emDeadTimeInversao = false;
            polaridadeDireta = !polaridadeDireta; // Inverte o lado
            msIonizacaoAcumulada = 0;             // reinicia o ciclo de inversão
            cargaAcumuladaAh = 0.0f;              // zera a carga do sentido (equilíbrio)
        }
        return;
    }

    // Rampa suave de ajuste da corrente contínua (subida/descida e passo
    // ajustáveis na bancada; padrão de fábrica: 1% a cada 50ms = ~5s full scale)
    if (correnteAtualPct < alvoReal) {
        correnteAtualPct = (correnteAtualPct + rampaIncSubidaPct > alvoReal)
                           ? alvoReal : (correnteAtualPct + rampaIncSubidaPct);
    } else if (correnteAtualPct > alvoReal) {
        correnteAtualPct = (correnteAtualPct < rampaIncDescidaPct)
                           ? 0 : (correnteAtualPct - rampaIncDescidaPct);
    }

    // Transições de estado avaliadas APÓS a rampa, tanto na subida quanto na descida.
    // Evita ficar preso em RAMP_UP quando o alvo é reduzido abaixo da corrente atual.
    if (estadoSistema == SystemState::RAMP_UP && correnteAtualPct == alvoReal) {
        estadoSistema = SystemState::RUNNING;
    } else if (estadoSistema == SystemState::RAMP_DOWN && correnteAtualPct == 0) {
        // Sequência de desligamento: ionização já em zero; purga a bomba antes de desligá-la
        if (bombaLigada) {
            msInicioFaseBomba = millis();
            estadoSistema = SystemState::WAIT_PUMP_POST;
            Serial.println("[SEQ] Ionizacao desligada. Aguardando purga pos-ionizacao...");
        } else {
            estadoSistema = SystemState::OFF;
        }
    }

    // Malha fechada (PID): em RUNNING o PID comanda o duty para manter a
    // corrente no setpoint derivado do alvo (sp = alvo% × I nominal).
    // Em Engenharia pode ser suspenso p/ teste A/B em malha aberta.
    if (pidPodeAtuar()) {
        correnteAtualPct = pidPasso();
    } else {
        pidResetar();
    }

    aplicarSaidaPotencia(correnteAtualPct);
}

void aplicarSaidaPotencia(uint8_t nivelPct) {
#if FIRMWARE_ENGENHARIA
    // Corrente estimada pelo modelo da célula (I = duty% × V/R_media) para o
    // card de Engenharia. Zero sempre que a saída estiver fisicamente bloqueada.
    if (!saidaPotenciaHabilitada || nivelPct == 0 || estadoSistema == SystemState::FAULT ||
        estadoSistema == SystemState::OVERTEMP_HOLD || !leituraSensorValida || emDeadTimeInversao ||
        !ledcPotenciaOk) {
        correnteEstimadaA = 0.0f;
    } else if (resistividadeMediaOhm > 0.5f && sensorTensaoV > 1.0f) {
        correnteEstimadaA = ((float)nivelPct / 100.0f) * (sensorTensaoV / resistividadeMediaOhm);
    } else {
        correnteEstimadaA = 0.0f;
    }
#endif

    // Bloqueio se: potência desabilitada, nível zero, FAULT, leitura de sensor
    // inválida/obsoleta, inversão de polaridade pendente (dead-time) ou canal
    // LEDC de potência não inicializado (E_LEDC_INIT).
    if (!saidaPotenciaHabilitada || nivelPct == 0 || estadoSistema == SystemState::FAULT ||
        estadoSistema == SystemState::OVERTEMP_HOLD || !leituraSensorValida || emDeadTimeInversao ||
        !ledcPotenciaOk) {
        // Bloqueio seguro: Corrente zero no LD24AJTA e ponte H desligada (Hi-Z)
        ledcWriteChannel(IonizadorConfig::LEDC_CH_BUCK_CTRL, 0);
        ledcWriteChannel(IonizadorConfig::LEDC_CH_IN1, 0);
        ledcWriteChannel(IonizadorConfig::LEDC_CH_IN2, 0);
        return;
    }

    // 1. Define a Polaridade Estática (0 Hz) na Ponte H DRV8871 - SEMPRE antes do
    // duty: a ponte nunca ve corrente com sentido indefinido. A invariante
    // "flip de polaridade so ocorre com duty 0 (dead-time)" e garantida pela FSM
    // (ver atualizarRampaCorrente); em regime esta escrita e um no-op.
    // Sem chaveamento PWM na água! Corrente contínua pura e reversão estática.
    if (polaridadeDireta) {
        ledcWriteChannel(IonizadorConfig::LEDC_CH_IN1, 255); // 100% estático (VCC no terminal A)
        ledcWriteChannel(IonizadorConfig::LEDC_CH_IN2, 0);   // 0V no terminal B
    } else {
        ledcWriteChannel(IonizadorConfig::LEDC_CH_IN1, 0);   // 0V no terminal A
        ledcWriteChannel(IonizadorConfig::LEDC_CH_IN2, 255); // 100% estático (VCC no terminal B)
    }

    // 2. Ajusta o nível de Corrente Contínua no LD24AJTA (via pino DIM/ADJ no GPIO 25)
    // 0 a 255 corresponde a 0 a 100% da corrente ajustada no módulo
    uint32_t dutyBuck = (nivelPct * 255) / 100;
    ledcWriteChannel(IonizadorConfig::LEDC_CH_BUCK_CTRL, dutyBuck);
}

void verificarProtecoes() {
    if (millis() - msUltimoLoopProtecoes < 100) return;
    msUltimoLoopProtecoes = millis();

    if (estadoSistema == SystemState::FAULT) {
        digitalWrite(IonizadorConfig::PIN_LED_FALHA, HIGH);
        return;
    }

    // Estado de espera térmica: potência já cortada; aguarda resfriamento (rearme automático)
    if (estadoSistema == SystemState::OVERTEMP_HOLD) {
        digitalWrite(IonizadorConfig::PIN_LED_FALHA, HIGH);
        return;
    }

    // 1-3. Proteções elétricas (sobrecorrente, sobre/subtensão) — só avaliadas
    // com leitura do INA226 confirmada como confiável; dados obsoletos/fallback
    // não devem mascarar nem disparar falsos positivos.
    if (leituraSensorValida) {
        if (sensorCorrenteA > IonizadorConfig::CORRENTE_MAX_A_PADRAO) {
            registrarFalha("E_OVERCURRENT", "Sobrecorrente no circuito (>1.5A)");
            return;
        }

        if (sensorTensaoV > IonizadorConfig::TENSAO_MAX_V_PADRAO) {
            registrarFalha("E_OVERVOLTAGE", "Sobretensão de barramento (>13.8V)");
            return;
        }

        // Subtensão avaliada em qualquer estado que aplique potência (inclui rampas)
        bool emOperacaoAtiva = (estadoSistema == SystemState::RUNNING ||
                                estadoSistema == SystemState::RAMP_UP ||
                                estadoSistema == SystemState::RAMP_DOWN);
        if (sensorTensaoV < IonizadorConfig::TENSAO_MIN_V_PADRAO && emOperacaoAtiva) {
            registrarFalha("E_UNDERVOLTAGE", "Subtensão de barramento (<10.5V)");
            return;
        }
    }

    // 4. Proteção Térmica (se sensor de temperatura estiver habilitado)
    // 4a. Sensor fora da faixa plausível (aberto/curto): não é seguro operar às cegas
    if (sensorTempHabilitado && sensorTempInvalido) {
        registrarFalha("E_TEMP_SENSOR", "Sensor de temperatura fora da faixa plausivel");
        return;
    }
    // 4b. Sobretemperatura: entra em espera térmica com rearme automático (histerese).
    // Não é uma falha latcheada: ao esfriar abaixo de TEMP_AUTO_RESET_C_PADRAO, retoma sozinho.
    if (sensorTempHabilitado && sensorTemperaturaC > IonizadorConfig::TEMP_MAX_OPERA_C_PADRAO) {
        Serial.println("[TEMP] Sobretemperatura. Potencia cortada; aguardando resfriamento (rearme automatico).");
        correnteAtualPct = 0;
        aplicarSaidaPotencia(0);
        estadoSistema = SystemState::OVERTEMP_HOLD;
        digitalWrite(IonizadorConfig::PIN_LED_FALHA, HIGH);
        return;
    }

    digitalWrite(IonizadorConfig::PIN_LED_FALHA, LOW);
}

void registrarFalha(const char* codigo, const char* motivo) {
    estadoSistema = SystemState::FAULT;
    codigoFalhaAtiva = codigo;
    mensagemFalhaAtiva = motivo;

    // Intertravamento de Segurança: Modo Choque desativado imediatamente em caso de qualquer falha
    if (modoLimpezaAtivo) {
        cancelarLimpeza(true);
        Serial.println("[LIMPEZA INTERTRAVAMENTO] Limpeza cancelada por registro de falha.");
    }

    // Corte imediato de potência
    correnteTargetPct = 0;
    correnteAtualPct = 0;
    modoManualAtivo = false;
    emDeadTimeInversao = false; // cancela inversão pendente (evita flip após reset com potência)
    aplicarSaidaPotencia(0);
    // Desliga a bomba auxiliar em qualquer falha
    bombaLigada = false;
    digitalWrite(IonizadorConfig::PIN_RELE_BOMBA, IonizadorConfig::RELE_BOMBA_NIVEL_DESLIGADO);

    digitalWrite(IonizadorConfig::PIN_LED_FALHA, HIGH);

    // Grava registro na tabela circular de auditoria (até 50 na SRAM)
    RegistroFalhaAuditoria &reg = historicoFalhas[indiceHistoricoFalhas];
    reg.timestamp_s = (uint32_t)(millis() / 1000);
    snprintf(reg.codigo, sizeof(reg.codigo), "%s", codigo);
    snprintf(reg.motivo, sizeof(reg.motivo), "%s", motivo);
    reg.tensao_v = sensorTensaoV;
    reg.corrente_a = sensorCorrenteA;
    reg.temperatura_c = sensorTemperaturaC;
    reg.resistividade_ohm = resistividadeOhm;
    reg.fluxo_detectado = true; // fluxostato removido: campo mantido por compatibilidade
    reg.modo_operacao = (uint8_t)modoAtivo;

    indiceHistoricoFalhas = (indiceHistoricoFalhas + 1) % IonizadorConfig::MAX_HISTORICO_FALHAS;
    if (totalFalhasRegistradas < IonizadorConfig::MAX_HISTORICO_FALHAS) {
        totalFalhasRegistradas++;
    }

    Serial.printf("[FALHA DISPARADA] %s: %s (V=%.1f, A=%.2f, T=%.1f, R=%.1f, Modo=%d)\n",
                  codigo, motivo, sensorTensaoV, sensorCorrenteA, sensorTemperaturaC, resistividadeOhm,
                  reg.modo_operacao);
}

void aplicarResetFalha() {
    if (estadoSistema != SystemState::FAULT) return;

    // Reset seguro: exige LEITURA VÁLIDA (não apenas valores em cache) e
    // condições elétricas/térmicas confirmadas com histerese.
    bool eletricoOk = leituraSensorValida &&
                      sensorCorrenteA <= IonizadorConfig::CORRENTE_MAX_A_PADRAO &&
                      sensorTensaoV >= IonizadorConfig::TENSAO_MIN_V_PADRAO &&
                      sensorTensaoV <= IonizadorConfig::TENSAO_MAX_V_PADRAO;
    bool termicoOk = !sensorTempHabilitado ||
                     (!sensorTempInvalido && sensorTemperaturaC < IonizadorConfig::TEMP_AUTO_RESET_C_PADRAO);

    if (eletricoOk && termicoOk) {
        estadoSistema = SystemState::OFF;
        codigoFalhaAtiva = nullptr;
        mensagemFalhaAtiva = nullptr;
        digitalWrite(IonizadorConfig::PIN_LED_FALHA, LOW);
        Serial.println("[RESET] Falha limpa com sucesso. Sistema em Standby.");
    } else {
        Serial.println("[RESET RECUSADO] Confirmacao de seguranca ausente (sensor I2C/temperatura).");
    }
}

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

// ============================================================================
// CONECTIVIDADE E WATCHDOG INTELIGENTE DE REDE
// 1. Só reseta se já tiver sido conectado anteriormente em STA
// 2. Em modo AP nunca reseta
// 3. Reseta apenas entre 15m e 48h de desconexão contínua
// 4. Se passar de 48h sem sinal, CESSA os resets e opera indefinidamente
// ============================================================================

void gerenciarConectividadeRede() {
    if (WiFi.status() == WL_CONNECTED) {
        msUltimaConexaoOk = millis();
        msInicioDesconexao = 0;
        watchdogSuspensoPorTempo = false;

        // Rede restabelecida: zera o downtime acumulado persistido na NVS
        if (msQuedaAcumulada != 0) {
            msQuedaAcumulada = 0;
            prefs.putULong("net_down_ms", 0);
        }

        if (!jaConectouRoteadorAlgumaVez) {
            jaConectouRoteadorAlgumaVez = true;
            prefs.putBool("sta_ok", true);
        }

        digitalWrite(IonizadorConfig::PIN_LED_STATUS, HIGH);
        return;
    }

    // LED no GPIO 23 pisca suavemente indicando busca de sinal
    digitalWrite(IonizadorConfig::PIN_LED_STATUS, (millis() / 500) % 2);

    // REGRA 1: Se o sistema NUNCA se conectou a um roteador (Modo AP puro), o watchdog não reseta
    if (!jaConectouRoteadorAlgumaVez) {
        return;
    }

    // Dispositivo já conhecia uma rede: contabiliza o tempo de queda
    if (msInicioDesconexao == 0) {
        msInicioDesconexao = millis();
    }

    // Downtime acumulado entre reboots (NVS) + desta sessão: garante que a regra
    // das 48h realmente cesse os resets (o contador não pode zerar a cada boot).
    unsigned long tempoSemNet = msQuedaAcumulada + (millis() - msInicioDesconexao);

    // REGRA 3: Se a desconexão ultrapassar 48 horas ininterruptas (172.800.000 ms),
    // o watchdog cessa os resets. O controlador assume que o roteador foi trocado/desligado
    // e mantém a ionização e o AP funcionando indefinidamente sem jamais travar!
    if (tempoSemNet > IonizadorConfig::WATCHDOG_NET_RESET_MAX_MS) {
        watchdogSuspensoPorTempo = true;

        // Intervalo de reconexão lento (a cada 5 minutos) para não sobrecarregar a CPU
        if (millis() - msUltimaTentativaReconexao >= IonizadorConfig::RECONNECT_INTERVAL_SLOW_MS) {
            msUltimaTentativaReconexao = millis();
            Serial.println("[WIFI] >48h sem sinal. Tentativa de reconexão lenta em background (sem reset)...");
            WiFi.reconnect();
        }
        return;
    }

    // Tentativas de reconexão normais em segundo plano (a cada 15 segundos)
    if (millis() - msUltimaTentativaReconexao >= IonizadorConfig::RECONNECT_INTERVAL_FAST_MS) {
        msUltimaTentativaReconexao = millis();
        Serial.println("[WIFI] Tentando reconexão STA em segundo plano...");
        WiFi.reconnect();
    }

    // REGRA 2: Se ficar desconectado entre 15 minutos e 48 horas, executa reset de software.
    // Não reinicia com operação em andamento (protege a agenda offline e a ionização).
    if (tempoSemNet >= IonizadorConfig::WATCHDOG_NET_RESET_MIN_MS) {
        if (agendaRodando || correnteAtualPct > 0 ||
            estadoSistema == SystemState::RUNNING || estadoSistema == SystemState::RAMP_UP ||
            estadoSistema == SystemState::WAIT_PUMP_PRE || estadoSistema == SystemState::PROBING_OVERCURRENT ||
            estadoSistema == SystemState::WAIT_VOLTAGE_STABILIZATION) {
            return; // adia o reset enquanto houver operação em curso
        }
        Serial.println("[WATCHDOG REDE] 15 minutos sem conexão após histórico de STA. Executando ESP.restart()...");

        // Persiste o downtime para que a regra das 48h seja atingida mesmo após reboot
        prefs.putULong("net_down_ms", tempoSemNet);

        // Corte controlado de potência antes do reinício (não depender só dos pull-downs)
        correnteTargetPct = 0;
        correnteAtualPct = 0;
        aplicarSaidaPotencia(0);
        bombaLigada = false;
        digitalWrite(IonizadorConfig::PIN_RELE_BOMBA, IonizadorConfig::RELE_BOMBA_NIVEL_DESLIGADO);
        delay(20); // garante propagação das saídas antes do reset de hardware

        ESP.restart();
    }
}

// ============================================================================
// GESTÃO DO PONTO DE ACESSO (AP)
// Liga o AP quando o STA está desconectado; desliga quando o STA conecta.
// ============================================================================
void gerenciarAP() {
    static unsigned long msStaConectadoDesde = 0;
    bool staOk = (WiFi.status() == WL_CONNECTED);

    if (staOk) {
        if (msStaConectadoDesde == 0) msStaConectadoDesde = millis();
    } else {
        msStaConectadoDesde = 0;
    }

    if (!staOk && !apLigado) {
        WiFi.softAP(IonizadorConfig::AP_SSID_DEFAULT, apSenha);
        apLigado = true;
        Serial.println("[WIFI] STA desconectado — AP religado.");
    } else if (staOk && apLigado && (millis() - msStaConectadoDesde >= 20000UL)) {
        WiFi.softAPdisconnect(false);
        apLigado = false;
        Serial.println("[WIFI] STA conectado estavel — AP desligado.");
    }
}

// ============================================================================
// HORÁRIO (NTP + RELÓGIO INTERNO) E AGENDA SEMANAL
// ============================================================================

// Retorna true se o relógio tem hora plausível (sincronizada por NTP ou restaurada da NVS).
bool horaValida() {
    return (time(nullptr) > 1700000000); // > ~nov/2023
}

// ============================================================================
// DOSAGEM DE COBRE — modelo preditivo + registro de medições do usuário
// ppm estimado = última medição × (1 - decaimento)^dias + carga real (Ah) ×
//                 1,185 g/Ah × eficiência ÷ volume (m³). A medição do kit de
// teste recalibra o modelo (histórico circular persistido na NVS).
// ============================================================================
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

void gerenciarHorario() {
    // NTP: sincroniza apenas quando há Wi-Fi. Uma vez sincronizado, o RTC interno
    // continua contando mesmo que a internet caia (operação offline).
    static bool ntpIniciado = false;
    if (!ntpIniciado && WiFi.status() == WL_CONNECTED) {
        configTzTime(IonizadorConfig::TZ_LOCAL, "pool.ntp.org", "a.ntp.br", "time.google.com");
        ntpIniciado = true;
        Serial.println("[NTP] Sincronizacao de horario iniciada (pool.ntp.org / a.ntp.br).");
    }

    // Persiste a hora atual na NVS para servir de base offline no próximo boot.
    if (horaValida() && (millis() - msUltimoSalvamentoHorario > IonizadorConfig::HORARIO_PERSIST_MS)) {
        msUltimoSalvamentoHorario = millis();
        prefs.putULong("epoch", (uint32_t)time(nullptr));
    }
}

// ============================================================================
// MODO DE OPERAÇÃO DO USUÁRIO (Acompanha a Bomba / Agendado / Manual)
// ============================================================================
const char* nomeModoUsuario(ModoUsuario m) {
    switch (m) {
        case ModoUsuario::ACOMPANHA_BOMBA: return "ACOMPANHA_BOMBA";
        case ModoUsuario::AGENDADO:        return "AGENDADO";
        case ModoUsuario::MANUAL:          return "MANUAL";
    }
    return "MANUAL";
}

// Detecta se há uma janela habilitada aberta agora; preenche dia/slot.
bool agendaJanelaAberta(int &diaOut, int &slotOut) {
    if (!horaValida()) return false;
    struct tm t;
    if (!getLocalTime(&t, 5)) return false;
    int minutos = t.tm_hour * 60 + t.tm_min;
    int dia = t.tm_wday;
    for (int i = 0; i < IonizadorConfig::MAX_JANELAS_POR_DIA; i++) {
        JanelaOperacao &j = agendaSemanal[dia][i];
        if (!j.habilitada) continue;
        int ini = j.hora_inicio * 60 + j.minuto_inicio;
        int fim = j.hora_fim * 60 + j.minuto_fim;
        if (fim <= ini) continue;
        if (minutos >= ini && minutos < fim) { diaOut = dia; slotOut = i; return true; }
    }
    return false;
}

// Histerese: se o override manual terminar a menos de AGENDA_HISTERESE_S do início
// da próxima janela, marca-a como "consumida" (suprimida por uma ocorrência).
void registrarHistereseManual() {
    if (modoUsuario != ModoUsuario::AGENDADO) return;
    if (!horaValida()) return;
    struct tm t;
    if (!getLocalTime(&t, 5)) return;
    uint32_t nowWeekSec = (uint32_t)t.tm_wday * 86400UL + (uint32_t)t.tm_hour * 3600UL +
                          (uint32_t)t.tm_min * 60UL + (uint32_t)t.tm_sec;
    uint32_t limiar = IonizadorConfig::AGENDA_HISTERESE_S;
    int melhorDia = -1, melhorSlot = -1;
    uint32_t melhorDiff = 0xFFFFFFFFUL;
    for (int d = 0; d < 7; d++) {
        for (int s = 0; s < IonizadorConfig::MAX_JANELAS_POR_DIA; s++) {
            JanelaOperacao &j = agendaSemanal[d][s];
            if (!j.habilitada) continue;
            int ini = j.hora_inicio * 60 + j.minuto_inicio;
            int fim = j.hora_fim * 60 + j.minuto_fim;
            if (fim <= ini) continue;
            uint32_t win = (uint32_t)d * 86400UL + (uint32_t)ini * 60UL;
            uint32_t diff = (win >= nowWeekSec) ? (win - nowWeekSec)
                                                : (604800UL - (nowWeekSec - win));
            if (diff <= limiar && diff < melhorDiff) { melhorDiff = diff; melhorDia = d; melhorSlot = s; }
        }
    }
    if (melhorDia >= 0) {
        agendaJanelaConsumidaDia = (int8_t)melhorDia;
        agendaJanelaConsumidaSlot = (int8_t)melhorSlot;
        Serial.printf("[AGENDA] Histerese manual: proxima janela (dia %d, slot %d, em %us) suprimida.\n",
                      melhorDia, melhorSlot, (unsigned)melhorDiff);
    }
}

// Marca a janela atualmente aberta como "consumida" pelo override manual.
void registrarJanelaConsumidaAgora() {
    if (modoUsuario != ModoUsuario::AGENDADO) return;
    int d, s;
    if (agendaJanelaAberta(d, s)) {
        agendaJanelaConsumidaDia = (int8_t)d;
        agendaJanelaConsumidaSlot = (int8_t)s;
        Serial.printf("[AGENDA] Override manual assume a janela (dia %d, slot %d).\n", d, s);
    }
}

// Inicia a ionização de uma janela da agenda (usado pela agenda e pela troca de modo).
void iniciarJanelaAgenda(int dia, int slot) {
    JanelaOperacao &j = agendaSemanal[dia][slot];
    agendaDiaAtivo = (int8_t)dia;
    agendaJanelaAtiva = (int8_t)slot;
    correnteTargetPct = j.potencia_pwm;
    agendaRodando = true;
    modoManualAtivo = false;
    modoAtivo = ModoOperacao::SEMANAL;
    solicitarInicioIonizacao(configPerifericos.bomba_aux_ativa);
    if (purgaJanelaMin > 0 &&
        (purgaModo == 2 || (purgaModo == 1 && limpezaUltimoDia != (int8_t)dia))) {
        limpezaPendAgenda = true;
        limpezaUltimoDia = (int8_t)dia;
        Serial.printf("[AGENDA] Purga de eletrodos agendada: %u min no inicio da janela.\n",
                      (unsigned)purgaJanelaMin);
    }
    Serial.printf("[AGENDA] Janela iniciada (dia %d, slot %d, %u%% corrente).\n",
                  dia, slot, j.potencia_pwm);
}

// Aplica o modo de operação escolhido pelo usuário.
// noBoot=true: chamada no encerramento do BOOT_WAIT (Acompanha a Bomba aguarda os 5 min).
void aplicarModoUsuario(bool noBoot) {
    if (estadoSistema == SystemState::FAULT || modoLimpezaAtivo) return;

    if (modoUsuario == ModoUsuario::ACOMPANHA_BOMBA) {
        if (noBoot && estadoSistema == SystemState::BOOT_WAIT) return;
        modoAtivo = ModoOperacao::MANUAL; // rótulo de origem (acionamento local automático)
        modoManualAtivo = false;          // não bloqueia a limpeza de eletrodos
        correnteTargetPct = modoAcompanhaCorrentePct;
        solicitarInicioIonizacao(configPerifericos.bomba_aux_ativa);
        Serial.println("[MODO] Acompanha a Bomba: ionizacao automatica ativa.");
        return;
    }

    // Agendado: se houver janela aberta agora, assume-a imediatamente.
    if (modoUsuario == ModoUsuario::AGENDADO) {
        int d, s;
        if (agendaJanelaAberta(d, s)) { iniciarJanelaAgenda(d, s); return; }
    }

    // Sem comando automático: encerra a run em curso e aguarda (Manual/Agendado ocioso).
    if (estadoSistema != SystemState::OFF && estadoSistema != SystemState::BOOT_WAIT) {
        correnteTargetPct = 0;
        modoManualAtivo = false;
        estadoSistema = SystemState::RAMP_DOWN;
    }
    Serial.printf("[MODO] %s: aguardando %s.\n", nomeModoUsuario(modoUsuario),
                  (modoUsuario == ModoUsuario::AGENDADO) ? "janelas" : "comando manual");
}

// Limpeza periódica do modo "Acompanha a Bomba": dispara a sessão 1:2:1 (curta,
// termina na polaridade original) a cada N horas de ionização acumulada.
void verificarLimpezaPeriodica() {
    if (modoUsuario != ModoUsuario::ACOMPANHA_BOMBA) return;
    if (limpezaIntervaloHoras <= 0.0f) return;
    if (limpezaSessaoAtiva || modoLimpezaAtivo) return;
    if (estadoSistema != SystemState::RUNNING) return;
    if (!saidaPotenciaHabilitada || !leituraSensorValida) return;
    if (horasDesdeLimpeza >= limpezaIntervaloHoras) {
        Serial.printf("[LIMPEZA] Periodica: %.1f h de ionizacao acumulada (limiar %.1f h).\n",
                      horasDesdeLimpeza, limpezaIntervaloHoras);
        iniciarLimpeza(ModoOperacao::MANUAL);
    }
}

// Agendador: verifica a cada segundo se há uma janela habilitada em curso.
void atualizarAgendaSemanal() {
    if (millis() - msUltimaChecagemAgenda < IonizadorConfig::AGENDA_CHECK_MS) return;
    msUltimaChecagemAgenda = millis();

    // A agenda só comanda no modo AGENDADO (escolha do usuário, persistida na NVS).
    if (modoUsuario != ModoUsuario::AGENDADO) {
        agendaRodando = false;
        agendaDiaAtivo = -1;
        agendaJanelaAtiva = -1;
        return;
    }

    // Não interfere durante falha, espera térmica, limpeza ou boot autônomo
    if (estadoSistema == SystemState::FAULT || estadoSistema == SystemState::OVERTEMP_HOLD ||
        estadoSistema == SystemState::BOOT_WAIT || modoLimpezaAtivo) {
        return;
    }
    if (!horaValida()) return; // sem relógio confiável: não opera por horário

    struct tm t;
    if (!getLocalTime(&t, 5)) return;
    int minutos = t.tm_hour * 60 + t.tm_min;
    int dia = t.tm_wday; // 0=Domingo .. 6=Sábado

    // Procura uma janela habilitada ativa agora (janelas não cruzam meia-noite)
    int achou = -1;
    for (int i = 0; i < IonizadorConfig::MAX_JANELAS_POR_DIA; i++) {
        JanelaOperacao &j = agendaSemanal[dia][i];
        if (!j.habilitada) continue;
        int ini = j.hora_inicio * 60 + j.minuto_inicio;
        int fim = j.hora_fim * 60 + j.minuto_fim;
        if (fim <= ini) continue;
        if (minutos >= ini && minutos < fim) { achou = i; break; }
    }

    if (achou >= 0) {
        // Prioridade: o comando MANUAL prevalece enquanto ativo (override da janela
        // atual). Ao cessar, a agenda NÃO retoma esta janela: ela fica "consumida" e
        // a programação retoma na PRÓXIMA janela (com histerese de AGENDA_HISTERESE_S).
        bool agendaJaIniciou = agendaRodando && agendaDiaAtivo == dia && agendaJanelaAtiva == achou;
        bool consumida = (agendaJanelaConsumidaDia == dia && agendaJanelaConsumidaSlot == achou);
        if (!agendaJaIniciou && consumida) {
            agendaRodando = false; // janela suprimida: aguarda a próxima
        } else if (!agendaJaIniciou && estadoSistema == SystemState::OFF) {
            iniciarJanelaAgenda(dia, achou);
        } else if (!agendaJaIniciou) {
            agendaRodando = false; // sistema ocupado por comando manual: agenda aguarda
        }
    } else {
        if (agendaRodando) {
            correnteTargetPct = 0;
            if (estadoSistema != SystemState::FAULT) estadoSistema = SystemState::RAMP_DOWN;
            Serial.println("[AGENDA] Janela encerrada. Desligando ionizacao.");
        }
        agendaRodando = false;
        agendaDiaAtivo = -1;
        agendaJanelaAtiva = -1;
        // Nenhuma janela aberta: libera a marca de "consumida" (uma vez por ocorrência)
        agendaJanelaConsumidaDia = -1;
        agendaJanelaConsumidaSlot = -1;
    }
}

// Parser TOLERANTE do JSON da agenda: {"agenda":[[{hab,ini,fim,pwm} x6] x7}]
// Independente de ordem de campos, espaços extras e valores negativos.
bool parsearAgendaJSON(const char* corpo) {
    const char* p = strstr(corpo, "\"agenda\"");
    if (!p) return false;

    int dia = 0, jan = 0;
    for (int n = 0; n < 42; n++) {
        const char* ab = strchr(p, '{');
        if (!ab) return false;
        const char* fe = strchr(ab, '}');
        if (!fe) return false;

        // Copia o objeto da janela para um buffer e parseia por chave (sem depender de ordem)
        char obj[128];
        size_t len = (size_t)(fe - ab) + 1;
        if (len > sizeof(obj) - 1) len = sizeof(obj) - 1;
        memcpy(obj, ab, len);
        obj[len] = '\0';

        if (dia < 7) {
            JanelaOperacao &j = agendaSemanal[dia][jan];
            j.habilitada = (jsonBooleano(obj, "hab") == 1);

            char ini[8] = "00:00", fim[8] = "00:00";
            if (jsonTexto(obj, "ini", ini, sizeof(ini))) {
                j.hora_inicio = (uint8_t)constrain(atoi(ini), 0, 23);
                const char* c = strchr(ini, ':');
                j.minuto_inicio = (uint8_t)constrain(c ? atoi(c + 1) : 0, 0, 59);
            }
            if (jsonTexto(obj, "fim", fim, sizeof(fim))) {
                j.hora_fim = (uint8_t)constrain(atoi(fim), 0, 23);
                const char* c = strchr(fim, ':');
                j.minuto_fim = (uint8_t)constrain(c ? atoi(c + 1) : 0, 0, 59);
            }
            j.potencia_pwm = (uint8_t)constrain(jsonInteiro(obj, "pwm", 100), 0, 100);
        }
        p = fe + 1;
        if (++jan >= IonizadorConfig::MAX_JANELAS_POR_DIA) { jan = 0; dia++; }
    }
    return (dia >= 7);
}

// ============================================================================
// STROBE DE LEDs (FIRMWARE DE ENGENHARIA) — teste visual das saídas GPIO 23/4.
// Roda no fim do loop(): sobrepõe visualmente os LED por 250ms em cada fase;
// ao desativar, os gerenciadores normais restauram o estado correto sozinhos.
// ============================================================================
#if FIRMWARE_ENGENHARIA
void atualizarStrobeLeds() {
    if (!engStrobeAtivo) return;
    if (millis() - msUltimoStrobe < 250) return; // 4 Hz alternado
    msUltimoStrobe = millis();
    engStrobeFase = !engStrobeFase;
    digitalWrite(IonizadorConfig::PIN_LED_STATUS, engStrobeFase ? HIGH : LOW);
    digitalWrite(IonizadorConfig::PIN_LED_FALHA, engStrobeFase ? LOW : HIGH); // alternados
}
#endif

// ============================================================================
// ENDPOINTS REST DA API (BUFFERS ESTÁTICOS / ZERO FRAGMENTAÇÃO)
// ============================================================================

void setupServidorWeb() {
    // Coleta o cabeçalho Origin (proteção anti-CSRF nas rotas POST)
    static const char* hdrsCSRF[] = {"Origin"};
    server.collectHeaders(hdrsCSRF, 1);

    // 1. Página Principal em PROGMEM — servida em blocos (sendContent_P):    //    PAGE_INDEX + [PAGE_INDEX_ENG_LINK, somente em firmware de teste] + PAGE_INDEX_FIM.
    //    O link do rodapé para /engenharia NÃO existe no firmware de produção.
    server.on("/", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "text/html", "");
        server.sendContent_P(PAGE_INDEX);
#if FIRMWARE_ENGENHARIA
        server.sendContent_P(PAGE_INDEX_ENG_LINK);
#endif
        server.sendContent_P(PAGE_INDEX_FIM);
    });

    // 2. Página de Teste Exclusiva em PROGMEM
#if FIRMWARE_ENGENHARIA
    // Página de ENGENHARIA (somente em firmware de teste)
    server.on("/engenharia", HTTP_GET, []() {
        if (!autenticado()) return;
        server.send_P(200, "text/html", PAGE_TESTE);
    });
#endif

    // 3. API de Estado Geral (/api/estado)
    server.on("/api/estado", HTTP_GET, []() {
        if (!autenticado()) return;
        const char* stNome = "OFF";
        switch (estadoSistema) {
            case SystemState::BOOT_WAIT: stNome = "BOOT"; break;
            case SystemState::OFF: stNome = "OFF"; break;
            case SystemState::WAIT_PUMP_PRE: stNome = "PRE_BOMBA"; break;
            case SystemState::RUNNING: stNome = "RUNNING"; break;
            case SystemState::RAMP_UP: stNome = "RAMPA_SUBIDA"; break;
            case SystemState::RAMP_DOWN: stNome = "RAMPA_DESCIDA"; break;
            case SystemState::WAIT_PUMP_POST: stNome = "POS_BOMBA"; break;
            case SystemState::OVERTEMP_HOLD: stNome = "AGUARDA_TEMP"; break;
            case SystemState::PROBING_OVERCURRENT: stNome = "SONDAGEM"; break;
            case SystemState::WAIT_VOLTAGE_STABILIZATION: stNome = "ESTABILIZANDO"; break;
            case SystemState::FAULT: stNome = "FAULT"; break;
            default: stNome = "RUNNING"; break;
        }

        uint32_t restanteChoqueS = 0;
        if (modoLimpezaAtivo) {
            unsigned long decorridoS = (millis() - msInicioLimpeza) / 1000UL;
            unsigned long totalS = (unsigned long)limpezaDuracaoMin * 60UL; // duração em MINUTOS
            restanteChoqueS = (totalS > decorridoS) ? (totalS - decorridoS) : 0;
        }

        int nJson = snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"estado\":\"%s\",\"tensao_v\":%.2f,\"corrente_a\":%.3f,\"temperatura_c\":%.1f,"
            "\"corrente_target_pct\":%d,\"corrente_atual_pct\":%d,"
            "\"resistividade_ohm\":%.1f,\"resistividade_media_ohm\":%.1f,\"divergencia_pct\":%.1f,\"alarme_divergencia\":%s,"
            "\"falha_codigo\":\"%s\",\"falha_msg\":\"%s\",\"potencia_habilitada\":%s,"
            "\"horas_ativas\":%.2f,\"volume_litros\":%u,"
            "\"sensor_temp_hab\":%s,"
            "\"bomba_ligada\":%s,\"polaridade_direta\":%s,\"rede_historico_sta\":%s,\"watchdog_suspenso\":%s,"
            "\"i2c_falhas\":%d,\"modo_choque\":%s,\"choque_restante_s\":%u,"
            "\"bomba_hab\":%s,\"manual_ativo\":%s,"
            "\"wifi_conectado\":%s,\"wifi_ssid\":\"%s\",\"wifi_ip\":\"%s\","
            "\"rssi_dbm\":%d,\"ap_ativo\":%s,\"modo\":\"%s\",\"modo_acompanha_pct\":%u,"
            "\"volume_definido\":%s}",
            stNome,
            sensorTensaoV,
            sensorCorrenteA,
            sensorTemperaturaC,
            correnteTargetPct,
            correnteAtualPct,
            resistividadeOhm,
            resistividadeMediaOhm,
            divergenciaResistividadePct,
            alarmeResistividadeDivergente ? "true" : "false",
            codigoFalhaAtiva ? codigoFalhaAtiva : "",
            mensagemFalhaAtiva ? mensagemFalhaAtiva : "",
            saidaPotenciaHabilitada ? "true" : "false",
            horasAtivasIonizacao,
            (unsigned)volumePiscinaLitros,
            sensorTempHabilitado ? "true" : "false",
            bombaLigada ? "true" : "false",
            polaridadeDireta ? "true" : "false",
            jaConectouRoteadorAlgumaVez ? "true" : "false",
            watchdogSuspensoPorTempo ? "true" : "false",
            falhasConsecutivasI2C,
            modoLimpezaAtivo ? "true" : "false",
            (unsigned)restanteChoqueS,
            configPerifericos.bomba_aux_ativa ? "true" : "false",
            modoManualAtivo ? "true" : "false",
            (WiFi.status() == WL_CONNECTED) ? "true" : "false",
            WiFi.SSID().c_str(),
            WiFi.localIP().toString().c_str(),
            (WiFi.status() == WL_CONNECTED) ? (int)WiFi.RSSI() : 0,
            apLigado ? "true" : "false",
            nomeModoUsuario(modoUsuario),
            (unsigned)modoAcompanhaCorrentePct,
            volumeDefinido ? "true" : "false"
        );
        if (nJson < 0 || (size_t)nJson >= sizeof(jsonBufferEstatico)) {
            Serial.println("[HTTP] AVISO: resposta /api/estado TRUNCADA (buffer JSON insuficiente).");
        }

        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 4. API de Diagnóstico e Configuração de Sensores
    server.on("/api/diagnostico/config", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            const char* corpo = corpoStr.c_str();
            int tp = jsonBooleano(corpo, "temp_ativa");
            if (tp == 0) {
                // Bloqueia desativar a proteção térmica com potência aplicada
                if (estadoSistema == SystemState::RUNNING || estadoSistema == SystemState::RAMP_UP) {
                    Serial.println("[SEGURANCA] Recusado desativar sensor de temperatura com potencia ativa.");
                } else {
                    configPerifericos.sensor_temp_ativo = false;
                    prefs.putBool("per_temp", false);
                }
            } else if (tp == 1) { configPerifericos.sensor_temp_ativo = true; prefs.putBool("per_temp", true); }

            if (jsonBooleano(corpo, "reset_rmedia") == 1) {
                resistividadeMediaOhm = (resistividadeOhm > 0.1f) ? resistividadeOhm : 24.0f;
            }

            long novoVol = jsonInteiro(corpo, "volume_litros", -1);
            if (novoVol > 0) {
                volumePiscinaLitros = (uint32_t)novoVol;
                volumeDefinido = true;
                prefs.putUInt("vol_piscina", volumePiscinaLitros);
                prefs.putBool("vol_set", true);
            }
        }
        server.send(200, "application/json", "{\"status\":\"ok\"}");
    });

    // 5. Botão Dedicado para Salvar Volume da Piscina com Persistência Imediata na NVS
    server.on("/api/volume", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            const char* corpo = corpoStr.c_str();
            long novoVol = jsonInteiro(corpo, "volume_litros", -1);
            if (novoVol >= 1000 && novoVol <= 1000000) {
                volumePiscinaLitros = (uint32_t)novoVol;
                volumeDefinido = true;
                prefs.putUInt("vol_piscina", volumePiscinaLitros);
                prefs.putBool("vol_set", true);
                Serial.printf("[NVS] Volume da piscina salvo com sucesso: %u litros.\n", (unsigned)volumePiscinaLitros);
            }
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"volume_litros\":%u}", (unsigned)volumePiscinaLitros);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 6. Controle da LIMPEZA DE ELETRODOS (substitui o antigo Modo Choque):
    //    corrente regulada pelo PID em LIMPEZA_INOM_A, polaridade 1:2:1.
    //    Compatibilidade: "duracao_horas"/"duracao_h" legados são tratados como
    //    MINUTOS (1-30) — clientes antigos continuam funcionando.
    server.on("/api/choque", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            const char* corpo = corpoStr.c_str();
            bool ativar = (jsonBooleano(corpo, "ativo") == 1);
            if (ativar) {
                long durMin = jsonInteiro(corpo, "duracao_min", -1);
                if (durMin < 0) {
                    durMin = jsonInteiro(corpo, "duracao_horas",
                           jsonInteiro(corpo, "duracao_h", IonizadorConfig::LIMPEZA_DURACAO_PADRAO_MIN));
                }
                durMin = constrain(durMin, (long)IonizadorConfig::LIMPEZA_DURACAO_MIN_MIN,
                                   (long)IonizadorConfig::LIMPEZA_DURACAO_MAX_MIN);
                limpezaDuracaoMin = (uint8_t)durMin;
                prefs.putUChar("lim_min", limpezaDuracaoMin);
                char origemStr[16];
                ModoOperacao orig = (jsonTexto(corpo, "origem", origemStr, sizeof(origemStr)) && strcmp(origemStr, "semanal") == 0)
                                    ? ModoOperacao::SEMANAL : ModoOperacao::MANUAL;
                iniciarLimpeza(orig);
            } else {
                cancelarLimpeza(true);
            }
        }
        bool limpezaEmCurso = (modoLimpezaAtivo || limpezaSessaoAtiva);
        uint32_t restanteS = 0;
        if (modoLimpezaAtivo) {
            unsigned long decorridoS = (millis() - msInicioLimpeza) / 1000UL;
            unsigned long totalS = (unsigned long)limpezaDuracaoMin * 60UL;
            restanteS = (totalS > decorridoS) ? (totalS - decorridoS) : 0;
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"choque_ativo\":%s,\"limpeza_ativa\":%s,\"duracao_min\":%u,\"tempo_restante_s\":%u}",
            limpezaEmCurso ? "true" : "false", limpezaEmCurso ? "true" : "false",
            (unsigned)limpezaDuracaoMin, (unsigned)restanteS);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 7. Periféricos COMUNS aos modos Manual e Semanal (aba Configuração)
    server.on("/api/perifericos", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            const char* corpo = corpoStr.c_str();
            int tp = jsonBooleano(corpo, "temp");       if (tp >= 0) configPerifericos.sensor_temp_ativo = (tp == 1);
            int bm = jsonBooleano(corpo, "bomba");      if (bm >= 0) configPerifericos.bomba_aux_ativa = (bm == 1);

            prefs.putBool("per_temp", configPerifericos.sensor_temp_ativo);
            prefs.putBool("per_bomba", configPerifericos.bomba_aux_ativa);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"temp\":%s,\"bomba\":%s}",
            configPerifericos.sensor_temp_ativo ? "true" : "false",
            configPerifericos.bomba_aux_ativa ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 9. Calculadora & Estimativa Manual de PPM de Cobre (Fases Inicial e Manutenção)
    server.on("/api/ppm/calcular", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        float ppmAtual = 0.0f;
        float ppmAlvo = IonizadorConfig::PPM_DEFAULT_TARGET;
        bool faseIni = true;
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            const char* corpo = corpoStr.c_str();
            ppmAtual = jsonDecimal(corpo, "ppm_atual", 0.0f);
            ppmAlvo  = jsonDecimal(corpo, "ppm_alvo", IonizadorConfig::PPM_DEFAULT_TARGET);
            char fase[16];
            if (jsonTexto(corpo, "fase", fase, sizeof(fase)) && strcmp(fase, "manutencao") == 0) faseIni = false;
            if (jsonBooleano(corpo, "fase_inicial") == 0) faseIni = false;
        }
        PpmCalculoResultado r = calcularDosagemPpm(ppmAtual, ppmAlvo, faseIni);
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"ppm_atual\":%.2f,\"ppm_alvo\":%.2f,\"massa_cu_g\":%.2f,\"horas_recomendadas\":%.1f,\"fase_inicial\":%s}",
            r.ppm_atual, r.ppm_alvo, r.massa_cu_g, r.horas_recomendadas, r.fase_inicial ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 9b. Cobre — rotas do USUÁRIO (status, registro, histórico e exportação CSV)
    server.on("/api/cobre/status", HTTP_GET, []() {
        if (!autenticado()) return;
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"ppm_estimado\":%.3f,\"ppm_ultima_medida\":%.3f,\"tem_medicao\":%s,"
            "\"dias_desde_medida\":%.2f,\"massa_acum_g\":%.2f,\"carga_desde_medida_ah\":%.3f,"
            "\"volume_litros\":%u}",
            ppmCobreEstimado(),
            (ppmUltimaMedida < 0.0f) ? 0.0f : ppmUltimaMedida,
            (ppmUltimaMedida >= 0.0f) ? "true" : "false",
            diasDesdeMedida(), massaCuAcumuladaG, cuCargaDesdeMedidaAh,
            (unsigned)volumePiscinaLitros);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/cobre/registrar", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            float ppm = jsonDecimal(server.arg("plain").c_str(), "ppm_medido", -1.0f);
            if (ppm >= 0.0f && ppm <= 5.0f) registrarMedicaoCobre(ppm);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"ppm_estimado\":%.3f}", ppmCobreEstimado());
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/cobre/historico", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "application/json", "");
        server.sendContent("[");
        char bufCuU[176];
        for (uint8_t i = 0; i < cuHistTotal; i++) {
            uint8_t idx = (cuHistInd + IonizadorConfig::CU_HISTORICO_MAX - cuHistTotal + i) % IonizadorConfig::CU_HISTORICO_MAX;
            RegistroCobre &m = historicoCobre[idx];
            snprintf(bufCuU, sizeof(bufCuU),
                "%s{\"id\":%d,\"epoch\":%u,\"uptime_s\":%u,\"ppm_medido\":%.2f,\"ppm_estimado\":%.2f,\"massa_acum_g\":%.2f}",
                (i > 0) ? "," : "", i + 1, (unsigned)m.epoch, (unsigned)m.uptime_s,
                m.ppm_medido, m.ppm_estimado, m.massa_acum_g);
            server.sendContent(bufCuU);
        }
        server.sendContent("]");
        server.sendContent("");
    });

    server.on("/api/cobre/exportar.csv", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.sendHeader("Content-Disposition", "attachment; filename=\"historico_cobre.csv\"");
        server.send(200, "text/csv; charset=utf-8", "");
        server.sendContent("ID;Data_Hora;Uptime_s;PPM_Medido;PPM_Estimado;Massa_Acumulada_g;Corrente_A\r\n");
        char linhaCuU[IonizadorConfig::BUFFER_CSV_LINHA_BYTES];
        char dbufU[24] = "epoch_invalido";
        for (uint8_t i = 0; i < cuHistTotal; i++) {
            uint8_t idx = (cuHistInd + IonizadorConfig::CU_HISTORICO_MAX - cuHistTotal + i) % IonizadorConfig::CU_HISTORICO_MAX;
            RegistroCobre &m = historicoCobre[idx];
            if (m.epoch > 0) {
                time_t t = (time_t)m.epoch;
                struct tm *lt = localtime(&t);
                if (lt) strftime(dbufU, sizeof(dbufU), "%Y-%m-%d %H:%M:%S", lt);
            } else {
                snprintf(dbufU, sizeof(dbufU), "boot+%us", (unsigned)m.uptime_s);
            }
            snprintf(linhaCuU, sizeof(linhaCuU), "%d;%s;%u;%.2f;%.2f;%.2f;%.2f\r\n",
                     i + 1, dbufU, (unsigned)m.uptime_s, m.ppm_medido, m.ppm_estimado,
                     m.massa_acum_g, m.corrente_a);
            server.sendContent(linhaCuU);
        }
        server.sendContent("");
    });

    // 10. Reset Manual do Barramento I2C (rota de bancada)
#if FIRMWARE_ENGENHARIA
    server.on("/api/i2c/reset", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        recoverI2CBus();
        falhasConsecutivasI2C = 0;
        server.send(200, "application/json", "{\"status\":\"ok\",\"mensagem\":\"Barramento I2C reinicializado via firmware com 9 pulsos em SCL\"}");
    });
#endif

    // 11. Ajuste de Corrente Manual com Rampa
    server.on("/api/manual/pwm", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        // Não permite sair do estado de FAULT por este caminho: exige /api/reset
        if (estadoSistema == SystemState::FAULT) {
            server.send(409, "application/json",
                        "{\"status\":\"erro\",\"mensagem\":\"Falha ativa: use /api/reset\"}");
            return;
        }
        // Limpeza em curso: manual indisponível (modos mutuamente exclusivos)
        if (modoLimpezaAtivo) {
            server.send(409, "application/json",
                        "{\"status\":\"erro\",\"mensagem\":\"Limpeza de eletrodos em andamento: aguarde o término para usar o manual\"}");
            return;
        }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            const char* corpo = corpoStr.c_str();
            long pwmLido = jsonInteiro(corpo, "pwm", -1);
            if (pwmLido >= 0) {
                int novoPwm = (int)pwmLido;
                if (novoPwm >= 0 && novoPwm <= 100) {
                    // Guarda a preferência manual do usuário (fonte de verdade)
                    potenciaManualPct = novoPwm;
                    // Comando manual assume o controle: a agenda deixa de comandar a
                    // run atual e marca a janela aberta como "consumida" (retomada só
                    // na próxima janela).
                    modoAtivo = ModoOperacao::MANUAL;
                    agendaRodando = false;
                    correnteTargetPct = novoPwm;
                    if (novoPwm > 0) {
                        modoManualAtivo = true;
                        registrarJanelaConsumidaAgora();
                        solicitarInicioIonizacao(obterPerifericosAtivos().bomba_aux_ativa);
                    } else {
                        modoManualAtivo = false;
                        registrarHistereseManual();
                        estadoSistema = SystemState::RAMP_DOWN;
                    }
                }
            }
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"pwm_alvo\":%d,\"pwm_manual\":%d,\"manual_ativo\":%s}",
                 correnteTargetPct, potenciaManualPct, modoManualAtivo ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 11b. Seleção do Modo de Operação do Usuário (Acompanha a Bomba / Agendado / Manual)
    server.on("/api/modo", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (estadoSistema == SystemState::FAULT) {
            server.send(409, "application/json",
                        "{\"status\":\"erro\",\"mensagem\":\"Falha ativa: use /api/reset\"}");
            return;
        }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            char m[24];
            if (jsonTexto(corpoStr.c_str(), "modo", m, sizeof(m))) {
                if (strcmp(m, "ACOMPANHA_BOMBA") == 0) modoUsuario = ModoUsuario::ACOMPANHA_BOMBA;
                else if (strcmp(m, "AGENDADO") == 0) modoUsuario = ModoUsuario::AGENDADO;
                else if (strcmp(m, "MANUAL") == 0) modoUsuario = ModoUsuario::MANUAL;
                prefs.putUChar("modo_user", (uint8_t)modoUsuario);
                aplicarModoUsuario(false);
                Serial.printf("[MODO] Usuario selecionou: %s.\n", nomeModoUsuario(modoUsuario));
            }
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"modo\":\"%s\"}",
                 nomeModoUsuario(modoUsuario));
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 12. Inversão de Polaridade e intervalo automático (rota de ENGENHARIA)
#if FIRMWARE_ENGENHARIA
    server.on("/api/manual/polaridade", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        emDeadTimeInversao = true;
        msInicioDeadTime = millis();
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"inversao_iniciada\":true,\"polaridade_direta\":%s}", (!polaridadeDireta) ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // Leitura/ajuste do intervalo de inversão automática (anti-desgaste dos eletrodos)
    server.on("/api/eng/inversao", HTTP_GET, []() {
        if (!autenticado()) return;
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"intervalo_s\":%u,\"carga_alvo_mah\":%.0f,\"carga_atual_mah\":%.0f,\"tempo_ion_s\":%u,\"polaridade_direta\":%s}",
            (unsigned)inversaoIntervaloSeg, alvoCargaAh * 1000.0f, cargaAcumuladaAh * 1000.0f,
            (unsigned)(msIonizacaoAcumulada / 1000UL), polaridadeDireta ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/inversao", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            const char* corpo = corpoStr.c_str();
            long val = jsonInteiro(corpo, "intervalo_s", -1);
            if (val >= 0) {
                if (val < 60) val = 60;
                if (val > 86400) val = 86400;
                inversaoIntervaloSeg = (uint32_t)val;
                prefs.putUInt("inv_int", inversaoIntervaloSeg);
            }
            long mah = jsonInteiro(corpo, "carga_alvo_mah", -1);
            if (mah >= 0) {
                if (mah < 10) mah = 10;         // mínimo 10 mAh
                if (mah > 100000) mah = 100000; // máximo 100 Ah
                alvoCargaAh = mah / 1000.0f;
                prefs.putFloat("inv_carga", alvoCargaAh);
            }
            Serial.printf("[ENG] Inversao: carga alvo=%.0f mAh, tempo max=%u s.\n",
                          alvoCargaAh * 1000.0f, (unsigned)inversaoIntervaloSeg);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"intervalo_s\":%u,\"carga_alvo_mah\":%.0f}",
            (unsigned)inversaoIntervaloSeg, alvoCargaAh * 1000.0f);
        server.send(200, "application/json", jsonBufferEstatico);
    });
#endif

    // 13. Toggle Bomba Auxiliar (Controle Seguro com Lógica Active-Low)
    server.on("/api/manual/bomba", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        bombaLigada = !bombaLigada;
        digitalWrite(IonizadorConfig::PIN_RELE_BOMBA, bombaLigada ? IonizadorConfig::RELE_BOMBA_NIVEL_LIGADO : IonizadorConfig::RELE_BOMBA_NIVEL_DESLIGADO);
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"bomba_ligada\":%s}", bombaLigada ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 14. Tabela Circular de Falhas para Auditoria (streaming — suporta os 50 registros)
    server.on("/api/auditoria/falhas", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "application/json", "");
        server.sendContent("[");
        char bufReg[288];
        for (uint8_t i = 0; i < totalFalhasRegistradas; i++) {
            uint8_t idx = (indiceHistoricoFalhas + IonizadorConfig::MAX_HISTORICO_FALHAS - totalFalhasRegistradas + i) % IonizadorConfig::MAX_HISTORICO_FALHAS;
            RegistroFalhaAuditoria &f = historicoFalhas[idx];
            const char* modoStr = (f.modo_operacao == 0) ? "Manual" : ((f.modo_operacao == 1) ? "Semanal" : "Limpeza");
            snprintf(bufReg, sizeof(bufReg),
                "%s{\"id\":%d,\"data\":\"+%us\",\"codigo\":\"%s\",\"motivo\":\"%s\",\"v\":%.1f,\"a\":%.2f,\"t\":%.1f,\"r\":%.1f,\"fluxo\":\"%s\",\"modo\":\"%s\"}",
                (i > 0) ? "," : "", i + 1, (unsigned)f.timestamp_s, f.codigo, f.motivo,
                f.tensao_v, f.corrente_a, f.temperatura_c, f.resistividade_ohm,
                f.fluxo_detectado ? "Com Fluxo" : "Sem Fluxo", modoStr);
            server.sendContent(bufReg);
        }
        server.sendContent("]");
    });

    // 15. Exportação de Log CSV em Streaming Chunked (Suporta 50 eventos sem esgotar RAM)
    server.on("/api/auditoria/exportar.csv", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.sendHeader("Content-Disposition", "attachment; filename=\"historico_falhas_ionizador.csv\"");
        server.send(200, "text/csv; charset=utf-8", "");

        // Cabeçalho CSV
        server.sendContent("ID;Data_Hora;Codigo_Falha;Motivo;Tensao_V;Corrente_A;Temperatura_C;Resistividade_Ohm;Status_Fluxostato;Modo_Operacao\r\n");

        char linhaCsv[IonizadorConfig::BUFFER_CSV_LINHA_BYTES];
        for (uint8_t i = 0; i < totalFalhasRegistradas; i++) {
            uint8_t idx = (indiceHistoricoFalhas + IonizadorConfig::MAX_HISTORICO_FALHAS - totalFalhasRegistradas + i) % IonizadorConfig::MAX_HISTORICO_FALHAS;
            RegistroFalhaAuditoria &f = historicoFalhas[idx];
            const char* modoStr = (f.modo_operacao == 0) ? "Manual" : ((f.modo_operacao == 1) ? "Semanal" : "Limpeza");
            
            snprintf(linhaCsv, sizeof(linhaCsv),
                "%d;+%us;%s;%s;%.2f;%.2f;%.1f;%.1f;%s;%s\r\n",
                i + 1, (unsigned)f.timestamp_s, f.codigo, f.motivo,
                f.tensao_v, f.corrente_a, f.temperatura_c, f.resistividade_ohm,
                f.fluxo_detectado ? "Com Fluxo" : "Sem Fluxo", modoStr
            );
            server.sendContent(linhaCsv);
        }
        server.sendContent(""); // Finaliza o stream chunked
    });

    // 16. Programação Semanal: GET devolve a agenda salva; POST valida e persiste na NVS
    server.on("/api/semanal", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "application/json", "");
        server.sendContent("{\"agenda\":[");
        char bufJanela[160];
        for (int d = 0; d < 7; d++) {
            if (d) server.sendContent(",");
            server.sendContent("[");
            for (int i = 0; i < IonizadorConfig::MAX_JANELAS_POR_DIA; i++) {
                JanelaOperacao &j = agendaSemanal[d][i];
                if (i) server.sendContent(",");
                snprintf(bufJanela, sizeof(bufJanela),
                    "{\"hab\":%s,\"ini\":\"%02u:%02u\",\"fim\":\"%02u:%02u\",\"pwm\":%u}",
                    j.habilitada ? "true" : "false", j.hora_inicio, j.minuto_inicio, j.hora_fim, j.minuto_fim,
                    j.potencia_pwm);
                server.sendContent(bufJanela);
            }
            server.sendContent("]");
        }
        server.sendContent("]}");
    });

    server.on("/api/semanal", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (!server.hasArg("plain")) {
            server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Corpo da requisicao vazio\"}");
            return;
        }

        String corpoStr = server.arg("plain");
        const char* corpo = corpoStr.c_str();
        if (parsearAgendaJSON(corpo)) {
            prefs.putBytes("agenda", agendaSemanal, sizeof(agendaSemanal));
            server.send(200, "application/json", "{\"status\":\"ok\",\"mensagem\":\"Programacao salva na NVS\"}");
        } else {
            server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"JSON da agenda invalido\"}");
        }
    });

    // 17. Comissionamento de Bancada: Habilitar Potência Física (rota de ENGENHARIA)
#if FIRMWARE_ENGENHARIA
    server.on("/api/teste/potencia_hab", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            int hab = jsonBooleano(server.arg("plain").c_str(), "habilitada");
            if (hab == 1) {
                // Liberacao recusada com falha ativa: o latch FAULT so sai por
                // /api/reset com condicoes de seguranca confirmadas.
                if (estadoSistema == SystemState::FAULT) {
                    server.send(409, "application/json",
                                "{\"status\":\"erro\",\"mensagem\":\"Falha ativa: resolva a causa e use /api/reset antes de liberar a potencia\"}");
                    return;
                }
                saidaPotenciaHabilitada = true;
                registrarEventoAuditoria("POTENCIA_HAB", "Potencia fisica LIBERADA via rota de engenharia");
            } else if (hab == 0) {
                saidaPotenciaHabilitada = false;
                aplicarSaidaPotencia(0);
                registrarEventoAuditoria("POTENCIA_HAB", "Potencia fisica BLOQUEADA via rota de engenharia");
            }
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"potencia_habilitada\":%s}", saidaPotenciaHabilitada ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });
#endif

    // 18. Reset Manual de Falha
    server.on("/api/reset", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        aplicarResetFalha();
        server.send(200, "application/json", "{\"status\":\"reset_processado\"}");
    });

    // 18b. Troca da senha da API (autenticado)
    server.on("/api/auth/senha", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            String cs = server.arg("plain");
            char nova[40] = "";
            jsonTexto(cs.c_str(), "senha", nova, sizeof(nova));
            if (strlen(nova) >= 4) {
                apiSenha = nova;
                prefs.putString("api_pass", apiSenha);
                server.send(200, "application/json", "{\"status\":\"ok\",\"mensagem\":\"Senha atualizada\"}");
            } else {
                server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Senha muito curta (min 4)\"}");
            }
        } else {
            server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Corpo vazio\"}");
        }
    });

    // 19. Injeção de Cenários de Bancada (rota de ENGENHARIA)
#if FIRMWARE_ENGENHARIA
    server.on("/api/teste/cenario", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        char cenario[24] = "";
        if (server.hasArg("plain")) {
            jsonTexto(server.arg("plain").c_str(), "cenario", cenario, sizeof(cenario));
        }

        if (strcmp(cenario, "normal") == 0) {
            sensorTensaoV = 12.0f;
            sensorTemperaturaC = 25.0f;
            resistividadeMediaOhm = 24.0f;
            resistividadeOhm = 24.0f;
            divergenciaResistividadePct = 0.0f;
            alarmeResistividadeDivergente = false;
            Serial.println("[SIM] Sensores normalizados: 12.0V, 25C, Fluxo OK.");
        } else if (strcmp(cenario, "subtensao") == 0) {
            sensorTensaoV = 9.2f;
            registrarFalha("E_UNDERVOLTAGE", "Subtensao de barramento (<10.5V)");
        } else if (strcmp(cenario, "sobretensao") == 0) {
            sensorTensaoV = 14.5f;
            registrarFalha("E_OVERVOLTAGE", "Sobretensao de barramento (>13.8V)");
        } else if (strcmp(cenario, "sobrecorrente") == 0) {
            sensorCorrenteA = 2.85f;
            registrarFalha("E_OVERCURRENT", "Sobrecorrente no circuito (>1.5A)");
        } else if (strcmp(cenario, "sobretemperatura") == 0) {
            sensorTemperaturaC = 68.0f;
            if (sensorTempHabilitado) {
                registrarFalha("E_OVERTEMP", "Sobretemperatura no controlador (>60C)");
            } else {
                Serial.println("[SIM] Sobretemperatura ignorada: sensor desativado (fallback 25C).");
            }
        } else if (strcmp(cenario, "calcificacao") == 0) {
            resistividadeOhm = 42.0f;
            divergenciaResistividadePct = 75.0f;
            alarmeResistividadeDivergente = true;
            Serial.println("[RESISTIVIDADE] Incrustacao injetada: R=42 Ohm (+75% divergencia).");
        } else {
            server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Cenario desconhecido\"}");
            return;
        }

        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"cenario\":\"%s\"}", cenario);
        server.send(200, "application/json", jsonBufferEstatico);
    });
#endif

#if FIRMWARE_ENGENHARIA
    // 20. Acionamento DIRETO da Bomba Auxiliar (bypass da sequência automática;
    //     permitido apenas com o sistema em repouso para não brigar com a FSM)
    server.on("/api/eng/bomba", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (estadoSistema != SystemState::OFF && estadoSistema != SystemState::BOOT_WAIT) {
            server.send(409, "application/json",
                        "{\"status\":\"erro\",\"mensagem\":\"Sequencia automatica em curso: aguarde ou desligue antes do acionamento direto\"}");
            return;
        }
        if (server.hasArg("plain")) {
            int ligar = jsonBooleano(server.arg("plain").c_str(), "ligar");
            if (ligar == 1) ligarBombaAux();
            else if (ligar == 0) desligarBombaAux();
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
                 "{\"status\":\"ok\",\"bomba_ligada\":%s}", bombaLigada ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 21. Strobe dos LEDs de Status (GPIO 23) e Falha (GPIO 4) — teste visual
    server.on("/api/eng/leds", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            int ativar = jsonBooleano(server.arg("plain").c_str(), "ativo");
            if (ativar == 1) {
                engStrobeAtivo = true;
                engStrobeFase = true;
                msUltimoStrobe = millis();
            } else if (ativar == 0) {
                engStrobeAtivo = false;
                // Restaura estado base; os gerenciadores do loop corrigem em seguida
                digitalWrite(IonizadorConfig::PIN_LED_STATUS, LOW);
                digitalWrite(IonizadorConfig::PIN_LED_FALHA, (estadoSistema == SystemState::FAULT) ? HIGH : LOW);
            }
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
                 "{\"status\":\"ok\",\"strobe_ativo\":%s}", engStrobeAtivo ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 22. Parâmetros de bancada: tempos e rampa — leitura (GET) e gravação NVS (POST)
    server.on("/api/eng/tempos", HTTP_GET, []() {
        if (!autenticado()) return;
        bool alterado = (tempoPreFluxoS != IonizadorConfig::BOMBA_ATRASO_PRE_FLUXO_PADRAO_S ||
                         tempoPospurgaS != IonizadorConfig::BOMBA_ATRASO_POS_PURGA_PADRAO_S ||
                         duracaoSondagemMs != IonizadorConfig::PROBE_DURATION_MS ||
                         tempoEstabilizacaoMs != IonizadorConfig::STABILIZATION_MS ||
                         deadTimeInversaoMs != IonizadorConfig::DRV8871_DEAD_TIME_MS ||
                         rampaIncSubidaPct != IonizadorConfig::RAMP_INC_PERCENT ||
                         rampaIncDescidaPct != IonizadorConfig::RAMP_INC_PERCENT ||
                         rampaPassoMs != IonizadorConfig::RAMP_STEP_MS);
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"pre_fluxo_s\":%u,\"pos_purga_s\":%u,\"sondagem_ms\":%u,\"estabilizacao_ms\":%u,\"dead_time_ms\":%u,"
            "\"rampa_subida_pct\":%u,\"rampa_descida_pct\":%u,\"rampa_passo_ms\":%u,"
            "\"padrao_fabrica\":{\"pre_fluxo_s\":%u,\"pos_purga_s\":%u,\"sondagem_ms\":%u,\"estabilizacao_ms\":%u,\"dead_time_ms\":%u,"
            "\"rampa_subida_pct\":%u,\"rampa_descida_pct\":%u,\"rampa_passo_ms\":%u},"
            "\"alterado_do_padrao\":%s}",
            (unsigned)tempoPreFluxoS, (unsigned)tempoPospurgaS, (unsigned)duracaoSondagemMs,
            (unsigned)tempoEstabilizacaoMs, (unsigned)deadTimeInversaoMs,
            (unsigned)rampaIncSubidaPct, (unsigned)rampaIncDescidaPct, (unsigned)rampaPassoMs,
            (unsigned)IonizadorConfig::BOMBA_ATRASO_PRE_FLUXO_PADRAO_S,
            (unsigned)IonizadorConfig::BOMBA_ATRASO_POS_PURGA_PADRAO_S,
            (unsigned)IonizadorConfig::PROBE_DURATION_MS,
            (unsigned)IonizadorConfig::STABILIZATION_MS,
            (unsigned)IonizadorConfig::DRV8871_DEAD_TIME_MS,
            (unsigned)IonizadorConfig::RAMP_INC_PERCENT,
            (unsigned)IonizadorConfig::RAMP_INC_PERCENT,
            (unsigned)IonizadorConfig::RAMP_STEP_MS,
            alterado ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/tempos", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            const char* corpo = server.arg("plain").c_str();
            if (jsonBooleano(corpo, "padrao_fabrica") == 1) {
                // Restaurar padrões de fábrica (apaga as chaves da NVS)
                tempoPreFluxoS = IonizadorConfig::BOMBA_ATRASO_PRE_FLUXO_PADRAO_S;
                tempoPospurgaS = IonizadorConfig::BOMBA_ATRASO_POS_PURGA_PADRAO_S;
                duracaoSondagemMs = IonizadorConfig::PROBE_DURATION_MS;
                tempoEstabilizacaoMs = IonizadorConfig::STABILIZATION_MS;
                deadTimeInversaoMs = IonizadorConfig::DRV8871_DEAD_TIME_MS;
                rampaIncSubidaPct = IonizadorConfig::RAMP_INC_PERCENT;
                rampaIncDescidaPct = IonizadorConfig::RAMP_INC_PERCENT;
                rampaPassoMs = IonizadorConfig::RAMP_STEP_MS;
                prefs.remove("t_pre_s"); prefs.remove("t_pos_s"); prefs.remove("t_probe_ms");
                prefs.remove("t_estab_ms"); prefs.remove("t_dead_ms");
                prefs.remove("r_up"); prefs.remove("r_dn"); prefs.remove("r_ms");
                Serial.println("[ENG] Parametros de tempo/rampa restaurados para os padroes de fabrica.");
            } else {
                long v;
                v = jsonInteiro(corpo, "pre_fluxo_s", -1);
                if (v >= 0) {
                    tempoPreFluxoS = (uint32_t)constrain((unsigned long)v,
                                        (unsigned long)IonizadorConfig::TEMPO_PRE_FLUXO_MIN_S,
                                        (unsigned long)IonizadorConfig::TEMPO_PRE_FLUXO_MAX_S);
                    prefs.putUInt("t_pre_s", tempoPreFluxoS);
                }
                v = jsonInteiro(corpo, "pos_purga_s", -1);
                if (v >= 0) {
                    tempoPospurgaS = (uint32_t)constrain((unsigned long)v,
                                         (unsigned long)IonizadorConfig::TEMPO_POS_PURGA_MIN_S,
                                         (unsigned long)IonizadorConfig::TEMPO_POS_PURGA_MAX_S);
                    prefs.putUInt("t_pos_s", tempoPospurgaS);
                }
                v = jsonInteiro(corpo, "sondagem_ms", -1);
                if (v >= 0) {
                    duracaoSondagemMs = (uint32_t)constrain((unsigned long)v,
                                          (unsigned long)IonizadorConfig::SONDAGEM_MIN_MS,
                                          (unsigned long)IonizadorConfig::SONDAGEM_MAX_MS);
                    prefs.putUInt("t_probe_ms", duracaoSondagemMs);
                }
                v = jsonInteiro(corpo, "estabilizacao_ms", -1);
                if (v >= 0) {
                    tempoEstabilizacaoMs = (uint32_t)constrain((unsigned long)v,
                                             (unsigned long)IonizadorConfig::ESTABILIZACAO_MIN_MS,
                                             (unsigned long)IonizadorConfig::ESTABILIZACAO_MAX_MS);
                    prefs.putUInt("t_estab_ms", tempoEstabilizacaoMs);
                }
                v = jsonInteiro(corpo, "dead_time_ms", -1);
                if (v >= 0) {
                    deadTimeInversaoMs = (uint32_t)constrain((unsigned long)v,
                                           (unsigned long)IonizadorConfig::DEAD_TIME_MIN_MS,
                                           (unsigned long)IonizadorConfig::DEAD_TIME_MAX_MS);
                    prefs.putUInt("t_dead_ms", deadTimeInversaoMs);
                }
                v = jsonInteiro(corpo, "rampa_subida_pct", -1);
                if (v >= 0) {
                    rampaIncSubidaPct = (uint8_t)constrain((unsigned long)v,
                                          (unsigned long)IonizadorConfig::RAMPA_INC_MIN_PCT,
                                          (unsigned long)IonizadorConfig::RAMPA_INC_MAX_PCT);
                    prefs.putUChar("r_up", rampaIncSubidaPct);
                }
                v = jsonInteiro(corpo, "rampa_descida_pct", -1);
                if (v >= 0) {
                    rampaIncDescidaPct = (uint8_t)constrain((unsigned long)v,
                                           (unsigned long)IonizadorConfig::RAMPA_INC_MIN_PCT,
                                           (unsigned long)IonizadorConfig::RAMPA_INC_MAX_PCT);
                    prefs.putUChar("r_dn", rampaIncDescidaPct);
                }
                v = jsonInteiro(corpo, "rampa_passo_ms", -1);
                if (v >= 0) {
                    rampaPassoMs = (uint16_t)constrain((unsigned long)v,
                                     (unsigned long)IonizadorConfig::RAMPA_PASSO_MIN_MS,
                                     (unsigned long)IonizadorConfig::RAMPA_PASSO_MAX_MS);
                    prefs.putUShort("r_ms", rampaPassoMs);
                }
                Serial.printf("[ENG] Bancada: pre=%us pos=%us probe=%ums estab=%ums dead=%ums | rampa: +%u%%/-%u%% a cada %ums\n",
                              (unsigned)tempoPreFluxoS, (unsigned)tempoPospurgaS, (unsigned)duracaoSondagemMs,
                              (unsigned)tempoEstabilizacaoMs, (unsigned)deadTimeInversaoMs,
                              (unsigned)rampaIncSubidaPct, (unsigned)rampaIncDescidaPct, (unsigned)rampaPassoMs);
            }
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"pre_fluxo_s\":%u,\"pos_purga_s\":%u,\"sondagem_ms\":%u,\"estabilizacao_ms\":%u,\"dead_time_ms\":%u,"
            "\"rampa_subida_pct\":%u,\"rampa_descida_pct\":%u,\"rampa_passo_ms\":%u}",            (unsigned)tempoPreFluxoS, (unsigned)tempoPospurgaS, (unsigned)duracaoSondagemMs,
            (unsigned)tempoEstabilizacaoMs, (unsigned)deadTimeInversaoMs,
            (unsigned)rampaIncSubidaPct, (unsigned)rampaIncDescidaPct, (unsigned)rampaPassoMs);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 23. Diagnóstico INA226/I2C + Informações do Sistema (rota de ENGENHARIA)
    server.on("/api/eng/diagnostico", HTTP_GET, []() {
        if (!autenticado()) return;
        uint32_t taxaFalhaPct = 0;
        if (amostrasJanelaI2C > 0) taxaFalhaPct = (uint32_t)falhasJanelaI2C * 100U / amostrasJanelaI2C;
        unsigned long idadeUltimaLeitura = millis() - msUltimaLeituraValida;
        int rssi = (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0;
        int nJson = snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"tensao_v\":%.3f,\"corrente_a\":%.4f,\"leitura_valida\":%s,"
            "\"mfg_id\":\"0x%04X\",\"mfg_ok\":%s,"
            "\"i2c\":{\"janela_ms\":%u,\"amostras\":%u,\"falhas\":%u,\"taxa_falha_pct\":%u,"
            "\"falhas_consecutivas\":%u,\"idade_ultima_leitura_ms\":%u},"
            "\"controle\":{\"pid_ativo\":%s,\"pwm_alvo_pct\":%u,\"pwm_atual_pct\":%u,"
            "\"corrente_estimada_a\":%.3f,\"corrente_real_a\":%.3f},"
            "\"sistema\":{\"versao\":\"%s\",\"uptime_s\":%lu,\"heap_livre\":%u,\"rssi_dbm\":%d,"
            "\"wifi_conectado\":%s,\"ap_ativo\":%s,\"ip\":\"%s\",\"strobe_ativo\":%s}}",
            sensorTensaoV, sensorCorrenteA,
            leituraSensorValida ? "true" : "false",
            inaManufacturerId, inaIdentificadoNoBoot ? "true" : "false",
            (unsigned)IonizadorConfig::I2C_JANELA_DIAGNOSTICO_MS,
            (unsigned)amostrasJanelaI2C, (unsigned)falhasJanelaI2C, (unsigned)taxaFalhaPct,
            (unsigned)falhasConsecutivasI2C, (unsigned)idadeUltimaLeitura,
            (!pidMalhaAbertaTeste) ? "true" : "false",
            (unsigned)correnteTargetPct, (unsigned)correnteAtualPct,
            correnteEstimadaA, sensorCorrenteA,
            IonizadorConfig::FIRMWARE_VERSION,
            (unsigned long)(millis() / 1000UL), (unsigned)ESP.getFreeHeap(), rssi,
            (WiFi.status() == WL_CONNECTED) ? "true" : "false",
            apLigado ? "true" : "false",
            WiFi.localIP().toString().c_str(),
            engStrobeAtivo ? "true" : "false");
        if (nJson < 0 || (size_t)nJson >= sizeof(jsonBufferEstatico)) {
            Serial.println("[HTTP] AVISO: resposta /api/eng/diagnostico TRUNCADA (buffer JSON insuficiente).");
        }
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 24. Relatório de Comissionamento: snapshot completo em JSON streaming chunked
    //     (mesmo padrão da exportação de auditoria — suporta histórico de 50 falhas)
    server.on("/api/eng/relatorio", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.sendHeader("Content-Disposition", "attachment; filename=\"relatorio_comissionamento.json\"");
        server.send(200, "application/json", "");

        // Buffer LOCAL de STACK (sem fragmentação de heap). Pior caso calculado
        // por chunk: cabecalho ~147B, sensores ~294B, i2c+tempos ~262B, pid ~92B.
        // Antes: bufRel[512] com os trechos i2c+tempos+pid unificados (~463B) —
        // margem de apenas ~49B: qualquer campo novo truncaria o JSON
        // SILENCIOSAMENTE no meio do stream, corrompendo o relatório baixado.
        char bufRel[640];
        uint32_t taxaFalhaPct = (amostrasJanelaI2C > 0)
                                ? (uint32_t)falhasJanelaI2C * 100U / amostrasJanelaI2C : 0;

        // Cabeçalho + identificação do equipamento
        int nRel = snprintf(bufRel, sizeof(bufRel),
            "{\"tipo\":\"relatorio_comissionamento\",\"versao_firmware\":\"%s\","
            "\"uptime_s\":%lu,\"heap_livre\":%u,\"rssi_dbm\":%d,\"ip\":\"%s\",",
            IonizadorConfig::FIRMWARE_VERSION, (unsigned long)(millis() / 1000UL),
            (unsigned)ESP.getFreeHeap(),
            (WiFi.status() == WL_CONNECTED) ? (int)WiFi.RSSI() : 0,
            WiFi.localIP().toString().c_str());
        if (nRel < 0 || (size_t)nRel >= sizeof(bufRel)) {
            Serial.println("[HTTP] AVISO: relatorio TRUNCADO no cabecalho (buffer insuficiente).");
        }
        server.sendContent(bufRel);

        // Snapshot dos sensores no instante do relatório
        nRel = snprintf(bufRel, sizeof(bufRel),
            "\"sensores\":{\"tensao_v\":%.3f,\"corrente_a\":%.4f,\"temperatura_c\":%.1f,"
            "\"resistividade_ohm\":%.1f,\"resistividade_media_ohm\":%.1f,\"leitura_valida\":%s,"
            "\"fluxo_detectado\":%s,\"bomba_ligada\":%s,\"polaridade_direta\":%s,"
            "\"potencia_habilitada\":%s,\"corrente_atual_pct\":%u},",
            sensorTensaoV, sensorCorrenteA, sensorTemperaturaC,
            resistividadeOhm, resistividadeMediaOhm,
            leituraSensorValida ? "true" : "false",
            "true", // fluxostato removido: campo mantido por compatibilidade
            bombaLigada ? "true" : "false",
            polaridadeDireta ? "true" : "false",
            saidaPotenciaHabilitada ? "true" : "false",
            (unsigned)correnteAtualPct);
        if (nRel < 0 || (size_t)nRel >= sizeof(bufRel)) {
            Serial.println("[HTTP] AVISO: relatorio TRUNCADO no trecho sensores (buffer insuficiente).");
        }
        server.sendContent(bufRel);

        // Diagnóstico I2C e parâmetros de tempo de bancada (trecho dividido em 2:
        // antes i2c+tempos+pid saíam numa única snprintf de ~463B — agora cada
        // parte tem folga >300B e o PID fica em um chunk próprio, facilmente auditável)
        nRel = snprintf(bufRel, sizeof(bufRel),
            "\"i2c\":{\"mfg_id\":\"0x%04X\",\"mfg_ok\":%s,\"amostras_janela\":%u,\"falhas_janela\":%u,"
            "\"taxa_falha_pct\":%u,\"falhas_consecutivas\":%u},"
            "\"tempos_bancada\":{\"pre_fluxo_s\":%u,\"pos_purga_s\":%u,\"sondagem_ms\":%u,"
            "\"estabilizacao_ms\":%u,\"dead_time_ms\":%u,\"rampa_subida_pct\":%u,\"rampa_descida_pct\":%u,"
            "\"rampa_passo_ms\":%u,\"inversao_intervalo_s\":%u,\"carga_alvo_mah\":%.0f},",
            inaManufacturerId, inaIdentificadoNoBoot ? "true" : "false",
            (unsigned)amostrasJanelaI2C, (unsigned)falhasJanelaI2C, (unsigned)taxaFalhaPct,
            (unsigned)falhasConsecutivasI2C,
            (unsigned)tempoPreFluxoS, (unsigned)tempoPospurgaS, (unsigned)duracaoSondagemMs,
            (unsigned)tempoEstabilizacaoMs, (unsigned)deadTimeInversaoMs,
            (unsigned)rampaIncSubidaPct, (unsigned)rampaIncDescidaPct, (unsigned)rampaPassoMs,
            (unsigned)inversaoIntervaloSeg, alvoCargaAh * 1000.0f);
        if (nRel < 0 || (size_t)nRel >= sizeof(bufRel)) {
            Serial.println("[HTTP] AVISO: relatorio TRUNCADO no trecho i2c/tempos (buffer insuficiente).");
        }
        server.sendContent(bufRel);

        // Controlador PID de corrente (estado no instante do relatório)
        nRel = snprintf(bufRel, sizeof(bufRel),
            "\"pid\":{\"ativo\":%s,\"setpoint_a\":%.2f,\"inom_a\":%.2f,\"kp\":%.1f,\"ki\":%.1f,\"kd\":%.1f},",
            (!pidMalhaAbertaTeste) ? "true" : "false", pidSetpointEfetivoA(), pidINominalA, pidKp, pidKi, pidKd);
        if (nRel < 0 || (size_t)nRel >= sizeof(bufRel)) {
            Serial.println("[HTTP] AVISO: relatorio TRUNCADO no trecho pid (buffer insuficiente).");
        }
        server.sendContent(bufRel);

        // Limpeza de Eletrodos (parâmetros no instante do relatório)
        nRel = snprintf(bufRel, sizeof(bufRel),
            "\"limpeza\":{\"inom_a\":%.2f,\"duracao_min\":%u,\"purga_janela_min\":%u,\"purga_modo\":%u},",
            limpezaInomA, (unsigned)limpezaDuracaoMin, (unsigned)purgaJanelaMin, (unsigned)purgaModo);
        if (nRel < 0 || (size_t)nRel >= sizeof(bufRel)) {
            Serial.println("[HTTP] AVISO: relatorio TRUNCADO no trecho limpeza (buffer insuficiente).");
        }
        server.sendContent(bufRel);

        // Histórico circular de falhas (mesmo padrão da rota 14)
        server.sendContent("\"historico_falhas\":[");
        char bufReg[288];
        for (uint8_t i = 0; i < totalFalhasRegistradas; i++) {
            uint8_t idx = (indiceHistoricoFalhas + IonizadorConfig::MAX_HISTORICO_FALHAS - totalFalhasRegistradas + i) % IonizadorConfig::MAX_HISTORICO_FALHAS;
            RegistroFalhaAuditoria &f = historicoFalhas[idx];
            int nReg = snprintf(bufReg, sizeof(bufReg),
                "%s{\"id\":%d,\"data\":\"+%us\",\"codigo\":\"%s\",\"motivo\":\"%s\",\"v\":%.1f,\"a\":%.2f,\"t\":%.1f}\n",
                (i > 0) ? "," : "", i + 1, (unsigned)f.timestamp_s, f.codigo, f.motivo,
                f.tensao_v, f.corrente_a, f.temperatura_c);
            if (nReg < 0 || (size_t)nReg >= sizeof(bufReg)) {
                Serial.println("[HTTP] AVISO: relatorio TRUNCADO em historico_falhas (buffer insuficiente).");
            }
            server.sendContent(bufReg);
        }
        server.sendContent("]");
        server.sendContent("}");
        server.sendContent(""); // Finaliza o stream chunked
    });

    // 25. Reset de Fábrica pela WEB — exige {"confirmar":"SIM"} no corpo.
    //     Mesmo efeito do botão físico: apaga a NVS inteira e reinicia.
    server.on("/api/eng/reset_fabrica", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        char confirmacao[8] = "";
        if (server.hasArg("plain")) {
            jsonTexto(server.arg("plain").c_str(), "confirmar", confirmacao, sizeof(confirmacao));
        }
        if (strcmp(confirmacao, "SIM") != 0) {
            server.send(400, "application/json",
                        "{\"status\":\"erro\",\"mensagem\":\"Confirmacao obrigatoria: envie {\\\"confirmar\\\":\\\"SIM\\\"}\"}");
            return;
        }
        Serial.println("[RESET] RESET DE FABRICA via web: apagando NVS...");
        // Corte seguro de saídas antes de reiniciar (mesmo padrão do watchdog)
        correnteTargetPct = 0;
        correnteAtualPct = 0;
        aplicarSaidaPotencia(0);
        desligarBombaAux();
        engStrobeAtivo = false;
        delay(50);
        prefs.clear();
        delay(400);
        ESP.restart();
    });

    // 26. Controlador PID de corrente (loop de controle NORMAL da aplicação):
    //     leitura de ganhos/estado (GET) e ajuste/persistência NVS (POST).
    //     O setpoint em A deriva do alvo % da FSM (sp = alvo% × I nominal).
    //     Em Engenharia, "malha_aberta_teste" suspende o PID p/ teste A/B.
    server.on("/api/eng/pid", HTTP_GET, []() {
        if (!autenticado()) return;
        int nJson = snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"ativo\":%s,\"malha_aberta_teste\":%s,\"setpoint_a\":%.2f,\"inom_a\":%.2f,"
            "\"kp\":%.1f,\"ki\":%.1f,\"kd\":%.1f,"
            "\"pwm_alvo_pct\":%u,\"pwm_atual_pct\":%u,"
            "\"corrente_real_a\":%.3f,\"corrente_estimada_a\":%.3f}",
            (!pidMalhaAbertaTeste) ? "true" : "false", pidMalhaAbertaTeste ? "true" : "false",
            pidSetpointEfetivoA(), pidINominalA, pidKp, pidKi, pidKd,
            (unsigned)correnteTargetPct, (unsigned)correnteAtualPct,
            sensorCorrenteA, correnteEstimadaA);
        if (nJson < 0 || (size_t)nJson >= sizeof(jsonBufferEstatico)) {
            Serial.println("[HTTP] AVISO: resposta /api/eng/pid TRUNCADA (buffer JSON insuficiente).");
        }
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/pid", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            const char* corpo = server.arg("plain").c_str();
            if (jsonBooleano(corpo, "padrao_fabrica") == 1) {
                pidKp = IonizadorConfig::PID_KP_PADRAO;
                pidKi = IonizadorConfig::PID_KI_PADRAO;
                pidKd = IonizadorConfig::PID_KD_PADRAO;
                pidINominalA = IonizadorConfig::PID_INOMINAL_PADRAO_A;
                prefs.remove("pid_kp"); prefs.remove("pid_ki"); prefs.remove("pid_kd"); prefs.remove("pid_inom");
                Serial.println("[ENG] Ganhos do PID restaurados para os padroes de fabrica.");
            } else {
                float f = jsonDecimal(corpo, "kp", -1.0f);
                if (f >= 0.0f) {
                    pidKp = constrain(f, 0.0f, IonizadorConfig::PID_KP_MAX);
                    prefs.putFloat("pid_kp", pidKp);
                }
                f = jsonDecimal(corpo, "ki", -1.0f);
                if (f >= 0.0f) {
                    pidKi = constrain(f, 0.0f, IonizadorConfig::PID_KI_MAX);
                    prefs.putFloat("pid_ki", pidKi);
                }
                f = jsonDecimal(corpo, "kd", -1.0f);
                if (f >= 0.0f) {
                    pidKd = constrain(f, 0.0f, IonizadorConfig::PID_KD_MAX);
                    prefs.putFloat("pid_kd", pidKd);
                }
                f = jsonDecimal(corpo, "inom_a", -1.0f);
                if (f >= 0.0f) {
                    // Corrente nominal a 100% de duty (calibração da célula na bancada)
                    pidINominalA = constrain(f, IonizadorConfig::PID_INOMINAL_MIN_A, IonizadorConfig::PID_INOMINAL_MAX_A);
                    prefs.putFloat("pid_inom", pidINominalA);
                }
                // Compatibilidade: setpoint em A agora deriva do alvo % da FSM
                f = jsonDecimal(corpo, "setpoint_a", -1.0f);
                if (f >= 0.0f && pidINominalA > 0.05f) {
                    long pctSp = (long)(((float)f / pidINominalA) * 100.0f + 0.5f);
                    correnteTargetPct = (uint8_t)constrain(pctSp, 0, 100);
                    Serial.printf("[ENG] Setpoint %.2fA -> alvo %d%% (I nom %.2fA)\n",
                                  f, (int)correnteTargetPct, pidINominalA);
                }
            }
            // Teste A/B de bancada: "malha_aberta_teste" suspende o PID (rampa pura).
            // "ativo" mantido por compatibilidade: 1 = malha fechada, 0 = malha aberta.
            int aberta = jsonBooleano(corpo, "malha_aberta_teste");
            if (aberta < 0) {
                int at = jsonBooleano(corpo, "ativo");
                if (at >= 0) aberta = (at == 1) ? 0 : 1;
            }
            if (aberta == 1) {
                pidMalhaAbertaTeste = true;
                pidResetar();
                prefs.putBool("pid_aberta", true);
            } else if (aberta == 0) {
                pidMalhaAbertaTeste = false;
                pidResetar();
                prefs.putBool("pid_aberta", false);
            }
            Serial.printf("[ENG] PID: malha_fechada=%s sp=%.2fA inom=%.2fA Kp=%.1f Ki=%.1f Kd=%.1f\n",
                          (!pidMalhaAbertaTeste) ? "true" : "false", pidSetpointEfetivoA(),
                          pidINominalA, pidKp, pidKi, pidKd);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"ativo\":%s,\"malha_aberta_teste\":%s,\"setpoint_a\":%.2f,\"inom_a\":%.2f,\"kp\":%.1f,\"ki\":%.1f,\"kd\":%.1f}",
            (!pidMalhaAbertaTeste) ? "true" : "false", pidMalhaAbertaTeste ? "true" : "false",
            pidSetpointEfetivoA(), pidINominalA, pidKp, pidKi, pidKd);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 27. Limpeza de Eletrodos (bancada): parâmetros NVS + status da sessão 1:2:1
    server.on("/api/eng/limpeza", HTTP_GET, []() {
        if (!autenticado()) return;
        uint32_t restanteS = 0;
        if (limpezaSessaoAtiva && limpezaSessaoTotalMs > 0) {
            unsigned long decorridoTotal = (limpezaFase >= 2 ? (unsigned long)limpezaFase1Ms : 0) +
                                           (limpezaFase >= 3 ? (unsigned long)limpezaFase2Ms : 0) +
                                           (millis() - msInicioFaseLimpeza);
            restanteS = (limpezaSessaoTotalMs > decorridoTotal)
                        ? (uint32_t)((limpezaSessaoTotalMs - decorridoTotal) / 1000UL) : 0;
        }
        bool polaridadeOk = (!limpezaSessaoAtiva) || (polaridadeDireta == limpezaPolaridadeInicial);
        int nJson = snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"inom_a\":%.2f,\"duracao_min\":%u,\"purga_janela_min\":%u,\"purga_modo\":%u,"
            "\"intervalo_h\":%.1f,\"horas_acum\":%.1f,"
            "\"sessao_ativa\":%s,\"fase\":%u,\"polaridade_ok\":%s,\"restante_s\":%u,"
            "\"modo_unico\":%s,\"purg_pendente\":%s}",
            limpezaInomA, (unsigned)limpezaDuracaoMin, (unsigned)purgaJanelaMin, (unsigned)purgaModo,
            limpezaIntervaloHoras, horasDesdeLimpeza,
            limpezaSessaoAtiva ? "true" : "false", (unsigned)limpezaFase,
            polaridadeOk ? "true" : "false", (unsigned)restanteS,
            modoLimpezaAtivo ? "true" : "false",
            (limpezaPendAgenda || limpezaPendManual) ? "true" : "false");
        if (nJson < 0 || (size_t)nJson >= sizeof(jsonBufferEstatico)) {
            Serial.println("[HTTP] AVISO: resposta /api/eng/limpeza TRUNCADA (buffer JSON insuficiente).");
        }
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/limpeza", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            const char* corpo = server.arg("plain").c_str();
            if (jsonBooleano(corpo, "padrao_fabrica") == 1) {
                limpezaInomA = IonizadorConfig::LIMPEZA_INOM_PADRAO_A;
                limpezaDuracaoMin = IonizadorConfig::LIMPEZA_DURACAO_PADRAO_MIN;
                purgaJanelaMin = IonizadorConfig::PURGA_JANELA_PADRAO_MIN;
                purgaModo = IonizadorConfig::PURGA_MODO_PADRAO;
                limpezaIntervaloHoras = IonizadorConfig::LIMPEZA_INTERVALO_HORAS_PADRAO;
                prefs.remove("lim_inom"); prefs.remove("lim_min");
                prefs.remove("purg_min"); prefs.remove("purg_modo");
                prefs.remove("lim_int_h");
                Serial.println("[ENG] Parâmetros de limpeza restaurados para os padrões de fábrica.");
            } else {
                float f = jsonDecimal(corpo, "inom_a", -1.0f);
                if (f >= 0.0f) {
                    limpezaInomA = constrain(f, IonizadorConfig::LIMPEZA_INOM_MIN_A, IonizadorConfig::LIMPEZA_INOM_MAX_A);
                    prefs.putFloat("lim_inom", limpezaInomA);
                }
                long v = jsonInteiro(corpo, "duracao_min", -1);
                if (v >= 0) {
                    limpezaDuracaoMin = (uint8_t)constrain((unsigned long)v,
                        (unsigned long)IonizadorConfig::LIMPEZA_DURACAO_MIN_MIN,
                        (unsigned long)IonizadorConfig::LIMPEZA_DURACAO_MAX_MIN);
                    prefs.putUChar("lim_min", limpezaDuracaoMin);
                }
                v = jsonInteiro(corpo, "purga_janela_min", -1);
                if (v >= 0) {
                    purgaJanelaMin = (uint8_t)constrain((unsigned long)v,
                        (unsigned long)IonizadorConfig::PURGA_JANELA_MIN_MIN,
                        (unsigned long)IonizadorConfig::PURGA_JANELA_MAX_MIN);
                    prefs.putUChar("purg_min", purgaJanelaMin);
                }
                v = jsonInteiro(corpo, "purga_modo", -1);
                if (v >= 0) {
                    purgaModo = (uint8_t)constrain(v, 0L, (long)IonizadorConfig::PURGA_MODO_MAX);
                    prefs.putUChar("purg_modo", purgaModo);
                }
                float fh = jsonDecimal(corpo, "intervalo_h", -1.0f);
                if (fh >= 0.0f) {
                    limpezaIntervaloHoras = constrain(fh,
                        IonizadorConfig::LIMPEZA_INTERVALO_HORAS_MIN, IonizadorConfig::LIMPEZA_INTERVALO_HORAS_MAX);
                    prefs.putFloat("lim_int_h", limpezaIntervaloHoras);
                }
            }
            if (jsonBooleano(corpo, "iniciar") == 1) {
                iniciarLimpeza(ModoOperacao::MANUAL); // recusa internamente se já em andamento
            }
            if (jsonBooleano(corpo, "cancelar") == 1) {
                cancelarLimpeza(true);
            }
            Serial.printf("[ENG] Limpeza: inom=%.2fA dur=%umin purga=%umin modo=%u\n",
                          limpezaInomA, (unsigned)limpezaDuracaoMin,
                          (unsigned)purgaJanelaMin, (unsigned)purgaModo);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"inom_a\":%.2f,\"duracao_min\":%u,\"purga_janela_min\":%u,\"purga_modo\":%u,\"intervalo_h\":%.1f}",
            limpezaInomA, (unsigned)limpezaDuracaoMin, (unsigned)purgaJanelaMin, (unsigned)purgaModo,
            limpezaIntervaloHoras);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 27b. Modo "Acompanha a Bomba": corrente alvo (ajustável na Engenharia)
    server.on("/api/eng/modo", HTTP_GET, []() {
        if (!autenticado()) return;
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"modo\":\"%s\",\"acompanha_corrente_pct\":%u}",
            nomeModoUsuario(modoUsuario), (unsigned)modoAcompanhaCorrentePct);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/modo", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            const char* corpo = server.arg("plain").c_str();
            long v = jsonInteiro(corpo, "acompanha_corrente_pct", -1);
            if (v >= 0) {
                modoAcompanhaCorrentePct = (uint8_t)constrain(v, 0L, 100L);
                prefs.putUChar("modo_ac_pct", modoAcompanhaCorrentePct);
                // Se o modo ativo é Acompanha a Bomba, aplica o novo alvo em regime
                if (modoUsuario == ModoUsuario::ACOMPANHA_BOMBA &&
                    (estadoSistema == SystemState::RUNNING || estadoSistema == SystemState::RAMP_UP)) {
                    correnteTargetPct = modoAcompanhaCorrentePct;
                }
            }
            Serial.printf("[ENG] Modo Acompanha a Bomba: corrente=%u%%\n", (unsigned)modoAcompanhaCorrentePct);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"acompanha_corrente_pct\":%u}", (unsigned)modoAcompanhaCorrentePct);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 28. Dosagem de Cobre: modelo Faraday + registro de medições do usuário
    server.on("/api/eng/cobre", HTTP_GET, []() {
        if (!autenticado()) return;
        int nJson = snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"ppm_estimado\":%.3f,\"ppm_ultima_medida\":%.3f,\"tem_medicao\":%s,"
            "\"dias_desde_medida\":%.2f,\"massa_acum_g\":%.2f,\"carga_desde_medida_ah\":%.3f,"
            "\"eficiencia\":%.2f,\"decaimento_pct\":%.1f,\"historico_total\":%u,\"volume_litros\":%u}",
            ppmCobreEstimado(),
            (ppmUltimaMedida < 0.0f) ? 0.0f : ppmUltimaMedida,
            (ppmUltimaMedida >= 0.0f) ? "true" : "false",
            diasDesdeMedida(), massaCuAcumuladaG, cuCargaDesdeMedidaAh,
            cuEficiencia, cuDecaimentoPctDia, (unsigned)cuHistTotal,
            (unsigned)volumePiscinaLitros);
        if (nJson < 0 || (size_t)nJson >= sizeof(jsonBufferEstatico)) {
            Serial.println("[HTTP] AVISO: resposta /api/eng/cobre TRUNCADA (buffer JSON insuficiente).");
        }
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/eng/cobre", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            const char* corpo = server.arg("plain").c_str();
            if (jsonBooleano(corpo, "padrao_fabrica") == 1) {
                cuEficiencia = IonizadorConfig::CU_EFICIENCIA_PADRAO;
                cuDecaimentoPctDia = IonizadorConfig::CU_DECAY_PADRAO_PCT_DIA;
                prefs.remove("cu_ef"); prefs.remove("cu_dec");
                Serial.println("[ENG] Parâmetros de cobre restaurados para os padrões de fábrica.");
            } else {
                float f = jsonDecimal(corpo, "eficiencia", -1.0f);
                if (f >= 0.0f) {
                    cuEficiencia = constrain(f, IonizadorConfig::CU_EFICIENCIA_MIN, IonizadorConfig::CU_EFICIENCIA_MAX);
                    prefs.putFloat("cu_ef", cuEficiencia);
                }
                f = jsonDecimal(corpo, "decaimento_pct", -1.0f);
                if (f >= 0.0f) {
                    cuDecaimentoPctDia = constrain(f, IonizadorConfig::CU_DECAY_MIN_PCT, IonizadorConfig::CU_DECAY_MAX_PCT);
                    prefs.putFloat("cu_dec", cuDecaimentoPctDia);
                }
            }
            float ppm = jsonDecimal(corpo, "ppm_medido", -1.0f);
            if (ppm >= 0.0f && ppm <= 5.0f) registrarMedicaoCobre(ppm);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"eficiencia\":%.2f,\"decaimento_pct\":%.1f,\"ppm_estimado\":%.3f}",
            cuEficiencia, cuDecaimentoPctDia, ppmCobreEstimado());
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 29. Histórico de medições de cobre (streaming chunked)
    server.on("/api/eng/cobre/historico", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "application/json", "");
        server.sendContent("[");
        char bufCu[176];
        for (uint8_t i = 0; i < cuHistTotal; i++) {
            uint8_t idx = (cuHistInd + IonizadorConfig::CU_HISTORICO_MAX - cuHistTotal + i) % IonizadorConfig::CU_HISTORICO_MAX;
            RegistroCobre &m = historicoCobre[idx];
            snprintf(bufCu, sizeof(bufCu),
                "%s{\"id\":%d,\"epoch\":%u,\"uptime_s\":%u,\"ppm_medido\":%.2f,\"ppm_estimado\":%.2f,\"massa_acum_g\":%.2f,\"corrente_a\":%.2f}",
                (i > 0) ? "," : "", i + 1, (unsigned)m.epoch, (unsigned)m.uptime_s,
                m.ppm_medido, m.ppm_estimado, m.massa_acum_g, m.corrente_a);
            server.sendContent(bufCu);
        }
        server.sendContent("]");
        server.sendContent("");
    });

    // 30. Exportação CSV do histórico de cobre (mesmo padrão da auditoria)
    server.on("/api/eng/cobre/exportar.csv", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.sendHeader("Content-Disposition", "attachment; filename=\"cobre_historico.csv\"");
        server.send(200, "text/csv; charset=utf-8", "");
        server.sendContent("ID;Data_Hora;Uptime_s;PPM_Medido;PPM_Estimado;Massa_Acumulada_g;Corrente_A\r\n");
        char linhaCu[IonizadorConfig::BUFFER_CSV_LINHA_BYTES];
        char dbuf[24] = "epoch_invalido";
        for (uint8_t i = 0; i < cuHistTotal; i++) {
            uint8_t idx = (cuHistInd + IonizadorConfig::CU_HISTORICO_MAX - cuHistTotal + i) % IonizadorConfig::CU_HISTORICO_MAX;
            RegistroCobre &m = historicoCobre[idx];
            if (m.epoch > 0) {
                time_t t = (time_t)m.epoch;
                struct tm *lt = localtime(&t);
                if (lt) strftime(dbuf, sizeof(dbuf), "%Y-%m-%d %H:%M:%S", lt);
            } else {
                snprintf(dbuf, sizeof(dbuf), "boot+%us", (unsigned)m.uptime_s);
            }
            snprintf(linhaCu, sizeof(linhaCu), "%d;%s;%u;%.2f;%.2f;%.2f;%.2f\r\n",
                     i + 1, dbuf, (unsigned)m.uptime_s, m.ppm_medido, m.ppm_estimado,
                     m.massa_acum_g, m.corrente_a);
            server.sendContent(linhaCu);
        }
        server.sendContent("");
    });
#endif

    // ---- Configuração de Rede Wi-Fi (STA) e Ponto de Acesso ----
    server.on("/api/wifi/scan", HTTP_GET, []() {
        if (!autenticado()) return;
        int n = WiFi.scanNetworks();
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "application/json", "");
        server.sendContent("[");
        char buf[120];
        for (int i = 0; i < n; i++) {
            snprintf(buf, sizeof(buf), "%s{\"ssid\":\"%s\",\"rssi\":%d,\"enc\":%d}",
                     (i > 0) ? "," : "", WiFi.SSID(i).c_str(), (int)WiFi.RSSI(i), (int)WiFi.encryptionType(i));
            server.sendContent(buf);
        }
        server.sendContent("]");
        WiFi.scanDelete();
    });

    server.on("/api/wifi/config", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (!server.hasArg("plain")) { server.send(400, "application/json", "{\"status\":\"erro\"}"); return; }
        String cs = server.arg("plain");
        const char* c = cs.c_str();
        if (jsonBooleano(c, "esquecer") == 1) {
            prefs.remove("sta_ssid");
            prefs.remove("sta_pass");
            WiFi.disconnect(true, true);
            WiFi.mode(WIFI_AP_STA);
            WiFi.softAP(IonizadorConfig::AP_SSID_DEFAULT, apSenha);
            apLigado = true;
            Serial.println("[WIFI] Credenciais STA esquecidas; AP reativado.");
            server.send(200, "application/json", "{\"status\":\"ok\",\"mensagem\":\"Rede esquecida\"}");
            return;
        }
        char ssid[33] = "", senha[65] = "";
        jsonTexto(c, "ssid", ssid, sizeof(ssid));
        jsonTexto(c, "senha", senha, sizeof(senha));
        if (strlen(ssid) > 0) {
            prefs.putString("sta_ssid", ssid);
            prefs.putString("sta_pass", senha);
            WiFi.begin(ssid, senha);
            Serial.printf("[WIFI] Conectando ao STA '%s'...\n", ssid);
            server.send(200, "application/json", "{\"status\":\"ok\",\"mensagem\":\"Conectando ao Wi-Fi...\"}");
        } else {
            server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"SSID vazio\"}");
        }
    });

    server.on("/api/wifi/ap", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (!server.hasArg("plain")) { server.send(400, "application/json", "{\"status\":\"erro\"}"); return; }
        String cs = server.arg("plain");
        char nova[65] = "";
        jsonTexto(cs.c_str(), "senha", nova, sizeof(nova));
        size_t n = strlen(nova);
        if (n == 0 || n >= 8) {
            // WPA2 aceita no máximo 63 caracteres: strlcpy copia até 63 + NUL
            // (mesma semântica do snprintf anterior, sem warning de truncamento)
            strlcpy(apSenha, nova, sizeof(apSenha));
            prefs.putString("ap_pass", apSenha);
            if (apLigado) WiFi.softAP(IonizadorConfig::AP_SSID_DEFAULT, apSenha);
            Serial.println("[WIFI] Senha do AP atualizada.");
            server.send(200, "application/json", "{\"status\":\"ok\",\"mensagem\":\"Senha do AP atualizada\"}");
        } else {
            server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"WPA2 exige >=8 caracteres (ou vazio p/ aberto)\"}");
        }
    });

    server.begin();
    Serial.println("[HTTP] Servidor Web iniciado na porta 80.");
}

// ============================================================================
// SETUP & LOOP PRINCIPAL (ZERO DELAY)
// ============================================================================

// Reset de fábrica: se o botão estiver pressionado no boot pelo tempo definido,
// apaga toda a NVS (Wi-Fi, senhas, agenda, volume) e reinicia com os padrões.
void verificarResetFabrica() {
    pinMode(IonizadorConfig::PIN_RESET_FABRICA, INPUT_PULLUP);
    if (digitalRead(IonizadorConfig::PIN_RESET_FABRICA) != LOW) return; // não pressionado

    Serial.printf("[RESET] Botao de fabrica pressionado. Mantenha por %us...\n",
                  (unsigned)(IonizadorConfig::RESET_FABRICA_HOLD_MS / 1000));
    unsigned long inicio = millis();
    while (millis() - inicio < IonizadorConfig::RESET_FABRICA_HOLD_MS) {
        digitalWrite(IonizadorConfig::PIN_LED_FALHA, !digitalRead(IonizadorConfig::PIN_LED_FALHA));
        delay(120);
        if (digitalRead(IonizadorConfig::PIN_RESET_FABRICA) != LOW) {
            digitalWrite(IonizadorConfig::PIN_LED_FALHA, LOW);
            Serial.println("[RESET] Cancelado (botao solto).");
            return;
        }
    }
    Serial.println("[RESET] RESET DE FABRICA: apagando NVS...");
    digitalWrite(IonizadorConfig::PIN_LED_FALHA, HIGH);
    prefs.clear();
    delay(400);
    ESP.restart();
}

void setup() {
    Serial.begin(IonizadorConfig::SERIAL_BAUD);

    inicializarHardware();
    inicializarLEDC();
    inicializarINA226();

    // Leitura das configurações salvas na NVS
    prefs.begin("ionizador", false);

    // Reset de fábrica por botão (segurar no boot) — apaga a NVS e reinicia
    verificarResetFabrica();
    horasAtivasIonizacao = prefs.getFloat("hr_ativas", 0.0f);
    resistividadeMediaOhm = prefs.getFloat("r_med", 24.0f);
    volumePiscinaLitros = prefs.getUInt("vol_piscina", IonizadorConfig::VOLUME_PISCINA_PADRAO_L);
    volumeDefinido = prefs.getBool("vol_set", false);
    jaConectouRoteadorAlgumaVez = prefs.getBool("sta_ok", false);
    msQuedaAcumulada = prefs.getULong("net_down_ms", 0); // downtime acumulado entre reboots

    // Restaura a configuração de periféricos (comum aos dois modos)
    configPerifericos.sensor_temp_ativo = prefs.getBool("per_temp", true);
    configPerifericos.bomba_aux_ativa   = prefs.getBool("per_bomba", false);

    // Intervalo de inversão de polaridade (ajustável na página de Engenharia)
    inversaoIntervaloSeg = prefs.getUInt("inv_int", IonizadorConfig::INVERSAO_INTERVALO_PADRAO_S);
    if (inversaoIntervaloSeg < 60) inversaoIntervaloSeg = 60;       // mínimo 1 min (teste)
    if (inversaoIntervaloSeg > 86400) inversaoIntervaloSeg = 86400; // máximo 24 h
    alvoCargaAh = prefs.getFloat("inv_carga", IonizadorConfig::INVERSAO_CARGA_ALVO_AH);
    if (alvoCargaAh < 0.01f) alvoCargaAh = 0.01f;   // mínimo 10 mAh
    if (alvoCargaAh > 100.0f) alvoCargaAh = 100.0f; // máximo 100 Ah

#if FIRMWARE_ENGENHARIA
    // Parâmetros de tempo de bancada (NVS) — restam nos padrões de fábrica se ausentes
    tempoPreFluxoS = prefs.getUInt("t_pre_s", IonizadorConfig::BOMBA_ATRASO_PRE_FLUXO_PADRAO_S);
    tempoPospurgaS = prefs.getUInt("t_pos_s", IonizadorConfig::BOMBA_ATRASO_POS_PURGA_PADRAO_S);
    duracaoSondagemMs = prefs.getUInt("t_probe_ms", IonizadorConfig::PROBE_DURATION_MS);
    tempoEstabilizacaoMs = prefs.getUInt("t_estab_ms", IonizadorConfig::STABILIZATION_MS);
    deadTimeInversaoMs = prefs.getUInt("t_dead_ms", IonizadorConfig::DRV8871_DEAD_TIME_MS);
    // Clamp de segurança (mesmos limites da rota /api/eng/tempos)
    tempoPreFluxoS = constrain(tempoPreFluxoS, IonizadorConfig::TEMPO_PRE_FLUXO_MIN_S, IonizadorConfig::TEMPO_PRE_FLUXO_MAX_S);
    tempoPospurgaS = constrain(tempoPospurgaS, IonizadorConfig::TEMPO_POS_PURGA_MIN_S, IonizadorConfig::TEMPO_POS_PURGA_MAX_S);
    duracaoSondagemMs = constrain(duracaoSondagemMs, IonizadorConfig::SONDAGEM_MIN_MS, IonizadorConfig::SONDAGEM_MAX_MS);
    tempoEstabilizacaoMs = constrain(tempoEstabilizacaoMs, IonizadorConfig::ESTABILIZACAO_MIN_MS, IonizadorConfig::ESTABILIZACAO_MAX_MS);
    deadTimeInversaoMs = constrain(deadTimeInversaoMs, IonizadorConfig::DEAD_TIME_MIN_MS, IonizadorConfig::DEAD_TIME_MAX_MS);

    // Parâmetros de rampa de bancada (NVS) — subida/descida separadas + passo
    rampaIncSubidaPct = prefs.getUChar("r_up", IonizadorConfig::RAMP_INC_PERCENT);
    rampaIncDescidaPct = prefs.getUChar("r_dn", IonizadorConfig::RAMP_INC_PERCENT);
    rampaPassoMs = prefs.getUShort("r_ms", IonizadorConfig::RAMP_STEP_MS);
    rampaIncSubidaPct = constrain(rampaIncSubidaPct, IonizadorConfig::RAMPA_INC_MIN_PCT, IonizadorConfig::RAMPA_INC_MAX_PCT);
    rampaIncDescidaPct = constrain(rampaIncDescidaPct, IonizadorConfig::RAMPA_INC_MIN_PCT, IonizadorConfig::RAMPA_INC_MAX_PCT);
    rampaPassoMs = constrain(rampaPassoMs, IonizadorConfig::RAMPA_PASSO_MIN_MS, IonizadorConfig::RAMPA_PASSO_MAX_MS);

#endif

    // Controlador PID de corrente — loop de controle NORMAL (produção + bancada
    // usam o MESMO controlador; a página de Engenharia apenas ajusta os ganhos)
    pidKp = prefs.getFloat("pid_kp", IonizadorConfig::PID_KP_PADRAO);
    pidKi = prefs.getFloat("pid_ki", IonizadorConfig::PID_KI_PADRAO);
    pidKd = prefs.getFloat("pid_kd", IonizadorConfig::PID_KD_PADRAO);
    pidINominalA = prefs.getFloat("pid_inom", IonizadorConfig::PID_INOMINAL_PADRAO_A);
    pidKp = constrain(pidKp, 0.0f, IonizadorConfig::PID_KP_MAX);
    pidKi = constrain(pidKi, 0.0f, IonizadorConfig::PID_KI_MAX);
    pidKd = constrain(pidKd, 0.0f, IonizadorConfig::PID_KD_MAX);
    pidINominalA = constrain(pidINominalA, IonizadorConfig::PID_INOMINAL_MIN_A, IonizadorConfig::PID_INOMINAL_MAX_A);
#if FIRMWARE_ENGENHARIA
    // Teste A/B (malha aberta) é exclusivo de bancada: produção é SEMPRE malha fechada
    pidMalhaAbertaTeste = prefs.getBool("pid_aberta", false);
#endif
    pidResetar();

    // Limpeza de Eletrodos (substitui o antigo Modo Choque) — parâmetros NVS
    limpezaInomA = prefs.getFloat("lim_inom", IonizadorConfig::LIMPEZA_INOM_PADRAO_A);
    limpezaInomA = constrain(limpezaInomA, IonizadorConfig::LIMPEZA_INOM_MIN_A, IonizadorConfig::LIMPEZA_INOM_MAX_A);
    limpezaDuracaoMin = prefs.getUChar("lim_min", IonizadorConfig::LIMPEZA_DURACAO_PADRAO_MIN);
    limpezaDuracaoMin = constrain(limpezaDuracaoMin, IonizadorConfig::LIMPEZA_DURACAO_MIN_MIN, IonizadorConfig::LIMPEZA_DURACAO_MAX_MIN);
    purgaJanelaMin = prefs.getUChar("purg_min", IonizadorConfig::PURGA_JANELA_PADRAO_MIN);
    purgaJanelaMin = constrain(purgaJanelaMin, IonizadorConfig::PURGA_JANELA_MIN_MIN, IonizadorConfig::PURGA_JANELA_MAX_MIN);
    purgaModo = prefs.getUChar("purg_modo", IonizadorConfig::PURGA_MODO_PADRAO);
    if (purgaModo > IonizadorConfig::PURGA_MODO_MAX) purgaModo = IonizadorConfig::PURGA_MODO_PADRAO;

    // Modo de operação do usuário + parâmetros do modo "Acompanha a Bomba"
    modoUsuario = (ModoUsuario)prefs.getUChar("modo_user", (uint8_t)ModoUsuario::ACOMPANHA_BOMBA);
    if ((uint8_t)modoUsuario > (uint8_t)ModoUsuario::MANUAL)
        modoUsuario = ModoUsuario::ACOMPANHA_BOMBA;
    modoAcompanhaCorrentePct = prefs.getUChar("modo_ac_pct", IonizadorConfig::MODO_ACOMPANHA_CORRENTE_PCT_PADRAO);
    if (modoAcompanhaCorrentePct > 100) modoAcompanhaCorrentePct = 100;
    limpezaIntervaloHoras = prefs.getFloat("lim_int_h", IonizadorConfig::LIMPEZA_INTERVALO_HORAS_PADRAO);
    limpezaIntervaloHoras = constrain(limpezaIntervaloHoras,
        IonizadorConfig::LIMPEZA_INTERVALO_HORAS_MIN, IonizadorConfig::LIMPEZA_INTERVALO_HORAS_MAX);
    horasDesdeLimpeza = prefs.getFloat("lim_h_acum", 0.0f);

    // Dosagem de Cobre: modelo + histórico de medições (NVS)
    massaCuAcumuladaG = prefs.getFloat("cu_massa", 0.0f);
    cuCargaDesdeMedidaAh = prefs.getFloat("cu_carga", 0.0f);
    cuEficiencia = prefs.getFloat("cu_ef", IonizadorConfig::CU_EFICIENCIA_PADRAO);
    cuEficiencia = constrain(cuEficiencia, IonizadorConfig::CU_EFICIENCIA_MIN, IonizadorConfig::CU_EFICIENCIA_MAX);
    cuDecaimentoPctDia = prefs.getFloat("cu_dec", IonizadorConfig::CU_DECAY_PADRAO_PCT_DIA);
    cuDecaimentoPctDia = constrain(cuDecaimentoPctDia, IonizadorConfig::CU_DECAY_MIN_PCT, IonizadorConfig::CU_DECAY_MAX_PCT);
    ppmUltimaMedida = prefs.getFloat("cu_med_ppm", -1.0f);
    cuMedidaEpoch = prefs.getUInt("cu_med_ep", 0);
    cuMedidaUptime = prefs.getUInt("cu_med_up", 0);
    if (prefs.getBytesLength("cu_hist") == sizeof(historicoCobre)) {
        prefs.getBytes("cu_hist", historicoCobre, sizeof(historicoCobre));
    }

    // Relógio: aplica o fuso e restaura a última hora conhecida (fallback offline)
    setenv("TZ", IonizadorConfig::TZ_LOCAL, 1);
    tzset();
    uint32_t epochSalvo = prefs.getULong("epoch", 0);
    if (epochSalvo > 1700000000UL) {
        struct timeval tv;
        tv.tv_sec = (time_t)epochSalvo;
        tv.tv_usec = 0;
        settimeofday(&tv, nullptr);
        Serial.printf("[HORARIO] Relogio interno restaurado da NVS (epoch=%u).\n", (unsigned)epochSalvo);
    }

    // Carrega a agenda semanal persistida (fallback: nenhuma janela habilitada)
    if (prefs.getBytesLength("agenda") == sizeof(agendaSemanal)) {
        prefs.getBytes("agenda", agendaSemanal, sizeof(agendaSemanal));
        Serial.println("[AGENDA] Programacao semanal carregada da NVS.");
    }

    // Senha da API (HTTP Basic) — persistida na NVS; grava a padrão no 1º boot
    if (prefs.isKey("api_pass")) {
        apiSenha = prefs.getString("api_pass", IonizadorConfig::API_PASS_PADRAO);
    } else {
        apiSenha = IonizadorConfig::API_PASS_PADRAO;
        prefs.putString("api_pass", apiSenha);
    }
    Serial.printf("[AUTH] API protegida (usuario '%s'). Troque a senha padrao.\n", IonizadorConfig::API_USER);

    // Senha do Ponto de Acesso (NVS) — padrão de fábrica se não existir
    if (prefs.isKey("ap_pass")) {
        snprintf(apSenha, sizeof(apSenha), "%s", prefs.getString("ap_pass", IonizadorConfig::AP_PASS_DEFAULT).c_str());
    } else {
        snprintf(apSenha, sizeof(apSenha), "%s", IonizadorConfig::AP_PASS_DEFAULT);
        prefs.putString("ap_pass", apSenha);
    }

    // Rede: modo híbrido AP + STA. Se houver credenciais STA salvas, conecta;
    // o AP fica ligado até o STA conectar (desligado por gerenciarAP()).
    WiFi.mode(WIFI_AP_STA);
    String staSsid = prefs.getString("sta_ssid", "");
    String staPass = prefs.getString("sta_pass", "");
    if (staSsid.length() > 0) {
        WiFi.begin(staSsid.c_str(), staPass.c_str());
        Serial.printf("[WIFI] Conectando ao STA '%s'...\n", staSsid.c_str());
    }
    WiFi.softAP(IonizadorConfig::AP_SSID_DEFAULT, apSenha);
    apLigado = true;

    if (MDNS.begin(IonizadorConfig::MDNS_HOSTNAME)) {
        Serial.println("[MDNS] Respondedor mDNS ativo: http://ionizador.local");
    }

    setupServidorWeb();

#if WATCHDOG_HARDWARE_ENABLED
  #if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    esp_task_wdt_config_t wdtConfig = { .timeout_ms = IonizadorConfig::WATCHDOG_HW_TIMEOUT_S * 1000UL, .idle_core_mask = 0, .trigger_panic = true };
    esp_task_wdt_init(&wdtConfig);
  #else
    esp_task_wdt_init(IonizadorConfig::WATCHDOG_HW_TIMEOUT_S, true);
  #endif
    esp_task_wdt_add(NULL);
    Serial.println("[WDT] Task Watchdog de hardware habilitado.");
#endif

    msInicioBoot = millis();
    msUltimaConexaoOk = millis();
    msUltimoTickIonizacao = millis();
    msUltimaLeituraValida = millis();
    msUltimaMudancaSensor = millis();

    Serial.println("==================================================");
    Serial.println("IONIZADOR SMART V1 — FIRMWARE ESP32 SEGURO");
    Serial.println("Controle CC: Módulo LD24AJTA (Pino DIM: GPIO 25)");
    Serial.println("Buck Futuro: GPIO 27 reservado (LEDC Ch 3 / 50 kHz)");
    Serial.println("Ponte H: DRV8871 (IN1=18, IN2=19) - Inversão 0 Hz");
    Serial.println("Sensor I2C: INA226 (SDA=21, SCL=22) c/ Pull-ups 4k7");
    Serial.println("Intertravamento celula: sondagem eletrica (corrente ~0 a 5% de duty)");
    Serial.println("Sensor Temp: NTC 10k GPIO 32 (Beta 3950K - VALIDAR EM BANCADA)");
    Serial.println("LED Status: GPIO 23 (Pino limpo sem strapping)");
    Serial.println("Relé Bomba: GPIO 26 (Optoisolado Active-Low)");
    Serial.println("Strapping Pins: GPIO 2, 0, 12, 15 mantidos livres");
    Serial.println("Resistividade: R = V / I com alarme de desvio >50%");
    Serial.printf("Watchdog Wi-Fi: %s (Reseta 15m a 48h, cessa >48h)\n",
                  jaConectouRoteadorAlgumaVez ? "ARMADO (STA anterior detectado)" : "DESARMADO (Modo AP puro)");
    Serial.println("==================================================");
}

void loop() {
    // 1. Servidor Web HTTP
    server.handleClient();

    // 2. Leitura dos Sensores Digitais e Analógicos
    atualizarLeiturasSensores();

    // 3. Acúmulo do tempo de ionização e Rampa Suave de Corrente / Inversão da Ponte H
    atualizarTempoIonizacao();
    atualizarRampaCorrente();

    // 4. Verificação Não-Bloqueante de Proteções Elétricas e Térmicas
    verificarProtecoes();

    // 5. Gerencia a sessão de Limpeza de Eletrodos (1:2:1) e disparos pendentes
    atualizarLimpeza();

    // 5b. Limpeza periódica do modo "Acompanha a Bomba" (a cada N horas ionizadas)
    verificarLimpezaPeriodica();

    // 6. Acúmulo do Horímetro de Operação Efetiva
    acumularHorimetro();

    // 7. Gerenciamento de Rede, Watchdog e Ponto de Acesso
    gerenciarConectividadeRede();
    gerenciarAP();

    // 8. Horário (NTP + relógio interno) e Agenda Semanal
    gerenciarHorario();
    atualizarAgendaSemanal();

#if FIRMWARE_ENGENHARIA
    // 9. Strobe de LEDs de bancada (por último: sobrepõe visualmente os gerenciadores)
    atualizarStrobeLeds();
#endif

    // Finalização da janela inicial de boot autônomo (5 minutos)
    if (estadoSistema == SystemState::BOOT_WAIT) {
        if (millis() - msInicioBoot >= IonizadorConfig::BOOT_DELAY_AUTONOMO_MS) {
            estadoSistema = SystemState::OFF;
            // Modo default "Acompanha a Bomba": inicia a ionização ao fim do boot.
            // Nos demais modos, fica em Standby e aguarda (agenda/comando manual).
            if (modoUsuario == ModoUsuario::ACOMPANHA_BOMBA) {
                aplicarModoUsuario(true);
            } else {
                Serial.println("[BOOT] 5 minutos concluídos. Sistema em Standby.");
            }
        }
    }

#if WATCHDOG_HARDWARE_ENABLED
    esp_task_wdt_reset(); // alimenta o watchdog de hardware
#endif
}
