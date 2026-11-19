#include "hw_potencia.h"
#include "estado.h"
#include "protecoes.h"

#if FIRMWARE_ENGENHARIA
namespace {
bool dacAtivo = false;
bool dacVarredura = false;
uint8_t dacCodigoAtual = 0;
uint8_t dacVarreduraInicio = 0;
uint8_t dacVarreduraFim = 0;
uint8_t dacVarreduraPasso = 1;
uint16_t dacVarreduraIntervaloMs = 500;
uint32_t dacUltimoPassoMs = 0;
uint32_t dacUltimaAcaoMs = 0;
constexpr uint32_t DAC_TESTE_TIMEOUT_MS = 300000UL;

void restaurarCanalBuckLEDC() {
    dacWrite(IonizadorConfig::PIN_BUCK_CORRENTE_CTRL, 0);
    dacAtivo = false;
    dacVarredura = false;
    if (ledcPotenciaOk) {
        if (!ledcAttachChannel(IonizadorConfig::PIN_BUCK_CORRENTE_CTRL,
                               IonizadorConfig::PWM_BUCK_FREQ_HZ,
                               IonizadorConfig::PWM_RESOLUTION,
                               IonizadorConfig::LEDC_CH_BUCK_CTRL)) {
            ledcPotenciaOk = false;
            registrarFalha("E_LEDC_INIT", "Falha ao restaurar LEDC do buck apos teste DAC");
            return;
        }
        ledcWriteChannel(IonizadorConfig::LEDC_CH_BUCK_CTRL, 0);
    } else {
        pinMode(IonizadorConfig::PIN_BUCK_CORRENTE_CTRL, OUTPUT);
        digitalWrite(IonizadorConfig::PIN_BUCK_CORRENTE_CTRL, LOW);
    }
    dacCodigoAtual = 0;
}
}
#endif

// ============================================================================
// Estágio de potência — movido de src/main.cpp na Fase A2 (mecânica).
// ============================================================================

void inicializarLEDC() {
    // 0. Estado seguro definido pelo FIRMWARE antes do attach (mesma convencao do
    // rele: nivel DESLIGADO antes de OUTPUT) - complementa os pull-downs externos
    // de 10 kOhm, que sao a protecao primaria durante boot/reset do SoC.
    // GPIO 18/19: ponte H em coast; GPIO 25: buck em 0%; GPIO 27: reservado.
    pinMode(IonizadorConfig::PIN_DRV8871_IN1, OUTPUT);
    digitalWrite(IonizadorConfig::PIN_DRV8871_IN1, LOW);
    pinMode(IonizadorConfig::PIN_DRV8871_IN2, OUTPUT);
    digitalWrite(IonizadorConfig::PIN_DRV8871_IN2, LOW);
    pinMode(IonizadorConfig::PIN_BUCK_CORRENTE_CTRL, OUTPUT);
    digitalWrite(IonizadorConfig::PIN_BUCK_CORRENTE_CTRL, LOW);
#if FIRMWARE_ENGENHARIA
    // Estado conhecido do DAC1 no boot. O pino continua sob controle do LEDC
    // normal; o DAC só assume GPIO25 durante o modo de calibração explícito.
    dacWrite(IonizadorConfig::PIN_BUCK_CORRENTE_CTRL, 0);
#endif
    pinMode(IonizadorConfig::PIN_BUCK_FUTURO_CTRL, OUTPUT);
    digitalWrite(IonizadorConfig::PIN_BUCK_FUTURO_CTRL, LOW);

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

void ligarXL4015() {
    // Defesa adicional: nunca energizar o conversor com potência bloqueada,
    // sensor inválido, driver não inicializado ou fora de uma fase operacional.
    bool faseOperacional = estadoSistema == SystemState::PROBING_OVERCURRENT ||
                           estadoSistema == SystemState::WAIT_VOLTAGE_STABILIZATION ||
                           estadoSistema == SystemState::RAMP_UP ||
                           estadoSistema == SystemState::RUNNING ||
                           estadoSistema == SystemState::RAMP_DOWN;
    if (!saidaPotenciaHabilitada || !leituraSensorValida || !ledcPotenciaOk ||
        estadoSistema == SystemState::FAULT || estadoSistema == SystemState::OVERTEMP_HOLD ||
        !faseOperacional) {
        desligarXL4015();
        return;
    }
    digitalWrite(IonizadorConfig::PIN_RELE_XL4015, IonizadorConfig::RELE_XL4015_NIVEL_LIGADO);
}

void desligarXL4015() {
    digitalWrite(IonizadorConfig::PIN_RELE_XL4015, IonizadorConfig::RELE_XL4015_NIVEL_DESLIGADO);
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
           !ledcPotenciaOk ||
           dacTesteAtivo();
}

void aplicarSaidaPotencia(uint8_t nivelPct) {
    // Durante a calibração, GPIO25 pertence ao DAC e o estágio de potência
    // normal não deve escrever no canal LEDC desanexado.
    if (dacTesteAtivo()) {
#if FIRMWARE_ENGENHARIA
        correnteEstimadaA = 0.0f;
#endif
        return;
    }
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
        if (!saidaPotenciaHabilitada || estadoSistema == SystemState::FAULT ||
            estadoSistema == SystemState::OVERTEMP_HOLD || !leituraSensorValida ||
            !ledcPotenciaOk || dacTesteAtivo()) {
            desligarXL4015();
        }
        return;
    }

    if (IonizadorConfig::MODO_CARACTERIZACAO_CELULA) {
        ligarXL4015(); // habilita o conversor somente com saída autorizada e leitura válida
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
    uint32_t dutyBuck = IonizadorConfig::MODO_CARACTERIZACAO_CELULA
                            ? 0
                            : (nivelPct * 255) / 100;
    ledcWriteChannel(IonizadorConfig::LEDC_CH_BUCK_CTRL, dutyBuck);
}

bool dacTesteIniciar() {
#if FIRMWARE_ENGENHARIA
    if (dacAtivo) return true;
    // BOOT_WAIT tambem e seguro para este teste: o estagio de potencia inicia
    // bloqueado e a partida normal e barrada enquanto o DAC estiver ativo.
    if ((estadoSistema != SystemState::OFF && estadoSistema != SystemState::BOOT_WAIT) || saidaPotenciaHabilitada ||
        correnteAtualPct != 0 || correnteRampaPct != 0 || bombaLigada || modoLimpezaAtivo) {
        return false;
    }
    // Bloqueia primeiro a rota normal para que o loop de controle não volte a
    // escrever no canal enquanto GPIO25 é transferido ao DAC. O sistema já foi
    // validado em OFF, com saída bloqueada e setpoints zerados.
    dacAtivo = true;
    dacVarredura = false;
    dacCodigoAtual = 0;
    dacUltimaAcaoMs = millis();
    dacUltimoPassoMs = dacUltimaAcaoMs;
    ledcWriteChannel(IonizadorConfig::LEDC_CH_BUCK_CTRL, 0);
    ledcWriteChannel(IonizadorConfig::LEDC_CH_IN1, 0);
    ledcWriteChannel(IonizadorConfig::LEDC_CH_IN2, 0);
    ledcDetach(IonizadorConfig::PIN_BUCK_CORRENTE_CTRL);
    dacWrite(IonizadorConfig::PIN_BUCK_CORRENTE_CTRL, 0);
    return true;
#else
    return false;
#endif
}

bool dacTesteDefinir(uint8_t codigo) {
#if FIRMWARE_ENGENHARIA
    if (!dacAtivo) return false;
    dacVarredura = false;
    dacCodigoAtual = codigo;
    dacUltimaAcaoMs = millis();
    dacWrite(IonizadorConfig::PIN_BUCK_CORRENTE_CTRL, codigo);
    return true;
#else
    (void)codigo;
    return false;
#endif
}

bool dacTesteIniciarVarredura(uint8_t inicio, uint8_t fim, uint8_t passo, uint16_t intervaloMs) {
#if FIRMWARE_ENGENHARIA
    if (!dacAtivo || passo == 0 || inicio == fim || intervaloMs < 100) return false;
    dacVarredura = true;
    dacVarreduraInicio = inicio;
    dacCodigoAtual = inicio;
    dacVarreduraFim = fim;
    dacVarreduraPasso = passo;
    dacVarreduraIntervaloMs = intervaloMs;
    dacUltimoPassoMs = millis();
    dacUltimaAcaoMs = dacUltimoPassoMs;
    dacWrite(IonizadorConfig::PIN_BUCK_CORRENTE_CTRL, inicio);
    return true;
#else
    (void)inicio; (void)fim; (void)passo; (void)intervaloMs;
    return false;
#endif
}

void dacTestePararVarredura() {
#if FIRMWARE_ENGENHARIA
    if (!dacAtivo) return;
    dacVarredura = false;
    dacCodigoAtual = 0;
    dacUltimaAcaoMs = millis();
    dacWrite(IonizadorConfig::PIN_BUCK_CORRENTE_CTRL, 0);
#endif
}

void dacTesteEncerrar() {
#if FIRMWARE_ENGENHARIA
    if (dacAtivo) restaurarCanalBuckLEDC();
#endif
}

void dacTesteAtualizar() {
#if FIRMWARE_ENGENHARIA
    if (!dacAtivo) return;
    const uint32_t agora = millis();
    if ((uint32_t)(agora - dacUltimaAcaoMs) >= DAC_TESTE_TIMEOUT_MS) {
        restaurarCanalBuckLEDC();
        return;
    }
    if (!dacVarredura || (uint32_t)(agora - dacUltimoPassoMs) < dacVarreduraIntervaloMs) return;
    dacUltimoPassoMs = agora;
    dacUltimaAcaoMs = agora;
    if (dacCodigoAtual == dacVarreduraFim) {
        dacVarredura = false;
        return;
    }
    const int direcao = (dacVarreduraFim > dacCodigoAtual) ? 1 : -1;
    int proximo = (int)dacCodigoAtual + direcao * (int)dacVarreduraPasso;
    if ((direcao > 0 && proximo > dacVarreduraFim) ||
        (direcao < 0 && proximo < dacVarreduraFim)) proximo = dacVarreduraFim;
    dacCodigoAtual = (uint8_t)proximo;
    dacWrite(IonizadorConfig::PIN_BUCK_CORRENTE_CTRL, dacCodigoAtual);
#endif
}

bool dacTesteAtivo() {
#if FIRMWARE_ENGENHARIA
    return dacAtivo;
#else
    return false;
#endif
}

DacTesteStatus dacTesteObterStatus() {
    DacTesteStatus s{};
#if FIRMWARE_ENGENHARIA
    s.ativo = dacAtivo;
    s.varredura = dacVarredura;
    s.codigo = dacCodigoAtual;
    s.inicio = dacVarreduraInicio;
    s.fim = dacVarreduraFim;
    s.passo = dacVarreduraPasso;
    s.intervalo_ms = dacVarreduraIntervaloMs;
#endif
    return s;
}
