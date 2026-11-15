#include "web_rotas.h"
#include "web_base.h"
#include "estado.h"
#include "util_json.h"
#include "fsm.h"
#include "pid.h"
#include "limpeza.h"
#include "cobre.h"
#include "agenda.h"
#include "modos.h"
#include "tempo_ntp.h"
#include "rede.h"
#include "persistencia.h"
#include "hw_potencia.h"
#include "hw_ina226.h"
#include "sensores.h"
#include "eng.h"
#include "horimetro.h"
#include "diagnostico.h"

// ============================================================================
// Rotas — extraídas de setupServidorWeb (src/main.cpp) na Fase A5.
// Mudança mecânica: os corpos dos handlers são byte-idênticos ao original.
// ============================================================================

void registrarRotasSemanal() {
    // 16. Programação Semanal: GET devolve a agenda salva; POST valida e persiste na NVS
    server.on("/api/semanal", HTTP_GET, []() {
        if (!autenticado()) return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "application/json", "");
        server.sendContent("{\"agenda\":[");
        char bufJanela[160];
        for (int d = 0; d < 7; d++) {
            if (d) server.sendContent(",");
            server.sendContent("[");
            for (int i = 0; i < IonizadorConfig::MAX_JANELAS_POR_DIA; i++) {
                JanelaOperacao &j = agendaSemanal[d][i];
                if (i) server.sendContent(",");
                snprintf(bufJanela, sizeof(bufJanela),
                    "{\"hab\":%s,\"bomba_sem_ion\":%s,\"ini\":\"%02u:%02u\",\"fim\":\"%02u:%02u\",\"pwm\":%u}",
                    j.habilitada ? "true" : "false",
                    j.bomba_sem_ionizacao ? "true" : "false",
                    j.hora_inicio, j.minuto_inicio, j.hora_fim, j.minuto_fim,
                    j.potencia_pwm);
                server.sendContent(bufJanela);
            }
            server.sendContent("]");
        }
        server.sendContent("]}");
    });
    server.on("/api/semanal", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (!server.hasArg("plain")) {
            server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Corpo da requisicao vazio\"}");
            return;
        }

        String corpoStr = server.arg("plain");
        const char* corpo = corpoStr.c_str();
        if (parsearAgendaJSON(corpo)) {
            prefs.putBytes("agenda", agendaSemanal, sizeof(agendaSemanal));
            diagnosticoRegistrarEvento("AGENDA", "Programacao semanal atualizada");
            // Força reavaliação imediata: se houver uma janela ativa agora,
            // inicia a ionização sem esperar o próximo ciclo de 1 segundo.
            atualizarAgendaSemanal();
            server.send(200, "application/json", "{\"status\":\"ok\",\"mensagem\":\"Programacao salva na NVS\"}");
        } else {
            server.send(400, "application/json", "{\"status\":\"erro\",\"mensagem\":\"JSON da agenda invalido\"}");
        }
    });

    // 17. Comissionamento de Bancada: Habilitar Potência Física (rota de ENGENHARIA)
    }
