#include "modos.h"
#include "agenda.h"
#include "fsm.h"
#include "hw_potencia.h"
#include "limpeza.h"
#include "pid.h"
#include "protecoes.h"

// ============================================================================
// Modos do usuário — movidos de src/main.cpp na Fase A4 (mecânica).
// ============================================================================

const char* nomeModoUsuario(ModoUsuario m) {
    switch (m) {
        case ModoUsuario::ACOMPANHA_BOMBA: return "ACOMPANHA_BOMBA";
        case ModoUsuario::AGENDADO:        return "AGENDADO";
    }
    return "AGENDADO";
}

void aplicarModoUsuario(bool noBoot) {
    if (modoUsuario != ModoUsuario::AGENDADO || estadoSistema == SystemState::FAULT) {
        agendaRodando = false;
        agendaDiaAtivo = -1;
        agendaJanelaAtiva = -1;
    }
    if (estadoSistema == SystemState::FAULT) return;

    // Regra 3.4: se limpeza ativa e trocando para Acompanha Bomba,
    // terminar limpeza primeiro antes de aplicar o novo modo.
    if (modoLimpezaAtivo && modoUsuario == ModoUsuario::ACOMPANHA_BOMBA) {
        cancelarLimpeza(true);
    } else if (modoLimpezaAtivo) {
        return; // limpeza ativa bloqueia outras trocas de modo
    }

    if (modoUsuario == ModoUsuario::ACOMPANHA_BOMBA) {
        if (noBoot && estadoSistema == SystemState::BOOT_WAIT) return;
        modoAtivo = ModoOperacao::MANUAL; // rótulo de origem (acionamento local automático)
        modoManualFuncaoAtiva = false;    // desliga Função Manual ao entrar em Acompanha Bomba
        desligarBombaAux();               // o relé auxiliar não é comandado neste modo
        agendaRodando = false;
        agendaDiaAtivo = -1;
        agendaJanelaAtiva = -1;
        correnteTargetPct = modoAcompanhaCorrentePct;
        if (!bombaExternaLigada &&
            estadoSistema != SystemState::OFF &&
            estadoSistema != SystemState::BOOT_WAIT &&
            estadoSistema != SystemState::WAIT_PUMP_POST &&
            estadoSistema != SystemState::OVERTEMP_HOLD) {
            correnteTargetPct = 0;
            estadoSistema = SystemState::RAMP_DOWN;
        }
        Serial.println("[MODO] Acompanha a Bomba: aguardando o sinal da bomba externa.");
        return;
    }

    // Agendado: se houver janela aberta agora, assume-a imediatamente.
    if (modoUsuario == ModoUsuario::AGENDADO) {
        int d, s;
        if (agendaJanelaAberta(d, s)) { iniciarJanelaAgenda(d, s); return; }
        agendaRodando = false;
        agendaDiaAtivo = -1;
        agendaJanelaAtiva = -1;
    }

    // Sem comando automático: encerra a run em curso e aguarda (Agendado ocioso).
    if (estadoSistema != SystemState::OFF && estadoSistema != SystemState::BOOT_WAIT) {
        correnteTargetPct = 0;
        modoManualFuncaoAtiva = false;
        estadoSistema = SystemState::RAMP_DOWN;
    }
    Serial.printf("[MODO] %s: aguardando %s.\n", nomeModoUsuario(modoUsuario),
                  (modoUsuario == ModoUsuario::AGENDADO) ? "janelas" : "sem comando automático");
}

// Transfere a autoridade entre bomba externa e agenda sem deixar a ionização
// ativa enquanto a origem do comando da bomba muda. O modo de destino só passa
// a ser efetivo depois da rampa de descida e, quando aplicável, da pós-purga.
bool solicitarTrocaModoUsuario(ModoUsuario novoModo) {
    if (novoModo != ModoUsuario::ACOMPANHA_BOMBA && novoModo != ModoUsuario::AGENDADO) return false;
    if (modoTransicaoPendente) return novoModo == modoTransicaoDestino;
    if (novoModo == modoUsuario) return true;

    if (estadoSistema == SystemState::FAULT) {
        modoUsuario = novoModo; // preferência pode ser escolhida durante falha; não aciona saídas
        return true;
    }
    if (modoLimpezaAtivo && novoModo == ModoUsuario::AGENDADO) return false;
    if (modoLimpezaAtivo && novoModo == ModoUsuario::ACOMPANHA_BOMBA) cancelarLimpeza(true);

    if (estadoSistema == SystemState::OFF || estadoSistema == SystemState::BOOT_WAIT) {
        modoUsuario = novoModo;
        aplicarModoUsuario(estadoSistema == SystemState::BOOT_WAIT);
        return true;
    }

    modoTransicaoPendente = true;
    modoTransicaoDestino = novoModo;
    modoTransicaoPurgaPendente = (bombaLigada || modoUsuario == ModoUsuario::ACOMPANHA_BOMBA);
    agendaRodando = false;
    agendaDiaAtivo = -1;
    agendaJanelaAtiva = -1;
    modoManualFuncaoAtiva = false;
    correnteTargetPct = 0;

    // Se já está em pós-purga ou espera térmica, deixe essa sequência concluir.
    if (estadoSistema != SystemState::WAIT_PUMP_POST &&
        estadoSistema != SystemState::OVERTEMP_HOLD) {
        estadoSistema = SystemState::RAMP_DOWN;
    }
    return true;
}

// ============================================================================
// Acompanhamento contínuo da bomba (chamado a cada passada do loop de controle).
//
// ACOMPANHA_BOMBA: a bomba é energizada por circuito EXTERNO (timer/contator);
// o opto PC817 (GPIO 33) é a fonte de verdade.
//   • Borda de subida  -> iniciar ionização SEM acionar o relé (bombaAuxAtiva=false);
//   • Borda de descida -> desce a corrente (RAMP_DOWN); a FSM conclui com o
//     timer pós-ionização (WAIT_PUMP_POST vira espera, sem tocar o relé).
//
// AGENDADO com bomba_aux_ativa: o relé (GPIO 26) comanda a bomba e o
// opto vira FEEDBACK da saída. A atuação de E_BOMBA_SEM_TENSAO está
// temporariamente inibida; a falta de confirmação continua sendo registrada
// no log, sem latchear FAULT nem cortar saídas.
// ============================================================================
void atualizarModoBomba() {
    if (estadoSistema == SystemState::FAULT) return;

    if (modoTransicaoPendente) {
        if (estadoSistema != SystemState::OFF) return;
        modoUsuario = modoTransicaoDestino;
        modoTransicaoPendente = false;
        modoTransicaoPurgaPendente = false;
        aplicarModoUsuario(false);
        // Continua abaixo para que Acompanha Bomba detecte uma entrada externa
        // que já estava ligada ao concluir a transição.
    }

    if (modoUsuario == ModoUsuario::ACOMPANHA_BOMBA) {
        static bool ultimaBombaDetectada = false;
        bool atual = bombaExternaLigada;

        if (atual && (!ultimaBombaDetectada ||
                      estadoSistema == SystemState::OFF ||
                      estadoSistema == SystemState::RAMP_DOWN ||
                      estadoSistema == SystemState::WAIT_PUMP_POST)) {
            Serial.println("[MODO] Bomba externa energizada: iniciando ionizacao.");
            solicitarInicioIonizacao(false); // a bomba NÃO é comandada pelo relé aqui
        } else if (!atual && ultimaBombaDetectada &&
                   estadoSistema != SystemState::OFF &&
                   estadoSistema != SystemState::BOOT_WAIT &&
                   estadoSistema != SystemState::WAIT_PUMP_POST &&
                   estadoSistema != SystemState::OVERTEMP_HOLD) {
            Serial.println("[MODO] Bomba externa desenergizada: encerrando ionizacao.");
            correnteTargetPct = 0;
            modoManualFuncaoAtiva = false;
            estadoSistema = SystemState::RAMP_DOWN;
        }
        ultimaBombaDetectada = atual;
        return;
    }

    // --- Feedback da saída do relé (Manual/Semanal com bomba auxiliar) ---
    if (configPerifericos.bomba_aux_ativa && bombaLigada) {
        if (!bombaExternaLigada) {
            if (msReleSemConfirmacao == 0) {
                msReleSemConfirmacao = millis();
            } else if (millis() - msReleSemConfirmacao >=
                       protBombaFeedbackS * 1000UL) {
                msReleSemConfirmacao = 0;
                Serial.println("[AVISO] E_BOMBA_SEM_TENSAO: rele ligado sem 110/220VAC detectada no opto (atuacao inibida)");
            }
        } else {
            msReleSemConfirmacao = 0;
        }
    } else {
        msReleSemConfirmacao = 0;
    }
}
