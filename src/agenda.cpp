#include "agenda.h"
#include "cobre.h"

#include <time.h>
#include "fsm.h"
#include "hw_potencia.h"
#include "limpeza.h"
#include "modos.h"
#include "pid.h"
#include "tempo_ntp.h"
#include "util_json.h"
#include "comandos.h"

// ============================================================================
// Agenda semanal — movida de src/main.cpp na Fase A4 (mecânica).
// ============================================================================

bool agendaJanelaAberta(int &diaOut, int &slotOut) {
    if (!horaValida()) return false;
    struct tm t;
    if (!getLocalTime(&t, 5)) return false;
    int minutos = t.tm_hour * 60 + t.tm_min;
    int dia = t.tm_wday;
    for (int i = 0; i < IonizadorConfig::MAX_JANELAS_POR_DIA; i++) {
        JanelaOperacao &j = agendaSemanal[dia][i];
        if (!j.habilitada) continue;
        int ini = j.hora_inicio * 60 + j.minuto_inicio;
        int fim = j.hora_fim * 60 + j.minuto_fim;
        if (fim <= ini) continue;
        if (minutos >= ini && minutos < fim) { diaOut = dia; slotOut = i; return true; }
    }
    return false;
}

// Histerese: se o override manual terminar a menos de AGENDA_HISTERESE_S do início
// da próxima janela, marca-a como "consumida" (suprimida por uma ocorrência).
void registrarHistereseManual() {
    if (modoUsuario != ModoUsuario::AGENDADO) return;
    if (!horaValida()) return;
    struct tm t;
    if (!getLocalTime(&t, 5)) return;
    uint32_t nowWeekSec = (uint32_t)t.tm_wday * 86400UL + (uint32_t)t.tm_hour * 3600UL +
                          (uint32_t)t.tm_min * 60UL + (uint32_t)t.tm_sec;
    uint32_t limiar = IonizadorConfig::AGENDA_HISTERESE_S;
    int melhorDia = -1, melhorSlot = -1;
    uint32_t melhorDiff = 0xFFFFFFFFUL;
    for (int d = 0; d < 7; d++) {
        for (int s = 0; s < IonizadorConfig::MAX_JANELAS_POR_DIA; s++) {
            JanelaOperacao &j = agendaSemanal[d][s];
            if (!j.habilitada) continue;
            int ini = j.hora_inicio * 60 + j.minuto_inicio;
            int fim = j.hora_fim * 60 + j.minuto_fim;
            if (fim <= ini) continue;
            uint32_t win = (uint32_t)d * 86400UL + (uint32_t)ini * 60UL;
            uint32_t diff = (win >= nowWeekSec) ? (win - nowWeekSec)
                                                : (604800UL - (nowWeekSec - win));
            if (diff <= limiar && diff < melhorDiff) { melhorDiff = diff; melhorDia = d; melhorSlot = s; }
        }
    }
    if (melhorDia >= 0) {
        agendaJanelaConsumidaDia = (int8_t)melhorDia;
        agendaJanelaConsumidaSlot = (int8_t)melhorSlot;
        Serial.printf("[AGENDA] Histerese manual: proxima janela (dia %d, slot %d, em %us) suprimida.\n",
                      melhorDia, melhorSlot, (unsigned)melhorDiff);
    }
}

// Marca a janela atualmente aberta como "consumida" pelo override manual.
void registrarJanelaConsumidaAgora() {
    if (modoUsuario != ModoUsuario::AGENDADO) return;
    int d, s;
    if (agendaJanelaAberta(d, s)) {
        agendaJanelaConsumidaDia = (int8_t)d;
        agendaJanelaConsumidaSlot = (int8_t)s;
        Serial.printf("[AGENDA] Override manual assume a janela (dia %d, slot %d).\n", d, s);
    }
}

// Inicia a ionização de uma janela da agenda (usado pela agenda e pela troca de modo).
void iniciarJanelaAgenda(int dia, int slot) {
    // O GPIO25 esta reservado ao teste DAC; nao permita que uma janela mude o
    // estado operacional enquanto a calibracao de Engenharia estiver ativa.
    if (dacTesteAtivo()) return;
    JanelaOperacao &j = agendaSemanal[dia][slot];
    agendaDiaAtivo = (int8_t)dia;
    agendaJanelaAtiva = (int8_t)slot;
    agendaRodando = true;
    modoManualFuncaoAtiva = false;
    modoAtivo = ModoOperacao::SEMANAL;

    // Janela "somente bomba": aciona apenas o relé, sem sequência de ionização.
    if (j.bomba_sem_ionizacao) {
        if (configPerifericos.bomba_aux_ativa) {
            ligarBombaAux();
            bombaLigadaPorAgenda = true;
        }
        Serial.printf("[AGENDA] Janela somente-bomba iniciada (dia %d, slot %d).\n", dia, slot);
        return;
    }

    correnteTargetPct = j.potencia_pwm;
    solicitarInicioIonizacao(configPerifericos.bomba_aux_ativa);
    if (purgaJanelaMin > 0 &&
        (purgaModo == 2 || (purgaModo == 1 && limpezaUltimoDia != (int8_t)dia))) {
        // Balanceamento: garantir que a limpeza ocorra no eletrodo devido, independentemente
        // da polaridade vigente. Como a agenda inicia a partir do repouso (OFF), e seguro
        // definir polaridadeDireta diretamente; a FSM aplicara essa polaridade ao energizar.
        if (polaridadeDireta != proximoEletrodoLimpezaDireta) {
            polaridadeDireta = proximoEletrodoLimpezaDireta;
            Serial.printf("[AGENDA] Polarity forcada para eletrodo devido: %s\n",
                          proximoEletrodoLimpezaDireta ? "DIRETA (A)" : "REVERSA (B)");
        }
        limpezaPendAgenda = true;
        limpezaUltimoDia = (int8_t)dia;
        Serial.printf("[AGENDA] Purga de eletrodos agendada: %u min no inicio da janela.\n",
                      (unsigned)purgaJanelaMin);
    }
    Serial.printf("[AGENDA] Janela iniciada (dia %d, slot %d, %u%% corrente).\n",
                  dia, slot, j.potencia_pwm);
}

// Agendador: verifica a cada segundo se há uma janela habilitada em curso.
void atualizarAgendaSemanal() {
    if (millis() - msUltimaChecagemAgenda < IonizadorConfig::AGENDA_CHECK_MS) return;
    msUltimaChecagemAgenda = millis();

    // A troca de autoridade precisa terminar antes que a agenda solicite outra janela.
    if (modoTransicaoPendente) return;

    // A agenda só comanda no modo AGENDADO (escolha do usuário, persistida na NVS).
    if (modoUsuario != ModoUsuario::AGENDADO) {
        agendaRodando = false;
        agendaDiaAtivo = -1;
        agendaJanelaAtiva = -1;
        return;
    }

    // Não interfere durante falha, espera térmica, limpeza ou boot autônomo
    if (estadoSistema == SystemState::FAULT || estadoSistema == SystemState::OVERTEMP_HOLD ||
        estadoSistema == SystemState::BOOT_WAIT || modoLimpezaAtivo) {
        return;
    }
    if (!horaValida()) return; // sem relógio confiável: não opera por horário

    struct tm t;
    if (!getLocalTime(&t, 5)) return;
    int minutos = t.tm_hour * 60 + t.tm_min;
    int dia = t.tm_wday; // 0=Domingo .. 6=Sábado

    // Procura uma janela habilitada ativa agora (janelas não cruzam meia-noite)
    int achou = -1;
    for (int i = 0; i < IonizadorConfig::MAX_JANELAS_POR_DIA; i++) {
        JanelaOperacao &j = agendaSemanal[dia][i];
        if (!j.habilitada) continue;
        int ini = j.hora_inicio * 60 + j.minuto_inicio;
        int fim = j.hora_fim * 60 + j.minuto_fim;
        if (fim <= ini) continue;
        if (minutos >= ini && minutos < fim) { achou = i; break; }
    }

    if (achou >= 0) {
        // Prioridade: o comando MANUAL prevalece enquanto ativo (override da janela
        // atual). Ao cessar, a agenda NÃO retoma esta janela: ela fica "consumida" e
        // a programação retoma na PRÓXIMA janela (com histerese de AGENDA_HISTERESE_S).
        bool agendaJaIniciou = agendaRodando && agendaDiaAtivo == dia && agendaJanelaAtiva == achou;
        bool consumida = (agendaJanelaConsumidaDia == dia && agendaJanelaConsumidaSlot == achou);
        if (!agendaJaIniciou && consumida) {
            agendaRodando = false; // janela suprimida: aguarda a próxima
        } else if (!agendaJaIniciou && estadoSistema == SystemState::OFF) {
            // Nível 1: este agendador roda na task de rede, então NÃO inicia a
            // ionização aqui — pede ao controle, que revalida ao aplicar.
            comandosEnfileirar(Cmd::AGENDA_INICIAR, (uint8_t)dia, (uint8_t)achou);
        } else if (!agendaJaIniciou) {
            agendaRodando = false; // sistema ocupado por comando manual: agenda aguarda
        }
    } else {
        // Janela fechou: se era "somente bomba", desligar o relé (se foi a agenda quem ligou).
        if (agendaRodando && agendaDiaAtivo >= 0 && agendaJanelaAtiva >= 0) {
            JanelaOperacao &j = agendaSemanal[agendaDiaAtivo][agendaJanelaAtiva];
            if (j.bomba_sem_ionizacao && bombaLigadaPorAgenda) {
                desligarBombaAux();
                bombaLigadaPorAgenda = false;
                Serial.printf("[AGENDA] Janela somente-bomba encerrada (dia %d, slot %d). Bomba desligada.\n",
                              (int)agendaDiaAtivo, (int)agendaJanelaAtiva);
            }
        }
        if (agendaRodando) {
            comandosEnfileirar(Cmd::AGENDA_ENCERROU);
        }
        agendaRodando = false;
        agendaDiaAtivo = -1;
        agendaJanelaAtiva = -1;
        // Nenhuma janela aberta: libera a marca de "consumida" (uma vez por ocorrência)
        agendaJanelaConsumidaDia = -1;
        agendaJanelaConsumidaSlot = -1;
    }
}

// Parser TOLERANTE do JSON da agenda: {"agenda":[[{hab,ini,fim,pwm} x6] x7}]
// Independente de ordem de campos, espaços extras e valores negativos.
bool parsearAgendaJSON(const char* corpo) {
    const char* p = strstr(corpo, "\"agenda\"");
    if (!p) return false;

    int dia = 0, jan = 0;
    for (int n = 0; n < 42; n++) {
        const char* ab = strchr(p, '{');
        if (!ab) return false;
        const char* fe = strchr(ab, '}');
        if (!fe) return false;

        // Copia o objeto da janela para um buffer e parseia por chave (sem depender de ordem)
        char obj[128];
        size_t len = (size_t)(fe - ab) + 1;
        if (len > sizeof(obj) - 1) len = sizeof(obj) - 1;
        memcpy(obj, ab, len);
        obj[len] = '\0';

        if (dia < 7) {
            JanelaOperacao &j = agendaSemanal[dia][jan];
            j.habilitada = (jsonBooleano(obj, "hab") == 1);

            char ini[8] = "00:00", fim[8] = "00:00";
            if (jsonTexto(obj, "ini", ini, sizeof(ini))) {
                j.hora_inicio = (uint8_t)constrain(atoi(ini), 0, 23);
                const char* c = strchr(ini, ':');
                j.minuto_inicio = (uint8_t)constrain(c ? atoi(c + 1) : 0, 0, 59);
            }
            if (jsonTexto(obj, "fim", fim, sizeof(fim))) {
                j.hora_fim = (uint8_t)constrain(atoi(fim), 0, 23);
                const char* c = strchr(fim, ':');
                j.minuto_fim = (uint8_t)constrain(c ? atoi(c + 1) : 0, 0, 59);
            }
            j.potencia_pwm = (uint8_t)constrain(jsonInteiro(obj, "pwm", 100), 0, 100);
            j.bomba_sem_ionizacao = (jsonBooleano(obj, "bomba_sem_ion") == 1);
        }
        p = fe + 1;
        if (++jan >= IonizadorConfig::MAX_JANELAS_POR_DIA) { jan = 0; dia++; }
    }
    return (dia >= 7);
}
