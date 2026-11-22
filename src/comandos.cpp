#include "comandos.h"
#include "estado.h"
#include "fsm.h"
#include "limpeza.h"
#include "protecoes.h"
#include "agenda.h"
#include "modos.h"
#include "sensores.h"
#include "hw_potencia.h"
#include "persistencia.h"
#include "pid.h"

// ============================================================================
// Fila de comandos (buffer fixo, sem alocação dinâmica).
// Fase 1: comandosExecutar() enfileira e drena na hora, então a profundidade
// efetiva é 1 e nada é perdido. A fila já existe para que o Nível 1 (2 tasks)
// só precise trocar quem drena.
// ============================================================================
namespace {
constexpr uint8_t FILA_TAM = 8;
Cmd filaTipo[FILA_TAM];
uint8_t filaA[FILA_TAM];
uint8_t filaB[FILA_TAM];
uint8_t filaIni = 0;
uint8_t filaFim = 0;
uint16_t filaDescartes = 0;
uint32_t aplicados = 0;              // comandos efetivamente aplicados
TaskHandle_t taskControle = nullptr; // quem drena a fila (evita auto-espera)
constexpr uint32_t COMANDO_TIMEOUT_MS = 100;

// Aplica um comando. Cada case reproduz EXATAMENTE a mutação que o handler
// fazia antes (Fase A/B), incluindo a ordem dos efeitos.
void aplicar(Cmd tipo, uint8_t a, uint8_t b) {
    switch (tipo) {
        case Cmd::AJUSTE_MANUAL: {
            // Autoridade revalidada no ponto de aplicação: com falha ativa ou limpeza
            // em curso o manual não assume (o handler já devolve 409 com a mensagem).
            if (estadoSistema == SystemState::FAULT || modoLimpezaAtivo) break;
            // Guarda a preferência manual do usuário (fonte de verdade)
            potenciaManualPct = a;
            // Comando manual assume o controle: a agenda deixa de comandar a
            // run atual e marca a janela aberta como "consumida" (retomada só
            // na próxima janela).
            modoAtivo = ModoOperacao::MANUAL;
            agendaRodando = false;
            correnteTargetPct = a;
            if (a > 0) {
                modoManualFuncaoAtiva = true;
                registrarJanelaConsumidaAgora();
                solicitarInicioIonizacao(obterPerifericosAtivos().bomba_aux_ativa);
            } else {
                modoManualFuncaoAtiva = false;
                registrarHistereseManual();
                estadoSistema = SystemState::RAMP_DOWN;
            }
            break;
        }

        case Cmd::MODO_USUARIO: {
        if (a != (uint8_t)ModoUsuario::ACOMPANHA_BOMBA && a != (uint8_t)ModoUsuario::AGENDADO) break;
            solicitarTrocaModoUsuario((ModoUsuario)a);
            break;
        }

        case Cmd::ALVO_CORRENTE:
            correnteTargetPct = a;
            if (estadoSistema == SystemState::RUNNING || estadoSistema == SystemState::RAMP_UP ||
                estadoSistema == SystemState::RAMP_DOWN) {
                estadoSistema = (a > 0) ? SystemState::RAMP_UP : SystemState::RAMP_DOWN;
            }
            break;

        case Cmd::ALVO_ACOMPANHA:
            modoAcompanhaCorrentePct = (uint8_t)constrain((long)a, 0L, 100L);
            // Se o modo ativo é Acompanha a Bomba, aplica o novo alvo em regime
            if (modoUsuario == ModoUsuario::ACOMPANHA_BOMBA &&
                (estadoSistema == SystemState::RUNNING || estadoSistema == SystemState::RAMP_UP ||
                 estadoSistema == SystemState::RAMP_DOWN)) {
                correnteTargetPct = modoAcompanhaCorrentePct;
                estadoSistema = (correnteTargetPct > 0) ? SystemState::RAMP_UP : SystemState::RAMP_DOWN;
            }
            break;

        case Cmd::PID_RESET:
            pidResetar();
            break;

        case Cmd::INVERTER_POLARIDADE:
            // Fluxo idêntico ao da rota: apenas arma o dead-time; o flip real
            // acontece na FSM quando o dead-time vence (com duty zero).
            emDeadTimeInversao = true;
            msInicioDeadTime = millis();
            break;

        case Cmd::BOMBA_TOGGLE:
            if (bombaLigada) desligarBombaAux();
            else ligarBombaAux();
            break;

        case Cmd::BOMBA:
            // Acionamento direto de bomba independente do ionizador.
            // Recusa apenas em FAULT (segurança) — permite ligar/desligar mesmo
            // com ionização em curso (coexistência bomba + ionizador).
            if (estadoSistema == SystemState::FAULT) break;
            if (a) ligarBombaAux();
            else desligarBombaAux();
            break;

        case Cmd::RESET_FALHA:
            aplicarResetFalha();
            break;

        case Cmd::PERIFERICO_TEMP:
            // Não é seguro operar sem proteção térmica já com potência aplicada.
            if (!a && (estadoSistema == SystemState::RUNNING || estadoSistema == SystemState::RAMP_UP)) {
                Serial.println("[SEGURANCA] Recusado desativar sensor de temperatura com potencia ativa.");
                break;
            }
            configPerifericos.sensor_temp_ativo = (a != 0);
            break;

        case Cmd::PERIFERICO_BOMBA:
            configPerifericos.bomba_aux_ativa = (a != 0);
            break;

        case Cmd::POTENCIA_HABILITAR:
            if (a) {
                // GPIO25 pertence ao teste DAC de Engenharia até o modo ser
                // encerrado; não reabilite a saída normal durante o ensaio.
                if (dacTesteAtivo()) break;
                // O latch FAULT só sai por reset com confirmação de segurança.
                if (estadoSistema == SystemState::FAULT) break;
                saidaPotenciaHabilitada = true;
                registrarEventoAuditoria("POTENCIA_HAB", "Potencia fisica LIBERADA via rota de engenharia");
            } else {
                saidaPotenciaHabilitada = false;
                aplicarSaidaPotencia(0);
                desligarXL4015();
                registrarEventoAuditoria("POTENCIA_HAB", "Potencia fisica BLOQUEADA via rota de engenharia");
            }
            break;

        case Cmd::LIMPEZA_INICIAR:
            if (b > 0) limpezaDuracaoMin = b;
            iniciarLimpeza((ModoOperacao)a);
            break;

        case Cmd::LIMPEZA_CANCELAR:
            cancelarLimpeza(true);
            break;

        case Cmd::STROBE_LEDS:
#if FIRMWARE_ENGENHARIA
            if (a) {
                engStrobeAtivo = true;
                engStrobeFase = true;
                msUltimoStrobe = millis();
            } else {
                engStrobeAtivo = false;
                // Restaura estado base; os gerenciadores do loop corrigem em seguida
                digitalWrite(IonizadorConfig::PIN_LED_STATUS, LOW);
                digitalWrite(IonizadorConfig::PIN_LED_FALHA, (estadoSistema == SystemState::FAULT) ? HIGH : LOW);
            }
#endif
            break;

        case Cmd::AGENDA_INICIAR:
            // O agendador roda na task de rede (Nível 1) e por isso não inicia a
            // ionização diretamente: pede, e a pré-condição é revalidada aqui — a
            // autoridade sobre a partida é da task de controle.
            if (estadoSistema == SystemState::OFF && !modoTransicaoPendente &&
                modoUsuario == ModoUsuario::AGENDADO) {
                iniciarJanelaAgenda((int)a, (int)b);
            }
            break;

        case Cmd::AGENDA_ENCERROU:
            correnteTargetPct = 0;
            if (estadoSistema != SystemState::FAULT) estadoSistema = SystemState::RAMP_DOWN;
            Serial.println("[AGENDA] Janela encerrada. Desligando ionizacao.");
            break;

        case Cmd::CORTE_SEGURO:
            // Corte imediato (reset de fábrica): executa no CONTROLE para que nada
            // reative a saída no intervalo até o restart.
            correnteTargetPct = 0;
            correnteRampaPct = 0;
            correnteAtualPct = 0;
            aplicarSaidaPotencia(0);
            desligarXL4015();
            desligarBombaAux();
#if FIRMWARE_ENGENHARIA
            engStrobeAtivo = false;
#endif
            break;

        case Cmd::OTA_MODO_SEGURO:
            // Suspende o controle antes de iniciar gravações que podem bloquear a flash.
            manutencaoOtaAtiva = true;
            correnteTargetPct = 0;
            correnteRampaPct = 0;
            correnteAtualPct = 0;
            saidaPotenciaHabilitada = false;
            estadoSistema = SystemState::OFF;
            aplicarSaidaPotencia(0);
            desligarXL4015();
            desligarBombaAux();
#if FIRMWARE_ENGENHARIA
            dacTesteEncerrar();
            engStrobeAtivo = false;
#endif
            break;

        case Cmd::RESET_RESISTENCIA:
            // Botão "Reiniciar referência dos eletrodos": zera a linha de tendência
            // e obriga nova calibração automática (tempo mínimo configurado).
            resistividadeCalibrado = false;
            msIonizacaoParaCalibracao = 0;
            resistividadeMediaDiretaOhm = 24.0f;
            resistividadeMediaReversaOhm = 24.0f;
            divergenciaResistividadePct = 0.0f;
            alarmeResistividadeDivergente = false;
            deltaPolaridadePct = 0.0f;
            alarmePolaridadeDivergente = false;
            Serial.println("[RESISTENCIA] Referência dos eletrodos reiniciada. Aguardando nova calibração.");
            nvsMarcarSujo();
            break;

        default:
            break;
    }
    aplicados++; // sinaliza a quem espera que o comando foi aplicado
}
}  // namespace

bool comandosEnfileirar(Cmd tipo, uint8_t a, uint8_t b) {
    const uint8_t proximo = (uint8_t)((filaFim + 1) % FILA_TAM);
    if (proximo == filaIni) {
        filaDescartes++;
        Serial.println("[CMD] Fila cheia: comando descartado.");
        return false;
    }
    filaTipo[filaFim] = tipo;
    filaA[filaFim] = a;
    filaB[filaFim] = b;
    filaFim = proximo;
    return true;
}

bool comandosProcessar() {
    bool aplicou = false;
    while (filaIni != filaFim) {
        const Cmd tipo = filaTipo[filaIni];
        const uint8_t a = filaA[filaIni];
        const uint8_t b = filaB[filaIni];
        filaIni = (uint8_t)((filaIni + 1) % FILA_TAM);
        aplicar(tipo, a, b);
        aplicou = true;
    }
    return aplicou;
}

void comandosRegistrarTaskControle() {
    taskControle = xTaskGetCurrentTaskHandle();
}

bool comandosExecutarEAguardar(Cmd tipo, uint8_t a, uint8_t b, uint32_t timeoutMs) {
    const uint32_t base = aplicados;
    if (!comandosEnfileirar(tipo, a, b)) return false;

    // Se quem chamou JÁ é a task de controle, aplicar na hora é obrigatório:
    // esperar por si mesma travaria.
    if (taskControle == xTaskGetCurrentTaskHandle()) {
        comandosProcessar();
        return aplicados != base;
    }

    const uint32_t limite = millis() + timeoutMs;
    while (aplicados == base) {
        if ((int32_t)(millis() - limite) >= 0) return false; // timeout: controle ocupado
        delay(1);
    }
    return true;
}

void comandosExecutar(Cmd tipo, uint8_t a, uint8_t b) {
    // Nível 1: quem muta o estado do controle é a task de CONTROLE. A task de rede
    // apenas pede e espera (bounded) — o que preserva o efeito síncrono que os
    // handlers já esperavam (vários respondem lendo o estado logo depois).
    comandosExecutarEAguardar(tipo, a, b, COMANDO_TIMEOUT_MS);
}

uint16_t comandosDescartados() {
    return filaDescartes;
}
