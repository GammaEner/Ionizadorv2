#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <Wire.h>
#include <time.h>
#include "config.h"
#include "web_pages.h"

// ============================================================================
// IONIZADOR SMART V1 — FIRMWARE DE PRODUÇÃO ESP32
// Hardware: Módulo LD24AJTA (Protótipo) / Driver Buck + DRV8871 + INA226
// Topologia: Corrente Contínua Pura (sem PWM na água) + Reversão 0 Hz na Ponte H
// Conectividade: Watchdog Inteligente (15m a 48h pós-STA, inativo em AP, cessa >48h)
// ============================================================================

enum class ModoOperacao {
    MANUAL,
    SEMANAL,
    CHOQUE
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

SystemState estadoSistema = SystemState::BOOT_WAIT;
ModoOperacao modoAtivo = ModoOperacao::MANUAL;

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

// Flags de Sensores Opcionais
bool fluxostatoHabilitado = true;
bool fluxoAguaDetectado = true;
bool sensorTempHabilitado = true;

// Debounce do Fluxostato
int ultimoLeituraPinoFluxo = HIGH;
unsigned long msUltimaMudancaFluxo = 0;

// Controle de Corrente Contínua (LD24AJTA / Buck Driver) e DRV8871
bool polaridadeDireta = true; // true = IN1 ativo (100%), false = IN2 ativo (100%)
bool emDeadTimeInversao = false;
unsigned long msInicioDeadTime = 0;
unsigned long msUltimaInversaoPolaridade = 0;

uint8_t correnteTargetPct = 0; // 0% a 100% de corrente contínua
uint8_t correnteAtualPct = 0;
uint8_t potenciaManualPct = 100;

// Horímetro e Dimensionamento
float horasAtivasIonizacao = 0.0f;
uint32_t volumePiscinaLitros = IonizadorConfig::VOLUME_PISCINA_PADRAO_L;
unsigned long msUltimoAcumuloHorimetro = 0;

// Intertravamento de Bomba Auxiliar
bool bombaHabilitada = true;
bool bombaLigada = false;
unsigned long msInicioFaseBomba = 0;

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
// PROTÓTIPOS DE FUNÇÕES
// ============================================================================
void inicializarHardware();
void inicializarLEDC();
void inicializarINA226();
void lerINA226(float &tensao, float &corrente);
void atualizarLeiturasSensores();
void atualizarFluxostato();
void atualizarRampaCorrente();
void aplicarSaidaPotencia(uint8_t nivelPct);
void verificarProtecoes();
void registrarFalha(const char* codigo, const char* motivo);
void aplicarResetFalha();
void acumularHorimetro();
void gerenciarConectividadeRede();
void setupServidorWeb();

// ============================================================================
// INICIALIZAÇÃO E HARDWARE
// ============================================================================

void inicializarHardware() {
    pinMode(IonizadorConfig::PIN_LED_STATUS, OUTPUT);
    pinMode(IonizadorConfig::PIN_LED_FALHA, OUTPUT);
    pinMode(IonizadorConfig::PIN_RELE_BOMBA, OUTPUT);
    pinMode(IonizadorConfig::PIN_FLUXOSTATO, INPUT_PULLUP);
    pinMode(IonizadorConfig::PIN_SENSOR_TEMP, INPUT);

    digitalWrite(IonizadorConfig::PIN_LED_STATUS, LOW);
    digitalWrite(IonizadorConfig::PIN_LED_FALHA, LOW);
    digitalWrite(IonizadorConfig::PIN_RELE_BOMBA, LOW);
}

void inicializarLEDC() {
    // 1. Canal LEDC para as entradas da Ponte H DRV8871 (Comutação Estática a 0 Hz)
    ledcSetup(IonizadorConfig::LEDC_CH_IN1, IonizadorConfig::PWM_FREQ_HZ, IonizadorConfig::PWM_RESOLUTION);
    ledcAttachPin(IonizadorConfig::PIN_DRV8871_IN1, IonizadorConfig::LEDC_CH_IN1);

    ledcSetup(IonizadorConfig::LEDC_CH_IN2, IonizadorConfig::PWM_FREQ_HZ, IonizadorConfig::PWM_RESOLUTION);
    ledcAttachPin(IonizadorConfig::PIN_DRV8871_IN2, IonizadorConfig::LEDC_CH_IN2);

    // 2. Canal LEDC de 20 kHz para o pino DIM do módulo LD24AJTA / Driver Buck
    ledcSetup(IonizadorConfig::LEDC_CH_BUCK_CTRL, IonizadorConfig::PWM_BUCK_FREQ_HZ, IonizadorConfig::PWM_RESOLUTION);
    ledcAttachPin(IonizadorConfig::PIN_BUCK_CORRENTE_CTRL, IonizadorConfig::LEDC_CH_BUCK_CTRL);

    // Inicializa tudo desligado
    ledcWrite(IonizadorConfig::LEDC_CH_IN1, 0);
    ledcWrite(IonizadorConfig::LEDC_CH_IN2, 0);
    ledcWrite(IonizadorConfig::LEDC_CH_BUCK_CTRL, 0);
}

void inicializarINA226() {
    Wire.begin(IonizadorConfig::PIN_I2C_SDA, IonizadorConfig::PIN_I2C_SCL);
    Wire.setClock(400000); // Fast Mode 400 kHz

    // Configura o INA226: Média de 16 amostras, conversão 1.1ms em Shunt e Bus
    Wire.beginTransmission(IonizadorConfig::INA226_I2C_ADDR);
    Wire.write(0x00); // Configuration Register
    Wire.write(0x45); // MSB
    Wire.write(0x27); // LSB
    Wire.endTransmission();
}

void lerINA226(float &tensao, float &corrente) {
    // Leitura do Bus Voltage (Registrador 0x02, LSB = 1.25 mV)
    Wire.beginTransmission(IonizadorConfig::INA226_I2C_ADDR);
    Wire.write(0x02);
    if (Wire.endTransmission(false) == 0 && Wire.requestFrom((uint8_t)IonizadorConfig::INA226_I2C_ADDR, (uint8_t)2) == 2) {
        int16_t rawBus = (Wire.read() << 8) | Wire.read();
        tensao = rawBus * 0.00125f;
    } else {
        // Fallback de bancada para quando INA226 não estiver conectado
        tensao = 12.0f;
    }

    // Leitura do Shunt Voltage (Registrador 0x01, LSB = 2.5 uV)
    Wire.beginTransmission(IonizadorConfig::INA226_I2C_ADDR);
    Wire.write(0x01);
    if (Wire.endTransmission(false) == 0 && Wire.requestFrom((uint8_t)IonizadorConfig::INA226_I2C_ADDR, (uint8_t)2) == 2) {
        int16_t rawShunt = (Wire.read() << 8) | Wire.read();
        float vShunt = rawShunt * 0.0000025f;
        corrente = fabsf(vShunt / IonizadorConfig::INA226_SHUNT_OHM);
    } else {
        // Estimativa linear proporcional ao ajuste do LD24AJTA (0 a 1.0A)
        corrente = (correnteAtualPct / 100.0f) * 1.00f;
    }
}

// ============================================================================
// MÁQUINAS DE ESTADO NÃO-BLOQUEANTES
// ============================================================================

void atualizarFluxostato() {
    int leituraAtual = digitalRead(IonizadorConfig::PIN_FLUXOSTATO);
    if (leituraAtual != ultimoLeituraPinoFluxo) {
        msUltimaMudancaFluxo = millis();
        ultimoLeituraPinoFluxo = leituraAtual;
    }

    // Debouncing não-bloqueante de 500ms
    if ((millis() - msUltimaMudancaFluxo) >= IonizadorConfig::FLUXO_DEBOUNCE_MS) {
        // Contato fechado para GND = fluxo presente (LOW)
        fluxoAguaDetectado = (leituraAtual == LOW);
    }
}

void atualizarLeiturasSensores() {
    if (millis() - msUltimaLeituraSensores < 100) return; // 10 Hz
    msUltimaLeituraSensores = millis();

    lerINA226(sensorTensaoV, sensorCorrenteA);

    // Leitura da Temperatura (Opcional com Fallback Neutro a 25.0 °C)
    if (sensorTempHabilitado) {
        int rawTemp = analogRead(IonizadorConfig::PIN_SENSOR_TEMP);
        sensorTemperaturaC = (rawTemp / 4095.0f) * 100.0f;
    } else {
        sensorTemperaturaC = IonizadorConfig::TEMP_FALLBACK_PADRAO_C;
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

void atualizarRampaCorrente() {
    if (millis() - msUltimaRampa < IonizadorConfig::RAMP_STEP_MS) return;
    msUltimaRampa = millis();

    // Intertravamento de Fluxostato: se ativado e sem fluxo de água, força corte imediato
    uint8_t alvoReal = correnteTargetPct;
    if (fluxostatoHabilitado && !fluxoAguaDetectado) {
        alvoReal = 0;
    }

    // Inversão Periódica de Polaridade do DRV8871 (a cada 1 hora)
    if (estadoSistema == SystemState::RUNNING &&
        (millis() - msUltimaInversaoPolaridade >= IonizadorConfig::INVERSAO_INTERVALO_PADRAO_S * 1000UL)) {
        msUltimaInversaoPolaridade = millis();
        emDeadTimeInversao = true;
        msInicioDeadTime = millis();
    }

    // Tratamento de Dead-Time de Inversão da Ponte H DRV8871
    if (emDeadTimeInversao) {
        // Reduz corrente a zero no LD24AJTA e desliga ambos os lados da ponte H
        correnteAtualPct = 0;
        aplicarSaidaPotencia(0);

        if (millis() - msInicioDeadTime >= IonizadorConfig::DRV8871_DEAD_TIME_MS) {
            emDeadTimeInversao = false;
            polaridadeDireta = !polaridadeDireta; // Inverte o lado
        }
        return;
    }

    // Rampa suave de ajuste da corrente contínua (1% a cada 50ms = ~8s full scale)
    if (correnteAtualPct < alvoReal) {
        correnteAtualPct = (correnteAtualPct + IonizadorConfig::RAMP_INC_PERCENT > alvoReal) 
                           ? alvoReal : (correnteAtualPct + IonizadorConfig::RAMP_INC_PERCENT);
        if (estadoSistema == SystemState::RAMP_UP && correnteAtualPct == alvoReal) {
            estadoSistema = SystemState::RUNNING;
        }
    } else if (correnteAtualPct > alvoReal) {
        correnteAtualPct = (correnteAtualPct < IonizadorConfig::RAMP_INC_PERCENT) 
                           ? 0 : (correnteAtualPct - IonizadorConfig::RAMP_INC_PERCENT);
        if (estadoSistema == SystemState::RAMP_DOWN && correnteAtualPct == 0) {
            estadoSistema = SystemState::OFF;
        }
    }

    aplicarSaidaPotencia(correnteAtualPct);
}

void aplicarSaidaPotencia(uint8_t nivelPct) {
    if (!saidaPotenciaHabilitada || nivelPct == 0 || estadoSistema == SystemState::FAULT) {
        // Bloqueio seguro: Corrente zero no LD24AJTA e ponte H desligada
        ledcWrite(IonizadorConfig::LEDC_CH_BUCK_CTRL, 0);
        ledcWrite(IonizadorConfig::LEDC_CH_IN1, 0);
        ledcWrite(IonizadorConfig::LEDC_CH_IN2, 0);
        return;
    }

    // 1. Ajusta o nível de Corrente Contínua no LD24AJTA (via pino DIM/ADJ no GPIO 25)
    // 0 a 255 corresponde a 0 a 100% da corrente ajustada no módulo
    uint32_t dutyBuck = (nivelPct * 255) / 100;
    ledcWrite(IonizadorConfig::LEDC_CH_BUCK_CTRL, dutyBuck);

    // 2. Define a Polaridade Estática (0 Hz) na Ponte H DRV8871
    // Sem chaveamento PWM na água! Corrente contínua pura e reversão estática.
    if (polaridadeDireta) {
        ledcWrite(IonizadorConfig::LEDC_CH_IN1, 255); // 100% estático (VCC no terminal A)
        ledcWrite(IonizadorConfig::LEDC_CH_IN2, 0);   // 0V no terminal B
    } else {
        ledcWrite(IonizadorConfig::LEDC_CH_IN1, 0);   // 0V no terminal A
        ledcWrite(IonizadorConfig::LEDC_CH_IN2, 255); // 100% estático (VCC no terminal B)
    }
}

void verificarProtecoes() {
    if (millis() - msUltimoLoopProtecoes < 100) return;
    msUltimoLoopProtecoes = millis();

    if (estadoSistema == SystemState::FAULT) {
        digitalWrite(IonizadorConfig::PIN_LED_FALHA, HIGH);
        return;
    }

    // 1. Proteção de Sobrecorrente (Teto de 1.50A para o módulo LD24AJTA / DRV8871)
    if (sensorCorrenteA > IonizadorConfig::CORRENTE_MAX_A_PADRAO) {
        registrarFalha("E_OVERCURRENT", "Sobrecorrente no circuito (>1.5A)");
        return;
    }

    // 2. Proteção de Sobretensão
    if (sensorTensaoV > IonizadorConfig::TENSAO_MAX_V_PADRAO) {
        registrarFalha("E_OVERVOLTAGE", "Sobretensão de barramento (>13.8V)");
        return;
    }

    // 3. Proteção de Subtensão
    if (sensorTensaoV < IonizadorConfig::TENSAO_MIN_V_PADRAO && estadoSistema == SystemState::RUNNING) {
        registrarFalha("E_UNDERVOLTAGE", "Subtensão de barramento (<10.5V)");
        return;
    }

    // 4. Proteção de Sobretemperatura (se sensor de temperatura estiver habilitado)
    if (sensorTempHabilitado && sensorTemperaturaC > IonizadorConfig::TEMP_MAX_OPERA_C_PADRAO) {
        registrarFalha("E_OVERTEMP", "Sobretemperatura no controlador (>60°C)");
        return;
    }

    digitalWrite(IonizadorConfig::PIN_LED_FALHA, LOW);
}

void registrarFalha(const char* codigo, const char* motivo) {
    estadoSistema = SystemState::FAULT;
    codigoFalhaAtiva = codigo;
    mensagemFalhaAtiva = motivo;

    // Corte imediato de potência
    correnteTargetPct = 0;
    correnteAtualPct = 0;
    aplicarSaidaPotencia(0);

    digitalWrite(IonizadorConfig::PIN_LED_FALHA, HIGH);

    // Grava registro na tabela circular de auditoria (até 20)
    RegistroFalhaAuditoria &reg = historicoFalhas[indiceHistoricoFalhas];
    reg.timestamp_s = (uint32_t)(millis() / 1000);
    snprintf(reg.codigo, sizeof(reg.codigo), "%s", codigo);
    snprintf(reg.motivo, sizeof(reg.motivo), "%s", motivo);
    reg.tensao_v = sensorTensaoV;
    reg.corrente_a = sensorCorrenteA;
    reg.temperatura_c = sensorTemperaturaC;
    reg.resistividade_ohm = resistividadeOhm;

    indiceHistoricoFalhas = (indiceHistoricoFalhas + 1) % IonizadorConfig::MAX_HISTORICO_FALHAS;
    if (totalFalhasRegistradas < IonizadorConfig::MAX_HISTORICO_FALHAS) {
        totalFalhasRegistradas++;
    }

    Serial.printf("[FALHA DISPARADA] %s: %s (V=%.1f, A=%.2f, T=%.1f, R=%.1f)\n",
                  codigo, motivo, sensorTensaoV, sensorCorrenteA, sensorTemperaturaC, resistividadeOhm);
}

void aplicarResetFalha() {
    if (estadoSistema != SystemState::FAULT) return;

    // Só permite reset se condições elétricas estiverem seguras
    if (sensorCorrenteA <= IonizadorConfig::CORRENTE_MAX_A_PADRAO &&
        sensorTensaoV >= IonizadorConfig::TENSAO_MIN_V_PADRAO &&
        sensorTensaoV <= IonizadorConfig::TENSAO_MAX_V_PADRAO) {
        
        estadoSistema = SystemState::OFF;
        codigoFalhaAtiva = nullptr;
        mensagemFalhaAtiva = nullptr;
        digitalWrite(IonizadorConfig::PIN_LED_FALHA, LOW);
        Serial.println("[RESET] Falha limpa com sucesso. Sistema em Standby.");
    } else {
        Serial.println("[RESET RECUSADO] Parâmetros elétricos ainda fora da faixa segura.");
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

        if (!jaConectouRoteadorAlgumaVez) {
            jaConectouRoteadorAlgumaVez = true;
            prefs.putBool("sta_ok", true);
        }

        digitalWrite(IonizadorConfig::PIN_LED_STATUS, HIGH);
        return;
    }

    // LED pisca suavemente indicando busca de sinal
    digitalWrite(IonizadorConfig::PIN_LED_STATUS, (millis() / 500) % 2);

    // REGRA 1: Se o sistema NUNCA se conectou a um roteador (Modo AP puro), o watchdog não reseta
    if (!jaConectouRoteadorAlgumaVez) {
        return;
    }

    // Dispositivo já conhecia uma rede: contabiliza o tempo de queda
    if (msInicioDesconexao == 0) {
        msInicioDesconexao = millis();
    }

    unsigned long tempoSemNet = millis() - msInicioDesconexao;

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

    // REGRA 2: Se ficar desconectado entre 15 minutos e 48 horas, executa reset de software
    if (tempoSemNet >= IonizadorConfig::WATCHDOG_NET_RESET_MIN_MS) {
        Serial.println("[WATCHDOG REDE] 15 minutos sem conexão após histórico de STA. Executando ESP.restart()...");
        ESP.restart();
    }
}

// ============================================================================
// ENDPOINTS REST DA API (BUFFERS ESTÁTICOS / ZERO FRAGMENTAÇÃO)
// ============================================================================

void setupServidorWeb() {
    // 1. Página Principal em PROGMEM
    server.on("/", HTTP_GET, []() {
        server.send_P(200, "text/html", PAGE_INDEX);
    });

    // 2. Página de Teste Exclusiva em PROGMEM
    server.on("/teste", HTTP_GET, []() {
        server.send_P(200, "text/html", PAGE_TESTE);
    });

    // 3. API de Estado Geral (/api/estado)
    server.on("/api/estado", HTTP_GET, []() {
        const char* stNome = "OFF";
        switch (estadoSistema) {
            case SystemState::BOOT_WAIT: stNome = "BOOT"; break;
            case SystemState::OFF: stNome = "OFF"; break;
            case SystemState::RUNNING: stNome = "RUNNING"; break;
            case SystemState::RAMP_UP: stNome = "RAMP_UP"; break;
            case SystemState::RAMP_DOWN: stNome = "RAMP_DOWN"; break;
            case SystemState::FAULT: stNome = "FAULT"; break;
            default: stNome = "OPERACIONAL"; break;
        }

        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"estado\":\"%s\",\"pwm_alvo\":%d,\"pwm_atual\":%d,\"em_rampa\":%s,"
            "\"sensores\":{\"tensao_v\":%.2f,\"corrente_a\":%.2f,\"temp_c\":%.1f,"
            "\"resistividade_ohm\":%.1f,\"r_media_ohm\":%.1f,\"divergencia_pct\":%.1f,"
            "\"alarme_resistividade\":%s},"
            "\"falha\":{\"ativa\":%s,\"codigo\":\"%s\",\"mensagem\":\"%s\"},"
            "\"potencia\":{\"habilitada\":%s},"
            "\"horas_ativas\":%.2f,\"fluxostato_ativo\":%s,\"fluxo_detectado\":%s,"
            "\"temp_ativa\":%s,\"bomba_ligada\":%s,\"polaridade_direta\":%s,"
            "\"watchdog\":{\"ja_conectou_sta\":%s,\"suspenso_48h\":%s}}",
            stNome,
            correnteTargetPct,
            correnteAtualPct,
            (correnteAtualPct != correnteTargetPct) ? "true" : "false",
            sensorTensaoV,
            sensorCorrenteA,
            sensorTemperaturaC,
            resistividadeOhm,
            resistividadeMediaOhm,
            divergenciaResistividadePct,
            alarmeResistividadeDivergente ? "true" : "false",
            (estadoSistema == SystemState::FAULT) ? "true" : "false",
            codigoFalhaAtiva ? codigoFalhaAtiva : "",
            mensagemFalhaAtiva ? mensagemFalhaAtiva : "",
            saidaPotenciaHabilitada ? "true" : "false",
            horasAtivasIonizacao,
            fluxostatoHabilitado ? "true" : "false",
            fluxoAguaDetectado ? "true" : "false",
            sensorTempHabilitado ? "true" : "false",
            bombaLigada ? "true" : "false",
            polaridadeDireta ? "true" : "false",
            jaConectouRoteadorAlgumaVez ? "true" : "false",
            watchdogSuspensoPorTempo ? "true" : "false"
        );

        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 4. API de Diagnóstico e Configuração de Sensores
    server.on("/api/diagnostico/config", HTTP_POST, []() {
        if (server.hasArg("plain")) {
            String corpo = server.arg("plain");
            if (corpo.indexOf("\"fluxostato_ativo\":false") >= 0) fluxostatoHabilitado = false;
            else if (corpo.indexOf("\"fluxostato_ativo\":true") >= 0) fluxostatoHabilitado = true;

            if (corpo.indexOf("\"temp_ativa\":false") >= 0) sensorTempHabilitado = false;
            else if (corpo.indexOf("\"temp_ativa\":true") >= 0) sensorTempHabilitado = true;

            if (corpo.indexOf("\"reset_rmedia\":true") >= 0) {
                resistividadeMediaOhm = (resistividadeOhm > 0.1f) ? resistividadeOhm : 24.0f;
            }

            int idxVol = corpo.indexOf("\"volume_litros\":");
            if (idxVol >= 0) {
                volumePiscinaLitros = corpo.substring(idxVol + 16).toInt();
            }
        }
        server.send(200, "application/json", "{\"status\":\"ok\"}");
    });

    // 5. Ajuste de Corrente Manual com Rampa
    server.on("/api/manual/pwm", HTTP_POST, []() {
        if (server.hasArg("plain")) {
            String corpo = server.arg("plain");
            int idxPwm = corpo.indexOf("\"pwm\":");
            if (idxPwm >= 0) {
                int novoPwm = corpo.substring(idxPwm + 6).toInt();
                if (novoPwm >= 0 && novoPwm <= 100) {
                    correnteTargetPct = novoPwm;
                    if (novoPwm > 0) {
                        estadoSistema = SystemState::RAMP_UP;
                    } else {
                        estadoSistema = SystemState::RAMP_DOWN;
                    }
                }
            }
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"pwm_alvo\":%d}", correnteTargetPct);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 6. Inversão Manual de Polaridade (Com Dead-Time de 500ms)
    server.on("/api/manual/polaridade", HTTP_POST, []() {
        emDeadTimeInversao = true;
        msInicioDeadTime = millis();
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"inversao_iniciada\":true,\"polaridade_direta\":%s}", (!polaridadeDireta) ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 7. Toggle Bomba Auxiliar
    server.on("/api/manual/bomba", HTTP_POST, []() {
        bombaLigada = !bombaLigada;
        digitalWrite(IonizadorConfig::PIN_RELE_BOMBA, bombaLigada ? HIGH : LOW);
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"bomba_ligada\":%s}", bombaLigada ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 8. Tabela Circular de Falhas para Auditoria (JSON)
    server.on("/api/auditoria/falhas", HTTP_GET, []() {
        char* ptr = jsonBufferEstatico;
        size_t espacoRestante = sizeof(jsonBufferEstatico);
        int escritos = snprintf(ptr, espacoRestante, "[");
        ptr += escritos;
        espacoRestante -= escritos;

        for (uint8_t i = 0; i < totalFalhasRegistradas; i++) {
            uint8_t idx = (indiceHistoricoFalhas + IonizadorConfig::MAX_HISTORICO_FALHAS - totalFalhasRegistradas + i) % IonizadorConfig::MAX_HISTORICO_FALHAS;
            RegistroFalhaAuditoria &f = historicoFalhas[idx];
            escritos = snprintf(ptr, espacoRestante,
                "%s{\"data\":\"+%ds\",\"codigo\":\"%s\",\"motivo\":\"%s\",\"v\":%.1f,\"a\":%.2f,\"t\":%.1f,\"r\":%.1f}",
                (i > 0) ? "," : "",
                f.timestamp_s, f.codigo, f.motivo, f.tensao_v, f.corrente_a, f.temperatura_c, f.resistividade_ohm
            );
            if (escritos > 0 && (size_t)escritos < espacoRestante) {
                ptr += escritos;
                espacoRestante -= escritos;
            } else {
                break;
            }
        }
        snprintf(ptr, espacoRestante, "]");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 9. Exportar Log Completo em CSV Delimitado
    server.on("/api/auditoria/exportar.csv", HTTP_GET, []() {
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "text/csv", "");

        server.sendContent("ID;Timestamp_s;Codigo_Falha;Descricao;Tensao_V;Corrente_A;Temp_C;Resistividade_Ohm\r\n");

        char linhaCsv[IonizadorConfig::BUFFER_CSV_LINHA_BYTES];
        for (uint8_t i = 0; i < totalFalhasRegistradas; i++) {
            uint8_t idx = (indiceHistoricoFalhas + IonizadorConfig::MAX_HISTORICO_FALHAS - totalFalhasRegistradas + i) % IonizadorConfig::MAX_HISTORICO_FALHAS;
            RegistroFalhaAuditoria &f = historicoFalhas[idx];
            snprintf(linhaCsv, sizeof(linhaCsv), "%d;%u;%s;%s;%.2f;%.2f;%.1f;%.2f\r\n",
                     i + 1, f.timestamp_s, f.codigo, f.motivo, f.tensao_v, f.corrente_a, f.temperatura_c, f.resistividade_ohm);
            server.sendContent(linhaCsv);
        }
        server.sendContent(""); // Finaliza chunk
    });

    // 10. Botão de Bloqueio/Desbloqueio Permanente do Estágio de Potência
    server.on("/api/teste/potencia_hab", HTTP_POST, []() {
        saidaPotenciaHabilitada = !saidaPotenciaHabilitada;
        if (!saidaPotenciaHabilitada) {
            aplicarSaidaPotencia(0);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"potencia_habilitada\":%s}", saidaPotenciaHabilitada ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 11. Injeção de Cenários Virtuais para Testes de Bancada
    server.on("/api/teste/cenario", HTTP_POST, []() {
        if (server.hasArg("plain")) {
            String corpo = server.arg("plain");
            if (corpo.indexOf("subtensao") >= 0) sensorTensaoV = 9.0f;
            else if (corpo.indexOf("sobretensao") >= 0) sensorTensaoV = 14.2f;
            else if (corpo.indexOf("sobrecorrente") >= 0) sensorCorrenteA = 1.8f;
            else if (corpo.indexOf("sobretemperatura") >= 0) sensorTemperaturaC = 68.0f;
            else if (corpo.indexOf("sem_fluxo") >= 0) fluxoAguaDetectado = false;
            else if (corpo.indexOf("normal") >= 0) {
                sensorTensaoV = 12.0f;
                sensorCorrenteA = 0.5f;
                sensorTemperaturaC = 25.0f;
                fluxoAguaDetectado = true;
            }
        }
        server.send(200, "application/json", "{\"status\":\"cenario_aplicado\"}");
    });

    // 12. Reset de Falha
    server.on("/api/reset", HTTP_POST, []() {
        aplicarResetFalha();
        server.send(200, "application/json", "{\"status\":\"reset_processado\"}");
    });

    server.begin();
    Serial.println("[HTTP] Servidor Web iniciado na porta 80.");
}

// ============================================================================
// SETUP & LOOP PRINCIPAL (ZERO DELAY)
// ============================================================================

void setup() {
    Serial.begin(IonizadorConfig::SERIAL_BAUD);

    inicializarHardware();
    inicializarLEDC();
    inicializarINA226();

    // Leitura das configurações salvas na NVS
    prefs.begin("ionizador", false);
    horasAtivasIonizacao = prefs.getFloat("hr_ativas", 0.0f);
    resistividadeMediaOhm = prefs.getFloat("r_med", 24.0f);
    volumePiscinaLitros = prefs.getUInt("vol_piscina", IonizadorConfig::VOLUME_PISCINA_PADRAO_L);
    jaConectouRoteadorAlgumaVez = prefs.getBool("sta_ok", false);

    // Inicialização da Rede Wi-Fi em Modo Híbrido (AP + STA)
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(IonizadorConfig::AP_SSID_DEFAULT, IonizadorConfig::AP_PASS_DEFAULT);

    if (MDNS.begin(IonizadorConfig::MDNS_HOSTNAME)) {
        Serial.println("[MDNS] Respondedor mDNS ativo: http://ionizador.local");
    }

    setupServidorWeb();

    msInicioBoot = millis();
    msUltimaConexaoOk = millis();
    msUltimaInversaoPolaridade = millis();

    Serial.println("==================================================");
    Serial.println("IONIZADOR SMART V1 — FIRMWARE ESP32 PRONTO");
    Serial.println("Controle CC: Módulo LD24AJTA (Pino DIM: GPIO 25)");
    Serial.println("Ponte H: DRV8871 (IN1=18, IN2=19) - Inversão 0 Hz");
    Serial.println("Sensor I2C: INA226 (SDA=21, SCL=22)");
    Serial.println("Fluxostato: GPIO 33 (Debounce 500ms)");
    Serial.println("Resistividade: R = V / I com alarme de desvio >50%");
    Serial.printf("Watchdog Wi-Fi: %s (Reseta 15m a 48h, cessa >48h)\n",
                  jaConectouRoteadorAlgumaVez ? "ARMADO (STA anterior detectado)" : "DESARMADO (Modo AP puro)");
    Serial.println("==================================================");
}

void loop() {
    // 1. Servidor Web HTTP
    server.handleClient();

    // 2. Leitura dos Sensores Digitais e Analógicos
    atualizarFluxostato();
    atualizarLeiturasSensores();

    // 3. Rampa Suave de Corrente Contínua e Inversão da Ponte H
    atualizarRampaCorrente();

    // 4. Verificação Não-Bloqueante de Proteções Elétricas e Térmicas
    verificarProtecoes();

    // 5. Acúmulo do Horímetro de Operação Efetiva
    acumularHorimetro();

    // 6. Gerenciamento de Rede e Watchdog Inteligente
    gerenciarConectividadeRede();

    // Finalização da janela inicial de boot autônomo (5 minutos)
    if (estadoSistema == SystemState::BOOT_WAIT) {
        if (millis() - msInicioBoot >= IonizadorConfig::BOOT_DELAY_AUTONOMO_MS) {
            estadoSistema = SystemState::OFF;
            Serial.println("[BOOT] 5 minutos concluídos. Sistema em Standby.");
        }
    }
}
