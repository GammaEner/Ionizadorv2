#include "fluxo_termico.h"
#include "estado.h"
#include "protecoes.h"

// ============================================================================
// Estado interno do monitor (estatico: modulo de dono unico, core 1 apenas)
// ============================================================================
static float termEmaC = 25.0f;          // EMA da temperatura do terminal (anti-ruido ADC)
static float tRef = 0.0f;               // referencia da janela de 1 min
static unsigned long msRef = 0;
static unsigned long msAlarme = 0;      // inicio da subida sustentada (0 = nao armado)
static bool monitorInicializado = false;

void fluxoTermicoAmostra(float tempTerminalC) {
    if (!monitorInicializado) {
        termEmaC = tempTerminalC;
        monitorInicializado = true;
        return;
    }
    // alpha ~0.05 a 10 Hz => constante de tempo ~2 s: filtra ruido de ADC
    // sem atrasar a deteccao de uma subida de minutos.
    termEmaC += 0.05f * (tempTerminalC - termEmaC);
    sensorTempTerminalC = termEmaC;
}

void atualizarFluxoTermico() {
    // Desarmado quando: fora de RUNNING (potencia zero), corrente baixa,
    // sensor desabilitado/invalido ou limpeza em curso (a corrente muda de
    // patamar no 1:2:1 e a termica pode subir legitimamente).
    bool armado = (estadoSistema == SystemState::RUNNING &&
                   sensorTermHabilitado && !fluxoTermicoInvalido &&
                   !limpezaSessaoAtiva && !modoLimpezaAtivo &&
                   sensorCorrenteA >= termCorrenteMinA);

    if (!armado) {
        msAlarme = 0;
        tRef = termEmaC;
        msRef = millis();
        taxaTempTerminalCMin = 0.0f;
        return;
    }

    unsigned long agora = millis();

    // Taxa de subida por janela de 1 minuto (nao-bloqueante)
    float dtMin = (float)(agora - msRef) / 60000.0f;
    if (dtMin >= 1.0f) {
        float taxa = (termEmaC - tRef) / dtMin;
        // Subida anomala: taxa sustentada acima do limiar OU limiar absoluto
        // do lado seco OU terminal mais quente que o controlador + margem.
        bool subindo = (taxa > termRateLimiteCMin) ||
                       (termEmaC > termAbsAlarmeC) ||
                       (termEmaC > sensorTemperaturaC + termBaselineMargemC);
        if (subindo) {
            if (msAlarme == 0) msAlarme = agora;
            if (agora - msAlarme >= IonizadorConfig::TERM_JANELA_SUSTENTADA_MS) {
                msAlarme = 0; // FAULT e latch; evita registrar repetidamente
                registrarFalha("E_SEM_FLUXO_TERMICO",
                               "Aquecimento rapido do terminal: possivel falta de circulacao");
            }
        } else {
            msAlarme = 0;
        }
        taxaTempTerminalCMin = taxa;
        tRef = termEmaC;
        msRef = agora;
    }
}
