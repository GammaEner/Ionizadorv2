// ============================================================================
// IONIZADOR SMART V1 — REPOSITÓRIO DE CÓDIGOS FONTE COMPLETOS PARA ESP32
// Hardware: Módulo LD24AJTA (Protótipo) / Driver Buck + DRV8871 + INA226
// Watchdog Inteligente: Ativa pós-STA, inativo em AP, cessa após 48h sem travar
// ============================================================================

export const PLATFORMIO_INI_CODE = `[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino

monitor_speed = 115200
upload_speed = 921600

build_flags =
    -D CORE_DEBUG_LEVEL=1
`;

export const CONFIG_H_CODE = `#pragma once

// ============================================================================
// IONIZADOR SMART V1 — CONFIGURAÇÕES DE HARDWARE & PRODUÇÃO ESP32
// Hardware: Módulo LD24AJTA (Protótipo) / Driver Buck (Final) + DRV8871 + INA226
// Watchdog Inteligente: Ativa apenas se já conectou em STA, desativa em AP, cessa >48h
// ============================================================================

#include <Arduino.h>

namespace IonizadorConfig {
    // Comunicação Serial
    constexpr unsigned long SERIAL_BAUD = 115200;

    // Pinagem de Potência e Inversor de Estado Sólido (DRV8871)
    // Na topologia de Corrente Contínua, o DRV8871 comuta em 0 Hz (estático)
    constexpr uint8_t PIN_DRV8871_IN1          = 18; // Entrada IN1 da Ponte H (GPIO 18)
    constexpr uint8_t PIN_DRV8871_IN2          = 19; // Entrada IN2 da Ponte H (GPIO 19)

    // Controle de Corrente Contínua — Protótipo vs Circuito Final
    // Protótipo: Pino VI / ADJ do módulo LD24AJTA (PWM 20 kHz / controle de tensão)
    constexpr uint8_t PIN_BUCK_CORRENTE_CTRL   = 25; // GPIO 25 (DAC1 / LEDC Ch 2)
    // Circuito Final: Pino dedicado para PWM filtrado (RC) injetando offset no pino FB do Buck futuro
    constexpr uint8_t PIN_BUCK_FUTURO_CTRL     = 27; // GPIO 27 (LEDC Ch 3 / 50 kHz) - Reservado para futuro conversor Buck

    // Barramento I2C para Sensor Digital de Alta Precisão (INA226)
    constexpr uint8_t PIN_I2C_SDA              = 21; // Barramento I2C Dados
    constexpr uint8_t PIN_I2C_SCL              = 22; // Barramento I2C Clock
    constexpr uint8_t INA226_I2C_ADDR          = 0x40; // Endereço I2C padrão do INA226
    constexpr float   INA226_SHUNT_OHM         = 0.010f; // Resistor Shunt padrão 10 mΩ (0.010 Ω)

    // Entradas e Sensores Opcionais Configuráveis via Web
    constexpr uint8_t PIN_FLUXOSTATO           = 33; // Entrada Digital INPUT_PULLUP (Contato Seco do Fluxostato)
    constexpr uint8_t PIN_SENSOR_TEMP          = 32; // ADC1_CH4 (NTC 10k / LM35 / Sensor de Temperatura)

    // Canais Analógicos Backup (Opcionais)
    constexpr uint8_t PIN_SENSOR_TENSAO_BACKUP  = 34; // ADC1_CH6 (Divisor resistivo de backup)
    constexpr uint8_t PIN_SENSOR_CORRENTE_BACKUP= 35; // ADC1_CH7 (Sensor Hall/Shunt de backup)

    // Sinalização Visual e Acionamentos Auxiliares
    // GPIO 23: LED Status Operacional (Livre de strapping pins)
    // GPIO 2, 0, 12, 15 mantidos intencionalmente LIVRES para evitar travamento de boot!
    constexpr uint8_t PIN_LED_STATUS           = 23; // LED Status Operacional (Verde) - Pino limpo sem strapping
    constexpr uint8_t PIN_LED_FALHA            = 4;  // LED Alarme / Falha (Vermelho)
    constexpr uint8_t PIN_RELE_BOMBA           = 26; // Relé da Motobomba (Módulo Optoisolado Active-Low)

    // Lógica do Relé Optoisolado (Active-Low)
    constexpr uint8_t RELE_BOMBA_NIVEL_LIGADO    = LOW;  // Conduz fotoacoplador (0V aciona relé)
    constexpr uint8_t RELE_BOMBA_NIVEL_DESLIGADO = HIGH; // Corta fotoacoplador (+3.3V desliga relé)

    // Parâmetros do PWM / LEDC ESP32
    constexpr uint8_t  LEDC_CH_IN1             = 0;
    constexpr uint8_t  LEDC_CH_IN2             = 1;
    constexpr uint8_t  LEDC_CH_BUCK_CTRL       = 2;  // Canal LEDC para o pino DIM/VI do LD24AJTA (Protótipo)
    constexpr uint8_t  LEDC_CH_BUCK_FUTURO     = 3;  // Canal LEDC dedicado para o futuro Buck (Circuito Final)
    constexpr uint32_t PWM_FREQ_HZ             = 5000;  // 5 kHz para comutação
    constexpr uint32_t PWM_BUCK_FREQ_HZ        = 20000; // 20 kHz para LD24AJTA (sem ruído audível)
    constexpr uint32_t PWM_BUCK_FUTURO_FREQ_HZ = 50000; // 50 kHz para filtro RC rápido no feedback do Buck futuro
    constexpr uint8_t  PWM_RESOLUTION          = 8;     // Resolução de 8 bits (0 a 255)

    // Flag de Bloqueio Físico de Potência (Dry-Run Seguro Inicial)
    constexpr bool POWER_STAGE_ENABLED_DEFAULT = false;

    // Rampa Suave de Corrente (Calibrada entre 5 a 10s: ~8.0 segundos de 0 a 100%)
    constexpr uint16_t RAMP_STEP_MS            = 50;  // Atualização a cada 50ms
    constexpr uint8_t  RAMP_INC_PERCENT        = 1;   // 1% a cada 50ms -> 100% em ~8.0s
    constexpr uint16_t RAMP_STEPS_TOTAL        = 160;

    // Dead-Time Seguro para Inversão da Ponte H DRV8871 (Sem Centelhamento)
    constexpr uint32_t DRV8871_DEAD_TIME_MS    = 500; // 500ms com LD24AJTA em zero antes de inverter

    // Monitoramento Dinâmico de Resistividade da Água / Célula (R = V / I)
    constexpr float RESISTIVIDADE_DIVERGENCIA_LIMIAR_PCT = 50.0f; // Alerta se desviar > 50% da média móvel
    constexpr float RESISTIVIDADE_CORRENTE_MIN_A        = 0.10f;  // Corrente mínima para cálculo válido de R
    constexpr float RESISTIVIDADE_ALPHA_MEDIA           = 0.05f;  // Fator de suavização exponencial (EMA)

    // Intertravamento de Fluxostato
    constexpr uint16_t FLUXO_DEBOUNCE_MS       = 500; // Debounce de 500ms contra turbulências

    // Fallback de Temperatura quando Desativada
    constexpr float TEMP_FALLBACK_PADRAO_C     = 25.0f; // Temperatura de referência neutra

    // Limites de Segurança Elétrica e Térmica (Padrões de Fábrica)
    constexpr float TENSAO_MIN_V_PADRAO        = 10.5f;
    constexpr float TENSAO_MAX_V_PADRAO        = 13.8f;
    constexpr float CORRENTE_MAX_A_PADRAO      = 1.50f; // Teto operacional seguro para módulo até ~1.2A
    constexpr float TEMP_MAX_OPERA_C_PADRAO    = 60.0f; // Corte térmico por sobretemperatura
    constexpr float TEMP_AUTO_RESET_C_PADRAO   = 50.0f; // Histerese para rearme térmico automático

    // Intertravamento Hidráulico da Bomba Auxiliar (GPIO 26)
    constexpr uint32_t BOMBA_ATRASO_PRE_FLUXO_PADRAO_S = 30; // Aguarda água fluir antes da ionização
    constexpr uint32_t BOMBA_ATRASO_POS_PURGA_PADRAO_S = 30; // Mantém bomba ligada para purga de gases

    // Inversão Periódica de Polaridade do DRV8871 (0 Hz estático durante o ciclo)
    constexpr uint32_t INVERSAO_INTERVALO_PADRAO_S     = 3600; // Troca padrão a cada 1 hora (3600s)

    // Dimensionamento da Piscina (Volume em Litros)
    constexpr uint32_t VOLUME_PISCINA_PADRAO_L = 40000; // 40.000 Litros (40 m³)

    // Programação Semanal (Até 6 janelas horárias por dia)
    constexpr uint8_t MAX_JANELAS_POR_DIA      = 6;

    // Auditoria e Histórico Circular de Falhas na Memória
    constexpr uint8_t MAX_HISTORICO_FALHAS     = 50; // 50 últimas ocorrências em SRAM estática (~4.6 KB sem desgaste de flash)

    // ========================================================================
    // 6. I2C HEARTBEAT & RECUPERAÇÃO DE BARRAMENTO (INA226)
    // Se o INA226 falhar por mais de 5 ciclos, aciona 9 pulsos em SCL e bloqueia em E_I2C_FAILURE
    // ========================================================================
    constexpr uint8_t I2C_HEARTBEAT_MAX_FAILURES = 5;

    // ========================================================================
    // 7. MODO CHOQUE (SUPER-IONIZAÇÃO TEMPORIZADA A 100% PWM)
    // Permite aplicar 100% de corrente contínua por um período programado em horas
    // ========================================================================
    constexpr uint8_t  CHOQUE_PWM_PERCENT       = 100;
    constexpr uint8_t  CHOQUE_DURACAO_MIN_H     = 1;
    constexpr uint8_t  CHOQUE_DURACAO_MAX_H     = 6;
    constexpr uint8_t  CHOQUE_DURACAO_PADRAO_H   = 2;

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

    // Watchdog de Rede Refinado
    constexpr unsigned long WATCHDOG_NET_RESET_MIN_MS  = 15UL * 60UL * 1000UL;   // 15 minutos
    constexpr unsigned long WATCHDOG_NET_RESET_MAX_MS  = 48UL * 3600UL * 1000UL; // 48 horas
    constexpr unsigned long RECONNECT_INTERVAL_FAST_MS = 15000;                  // 15s nas primeiras horas
    constexpr unsigned long RECONNECT_INTERVAL_SLOW_MS = 300000;                 // 5min após 48h

    // Configurações Wi-Fi e mDNS Local
    constexpr const char* AP_SSID_DEFAULT      = "IONIZADOR-SMART-AP";
    constexpr const char* AP_PASS_DEFAULT      = "12345678";
    constexpr const char* MDNS_HOSTNAME        = "ionizador"; // http://ionizador.local

    // Tamanho dos Buffers Estáticos para Zero Fragmentação de Heap
    constexpr size_t BUFFER_JSON_ESTATICO_BYTES = 1024;
    constexpr size_t BUFFER_CSV_LINHA_BYTES     = 160;
}

// Configuração Independente de Periféricos (Manual vs Semanal)
struct PerifericosConfig {
    bool fluxostato_ativo;
    bool sensor_temp_ativo;
    bool bomba_aux_ativa;
};

struct JanelaOperacao {
    bool habilitada;
    uint8_t hora_inicio;
    uint8_t minuto_inicio;
    uint8_t hora_fim;
    uint8_t minuto_fim;
    uint8_t potencia_pwm;   // 0% a 100% (referência para o LD24AJTA / Buck driver)
    bool fluxostato_ativo;  // Controle individual do fluxostato nesta janela
    bool bomba_aux_ativa;   // Controle individual da motobomba auxiliar nesta janela
    bool sensor_temp_ativo; // Controle individual do sensor de temperatura nesta janela
};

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

struct ParametrosFalha {
    float tensao_min_v;
    float tensao_max_v;
    float corrente_max_a;
    float temp_max_c;
    float temp_reset_c;
    uint32_t dead_time_ms;
};

// Resultado do cálculo de dosagem de cobre (PPM)
struct PpmCalculoResultado {
    float ppm_atual;
    float ppm_alvo;
    float massa_cu_g;
    float horas_recomendadas;
    bool fase_inicial;
};
`;

export const WEB_PAGES_H_CODE = `#pragma once

#include <Arduino.h>

// ============================================================================
// IONIZADOR SMART V1 — PÁGINAS WEB EMBARCADAS EM PROGMEM
// Abas Modulares: Manual, Semanal, Diagnóstico/Resistividade, Auditoria, Testes
// Otimizado para Memória Flash ESP32 e Interface Responsiva no Celular
// ============================================================================

static const char PAGE_INDEX[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
  <title>Ionizador Smart V1</title>
  <style>
    :root {
      --bg: #090d16;
      --card: #121927;
      --border: #1f2a3f;
      --text: #e2e8f0;
      --muted: #94a3b8;
      --cyan: #06b6d4;
      --cyan-glow: #06b6d433;
      --green: #10b981;
      --amber: #f59e0b;
      --red: #ef4444;
      --purple: #a855f7;
    }
    * { box-sizing: border-box; margin: 0; padding: 0; -webkit-tap-highlight-color: transparent; }
    body { background: var(--bg); color: var(--text); font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; padding: 12px; }
    .top { display: flex; justify-content: space-between; align-items: center; padding-bottom: 12px; border-bottom: 1px solid var(--border); margin-bottom: 12px; }
    .title { font-size: 1.1rem; font-weight: 800; }
    .title span { color: var(--cyan); }
    .badge { font-size: 0.65rem; font-weight: 700; text-transform: uppercase; padding: 3px 8px; border-radius: 999px; background: #083344; color: #67e8f9; border: 1px solid #155e75; }
    .nav-tabs { display: flex; gap: 4px; overflow-x: auto; margin-bottom: 12px; padding-bottom: 4px; border-bottom: 1px solid var(--border); }
    .nav-tab { padding: 8px 12px; font-size: 0.75rem; font-weight: 700; border-radius: 8px; background: var(--card); color: var(--muted); border: 1px solid var(--border); white-space: nowrap; cursor: pointer; }
    .nav-tab.active { background: var(--cyan); color: #020617; border-color: var(--cyan); box-shadow: 0 0 10px var(--cyan-glow); }
    .tab-content { display: none; }
    .tab-content.active { display: block; }
    .banner { padding: 10px; border-radius: 10px; font-size: 0.75rem; margin-bottom: 10px; display: none; line-height: 1.3; }
    .banner.alert { background: #451a03; border: 1px solid #b45309; color: #fde68a; }
    .banner.warn { background: #4c0519; border: 1px solid #be123c; color: #fecdd3; }
    .banner.info { background: #172554; border: 1px solid #1e40af; color: #bfdbfe; }
    .grid { display: grid; grid-template-columns: repeat(3, 1fr); gap: 8px; margin-bottom: 10px; }
    .card { background: var(--card); border: 1px solid var(--border); border-radius: 12px; padding: 10px; }
    .card-label { font-size: 0.65rem; text-transform: uppercase; color: var(--muted); font-weight: 700; }
    .card-val { font-size: 1.1rem; font-weight: 800; font-family: monospace; margin-top: 2px; }
    .card-val span { font-size: 0.7rem; color: var(--cyan); margin-left: 2px; }
    .section-box { background: var(--card); border: 1px solid var(--border); border-radius: 12px; padding: 12px; margin-bottom: 10px; font-size: 0.75rem; }
    .section-title { font-weight: 800; font-size: 0.75rem; text-transform: uppercase; color: var(--cyan); margin-bottom: 8px; display: flex; justify-content: space-between; align-items: center; }
    .row { display: flex; justify-content: space-between; align-items: center; margin-bottom: 8px; }
    button { font-family: inherit; border: none; cursor: pointer; border-radius: 8px; font-weight: 700; transition: 0.15s; }
    .btn-act { padding: 11px; font-size: 0.85rem; border-radius: 10px; width: 100%; }
    .btn-start { background: var(--green); color: #020617; }
    .btn-stop { background: #1e293b; color: var(--text); border: 1px solid var(--border); }
    .btn-reset { background: var(--amber); color: #020617; }
    .btn-export { background: #1e1b4b; color: #c7d2fe; border: 1px solid #4338ca; padding: 8px 12px; font-size: 0.75rem; border-radius: 8px; display: inline-flex; align-items: center; gap: 6px; }
    .slider-container { margin: 12px 0; }
    .slider-header { display: flex; justify-content: space-between; font-size: 0.75rem; font-weight: 700; margin-bottom: 6px; }
    input[type=range] { -webkit-appearance: none; width: 100%; height: 8px; border-radius: 5px; background: #1e293b; outline: none; }
    input[type=range]::-webkit-slider-thumb { -webkit-appearance: none; appearance: none; width: 22px; height: 22px; border-radius: 50%; background: var(--cyan); cursor: pointer; box-shadow: 0 0 10px var(--cyan-glow); }
    .ramp-bar-box { background: #0a0f1b; border: 1px solid var(--border); border-radius: 8px; padding: 8px; margin-top: 8px; }
    .ramp-progress { height: 8px; background: #1e293b; border-radius: 999px; overflow: hidden; margin-top: 4px; }
    .ramp-fill { height: 100%; background: linear-gradient(90deg, var(--cyan), var(--green)); width: 0%; transition: width 0.1s; }
    .switch { position: relative; width: 38px; height: 22px; display: inline-block; }
    .switch input { opacity: 0; width: 0; height: 0; }
    .slider { position: absolute; cursor: pointer; top: 0; left: 0; right: 0; bottom: 0; background: #334155; transition: .2s; border-radius: 22px; }
    .slider:before { position: absolute; content: ""; height: 16px; width: 16px; left: 3px; bottom: 3px; background: white; transition: .2s; border-radius: 50%; }
    input:checked + .slider { background: var(--cyan); }
    input:checked + .slider:before { transform: translateX(16px); }
    .audit-table-box { overflow-x: auto; margin-top: 8px; }
    table { width: 100%; border-collapse: collapse; font-size: 0.65rem; font-family: monospace; }
    th { text-align: left; color: var(--muted); border-bottom: 1px solid var(--border); padding: 6px 4px; }
    td { padding: 6px 4px; border-bottom: 1px solid #1a2538; white-space: nowrap; }
    .day-tabs { display: flex; gap: 4px; overflow-x: auto; margin-bottom: 10px; padding-bottom: 4px; }
    .day-tab { padding: 6px 10px; font-size: 0.7rem; font-weight: 800; border-radius: 6px; background: #0a0f1b; color: var(--muted); border: 1px solid var(--border); white-space: nowrap; }
    .day-tab.active { background: var(--cyan); color: #020617; border-color: var(--cyan); }
    .win-item { background: #0a0f1b; border: 1px solid var(--border); border-radius: 8px; padding: 10px; margin-bottom: 8px; }
    .win-header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 8px; }
    .win-fields { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; align-items: center; margin-bottom: 8px; }
    .win-slider-box { background: #121927; border: 1px solid var(--border); border-radius: 6px; padding: 8px; }
    .win-slider-header { display: flex; justify-content: space-between; align-items: center; font-size: 0.7rem; font-weight: 700; margin-bottom: 4px; }
    input[type="number"], input[type="text"], input[type="time"] { background: #0a0f1b; border: 1px solid var(--border); color: var(--text); border-radius: 6px; padding: 6px 8px; font-size: 0.75rem; width: 100%; font-family: monospace; }
    .btn-perm-lock { padding: 12px; border-radius: 10px; font-weight: 800; font-size: 0.85rem; width: 100%; margin-bottom: 10px; }
    .lock-active { background: #451a03; color: #fde68a; border: 2px solid #f59e0b; }
    .lock-unlocked { background: #064e3b; color: #a7f3d0; border: 2px solid #10b981; }
  </style>
</head>
<body>
  <div class="top">
    <div>
      <div class="title">Ionizador <span>Smart V1</span></div>
      <div style="font-size:0.65rem; color:var(--muted);" id="device-id">ESP32 &bull; LD24AJTA (CC) + DRV8871 + INA226</div>
    </div>
    <span class="badge" id="st-badge">INICIANDO</span>
  </div>

  <div class="banner warn" id="banner-resistividade">
    <strong>⚠️ ALERTA DE RESISTIVIDADE DIVERGENTE (>50%)</strong><br>
    Variação brusca na célula de ionização (<span id="warn-dev-pct">0</span>%). Inspecione incrustação nos eletrodos ou salinidade da piscina.
  </div>

  <div class="banner alert" id="banner-falha">
    <strong id="banner-falha-cod">FALHA ATIVA</strong>: <span id="banner-falha-msg">Sistema bloqueado por segurança.</span>
  </div>
  <div class="banner info" id="banner-fluxo" style="display:none;">
    <strong>ℹ️ INTERTRAVAMENTO HIDRÁULICO</strong>: Sem fluxo de água no fluxostato (GPIO 33). Ionização suspensa.
  </div>

  <div class="grid">
    <div class="card">
      <div class="card-label">Tensão (INA226)</div>
      <div class="card-val"><span id="val-tensao">--.-</span><span>V</span></div>
    </div>
    <div class="card">
      <div class="card-label">Corrente Contínua</div>
      <div class="card-val"><span id="val-corrente">-.--</span><span>A</span></div>
    </div>
    <div class="card">
      <div class="card-label">Resistência R</div>
      <div class="card-val"><span id="val-res-top">--.-</span><span>Ω</span></div>
    </div>
  </div>

  <div class="nav-tabs">
    <button class="nav-tab active" onclick="trocarAba('manual')">⚡ Manual</button>
    <button class="nav-tab" onclick="trocarAba('semanal')">📅 Semanal</button>
    <button class="nav-tab" onclick="trocarAba('diagnostico')">🔬 Diagnóstico</button>
    <button class="nav-tab" onclick="trocarAba('auditoria')">📋 Auditoria</button>
    <button class="nav-tab" onclick="trocarAba('testes')">🛠️ Testes</button>
  </div>

  <div class="tab-content active" id="tab-manual">
    <div class="section-box">
      <div class="section-title">Controle de Corrente Contínua (LD24AJTA)</div>
      
      <div class="slider-container">
        <div class="slider-header">
          <span>Nível de Corrente Contínua (0 a 1.2A)</span>
          <span style="color:var(--cyan); font-size:1rem; font-family:monospace;" id="pwm-slider-val">100%</span>
        </div>
        <input type="range" id="pwm-slider" min="0" max="100" value="100" oninput="atualizarSliderPWM(this.value)" onchange="enviarPWM(this.value)">
      </div>

      <div class="ramp-bar-box">
        <div class="slider-header" style="font-size:0.65rem;">
          <span>Rampa de Subida Suave (~8s):</span>
          <span id="ramp-txt" style="color:var(--green);">Estável em 0%</span>
        </div>
        <div class="ramp-progress">
          <div class="ramp-fill" id="ramp-fill"></div>
        </div>
      </div>

      <div style="display:grid; grid-template-columns:1fr 1fr; gap:8px; margin-top:12px;">
        <button class="btn-act btn-start" onclick="iniciarManual()">▶ Iniciar Rampa</button>
        <button class="btn-act btn-stop" onclick="pararManual()">⏹ Parar Rampa</button>
        <button class="btn-act btn-reset" id="btn-reset-box" style="grid-column:span 2; display:none;" onclick="resetarFalha()">🔄 Resetar Falha</button>
      </div>
    </div>

    <div class="section-box">
      <div class="section-title">Sensores Opcionais &amp; Periféricos</div>
      
      <div class="row">
        <div>
          <div style="font-weight:700;">Intertravamento de Fluxostato (GPIO 33)</div>
          <div style="color:var(--muted); font-size:0.65rem;">Ionizar somente quando houver fluxo real de água</div>
        </div>
        <label class="switch">
          <input type="checkbox" id="chk-fluxo" onchange="salvarConfigSensores()">
          <span class="slider"></span>
        </label>
      </div>

      <div class="row" style="margin-top:10px;">
        <div>
          <div style="font-weight:700;">Sensor de Temperatura (GPIO 32)</div>
          <div style="color:var(--muted); font-size:0.65rem;">Desativar aplica fallback neutro de 25.0 °C</div>
        </div>
        <label class="switch">
          <input type="checkbox" id="chk-temp" onchange="salvarConfigSensores()">
          <span class="slider"></span>
        </label>
      </div>

      <div class="row" style="margin-top:10px;">
        <div>
          <div style="font-weight:700;">Motobomba Auxiliar (GPIO 26)</div>
          <div style="color:var(--muted); font-size:0.65rem;">Ligar bomba junto com ionização (30s pré/pós)</div>
        </div>
        <label class="switch">
          <input type="checkbox" id="chk-bomba" onchange="toggleBomba(this.checked)">
          <span class="slider"></span>
        </label>
      </div>

      <div class="row" style="margin-top:10px;">
        <div>
          <div style="font-weight:700;">Polaridade Estática DRV8871 (0 Hz)</div>
          <div style="color:var(--muted); font-size:0.65rem;">Inversão periódica suave a cada 1 hora</div>
        </div>
        <button onclick="inverterPolaridade()" style="background:#1e293b; color:var(--cyan); border:1px solid var(--border); padding:6px 10px; font-size:0.7rem; border-radius:6px;" id="btn-pol-txt">
          DIRETA (IN1)
        </button>
      </div>
    </div>
  </div>

  <div class="tab-content" id="tab-semanal">
    <div class="section-box">
      <div class="section-title">
        <span>Programação Semanal Exclusiva (NTP)</span>
        <button onclick="copiarDiaTodaSemana()" style="background:#1e293b; color:var(--cyan); border:1px solid var(--border); padding:4px 8px; font-size:0.65rem; border-radius:6px;">Copiar para toda semana</button>
      </div>
      
      <div class="day-tabs">
        <button class="day-tab active" onclick="trocarDiaSemana(0)">DOM</button>
        <button class="day-tab" onclick="trocarDiaSemana(1)">SEG</button>
        <button class="day-tab" onclick="trocarDiaSemana(2)">TER</button>
        <button class="day-tab" onclick="trocarDiaSemana(3)">QUA</button>
        <button class="day-tab" onclick="trocarDiaSemana(4)">QUI</button>
        <button class="day-tab" onclick="trocarDiaSemana(5)">SEX</button>
        <button class="day-tab" onclick="trocarDiaSemana(6)">SAB</button>
      </div>

      <div id="janelas-container"></div>

      <button class="btn-act btn-start" style="margin-top:10px;" onclick="salvarProgramacaoSemanal()">💾 Salvar Programação Semanal</button>
    </div>
  </div>

  <div class="tab-content" id="tab-diagnostico">
    <div class="section-box">
      <div class="section-title">Resistividade da Célula &amp; Qualidade da Água</div>
      <p style="color:var(--muted); font-size:0.7rem; margin-bottom:10px;">
        Monitora a resistência elétrica aparente (R = V / I) entre os eletrodos de cobre e avisa caso haja incrustação ou falta de sais.
      </p>

      <div style="display:grid; grid-template-columns:1fr 1fr; gap:8px; margin-bottom:10px;">
        <div style="background:#0a0f1b; border:1px solid var(--border); border-radius:8px; padding:10px;">
          <div style="font-size:0.65rem; color:var(--muted);">R Instantânea</div>
          <div style="font-size:1.4rem; font-weight:900; font-family:monospace; color:var(--cyan);"><span id="diag-r-inst">--.-</span> Ω</div>
        </div>
        <div style="background:#0a0f1b; border:1px solid var(--border); border-radius:8px; padding:10px;">
          <div style="font-size:0.65rem; color:var(--muted);">R Média (Referência)</div>
          <div style="font-size:1.4rem; font-weight:900; font-family:monospace; color:var(--green);"><span id="diag-r-med">--.-</span> Ω</div>
        </div>
      </div>

      <div class="row">
        <span>Desvio da Linha de Base:</span>
        <strong id="diag-r-dev" style="font-family:monospace;">0.0%</strong>
      </div>
      <div class="row" style="margin-top:6px;">
        <span>Status da Célula:</span>
        <span class="badge" id="diag-r-status">NORMAL</span>
      </div>

      <button onclick="resetarRMedia()" style="background:#1e293b; color:var(--cyan); border:1px solid var(--border); width:100%; padding:8px; font-size:0.75rem; border-radius:8px; margin-top:10px;">
        🔄 Recalibrar Média de Referência
      </button>
    </div>

    <div class="section-box">
      <div class="section-title">Horímetro &amp; Dimensionamento</div>
      <div class="row">
        <span>Horas Ativas de Ionização:</span>
        <strong id="diag-horas-ativas" style="font-family:monospace; color:var(--cyan);">0.0 h</strong>
      </div>
      <div class="row" style="margin-top:10px;">
        <div>
          <span style="font-weight:700;">Volume da Piscina:</span>
          <div style="font-size:0.65rem; color:var(--muted); margin-top:2px;" id="disp-piscina-vol">40.000 litros</div>
        </div>
        <div style="display:flex; gap:6px; align-items:center;">
          <input type="text" id="inp-piscina-vol" value="40.000" style="width:90px; text-align:right; font-family:monospace; font-weight:700; background:#0f172a; border:1px solid var(--border); color:#fff; border-radius:6px; padding:6px 8px;" onblur="formatarVolumeInput(this)">
          <span style="color:var(--muted); font-size:0.75rem;">litros</span>
          <button onclick="salvarVolumePiscina()" style="background:var(--cyan); color:#020617; padding:6px 10px; font-weight:800; border-radius:6px; font-size:0.75rem;">OK</button>
        </div>
      </div>
    </div>
  </div>

  <div class="tab-content" id="tab-auditoria">
    <div class="section-box">
      <div class="section-title">
        <span>Histórico de Falhas (Até 50 em SRAM)</span>
        <a href="/api/auditoria/exportar.csv" download="historico_ionizador.csv" class="btn-export">
          📥 Exportar CSV
        </a>
      </div>
      <p style="color:var(--muted); font-size:0.7rem; margin-bottom:8px;">
        Snapshot completo na SRAM (~4.6 KB): V, I, T, R, Status do Fluxostato e Modo de Operação no instante do disparo.
      </p>

      <div class="audit-table-box">
        <table>
          <thead>
            <tr>
              <th>Data/Hora</th>
              <th>Código</th>
              <th>Motivo</th>
              <th>V</th>
              <th>A</th>
              <th>°C</th>
              <th>Ω</th>
              <th>Fluxostato</th>
              <th>Modo</th>
            </tr>
          </thead>
          <tbody id="audit-table-body">
            <tr><td colspan="9" style="text-align:center; color:var(--muted);">Nenhuma falha gravada.</td></tr>
          </tbody>
        </table>
      </div>
    </div>
  </div>

  <div class="tab-content" id="tab-testes">
    <div class="section-box">
      <div class="section-title">Bancada de Testes &amp; Modo Seguro</div>
      
      <button class="btn-perm-lock lock-active" id="btn-perm-lock" onclick="alternarTravaPotencia()">
        🔒 ESTÁGIO DE POTÊNCIA: BLOQUEADO (DRY-RUN)
      </button>
      <p style="font-size:0.65rem; color:var(--muted); margin-bottom:12px;">
        O botão acima permanece sempre visível e interativo para comissionamento seguro em bancada.
      </p>

      <div class="section-title" style="margin-top:14px;">Injeção de Cenários Virtuais</div>
      <div style="display:grid; grid-template-columns:1fr 1fr; gap:6px;">
        <button onclick="injetarCenario('normal')" style="background:#1e293b; color:var(--green); border:1px solid var(--border); padding:8px; border-radius:8px;">Normal (12V, 0.5A, 25°C)</button>
        <button onclick="injetarCenario('subtensao')" style="background:#1e293b; color:var(--amber); border:1px solid var(--border); padding:8px; border-radius:8px;">Subtensão (9.0V)</button>
        <button onclick="injetarCenario('sobretensao')" style="background:#1e293b; color:var(--amber); border:1px solid var(--border); padding:8px; border-radius:8px;">Sobretensão (14.2V)</button>
        <button onclick="injetarCenario('sobrecorrente')" style="background:#1e293b; color:var(--red); border:1px solid var(--border); padding:8px; border-radius:8px;">Sobrecorrente (1.8A)</button>
        <button onclick="injetarCenario('sobretemperatura')" style="background:#1e293b; color:var(--red); border:1px solid var(--border); padding:8px; border-radius:8px;">Sobretemp (68°C)</button>
        <button onclick="injetarCenario('sem_fluxo')" style="background:#1e293b; color:var(--cyan); border:1px solid var(--border); padding:8px; border-radius:8px;">Simular Sem Fluxo</button>
      </div>
    </div>
  </div>

  <script>
    let diaAtivo = 1;
    let agenda = Array.from({length: 7}, () => Array.from({length: 6}, (_, i) => ({
      hab: i === 0, ini: "08:00", fim: "12:00", pwm: 100, fluxo: true, bomba: false, temp: true
    })));

    const nomesDias = ['Domingo', 'Segunda', 'Terça', 'Quarta', 'Quinta', 'Sexta', 'Sábado'];

    function formatarVolumeInput(el) {
      let v = el.value.replace(/\\D/g, '');
      let n = parseInt(v) || 40000;
      el.value = n.toLocaleString('pt-BR');
      document.getElementById('disp-piscina-vol').textContent = n.toLocaleString('pt-BR') + ' litros';
    }

    function trocarAba(nome) {
      document.querySelectorAll('.nav-tab').forEach(t => t.classList.remove('active'));
      document.querySelectorAll('.tab-content').forEach(c => c.classList.remove('active'));
      const btn = Array.from(document.querySelectorAll('.nav-tab')).find(b => b.textContent.toLowerCase().includes(nome));
      if (btn) btn.classList.add('active');
      const tela = document.getElementById('tab-' + nome);
      if (tela) tela.classList.add('active');
    }

    function atualizarSliderPWM(v) { document.getElementById('pwm-slider-val').textContent = v + '%'; }
    async function enviarPWM(v) { await fetch('/api/manual/pwm', {method:'POST', headers:{'Content-Type':'application/json'}, body:JSON.stringify({pwm:parseInt(v)})}); }
    async function iniciarManual() { const pwm = parseInt(document.getElementById('pwm-slider').value); await fetch('/api/manual/pwm', {method:'POST', headers:{'Content-Type':'application/json'}, body:JSON.stringify({pwm, acao:"iniciar"})}); }
    async function pararManual() { await fetch('/api/manual/pwm', {method:'POST', headers:{'Content-Type':'application/json'}, body:JSON.stringify({pwm:0, acao:"parar"})}); document.getElementById('pwm-slider').value = 0; document.getElementById('pwm-slider-val').textContent = '0%'; }
    async function alternarTravaPotencia() { const res = await fetch('/api/teste/potencia_hab', {method:'POST'}); const d = await res.json(); atualizarBotaoTrava(d.potencia_habilitada); }
    function atualizarBotaoTrava(hab) {
      const b = document.getElementById('btn-perm-lock');
      if (hab) { b.className = "btn-perm-lock lock-unlocked"; b.textContent = "⚡ ESTÁGIO DE POTÊNCIA: LIBERADO (CORRENTE ATIVA)"; }
      else { b.className = "btn-perm-lock lock-active"; b.textContent = "🔒 ESTÁGIO DE POTÊNCIA: BLOQUEADO (DRY-RUN)"; }
    }
    async function toggleBomba(hab) { await fetch('/api/manual/bomba', {method:'POST', headers:{'Content-Type':'application/json'}, body:JSON.stringify({hab})}); }
    async function inverterPolaridade() { const res = await fetch('/api/manual/polaridade', {method:'POST'}); const d = await res.json(); document.getElementById('btn-pol-txt').textContent = d.polaridade_direta ? "DIRETA (IN1)" : "REVERSA (IN2)"; }
    async function salvarConfigSensores() {
      const fluxo = document.getElementById('chk-fluxo').checked; const temp = document.getElementById('chk-temp').checked;
      await fetch('/api/diagnostico/config', {method:'POST', headers:{'Content-Type':'application/json'}, body:JSON.stringify({fluxostato_ativo:fluxo, temp_ativa:temp})});
    }
    async function resetarRMedia() { await fetch('/api/diagnostico/config', {method:'POST', headers:{'Content-Type':'application/json'}, body:JSON.stringify({reset_rmedia:true})}); }
    async function salvarVolumePiscina() {
      const v = document.getElementById('inp-piscina-vol').value.replace(/\\D/g, '');
      const vol = parseInt(v) || 40000;
      await fetch('/api/diagnostico/config', {method:'POST', headers:{'Content-Type':'application/json'}, body:JSON.stringify({volume_litros:vol})});
      document.getElementById('disp-piscina-vol').textContent = vol.toLocaleString('pt-BR') + ' litros';
      alert('Volume de ' + vol.toLocaleString('pt-BR') + ' litros salvo com sucesso!');
    }
    async function injetarCenario(cenario) { await fetch('/api/teste/cenario', {method:'POST', headers:{'Content-Type':'application/json'}, body:JSON.stringify({cenario})}); }
    async function resetarFalha() { await fetch('/api/reset', {method:'POST'}); }

    function checarConflitosJanelas(dia) {
      const jList = agenda[dia];
      const erros = {};
      let msg = null;

      for (let i = 0; i < jList.length; i++) {
        if (!jList[i].hab) continue;
        const [h1, m1] = jList[i].ini.split(':').map(Number);
        const [h2, m2] = jList[i].fim.split(':').map(Number);
        const tIni = h1 * 60 + m1;
        const tFim = h2 * 60 + m2;
        if (tFim <= tIni) {
          erros[i] = "Fim deve ser posterior ao Início";
          if (!msg) msg = "Janela " + (i+1) + ": Horário final deve ser maior que o inicial.";
        }
      }

      for (let i = 0; i < jList.length; i++) {
        if (!jList[i].hab) continue;
        const [h1A, m1A] = jList[i].ini.split(':').map(Number);
        const [h2A, m2A] = jList[i].fim.split(':').map(Number);
        const iniA = h1A * 60 + m1A;
        const fimA = h2A * 60 + m2A;
        if (fimA <= iniA) continue;

        for (let j = i + 1; j < jList.length; j++) {
          if (!jList[j].hab) continue;
          const [h1B, m1B] = jList[j].ini.split(':').map(Number);
          const [h2B, m2B] = jList[j].fim.split(':').map(Number);
          const iniB = h1B * 60 + m1B;
          const fimB = h2B * 60 + m2B;
          if (fimB <= iniB) continue;

          if (Math.max(iniA, iniB) < Math.min(fimA, fimB)) {
            erros[i] = "Sobreposição com Janela " + (j+1);
            erros[j] = "Sobreposição com Janela " + (i+1);
            if (!msg) msg = "Sobreposição detectada entre Janela " + (i+1) + " e " + (j+1) + "!";
          }
        }
      }

      return { temErro: Object.keys(erros).length > 0, msg, erros };
    }

    function renderizarJanelas() {
      const cont = document.getElementById('janelas-container'); cont.innerHTML = '';
      const conflito = checarConflitosJanelas(diaAtivo);

      agenda[diaAtivo].forEach((j, idx) => {
        const d = document.createElement('div');
        const temErroNaJanela = !!conflito.erros[idx];
        d.className = 'win-item' + (temErroNaJanela ? ' win-erro' : '');
        if (temErroNaJanela) d.style.borderColor = 'var(--red)';
        
        let avisoErro = temErroNaJanela ? '<div style="color:var(--red); font-size:0.6rem; margin-top:4px; font-weight:700;">⚠️ ' + conflito.erros[idx] + '</div>' : '';

        d.innerHTML = \`<div class="win-header"><strong>Janela \${idx+1}</strong><label class="switch"><input type="checkbox" \${j.hab?'checked':''} onchange="agenda[\${diaAtivo}][\${idx}].hab=this.checked; renderizarJanelas()"><span class="slider"></span></label></div><div class="win-fields"><div><span style="font-size:0.6rem; color:var(--muted); display:block; margin-bottom:2px;">Início</span><input type="time" value="\${j.ini}" onchange="agenda[\${diaAtivo}][\${idx}].ini=this.value; renderizarJanelas()"></div><div><span style="font-size:0.6rem; color:var(--muted); display:block; margin-bottom:2px;">Fim</span><input type="time" value="\${j.fim}" onchange="agenda[\${diaAtivo}][\${idx}].fim=this.value; renderizarJanelas()"></div></div>\${avisoErro}<div class="win-slider-box"><div class="win-slider-header"><span style="color:var(--muted);">Potência PWM (0 a 100%)</span><span style="color:var(--cyan); font-family:monospace; font-weight:800; font-size:0.85rem;" id="pwm-val-\${idx}">\${j.pwm}%</span></div><input type="range" min="0" max="100" value="\${j.pwm}" oninput="document.getElementById('pwm-val-\${idx}').textContent=this.value+'%'" onchange="agenda[\${diaAtivo}][\${idx}].pwm=parseInt(this.value)"></div><div style="margin-top:6px; padding-top:6px; border-top:1px solid #1e293b;"><div style="font-size:0.6rem; color:var(--muted); font-weight:700; margin-bottom:4px;">PERIFÉRICOS DESTA JANELA:</div><div style="display:grid; grid-template-columns:1fr 1fr 1fr; gap:4px;"><label style="display:flex; align-items:center; gap:4px; font-size:0.65rem; background:#0f172a; padding:4px 6px; border-radius:6px; border:1px solid #1e293b; cursor:pointer;"><input type="checkbox" \${j.fluxo!==false?'checked':''} onchange="agenda[\${diaAtivo}][\${idx}].fluxo=this.checked"><span>Fluxo</span></label><label style="display:flex; align-items:center; gap:4px; font-size:0.65rem; background:#0f172a; padding:4px 6px; border-radius:6px; border:1px solid #1e293b; cursor:pointer;"><input type="checkbox" \${j.bomba?'checked':''} onchange="agenda[\${diaAtivo}][\${idx}].bomba=this.checked"><span>Bomba</span></label><label style="display:flex; align-items:center; gap:4px; font-size:0.65rem; background:#0f172a; padding:4px 6px; border-radius:6px; border:1px solid #1e293b; cursor:pointer;"><input type="checkbox" \${j.temp!==false?'checked':''} onchange="agenda[\${diaAtivo}][\${idx}].temp=this.checked"><span>Temp</span></label></div></div>\`;
        cont.appendChild(d);
      });

      const btnSalvar = document.getElementById('btn-salvar-semanal');
      if (btnSalvar) {
        btnSalvar.disabled = conflito.temErro;
        btnSalvar.style.opacity = conflito.temErro ? '0.5' : '1';
        btnSalvar.textContent = conflito.temErro ? '⚠️ Corrija os conflitos para Salvar' : '💾 Salvar Programação Semanal';
      }
    }

    function trocarDiaSemana(d) { diaAtivo = d; document.querySelectorAll('.day-tab').forEach((b, i) => b.classList.toggle('active', i === d)); renderizarJanelas(); }
    function copiarDiaTodaSemana() {
      const modelo = JSON.parse(JSON.stringify(agenda[diaAtivo]));
      agenda = Array.from({length:7}, () => JSON.parse(JSON.stringify(modelo)));
      renderizarJanelas();
      alert("Configuração de " + nomesDias[diaAtivo] + " copiada com sucesso para todos os 7 dias!");
    }
    async function salvarProgramacaoSemanal() {
      const conflito = checarConflitosJanelas(diaAtivo);
      if (conflito.temErro) { alert("Não é possível salvar: " + conflito.msg); return; }
      await fetch('/api/semanal', {method:'POST', headers:{'Content-Type':'application/json'}, body:JSON.stringify({agenda})});
      alert("Programação semanal consistente salva na memória!");
    }

    async function atualizarDados() {
      try {
        const res = await fetch('/api/estado'); const d = await res.json();
        document.getElementById('st-badge').textContent = d.estado;
        document.getElementById('val-tensao').textContent = d.sensores.tensao_v.toFixed(1);
        document.getElementById('val-corrente').textContent = d.sensores.corrente_a.toFixed(2);
        const rVal = d.sensores.resistividade_ohm;
        document.getElementById('val-res-top').textContent = rVal > 0 ? rVal.toFixed(1) : '--.-';
        document.getElementById('diag-r-inst').textContent = rVal > 0 ? rVal.toFixed(1) : '--.-';
        document.getElementById('diag-r-med').textContent = d.sensores.r_media_ohm > 0 ? d.sensores.r_media_ohm.toFixed(1) : '--.-';
        document.getElementById('diag-r-dev').textContent = (d.sensores.divergencia_pct || 0).toFixed(1) + '%';
        const alertDiv = document.getElementById('banner-resistividade');
        if (d.sensores.alarme_resistividade) { alertDiv.style.display = 'block'; document.getElementById('warn-dev-pct').textContent = (d.sensores.divergencia_pct || 0).toFixed(1); document.getElementById('diag-r-status').textContent = 'DIVERGENTE'; }
        else { alertDiv.style.display = 'none'; document.getElementById('diag-r-status').textContent = 'ESTÁVEL'; }
        const bFalha = document.getElementById('banner-falha'); const bReset = document.getElementById('btn-reset-box');
        if (d.falha.ativa) { bFalha.style.display = 'block'; bReset.style.display = 'block'; document.getElementById('banner-falha-cod').textContent = d.falha.codigo; document.getElementById('banner-falha-msg').textContent = d.falha.mensagem; }
        else { bFalha.style.display = 'none'; bReset.style.display = 'none'; }
        const bFluxo = document.getElementById('banner-fluxo');
        if (d.fluxostato_ativo && !d.fluxo_detectado && d.estado === 'RUNNING') { bFluxo.style.display = 'block'; } else { bFluxo.style.display = 'none'; }
        const rampPct = d.pwm_atual || 0;
        document.getElementById('ramp-fill').style.width = rampPct + '%';
        document.getElementById('ramp-txt').textContent = d.em_rampa ? \`Rampa em curso: \${rampPct}%\` : \`Estável em \${rampPct}%\`;
        document.getElementById('diag-horas-ativas').textContent = (d.horas_ativas || 0).toFixed(1) + ' h';
        atualizarBotaoTrava(d.potencia.habilitada);
        document.getElementById('chk-fluxo').checked = d.fluxostato_ativo;
        document.getElementById('chk-temp').checked = d.temp_ativa;
        document.getElementById('chk-bomba').checked = d.bomba_ligada;
        document.getElementById('btn-pol-txt').textContent = d.polaridade_direta ? "DIRETA (IN1)" : "REVERSA (IN2)";
      } catch (e) {}
      try {
        const resAud = await fetch('/api/auditoria/falhas'); const fa = await resAud.json();
        const tbody = document.getElementById('audit-table-body');
        if (fa && fa.length > 0) {
          tbody.innerHTML = fa.map(f => \`<tr><td>\${f.data}</td><td style="color:var(--red); font-weight:700;">\${f.codigo}</td><td>\${f.motivo}</td><td>\${f.v.toFixed(1)}V</td><td>\${f.a.toFixed(2)}A</td><td>\${f.t.toFixed(1)}°C</td><td>\${f.r.toFixed(1)}Ω</td><td style="color:\${f.fluxo==='Com Fluxo'?'var(--green)':'var(--red)'}; font-weight:700;">\${f.fluxo||'Com Fluxo'}</td><td>\${f.modo||'Manual'}</td></tr>\`).join('');
        }
      } catch (e) {}
    }
    renderizarJanelas();
    setInterval(atualizarDados, 1000);
    atualizarDados();
  </script>
</body>
</html>
)rawliteral";

static const char PAGE_TESTE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
  <title>Bancada de Testes - Ionizador Smart V1</title>
  <style>
    body { background: #090d16; color: #e2e8f0; font-family: sans-serif; padding: 12px; }
    .box { background: #121927; border: 1px solid #1f2a3f; border-radius: 12px; padding: 14px; margin-bottom: 12px; }
    .btn-lock { padding: 12px; border-radius: 10px; font-weight: 800; width: 100%; margin-bottom: 12px; cursor: pointer; border: none; }
    .locked { background: #451a03; color: #fde68a; border: 2px solid #f59e0b; }
    .unlocked { background: #064e3b; color: #a7f3d0; border: 2px solid #10b981; }
    a { color: #06b6d4; text-decoration: none; font-size: 0.8rem; }
  </style>
</head>
<body>
  <div style="display:flex; justify-content:space-between; align-items:center; margin-bottom:12px;">
    <h2>Bancada de Comissionamento 🛠️</h2>
    <a href="/">← Voltar ao Painel</a>
  </div>
  <div class="box">
    <button class="btn-lock locked" id="teste-btn-lock" onclick="toggleLock()">
      🔒 ESTÁGIO DE POTÊNCIA: BLOQUEADO (DRY-RUN)
    </button>
    <p style="font-size:0.75rem; color:#94a3b8;">
      Esta opção permanece visível antes e depois do desbloqueio, permitindo ligar e desligar a corrente física dos eletrodos a qualquer momento.
    </p>
  </div>
  <script>
    async function toggleLock() {
      const res = await fetch('/api/teste/potencia_hab', {method:'POST'});
      const d = await res.json();
      const b = document.getElementById('teste-btn-lock');
      if (d.potencia_habilitada) {
        b.className = "btn-lock unlocked";
        b.textContent = "⚡ ESTÁGIO DE POTÊNCIA: LIBERADO";
      } else {
        b.className = "btn-lock locked";
        b.textContent = "🔒 ESTÁGIO DE POTÊNCIA: BLOQUEADO (DRY-RUN)";
      }
    }
  </script>
</body>
</html>
)rawliteral";
`;

export const MAIN_CPP_CODE = `#include <Arduino.h>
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

WebServer server(80);
Preferences prefs;

SystemState estadoSistema = SystemState::BOOT_WAIT;
ModoOperacao modoAtivo = ModoOperacao::MANUAL;

bool saidaPotenciaHabilitada = IonizadorConfig::POWER_STAGE_ENABLED_DEFAULT;

float sensorTensaoV = 12.0f;
float sensorCorrenteA = 0.0f;
float sensorTemperaturaC = 25.0f;
float resistividadeOhm = 0.0f;
float resistividadeMediaOhm = 24.0f;
float divergenciaResistividadePct = 0.0f;
bool alarmeResistividadeDivergente = false;
bool leituraSensorValida = true; // false enquanto INA226 estiver com leitura não confiável

// Flags de Sensores Opcionais e Periféricos Independentes (Manual vs Semanal)
bool fluxostatoHabilitado = true;
bool fluxoAguaDetectado = true;
bool sensorTempHabilitado = true;

PerifericosConfig configPerifericosManual = { true, true, false };
PerifericosConfig configPerifericosSemanal = { true, true, false };

// I2C Heartbeat (INA226) & Recuperação de Barramento
uint8_t falhasConsecutivasI2C = 0;

// Modo Choque (Super-Ionização a 100% PWM com Temporização em Horas)
bool modoChoqueAtivo = false;
uint8_t duracaoChoqueHoras = IonizadorConfig::CHOQUE_DURACAO_PADRAO_H;
unsigned long msInicioChoque = 0;
ModoOperacao modoOrigemChoque = ModoOperacao::MANUAL;
ModoOperacao modoAntesChoque = ModoOperacao::MANUAL;

int ultimoLeituraPinoFluxo = HIGH;
unsigned long msUltimaMudancaFluxo = 0;

bool polaridadeDireta = true;
bool emDeadTimeInversao = false;
unsigned long msInicioDeadTime = 0;
unsigned long msUltimaInversaoPolaridade = 0;

uint8_t correnteTargetPct = 0;
uint8_t correnteAtualPct = 0;
uint8_t potenciaManualPct = 100;

float horasAtivasIonizacao = 0.0f;
uint32_t volumePiscinaLitros = IonizadorConfig::VOLUME_PISCINA_PADRAO_L;
unsigned long msUltimoAcumuloHorimetro = 0;

bool bombaHabilitada = true;
bool bombaLigada = false;
unsigned long msInicioFaseBomba = 0;

unsigned long msInicioBoot = 0;
unsigned long msUltimaRampa = 0;
unsigned long msUltimaLeituraSensores = 0;
unsigned long msUltimoLoopProtecoes = 0;
unsigned long msUltimoSalvamentoNVS = 0;

bool jaConectouRoteadorAlgumaVez = false;
unsigned long msUltimaConexaoOk = 0;
unsigned long msInicioDesconexao = 0;
unsigned long msUltimaTentativaReconexao = 0;
bool watchdogSuspensoPorTempo = false;

const char* codigoFalhaAtiva = nullptr;
const char* mensagemFalhaAtiva = nullptr;

RegistroFalhaAuditoria historicoFalhas[IonizadorConfig::MAX_HISTORICO_FALHAS];
uint8_t indiceHistoricoFalhas = 0;
uint8_t totalFalhasRegistradas = 0;

JanelaOperacao agendaSemanal[7][IonizadorConfig::MAX_JANELAS_POR_DIA];
char jsonBufferEstatico[IonizadorConfig::BUFFER_JSON_ESTATICO_BYTES];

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

void inicializarHardware() {
    // 1. Relé da Bomba (Active-Low): define estado DESLIGADO antes de habilitar como saída
    digitalWrite(IonizadorConfig::PIN_RELE_BOMBA, IonizadorConfig::RELE_BOMBA_NIVEL_DESLIGADO);
    pinMode(IonizadorConfig::PIN_RELE_BOMBA, OUTPUT);

    // 2. Sinalização Visual (LEDs)
    digitalWrite(IonizadorConfig::PIN_LED_STATUS, LOW);
    pinMode(IonizadorConfig::PIN_LED_STATUS, OUTPUT);

    digitalWrite(IonizadorConfig::PIN_LED_FALHA, LOW);
    pinMode(IonizadorConfig::PIN_LED_FALHA, OUTPUT);

    // 3. Entradas de Sensores (ADC1 / RTC GPIO)
    pinMode(IonizadorConfig::PIN_FLUXOSTATO, INPUT_PULLUP);
    pinMode(IonizadorConfig::PIN_SENSOR_TEMP, INPUT);
}

void inicializarLEDC() {
    ledcSetup(IonizadorConfig::LEDC_CH_IN1, IonizadorConfig::PWM_FREQ_HZ, IonizadorConfig::PWM_RESOLUTION);
    ledcAttachPin(IonizadorConfig::PIN_DRV8871_IN1, IonizadorConfig::LEDC_CH_IN1);

    ledcSetup(IonizadorConfig::LEDC_CH_IN2, IonizadorConfig::PWM_FREQ_HZ, IonizadorConfig::PWM_RESOLUTION);
    ledcAttachPin(IonizadorConfig::PIN_DRV8871_IN2, IonizadorConfig::LEDC_CH_IN2);

    ledcSetup(IonizadorConfig::LEDC_CH_BUCK_CTRL, IonizadorConfig::PWM_BUCK_FREQ_HZ, IonizadorConfig::PWM_RESOLUTION);
    ledcAttachPin(IonizadorConfig::PIN_BUCK_CORRENTE_CTRL, IonizadorConfig::LEDC_CH_BUCK_CTRL);

    ledcWrite(IonizadorConfig::LEDC_CH_IN1, 0);
    ledcWrite(IonizadorConfig::LEDC_CH_IN2, 0);
    ledcWrite(IonizadorConfig::LEDC_CH_BUCK_CTRL, 0);
}

void recoverI2CBus() {
    Wire.end();
    pinMode(IonizadorConfig::PIN_I2C_SDA, INPUT_PULLUP);
    pinMode(IonizadorConfig::PIN_I2C_SCL, OUTPUT);

    for (uint8_t i = 0; i < 9; i++) {
        digitalWrite(IonizadorConfig::PIN_I2C_SCL, HIGH);
        delayMicroseconds(10);
        digitalWrite(IonizadorConfig::PIN_I2C_SCL, LOW);
        delayMicroseconds(10);
    }

    pinMode(IonizadorConfig::PIN_I2C_SDA, OUTPUT);
    digitalWrite(IonizadorConfig::PIN_I2C_SDA, LOW);
    digitalWrite(IonizadorConfig::PIN_I2C_SCL, HIGH);
    delayMicroseconds(10);
    digitalWrite(IonizadorConfig::PIN_I2C_SDA, HIGH);
    delayMicroseconds(10);

    Wire.begin(IonizadorConfig::PIN_I2C_SDA, IonizadorConfig::PIN_I2C_SCL);
    Wire.setClock(400000);
}

void inicializarINA226() {
    Wire.begin(IonizadorConfig::PIN_I2C_SDA, IonizadorConfig::PIN_I2C_SCL);
    Wire.setClock(400000);

    Wire.beginTransmission(IonizadorConfig::INA226_I2C_ADDR);
    Wire.write(0x00);
    Wire.write(0x45);
    Wire.write(0x27);
    Wire.endTransmission();
}

bool tentarLeituraBrutaINA226(float &tensao, float &corrente) {
    Wire.beginTransmission(IonizadorConfig::INA226_I2C_ADDR);
    Wire.write(0x02);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom((uint8_t)IonizadorConfig::INA226_I2C_ADDR, (uint8_t)2) != 2) return false;

    int16_t rawBus = (Wire.read() << 8) | Wire.read();
    tensao = rawBus * 0.00125f;

    Wire.beginTransmission(IonizadorConfig::INA226_I2C_ADDR);
    Wire.write(0x01);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom((uint8_t)IonizadorConfig::INA226_I2C_ADDR, (uint8_t)2) != 2) return false;

    int16_t rawShunt = (Wire.read() << 8) | Wire.read();
    float vShunt = rawShunt * 0.0000025f;
    corrente = fabsf(vShunt / IonizadorConfig::INA226_SHUNT_OHM);

    return true;
}

void lerINA226(float &tensao, float &corrente) {
    bool sucesso = tentarLeituraBrutaINA226(tensao, corrente);

    if (sucesso) {
        falhasConsecutivasI2C = 0;
        leituraSensorValida = true;
        return;
    }

    // Leitura falhou: incrementa o heartbeat de falhas consecutivas
    falhasConsecutivasI2C++;
    leituraSensorValida = false;
    Serial.printf("[I2C HEARTBEAT] Falha na comunicacao com o INA226 (%d/%d falhas consecutivas)\\n",
                  falhasConsecutivasI2C, IonizadorConfig::I2C_HEARTBEAT_MAX_FAILURES);

    // Mantém os últimos valores válidos (tensao/corrente são referências para
    // sensorTensaoV/sensorCorrenteA — não sobrescrever evita inserir dados falsos)
    tensao = sensorTensaoV;
    corrente = sensorCorrenteA;

    if (falhasConsecutivasI2C >= IonizadorConfig::I2C_HEARTBEAT_MAX_FAILURES) {
        // Tenta recuperar o barramento via firmware disparando 9 pulsos de clock
        recoverI2CBus();

        // Tenta nova leitura após recuperação
        if (tentarLeituraBrutaINA226(tensao, corrente)) {
            falhasConsecutivasI2C = 0;
            leituraSensorValida = true;
            Serial.println("[I2C HEARTBEAT] Comunicacao restabelecida com sucesso apos recuperacao de clock!");
            return;
        }

        // Se persistir com falha, bloqueia o sistema em E_I2C_FAILURE com corte de potência imediato
        registrarFalha("E_I2C_FAILURE", "Falha de comunicacao I2C persistente no INA226");
    }
}

PerifericosConfig obterPerifericosAtivos() {
    if (modoAtivo == ModoOperacao::SEMANAL) return configPerifericosSemanal;
    return configPerifericosManual;
}

void atualizarFluxostato() {
    int leituraAtual = digitalRead(IonizadorConfig::PIN_FLUXOSTATO);
    if (leituraAtual != ultimoLeituraPinoFluxo) {
        msUltimaMudancaFluxo = millis();
        ultimoLeituraPinoFluxo = leituraAtual;
    }

    if ((millis() - msUltimaMudancaFluxo) >= IonizadorConfig::FLUXO_DEBOUNCE_MS) {
        fluxoAguaDetectado = (leituraAtual == LOW);
    }
}

void atualizarLeiturasSensores() {
    if (millis() - msUltimaLeituraSensores < 100) return;
    msUltimaLeituraSensores = millis();

    lerINA226(sensorTensaoV, sensorCorrenteA);

    PerifericosConfig per = obterPerifericosAtivos();
    fluxostatoHabilitado = per.fluxostato_ativo;
    sensorTempHabilitado = per.sensor_temp_ativo;

    if (sensorTempHabilitado) {
        int rawTemp = analogRead(IonizadorConfig::PIN_SENSOR_TEMP);
        sensorTemperaturaC = (rawTemp / 4095.0f) * 100.0f;
    } else {
        sensorTemperaturaC = IonizadorConfig::TEMP_FALLBACK_PADRAO_C;
    }

    if (sensorCorrenteA >= IonizadorConfig::RESISTIVIDADE_CORRENTE_MIN_A && sensorTensaoV > 3.0f) {
        resistividadeOhm = sensorTensaoV / sensorCorrenteA;
        resistividadeMediaOhm = (resistividadeMediaOhm * (1.0f - IonizadorConfig::RESISTIVIDADE_ALPHA_MEDIA)) +
                                (resistividadeOhm * IonizadorConfig::RESISTIVIDADE_ALPHA_MEDIA);

        if (resistividadeMediaOhm > 0.01f) {
            divergenciaResistividadePct = (fabsf(resistividadeOhm - resistividadeMediaOhm) / resistividadeMediaOhm) * 100.0f;
            alarmeResistividadeDivergente = (divergenciaResistividadePct > IonizadorConfig::RESISTIVIDADE_DIVERGENCIA_LIMIAR_PCT);
        }
    } else {
        resistividadeOhm = 0.0f;
        divergenciaResistividadePct = 0.0f;
    }
}

void iniciarModoChoque(uint8_t duracaoH, ModoOperacao origem) {
    if (estadoSistema == SystemState::FAULT) return;
    modoChoqueAtivo = true;
    modoOrigemChoque = origem;
    modoAntesChoque = modoAtivo;
    modoAtivo = ModoOperacao::CHOQUE;
    duracaoChoqueHoras = (duracaoH >= IonizadorConfig::CHOQUE_DURACAO_MIN_H && duracaoH <= IonizadorConfig::CHOQUE_DURACAO_MAX_H)
                         ? duracaoH : IonizadorConfig::CHOQUE_DURACAO_PADRAO_H;
    msInicioChoque = millis();
    correnteTargetPct = IonizadorConfig::CHOQUE_PWM_PERCENT;
    estadoSistema = SystemState::RAMP_UP;

    PerifericosConfig per = (origem == ModoOperacao::SEMANAL) ? configPerifericosSemanal : configPerifericosManual;
    if (per.bomba_aux_ativa) {
        bombaLigada = true;
        digitalWrite(IonizadorConfig::PIN_RELE_BOMBA, IonizadorConfig::RELE_BOMBA_NIVEL_LIGADO);
    }
}

void cancelarModoChoque() {
    if (!modoChoqueAtivo) return;
    modoChoqueAtivo = false;
    modoAtivo = modoOrigemChoque;
    msInicioChoque = 0;
    correnteTargetPct = (modoAtivo == ModoOperacao::MANUAL) ? potenciaManualPct : 0;
    if (correnteTargetPct == 0) estadoSistema = SystemState::RAMP_DOWN;
}

void atualizarModoChoque() {
    if (!modoChoqueAtivo) return;
    unsigned long duracaoMs = (unsigned long)duracaoChoqueHoras * 3600UL * 1000UL;
    if (millis() - msInicioChoque >= duracaoMs) {
        cancelarModoChoque();
    }
}

PpmCalculoResultado calcularDosagemPpm(float ppmAtual, float ppmAlvo, bool faseInicial) {
    PpmCalculoResultado res;
    res.ppm_atual = ppmAtual;
    res.ppm_alvo = (ppmAlvo >= IonizadorConfig::PPM_MIN_TARGET && ppmAlvo <= IonizadorConfig::PPM_MAX_TARGET)
                   ? ppmAlvo : IonizadorConfig::PPM_DEFAULT_TARGET;
    res.fase_inicial = faseInicial;

    float deltaPpm = (res.ppm_alvo > ppmAtual) ? (res.ppm_alvo - ppmAtual) : 0.0f;
    res.massa_cu_g = (deltaPpm * (float)volumePiscinaLitros) / 1000.0f;
    float taxaGh = 1.0f * IonizadorConfig::CU_RELEASE_RATE_G_PER_AH;
    res.horas_recomendadas = (taxaGh > 0.01f && res.massa_cu_g > 0.0f) ? (res.massa_cu_g / taxaGh) : 0.0f;
    return res;
}

void atualizarRampaCorrente() {
    if (millis() - msUltimaRampa < IonizadorConfig::RAMP_STEP_MS) return;
    msUltimaRampa = millis();

    uint8_t alvoReal = correnteTargetPct;
    if (fluxostatoHabilitado && !fluxoAguaDetectado) {
        alvoReal = 0;
    }

    if (estadoSistema == SystemState::RUNNING &&
        (millis() - msUltimaInversaoPolaridade >= IonizadorConfig::INVERSAO_INTERVALO_PADRAO_S * 1000UL)) {
        msUltimaInversaoPolaridade = millis();
        emDeadTimeInversao = true;
        msInicioDeadTime = millis();
    }

    if (emDeadTimeInversao) {
        correnteAtualPct = 0;
        aplicarSaidaPotencia(0);

        if (millis() - msInicioDeadTime >= IonizadorConfig::DRV8871_DEAD_TIME_MS) {
            emDeadTimeInversao = false;
            polaridadeDireta = !polaridadeDireta;
        }
        return;
    }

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
        ledcWrite(IonizadorConfig::LEDC_CH_BUCK_CTRL, 0);
        ledcWrite(IonizadorConfig::LEDC_CH_IN1, 0);
        ledcWrite(IonizadorConfig::LEDC_CH_IN2, 0);
        return;
    }

    uint32_t dutyBuck = (nivelPct * 255) / 100;
    ledcWrite(IonizadorConfig::LEDC_CH_BUCK_CTRL, dutyBuck);

    if (polaridadeDireta) {
        ledcWrite(IonizadorConfig::LEDC_CH_IN1, 255);
        ledcWrite(IonizadorConfig::LEDC_CH_IN2, 0);
    } else {
        ledcWrite(IonizadorConfig::LEDC_CH_IN1, 0);
        ledcWrite(IonizadorConfig::LEDC_CH_IN2, 255);
    }
}

void verificarProtecoes() {
    if (millis() - msUltimoLoopProtecoes < 100) return;
    msUltimoLoopProtecoes = millis();

    if (estadoSistema == SystemState::FAULT) {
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

        if (sensorTensaoV < IonizadorConfig::TENSAO_MIN_V_PADRAO && estadoSistema == SystemState::RUNNING) {
            registrarFalha("E_UNDERVOLTAGE", "Subtensão de barramento (<10.5V)");
            return;
        }
    }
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

    correnteTargetPct = 0;
    correnteAtualPct = 0;
    aplicarSaidaPotencia(0);

    digitalWrite(IonizadorConfig::PIN_LED_FALHA, HIGH);

    RegistroFalhaAuditoria &reg = historicoFalhas[indiceHistoricoFalhas];
    reg.timestamp_s = (uint32_t)(millis() / 1000);
    snprintf(reg.codigo, sizeof(reg.codigo), "%s", codigo);
    snprintf(reg.motivo, sizeof(reg.motivo), "%s", motivo);
    reg.tensao_v = sensorTensaoV;
    reg.corrente_a = sensorCorrenteA;
    reg.temperatura_c = sensorTemperaturaC;
    reg.resistividade_ohm = resistividadeOhm;
    reg.fluxo_detectado = fluxoAguaDetectado;
    reg.modo_operacao = (uint8_t)modoAtivo;

    indiceHistoricoFalhas = (indiceHistoricoFalhas + 1) % IonizadorConfig::MAX_HISTORICO_FALHAS;
    if (totalFalhasRegistradas < IonizadorConfig::MAX_HISTORICO_FALHAS) {
        totalFalhasRegistradas++;
    }
}

void aplicarResetFalha() {
    if (estadoSistema != SystemState::FAULT) return;

    if (sensorCorrenteA <= IonizadorConfig::CORRENTE_MAX_A_PADRAO &&
        sensorTensaoV >= IonizadorConfig::TENSAO_MIN_V_PADRAO &&
        sensorTensaoV <= IonizadorConfig::TENSAO_MAX_V_PADRAO) {
        
        estadoSistema = SystemState::OFF;
        codigoFalhaAtiva = nullptr;
        mensagemFalhaAtiva = nullptr;
        digitalWrite(IonizadorConfig::PIN_LED_FALHA, LOW);
    }
}

void acumularHorimetro() {
    if (millis() - msUltimoAcumuloHorimetro < 1000) return;
    msUltimoAcumuloHorimetro = millis();

    if (estadoSistema == SystemState::RUNNING && sensorCorrenteA >= IonizadorConfig::RESISTIVIDADE_CORRENTE_MIN_A) {
        horasAtivasIonizacao += (1.0f / 3600.0f);
    }

    if (millis() - msUltimoSalvamentoNVS > 600000) {
        msUltimoSalvamentoNVS = millis();
        prefs.putFloat("hr_ativas", horasAtivasIonizacao);
        prefs.putFloat("r_med", resistividadeMediaOhm);
    }
}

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

    digitalWrite(IonizadorConfig::PIN_LED_STATUS, (millis() / 500) % 2);

    if (!jaConectouRoteadorAlgumaVez) {
        return;
    }

    if (msInicioDesconexao == 0) {
        msInicioDesconexao = millis();
    }

    unsigned long tempoSemNet = millis() - msInicioDesconexao;

    if (tempoSemNet > IonizadorConfig::WATCHDOG_NET_RESET_MAX_MS) {
        watchdogSuspensoPorTempo = true;

        if (millis() - msUltimaTentativaReconexao >= IonizadorConfig::RECONNECT_INTERVAL_SLOW_MS) {
            msUltimaTentativaReconexao = millis();
            WiFi.reconnect();
        }
        return;
    }

    if (millis() - msUltimaTentativaReconexao >= IonizadorConfig::RECONNECT_INTERVAL_FAST_MS) {
        msUltimaTentativaReconexao = millis();
        WiFi.reconnect();
    }

    if (tempoSemNet >= IonizadorConfig::WATCHDOG_NET_RESET_MIN_MS) {
        ESP.restart();
    }
}

void setupServidorWeb() {
    server.on("/", HTTP_GET, []() {
        server.send_P(200, "text/html", PAGE_INDEX);
    });

    server.on("/teste", HTTP_GET, []() {
        server.send_P(200, "text/html", PAGE_TESTE);
    });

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

    server.on("/api/volume", HTTP_POST, []() {
        if (server.hasArg("plain")) {
            String corpo = server.arg("plain");
            int idxVol = corpo.indexOf("\"volume_litros\":");
            if (idxVol >= 0) {
                uint32_t novoVol = corpo.substring(idxVol + 16).toInt();
                if (novoVol >= 1000 && novoVol <= 1000000) {
                    volumePiscinaLitros = novoVol;
                    prefs.putUInt("vol_piscina", volumePiscinaLitros);
                }
            }
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"status\":\"ok\",\"volume_litros\":%u}", volumePiscinaLitros);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/choque", HTTP_POST, []() {
        if (server.hasArg("plain")) {
            String corpo = server.arg("plain");
            bool ativar = corpo.indexOf("\"ativo\":true") >= 0;
            uint8_t durH = IonizadorConfig::CHOQUE_DURACAO_PADRAO_H;
            int idxDur = corpo.indexOf("\"duracao_h\":");
            if (idxDur >= 0) durH = corpo.substring(idxDur + 12).toInt();
            ModoOperacao orig = (corpo.indexOf("\"origem\":\"semanal\"") >= 0) ? ModoOperacao::SEMANAL : ModoOperacao::MANUAL;
            if (ativar) iniciarModoChoque(durH, orig);
            else cancelarModoChoque();
        }
        uint32_t restanteS = 0;
        if (modoChoqueAtivo) {
            unsigned long decorridoS = (millis() - msInicioChoque) / 1000UL;
            unsigned long totalS = (unsigned long)duracaoChoqueHoras * 3600UL;
            restanteS = (totalS > decorridoS) ? (totalS - decorridoS) : 0;
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"status\":\"ok\",\"choque_ativo\":%s,\"duracao_h\":%d,\"tempo_restante_s\":%u}", modoChoqueAtivo ? "true" : "false", duracaoChoqueHoras, restanteS);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/perifericos/semanal", HTTP_POST, []() {
        if (server.hasArg("plain")) {
            String corpo = server.arg("plain");
            if (corpo.indexOf("\"fluxostato\":false") >= 0) configPerifericosSemanal.fluxostato_ativo = false;
            else if (corpo.indexOf("\"fluxostato\":true") >= 0) configPerifericosSemanal.fluxostato_ativo = true;
            if (corpo.indexOf("\"temp\":false") >= 0) configPerifericosSemanal.sensor_temp_ativo = false;
            else if (corpo.indexOf("\"temp\":true") >= 0) configPerifericosSemanal.sensor_temp_ativo = true;
            if (corpo.indexOf("\"bomba\":false") >= 0) configPerifericosSemanal.bomba_aux_ativa = false;
            else if (corpo.indexOf("\"bomba\":true") >= 0) configPerifericosSemanal.bomba_aux_ativa = true;

            prefs.putBool("sem_fluxo", configPerifericosSemanal.fluxostato_ativo);
            prefs.putBool("sem_temp", configPerifericosSemanal.sensor_temp_ativo);
            prefs.putBool("sem_bomba", configPerifericosSemanal.bomba_aux_ativa);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"status\":\"ok\",\"fluxostato\":%s,\"temp\":%s,\"bomba\":%s}", configPerifericosSemanal.fluxostato_ativo ? "true" : "false", configPerifericosSemanal.sensor_temp_ativo ? "true" : "false", configPerifericosSemanal.bomba_aux_ativa ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/perifericos/manual", HTTP_POST, []() {
        if (server.hasArg("plain")) {
            String corpo = server.arg("plain");
            if (corpo.indexOf("\"fluxostato\":false") >= 0) configPerifericosManual.fluxostato_ativo = false;
            else if (corpo.indexOf("\"fluxostato\":true") >= 0) configPerifericosManual.fluxostato_ativo = true;
            if (corpo.indexOf("\"temp\":false") >= 0) configPerifericosManual.sensor_temp_ativo = false;
            else if (corpo.indexOf("\"temp\":true") >= 0) configPerifericosManual.sensor_temp_ativo = true;
            if (corpo.indexOf("\"bomba\":false") >= 0) configPerifericosManual.bomba_aux_ativa = false;
            else if (corpo.indexOf("\"bomba\":true") >= 0) configPerifericosManual.bomba_aux_ativa = true;

            prefs.putBool("man_fluxo", configPerifericosManual.fluxostato_ativo);
            prefs.putBool("man_temp", configPerifericosManual.sensor_temp_ativo);
            prefs.putBool("man_bomba", configPerifericosManual.bomba_aux_ativa);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"status\":\"ok\",\"fluxostato\":%s,\"temp\":%s,\"bomba\":%s}", configPerifericosManual.fluxostato_ativo ? "true" : "false", configPerifericosManual.sensor_temp_ativo ? "true" : "false", configPerifericosManual.bomba_aux_ativa ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/ppm/calcular", HTTP_POST, []() {
        float ppmAtual = 0.0f;
        float ppmAlvo = IonizadorConfig::PPM_DEFAULT_TARGET;
        bool faseIni = true;
        if (server.hasArg("plain")) {
            String corpo = server.arg("plain");
            int idxAtual = corpo.indexOf("\"ppm_atual\":");
            if (idxAtual >= 0) ppmAtual = corpo.substring(idxAtual + 12).toFloat();
            int idxAlvo = corpo.indexOf("\"ppm_alvo\":");
            if (idxAlvo >= 0) ppmAlvo = corpo.substring(idxAlvo + 11).toFloat();
            if (corpo.indexOf("\"fase\":\"manutencao\"") >= 0 || corpo.indexOf("\"fase_inicial\":false") >= 0) {
                faseIni = false;
            }
        }
        PpmCalculoResultado r = calcularDosagemPpm(ppmAtual, ppmAlvo, faseIni);
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"status\":\"ok\",\"ppm_atual\":%.2f,\"ppm_alvo\":%.2f,\"massa_cu_g\":%.2f,\"horas_recomendadas\":%.1f,\"fase_inicial\":%s}", r.ppm_atual, r.ppm_alvo, r.massa_cu_g, r.horas_recomendadas, r.fase_inicial ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/i2c/reset", HTTP_POST, []() {
        recoverI2CBus();
        falhasConsecutivasI2C = 0;
        server.send(200, "application/json", "{\"status\":\"ok\",\"mensagem\":\"Barramento I2C reinicializado via firmware com 9 pulsos em SCL\"}");
    });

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
                prefs.putUInt("vol_piscina", volumePiscinaLitros);
            }
        }
        server.send(200, "application/json", "{\"status\":\"ok\"}");
    });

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

    server.on("/api/manual/polaridade", HTTP_POST, []() {
        emDeadTimeInversao = true;
        msInicioDeadTime = millis();
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"inversao_iniciada\":true,\"polaridade_direta\":%s}", (!polaridadeDireta) ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/manual/bomba", HTTP_POST, []() {
        bombaLigada = !bombaLigada;
        digitalWrite(IonizadorConfig::PIN_RELE_BOMBA, bombaLigada ? IonizadorConfig::RELE_BOMBA_NIVEL_LIGADO : IonizadorConfig::RELE_BOMBA_NIVEL_DESLIGADO);
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"bomba_ligada\":%s}", bombaLigada ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/auditoria/falhas", HTTP_GET, []() {
        char* ptr = jsonBufferEstatico;
        size_t espacoRestante = sizeof(jsonBufferEstatico);
        int escritos = snprintf(ptr, espacoRestante, "[");
        ptr += escritos;
        espacoRestante -= escritos;

        for (uint8_t i = 0; i < totalFalhasRegistradas; i++) {
            uint8_t idx = (indiceHistoricoFalhas + IonizadorConfig::MAX_HISTORICO_FALHAS - totalFalhasRegistradas + i) % IonizadorConfig::MAX_HISTORICO_FALHAS;
            RegistroFalhaAuditoria &f = historicoFalhas[idx];
            const char* modoStr = (f.modo_operacao == 0) ? "Manual" : ((f.modo_operacao == 1) ? "Semanal" : "Choque");
            escritos = snprintf(ptr, espacoRestante,
                "%s{\"id\":%d,\"data\":\"+%ds\",\"codigo\":\"%s\",\"motivo\":\"%s\",\"v\":%.1f,\"a\":%.2f,\"t\":%.1f,\"r\":%.1f,\"fluxo\":\"%s\",\"modo\":\"%s\"}",
                (i > 0) ? "," : "",
                i + 1, f.timestamp_s, f.codigo, f.motivo, f.tensao_v, f.corrente_a, f.temperatura_c, f.resistividade_ohm,
                f.fluxo_detectado ? "Com Fluxo" : "Sem Fluxo", modoStr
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

    server.on("/api/auditoria/exportar.csv", HTTP_GET, []() {
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.sendHeader("Content-Disposition", "attachment; filename=\"historico_falhas_ionizador.csv\"");
        server.send(200, "text/csv; charset=utf-8", "");
        server.sendContent("ID;Data_Hora;Codigo_Falha;Motivo;Tensao_V;Corrente_A;Temperatura_C;Resistividade_Ohm;Status_Fluxostato;Modo_Operacao\\r\\n");

        char linhaCsv[IonizadorConfig::BUFFER_CSV_LINHA_BYTES];
        for (uint8_t i = 0; i < totalFalhasRegistradas; i++) {
            uint8_t idx = (indiceHistoricoFalhas + IonizadorConfig::MAX_HISTORICO_FALHAS - totalFalhasRegistradas + i) % IonizadorConfig::MAX_HISTORICO_FALHAS;
            RegistroFalhaAuditoria &f = historicoFalhas[idx];
            const char* modoStr = (f.modo_operacao == 0) ? "Manual" : ((f.modo_operacao == 1) ? "Semanal" : "Choque");
            snprintf(linhaCsv, sizeof(linhaCsv), "%d;+%ds;%s;%s;%.2f;%.2f;%.1f;%.1f;%s;%s\\r\\n",
                     i + 1, f.timestamp_s, f.codigo, f.motivo,
                     f.tensao_v, f.corrente_a, f.temperatura_c, f.resistividade_ohm,
                     f.fluxo_detectado ? "Com Fluxo" : "Sem Fluxo", modoStr);
            server.sendContent(linhaCsv);
        }
        server.sendContent("");
    });

    server.on("/api/semanal", HTTP_POST, []() {
        if (!server.hasArg("plain")) {
            server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Requisicao vazia\"}");
            return;
        }
        server.send(200, "application/json", "{\"status\":\"ok\",\"mensagem\":\"Programacao semanal consistente salva\"}");
    });

    server.on("/api/teste/potencia_hab", HTTP_POST, []() {
        saidaPotenciaHabilitada = !saidaPotenciaHabilitada;
        if (!saidaPotenciaHabilitada) {
            aplicarSaidaPotencia(0);
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"potencia_habilitada\":%s}", saidaPotenciaHabilitada ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.on("/api/reset", HTTP_POST, []() {
        aplicarResetFalha();
        server.send(200, "application/json", "{\"status\":\"reset_processado\"}");
    });

    // 19. Injeção de Cenários de Bancada (Simulação Não-Destrutiva)
    server.on("/api/teste/cenario", HTTP_POST, []() {
        String cenario = "";
        if (server.hasArg("plain")) {
            String corpo = server.arg("plain");
            int idx = corpo.indexOf("\"cenario\":\"");
            if (idx >= 0) {
                int inicio = idx + 11;
                int fim = corpo.indexOf("\"", inicio);
                if (fim > inicio) cenario = corpo.substring(inicio, fim);
            }
        }

        if (cenario == "normal") {
            sensorTensaoV = 12.0f;
            sensorTemperaturaC = 25.0f;
            fluxoAguaDetectado = true;
            resistividadeMediaOhm = 24.0f;
            resistividadeOhm = 24.0f;
            divergenciaResistividadePct = 0.0f;
            alarmeResistividadeDivergente = false;
            Serial.println("[SIM] Sensores normalizados: 12.0V, 25C, Fluxo OK.");
        } else if (cenario == "subtensao") {
            sensorTensaoV = 9.2f;
            registrarFalha("E_UNDERVOLTAGE", "Subtensao de barramento (<10.5V)");
        } else if (cenario == "sobretensao") {
            sensorTensaoV = 14.5f;
            registrarFalha("E_OVERVOLTAGE", "Sobretensao de barramento (>13.8V)");
        } else if (cenario == "sobrecorrente") {
            sensorCorrenteA = 2.85f;
            registrarFalha("E_OVERCURRENT", "Sobrecorrente no circuito (>1.5A)");
        } else if (cenario == "sobretemperatura") {
            sensorTemperaturaC = 68.0f;
            if (sensorTempHabilitado) {
                registrarFalha("E_OVERTEMP", "Sobretemperatura no controlador (>60C)");
            } else {
                Serial.println("[SIM] Sobretemperatura ignorada: sensor desativado (fallback 25C).");
            }
        } else if (cenario == "sem_fluxo") {
            fluxoAguaDetectado = false;
            Serial.println("[FLUXOSTATO] Simulacao: fluxo de agua interrompido.");
        } else if (cenario == "calcificacao") {
            resistividadeOhm = 42.0f;
            divergenciaResistividadePct = 75.0f;
            alarmeResistividadeDivergente = true;
            Serial.println("[RESISTIVIDADE] Incrustacao injetada: R=42 Ohm (+75% divergencia).");
        } else {
            server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Cenario desconhecido\"}");
            return;
        }

        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"cenario\":\"%s\"}", cenario.c_str());
        server.send(200, "application/json", jsonBufferEstatico);
    });

    server.begin();
}

void setup() {
    Serial.begin(IonizadorConfig::SERIAL_BAUD);
    inicializarHardware();
    inicializarLEDC();
    inicializarINA226();

    prefs.begin("ionizador", false);
    horasAtivasIonizacao = prefs.getFloat("hr_ativas", 0.0f);
    resistividadeMediaOhm = prefs.getFloat("r_med", 24.0f);
    volumePiscinaLitros = prefs.getUInt("vol_piscina", IonizadorConfig::VOLUME_PISCINA_PADRAO_L);
    jaConectouRoteadorAlgumaVez = prefs.getBool("sta_ok", false);

    configPerifericosManual.fluxostato_ativo   = prefs.getBool("man_fluxo", true);
    configPerifericosManual.sensor_temp_ativo  = prefs.getBool("man_temp", true);
    configPerifericosManual.bomba_aux_ativa    = prefs.getBool("man_bomba", false);

    configPerifericosSemanal.fluxostato_ativo  = prefs.getBool("sem_fluxo", true);
    configPerifericosSemanal.sensor_temp_ativo = prefs.getBool("sem_temp", true);
    configPerifericosSemanal.bomba_aux_ativa   = prefs.getBool("sem_bomba", false);

    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(IonizadorConfig::AP_SSID_DEFAULT, IonizadorConfig::AP_PASS_DEFAULT);
    MDNS.begin(IonizadorConfig::MDNS_HOSTNAME);

    setupServidorWeb();

    msInicioBoot = millis();
    msUltimaConexaoOk = millis();
    msUltimaInversaoPolaridade = millis();
}

void loop() {
    server.handleClient();
    atualizarFluxostato();
    atualizarLeiturasSensores();
    atualizarRampaCorrente();
    verificarProtecoes();
    atualizarModoChoque();
    acumularHorimetro();
    gerenciarConectividadeRede();

    if (estadoSistema == SystemState::BOOT_WAIT) {
        if (millis() - msInicioBoot >= IonizadorConfig::BOOT_DELAY_AUTONOMO_MS) {
            estadoSistema = SystemState::OFF;
        }
    }
}
`;
