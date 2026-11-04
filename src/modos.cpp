#include "modos.h"
#include "agenda.h"
#include "fsm.h"
#include "hw_potencia.h"
#include "limpeza.h"
#include "pid.h"

// ============================================================================
// Modos do usuário — movidos de src/main.cpp na Fase A4 (mecânica).
// ============================================================================

const char* nomeModoUsuario(ModoUsuario m) {
    switch (m) {
        case ModoUsuario::ACOMPANHA_BOMBA: return "ACOMPANHA_BOMBA";
        case ModoUsuario::AGENDADO:        return "AGENDADO";
        case ModoUsuario::MANUAL:          return "MANUAL";
    }
    return "MANUAL";
}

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
