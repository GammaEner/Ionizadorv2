#include "comandos.h"
#include "estado.h"
#include "fsm.h"
#include "limpeza.h"
#include "protecoes.h"
#include "agenda.h"
#include "modos.h"
#include "sensores.h"
#include "hw_potencia.h"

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

// Aplica um comando. Cada case reproduz EXATAMENTE a mutação que o handler
// fazia antes (Fase A/B), incluindo a ordem dos efeitos.
void aplicar(Cmd tipo, uint8_t a, uint8_t b) {
    switch (tipo) {
        case Cmd::AJUSTE_MANUAL: {
            // Guarda a preferência manual do usuário (fonte de verdade)
            potenciaManualPct = a;
            // Comando manual assume o controle: a agenda deixa de comandar a
            // run atual e marca a janela aberta como "consumida" (retomada só
            // na próxima janela).
            modoAtivo = ModoOperacao::MANUAL;
            agendaRodando = false;
            correnteTargetPct = a;
            if (a > 0) {
                modoManualAtivo = true;
                registrarJanelaConsumidaAgora();
                solicitarInicioIonizacao(obterPerifericosAtivos().bomba_aux_ativa);
            } else {
                modoManualAtivo = false;
                registrarHistereseManual();
                estadoSistema = SystemState::RAMP_DOWN;
            }
            break;
        }

        case Cmd::MODO_USUARIO:
            modoUsuario = (ModoUsuario)a;
            aplicarModoUsuario(false);
            break;

        case Cmd::ALVO_CORRENTE:
            correnteTargetPct = a;
            break;

        case Cmd::ALVO_ACOMPANHA:
            modoAcompanhaCorrentePct = (uint8_t)constrain((long)a, 0L, 100L);
            // Se o modo ativo é Acompanha a Bomba, aplica o novo alvo em regime
            if (modoUsuario == ModoUsuario::ACOMPANHA_BOMBA &&
                (estadoSistema == SystemState::RUNNING || estadoSistema == SystemState::RAMP_UP)) {
                correnteTargetPct = modoAcompanhaCorrentePct;
            }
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
            if (a) ligarBombaAux();
            else desligarBombaAux();
            break;

        case Cmd::RESET_FALHA:
            aplicarResetFalha();
            break;

        case Cmd::PERIFERICO_TEMP:
            configPerifericos.sensor_temp_ativo = (a != 0);
            break;

        case Cmd::PERIFERICO_BOMBA:
            configPerifericos.bomba_aux_ativa = (a != 0);
            break;

        case Cmd::POTENCIA_HABILITAR:
            if (a) {
                saidaPotenciaHabilitada = true;
                registrarEventoAuditoria("POTENCIA_HAB", "Potencia fisica LIBERADA via rota de engenharia");
            } else {
                saidaPotenciaHabilitada = false;
                aplicarSaidaPotencia(0);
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
            if (estadoSistema == SystemState::OFF) {
                iniciarJanelaAgenda((int)a, (int)b);
            }
            break;

        case Cmd::AGENDA_ENCERROU:
            correnteTargetPct = 0;
            if (estadoSistema != SystemState::FAULT) estadoSistema = SystemState::RAMP_DOWN;
            Serial.println("[AGENDA] Janela encerrada. Desligando ionizacao.");
            break;

        default:
            break;
    }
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

void comandosExecutar(Cmd tipo, uint8_t a, uint8_t b) {
    // Fase 1 (1 task): aplicar imediatamente mantém o efeito síncrono que os
    // handlers já esperavam (vários respondem lendo o estado logo depois).
    // Fase 2 (2 tasks): esta linha deixa de drenar; a task de controle drena.
    comandosEnfileirar(tipo, a, b);
    comandosProcessar();
}

uint16_t comandosDescartados() {
    return filaDescartes;
}
