#include "limpeza.h"
#include "fsm.h"
#include "persistencia.h"
#include "pid.h"
#include "protecoes.h"

// ============================================================================
// Limpeza de eletrodos — movida de src/main.cpp na Fase A4 (mudança mecânica:
// nenhuma lógica alterada).
// ============================================================================

// Inicia a sessão efetiva 1:2:1 (chamada quando o sistema está em RUNNING)
void iniciarSessaoLimpeza(bool origemManual, uint16_t duracaoMin) {
    if (limpezaSessaoAtiva) return;
    duracaoMin = (uint16_t)constrain((unsigned)duracaoMin,
                  (unsigned)IonizadorConfig::LIMPEZA_DURACAO_MIN_MIN,
                  (unsigned)IonizadorConfig::LIMPEZA_DURACAO_MAX_MIN);
    limpezaSessaoAtiva = true;
    limpezaFase = 1;
    limpezaFasePendente = 0;
    limpezaAguardandoFlip = false;
    limpezaPolaridadeInicial = polaridadeDireta;
    limpezaOrigemManual = origemManual;
    limpezaSessaoTotalMs = (uint32_t)duracaoMin * 60000UL;
    limpezaFase1Ms = limpezaSessaoTotalMs * IonizadorConfig::LIMPEZA_FASE1_PCT / 100;
    limpezaFase2Ms = limpezaSessaoTotalMs * IonizadorConfig::LIMPEZA_FASE2_PCT / 100;
    limpezaFase3Ms = limpezaSessaoTotalMs - limpezaFase1Ms - limpezaFase2Ms;
    msInicioFaseLimpeza = millis();
    pidResetar(); // integral reinicia para o novo setpoint (corrente de limpeza)
    char motivo[64];
    snprintf(motivo, sizeof(motivo), "Limpeza 1:2:1 iniciada: %u min a %.2f A (%s)",
             (unsigned)duracaoMin, limpezaInomA, origemManual ? "manual" : "purga semanal");
    registrarEventoAuditoria("LIMPEZA_ELETRODOS", motivo);
    Serial.println(motivo);
}

// Encerra a sessão; garante retorno à polaridade original (potência cai no dead-time)
void encerrarSessaoLimpeza(bool abortada) {
    if (!limpezaSessaoAtiva) { limpezaPendAgenda = false; return; }
    limpezaSessaoAtiva = false;
    limpezaFase = 0;
    limpezaAguardandoFlip = false;
    if (emDeadTimeInversao) {
        limpezaRestaurarAposFlip = true; // flip em curso: confere a polaridade ao completar
    } else if (polaridadeDireta != limpezaPolaridadeInicial) {
        // aborto no meio da fase invertida: volta à polaridade original
        emDeadTimeInversao = true;
        msInicioDeadTime = millis();
        limpezaRestaurarAposFlip = true;
    }
    pidResetar();
    if (abortada) {
        registrarEventoAuditoria("LIMPEZA_ELETRODOS", "Limpeza interrompida (intertravamento)");
        // NÃO alternar o eletrodo devido: o mesmo permanece pendente para a próxima janela.
    } else {
        registrarEventoAuditoria("LIMPEZA_ELETRODOS", "Limpeza concluída (1:2:1, polaridade restaurada)");
        // Balanceamento: alternar o eletrodo devido apenas após sucesso.
        proximoEletrodoLimpezaDireta = !proximoEletrodoLimpezaDireta;
        nvsMarcarSujo();
        Serial.printf("[LIMPEZA] Proximo eletrodo devido: %s\n",
                      proximoEletrodoLimpezaDireta ? "DIRETA (A)" : "REVERSA (B)");
    }
    horasDesdeLimpeza = 0.0f; // reinicia o intervalo da limpeza periódica
    nvsMarcarSujo();          // a gravação sai na task de rede
}

// Inicia a Limpeza de Eletrodos (substitui o antigo "Modo Choque").
// Duração em minutos (NVS); corrente regulada pelo PID em LIMPEZA_INOM_A;
// polaridade 1:2:1. A partir do REPOUSO: sequência segura (bomba → sondagem →
// estabilização → rampa) e desliga ao final; em operação: injetada e a corrente
// normal da janela/manual é retomada ao terminar.
void iniciarLimpeza(ModoOperacao origem) {
    if (estadoSistema == SystemState::FAULT) {
        Serial.println("[LIMPEZA] Recusado: sistema com falha ativa.");
        return;
    }
    if (limpezaSessaoAtiva || modoLimpezaAtivo) {
        Serial.println("[LIMPEZA] Recusado: limpeza já em andamento.");
        return;
    }
    if (modoManualFuncaoAtiva) {
        Serial.println("[LIMPEZA] Recusado: Função Manual de Ionização ativa. Desligue o modo manual antes.");
        return;
    }
    modoLimpezaAtivo = true;
    modoManualFuncaoAtiva = false;
    modoOrigemLimpeza = origem;
    modoAtivo = ModoOperacao::LIMPEZA;
    msInicioLimpeza = millis();

    bool emRepouso = (estadoSistema == SystemState::OFF || estadoSistema == SystemState::BOOT_WAIT);
    limpezaPararAoTerminar = emRepouso;
    limpezaPendManual = true; // sessão dispara ao atingir RUNNING
    if (emRepouso) {
        correnteTargetPct = 100; // o PID limita o duty real ao setpoint da limpeza
        solicitarInicioIonizacao(configPerifericos.bomba_aux_ativa);
    }
    Serial.printf("[LIMPEZA] Solicitada (%s): até %u min a %.2f A quando em regime.\n",
                  (origem == ModoOperacao::MANUAL) ? "manual" : "agenda",
                  (unsigned)limpezaDuracaoMin, limpezaInomA);
}

// Qual eletrodo está devido para a próxima limpeza bem-sucedida.
// true = eletrodo A (polaridade direta), false = eletrodo B (reversa).
bool limpezaProximoEletrodoDireta() {
    return proximoEletrodoLimpezaDireta;
}

// Força o eletrodo devido para a próxima limpeza (API/engenharia).
// Persistido imediatamente na NVS para sobreviver a reinício/queda de energia.
void limpezaDefinirProximoEletrodo(bool direta) {
    if (proximoEletrodoLimpezaDireta == direta) return;
    proximoEletrodoLimpezaDireta = direta;
    nvsMarcarSujo();
    Serial.printf("[LIMPEZA] Eletrodo devido definido: %s\n",
                  direta ? "DIRETA (A)" : "REVERSA (B)");
}

// Cancela a limpeza única (não interfere na purga automática da agenda)
void cancelarLimpeza(bool encerrarSessao) {
    if (!modoLimpezaAtivo && !limpezaSessaoAtiva) return;
    modoLimpezaAtivo = false;
    limpezaPendManual = false;
    modoAtivo = modoOrigemLimpeza;
    msInicioLimpeza = 0;
    if (limpezaSessaoAtiva && encerrarSessao) encerrarSessaoLimpeza(true);
    // NUNCA sobrescrever um estado de FAULT: o latch de falha só pode ser
    // liberado por aplicarResetFalha() com confirmação real de segurança.
    if (estadoSistema != SystemState::FAULT) {
        if (modoUsuario == ModoUsuario::ACOMPANHA_BOMBA) {
            correnteTargetPct = modoAcompanhaCorrentePct;
        } else {
            correnteTargetPct = (modoAtivo == ModoOperacao::MANUAL) ? potenciaManualPct : 0;
        }
        if (correnteTargetPct == 0) estadoSistema = SystemState::RAMP_DOWN;
    }
    Serial.println("[LIMPEZA] Limpeza finalizada/cancelada. Retornando ao estado anterior.");
}

// Máquina da sessão de Limpeza: disparos pendentes, fases 1:2:1 e intertravamentos.
// Fases: 1 (25% polo atual) → dead-time → 2 (50% invertido) → dead-time →
// 3 (25% polo atual) → encerra na polaridade original.
void atualizarLimpeza() {
    if (!limpezaSessaoAtiva) {
        // Restauração de polaridade pendente (aborto durante flip)
        if (limpezaRestaurarAposFlip && !emDeadTimeInversao) {
            limpezaRestaurarAposFlip = false;
            if (polaridadeDireta != limpezaPolaridadeInicial) {
                emDeadTimeInversao = true;
                msInicioDeadTime = millis();
                limpezaRestaurarAposFlip = true;
            }
        }
        // Dispara sessões pendentes ao entrar em regime
        bool condicOkey = saidaPotenciaHabilitada && leituraSensorValida &&
                          estadoSistema == SystemState::RUNNING && correnteTargetPct > 0;
        if (condicOkey && limpezaPendManual) {
            limpezaPendManual = false;
            iniciarSessaoLimpeza(true, limpezaDuracaoMin);
        } else if (condicOkey && limpezaPendAgenda && purgaJanelaMin > 0) {
            limpezaPendAgenda = false;
            iniciarSessaoLimpeza(false, purgaJanelaMin);
        }
        return;
    }

    // Intertravamento: falha do sistema aborta a sessão imediatamente
    if (estadoSistema == SystemState::FAULT) {
        Serial.println("[LIMPEZA INTERTRAVAMENTO] Abortando sessão de limpeza por segurança.");
        encerrarSessaoLimpeza(true);
        if (estadoSistema != SystemState::FAULT && modoLimpezaAtivo) {
            correnteTargetPct = 0;
            estadoSistema = SystemState::RAMP_DOWN;
        }
        return;
    }

    // Avança a fase quando o dead-time de inversão completa
    if (limpezaAguardandoFlip && !emDeadTimeInversao) {
        limpezaAguardandoFlip = false;
        limpezaFase = limpezaFasePendente;
        msInicioFaseLimpeza = millis();
        Serial.printf("[LIMPEZA] Fase %u iniciada (polaridade %s).\n",
                      (unsigned)limpezaFase,
                      ((limpezaFase == 2) != limpezaPolaridadeInicial) ? "invertida" : "original");
    }
    if (emDeadTimeInversao) return; // transição em curso (potência a zero)

    unsigned long decorrido = millis() - msInicioFaseLimpeza;
    if (limpezaFase == 1 && decorrido >= limpezaFase1Ms) {
        limpezaFasePendente = 2;
        emDeadTimeInversao = true;
        msInicioDeadTime = millis();
        limpezaAguardandoFlip = true;
    } else if (limpezaFase == 2 && decorrido >= limpezaFase2Ms) {
        limpezaFasePendente = 3;
        emDeadTimeInversao = true;
        msInicioDeadTime = millis();
        limpezaAguardandoFlip = true;
    } else if (limpezaFase == 3 && decorrido >= limpezaFase3Ms) {
        encerrarSessaoLimpeza(false);
        if (modoLimpezaAtivo) {
            modoLimpezaAtivo = false;
            modoAtivo = modoOrigemLimpeza;
            if (limpezaPararAoTerminar && estadoSistema != SystemState::FAULT) {
                correnteTargetPct = 0;
                estadoSistema = SystemState::RAMP_DOWN;
                Serial.println("[LIMPEZA] Sessão concluída. Ionização desligada (partida a partir do repouso).");
            } else {
                Serial.println("[LIMPEZA] Sessão concluída. Corrente normal retomada.");
            }
        }
    }
}

void verificarLimpezaPeriodica() {
    if (modoUsuario != ModoUsuario::ACOMPANHA_BOMBA) return;
    if (limpezaIntervaloHoras <= 0.0f) return;
    if (limpezaSessaoAtiva || modoLimpezaAtivo) return;
    if (estadoSistema != SystemState::RUNNING) return;
    if (!saidaPotenciaHabilitada || !leituraSensorValida) return;
    if (horasDesdeLimpeza >= limpezaIntervaloHoras) {
        Serial.printf("[LIMPEZA] Periodica: %.1f h de ionizacao acumulada (limiar %.1f h).\n",
                      horasDesdeLimpeza, limpezaIntervaloHoras);
        iniciarLimpeza(ModoOperacao::MANUAL);
    }
}
