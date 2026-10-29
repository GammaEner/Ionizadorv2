#pragma once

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

    // Controle de Corrente Contínua (LD24AJTA / Driver Buck Dedicado)
    // Pino DIM / ADJ de controle analógico/PWM de alta frequência para o regulador Buck
    constexpr uint8_t PIN_BUCK_CORRENTE_CTRL   = 25; // GPIO 25 (DAC1 / LEDC Ch 2)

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
    constexpr uint8_t PIN_LED_STATUS           = 2;  // LED onboard Azul (Sinalização operacional contínua)
    constexpr uint8_t PIN_LED_FALHA            = 4;  // LED Vermelho dedicado (Indicação visual de falha e desarme)
    constexpr uint8_t PIN_RELE_BOMBA           = 26; // Relé / Saída Auxiliar para Contator da Motobomba

    // Parâmetros do PWM / LEDC ESP32
    constexpr uint8_t  LEDC_CH_IN1             = 0;
    constexpr uint8_t  LEDC_CH_IN2             = 1;
    constexpr uint8_t  LEDC_CH_BUCK_CTRL       = 2;  // Canal LEDC para o pino DIM do LD24AJTA
    constexpr uint32_t PWM_FREQ_HZ             = 5000;  // 5 kHz para comutação
    constexpr uint32_t PWM_BUCK_FREQ_HZ        = 20000; // 20 kHz para controle de corrente sem ruído audível
    constexpr uint8_t  PWM_RESOLUTION          = 8;     // Resolução de 8 bits (0 a 255)

    // Flag de Bloqueio Físico de Potência (Dry-Run Seguro Inicial)
    // Permite testar bancada sem emitir corrente nos eletrodos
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
    constexpr uint8_t MAX_HISTORICO_FALHAS     = 20; // 20 últimas ocorrências com snapshot dos sensores

    // Inicialização Autônoma (Plug & Play sem Internet)
    constexpr uint32_t BOOT_DELAY_AUTONOMO_MS  = 300000; // 5 minutos (300 segundos)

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

    // Tamanho dos Buffers Estáticos para Zero Fragmentação de Heap
    constexpr size_t BUFFER_JSON_ESTATICO_BYTES = 1024;
    constexpr size_t BUFFER_CSV_LINHA_BYTES     = 128;
}

// Estrutura de cada janela horária de operação com controle de corrente
struct JanelaOperacao {
    bool habilitada;
    uint8_t hora_inicio;
    uint8_t minuto_inicio;
    uint8_t hora_fim;
    uint8_t minuto_fim;
    uint8_t potencia_pwm; // 0% a 100% (referência para o LD24AJTA / Buck driver)
};

// Registro de Falha para Auditoria (20 últimas com snapshot completo)
struct RegistroFalhaAuditoria {
    uint32_t timestamp_s;
    char codigo[20];
    char motivo[48];
    float tensao_v;
    float corrente_a;
    float temperatura_c;
    float resistividade_ohm;
};

// Estrutura de calibração de falhas na NVS
struct ParametrosFalha {
    float tensao_min_v;
    float tensao_max_v;
    float corrente_max_a;
    float temp_max_c;
    float temp_reset_c;
    uint32_t dead_time_ms;
};
