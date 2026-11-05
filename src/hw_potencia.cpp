#include "hw_potencia.h"
#include "estado.h"
#include "protecoes.h"

// ============================================================================
// Estágio de potência — movido de src/main.cpp na Fase A2 (mecânica).
// ============================================================================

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

// Invariante de segurança em um único lugar: toda condição que impeça fisicamente
// a aplicação de potência está aqui. O estágio de potência a reavalia por conta
// própria (defesa em profundidade), de modo que um chamador com bug NUNCA consiga
// aplicar corrente com sensor inválido, em FAULT ou durante o dead-time.
bool saidaPotenciaBloqueada() {
    return !saidaPotenciaHabilitada ||
           estadoSistema == SystemState::FAULT ||
           estadoSistema == SystemState::OVERTEMP_HOLD ||
           !leituraSensorValida ||
           emDeadTimeInversao ||
           !ledcPotenciaOk;
}

void aplicarSaidaPotencia(uint8_t nivelPct) {
#if FIRMWARE_ENGENHARIA
    // Corrente estimada pelo modelo da célula (I = duty% × V/R_media) para o
    // card de Engenharia. Zero sempre que a saída estiver fisicamente bloqueada.
    if (nivelPct == 0 || saidaPotenciaBloqueada()) {
        correnteEstimadaA = 0.0f;
    } else if (resistividadeMediaOhm > 0.5f && sensorTensaoV > 1.0f) {
        correnteEstimadaA = ((float)nivelPct / 100.0f) * (sensorTensaoV / resistividadeMediaOhm);
    } else {
        correnteEstimadaA = 0.0f;
    }
#endif

    // Nível zero ou qualquer condição de bloqueio (ver saidaPotenciaBloqueada).
    if (nivelPct == 0 || saidaPotenciaBloqueada()) {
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
