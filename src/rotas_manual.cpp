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
#include "comandos.h"
#include "diagnostico.h"

// ============================================================================
// Rotas — extraídas de setupServidorWeb (src/main.cpp) na Fase A5.
// Mudança mecânica: os corpos dos handlers são byte-idênticos ao original.
// ============================================================================

void registrarRotasManual() {
    // 5. Botão Dedicado para Salvar Volume da Piscina com Persistência Imediata na NVS
    server.on("/api/volume", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            const char* corpo = corpoStr.c_str();
            long novoVol = jsonInteiro(corpo, "volume_litros", -1);
            if (novoVol >= 1000 && novoVol <= 1000000) {
                volumePiscinaLitros = (uint32_t)novoVol;
                volumeDefinido = true;
                prefs.putUInt("vol_piscina", volumePiscinaLitros);
                prefs.putBool("vol_set", true);
                char detalhe[28];
                snprintf(detalhe, sizeof(detalhe), "volume_litros=%u", (unsigned)volumePiscinaLitros);
                diagnosticoRegistrarEvento("VOLUME", detalhe);
                Serial.printf("[NVS] Volume da piscina salvo com sucesso: %u litros.\n", (unsigned)volumePiscinaLitros);
            }
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"volume_litros\":%u}", (unsigned)volumePiscinaLitros);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 6. Controle da LIMPEZA DE ELETRODOS (substitui o antigo Modo Choque):
    //    corrente regulada pelo PID em LIMPEZA_INOM_A, polaridade 1:2:1.
    //    Compatibilidade: "duracao_horas"/"duracao_h" legados são tratados como
    //    MINUTOS (1-30) — clientes antigos continuam funcionando.
    server.on("/api/choque", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            const char* corpo = corpoStr.c_str();
            bool ativar = (jsonBooleano(corpo, "ativo") == 1);
            if (ativar) {
                long durMin = jsonInteiro(corpo, "duracao_min", -1);
                if (durMin < 0) {
                    durMin = jsonInteiro(corpo, "duracao_horas",
                           jsonInteiro(corpo, "duracao_h", IonizadorConfig::LIMPEZA_DURACAO_PADRAO_MIN));
                }
                durMin = constrain(durMin, (long)IonizadorConfig::LIMPEZA_DURACAO_MIN_MIN,
                                   (long)IonizadorConfig::LIMPEZA_DURACAO_MAX_MIN);
                prefs.putUChar("lim_min", (uint8_t)durMin);
                char origemStr[16];
                ModoOperacao orig = (jsonTexto(corpo, "origem", origemStr, sizeof(origemStr)) && strcmp(origemStr, "semanal") == 0)
                                    ? ModoOperacao::SEMANAL : ModoOperacao::MANUAL;
                // Duração + início passam pelo funil de comandos (a duração é
                // aplicada na própria transição, como antes).
                comandosExecutar(Cmd::LIMPEZA_INICIAR, (uint8_t)orig, (uint8_t)durMin);
            } else {
                comandosExecutar(Cmd::LIMPEZA_CANCELAR);
            }
        }
        bool limpezaEmCurso = (modoLimpezaAtivo || limpezaSessaoAtiva);
        uint32_t restanteS = 0;
        if (modoLimpezaAtivo) {
            unsigned long decorridoS = (millis() - msInicioLimpeza) / 1000UL;
            unsigned long totalS = (unsigned long)limpezaDuracaoMin * 60UL;
            restanteS = (totalS > decorridoS) ? (totalS - decorridoS) : 0;
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"choque_ativo\":%s,\"limpeza_ativa\":%s,\"duracao_min\":%u,\"tempo_restante_s\":%u}",
            limpezaEmCurso ? "true" : "false", limpezaEmCurso ? "true" : "false",
            (unsigned)limpezaDuracaoMin, (unsigned)restanteS);
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 7. Periféricos COMUNS aos modos Manual e Semanal (aba Configuração)
    server.on("/api/perifericos", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            const char* corpo = corpoStr.c_str();
            int tp = jsonBooleano(corpo, "temp");       if (tp >= 0) comandosExecutar(Cmd::PERIFERICO_TEMP, (uint8_t)(tp == 1));
            int bm = jsonBooleano(corpo, "bomba");      if (bm >= 0) comandosExecutar(Cmd::PERIFERICO_BOMBA, (uint8_t)(bm == 1));

            prefs.putBool("per_temp", configPerifericos.sensor_temp_ativo);
            prefs.putBool("per_bomba", configPerifericos.bomba_aux_ativa);
            diagnosticoRegistrarEvento("PERIFERICOS", "Sensores ou bomba auxiliar alterados");
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
            "{\"status\":\"ok\",\"temp\":%s,\"bomba\":%s}",
            configPerifericos.sensor_temp_ativo ? "true" : "false",
            configPerifericos.bomba_aux_ativa ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 11. Ajuste de Corrente Manual com Rampa
    server.on("/api/manual/pwm", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        // Não permite sair do estado de FAULT por este caminho: exige /api/reset
        if (estadoSistema == SystemState::FAULT) {
            server.send(409, "application/json",
                        "{\"status\":\"erro\",\"mensagem\":\"Falha ativa: use /api/reset\"}");
            return;
        }
        // Limpeza em curso: manual indisponível (modos mutuamente exclusivos)
        if (modoLimpezaAtivo) {
            server.send(409, "application/json",
                        "{\"status\":\"erro\",\"mensagem\":\"Limpeza de eletrodos em andamento: aguarde o término para usar o manual\"}");
            return;
        }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            const char* corpo = corpoStr.c_str();
            long pwmLido = jsonInteiro(corpo, "pwm", -1);
            if (pwmLido >= 0) {
                int novoPwm = (int)pwmLido;
                if (novoPwm >= 0 && novoPwm <= 100) {
                    // Toda a transição (alvo, modo, override da agenda, partida ou
                    // desligamento) vive em comandos.cpp — o handler só pede.
                    uint8_t alvoAnterior = correnteTargetPct;
                    comandosExecutar(Cmd::AJUSTE_MANUAL, (uint8_t)novoPwm);
                    if (correnteTargetPct != alvoAnterior) {
                        char detalhe[28];
                        snprintf(detalhe, sizeof(detalhe), "alvo_pwm_pct=%u", (unsigned)correnteTargetPct);
                        diagnosticoRegistrarEvento("SETPOINT", detalhe);
                    }
                }
            }
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"pwm_alvo\":%d,\"pwm_manual\":%d,\"manual_ativo\":%s,\"funcao_manual_ativa\":%s}",
                 correnteTargetPct, potenciaManualPct, modoManualFuncaoAtiva ? "true" : "false",
                 modoManualFuncaoAtiva ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 11b. Seleção do Modo de Operação do Usuário (Acompanha a Bomba / Agendado / Manual)
    server.on("/api/modo", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            char m[24];
            if (jsonTexto(corpoStr.c_str(), "modo", m, sizeof(m))) {
                ModoUsuario novo = modoUsuario; // string desconhecida mantém o modo atual
                if (strcmp(m, "ACOMPANHA_BOMBA") == 0) novo = ModoUsuario::ACOMPANHA_BOMBA;
                else if (strcmp(m, "AGENDADO") == 0) novo = ModoUsuario::AGENDADO;
                // A preferência pode mudar em FAULT; aplicarModoUsuario mantém
                // as saídas bloqueadas enquanto a falha não for resetada.
                comandosExecutar(Cmd::MODO_USUARIO, (uint8_t)novo);
                bool aceito = modoUsuario == novo || (modoTransicaoPendente && modoTransicaoDestino == novo);
                if (!aceito) {
                    server.send(409, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Finalize ou cancele a limpeza antes de mudar para Agendado\"}");
                    return;
                }
                ModoUsuario preferido = modoTransicaoPendente ? modoTransicaoDestino : modoUsuario;
                prefs.putUChar("modo_user", (uint8_t)preferido);
                diagnosticoRegistrarEvento("MODO", nomeModoUsuario(preferido));
                Serial.printf("[MODO] Usuario selecionou: %s%s.\n", nomeModoUsuario(preferido), modoTransicaoPendente ? " (transicao pendente)" : "");
            }
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico),
                 "{\"modo\":\"%s\",\"modo_pendente\":\"%s\",\"transicao_modo\":%s}",
                 nomeModoUsuario(modoUsuario),
                 modoTransicaoPendente ? nomeModoUsuario(modoTransicaoDestino) : "",
                 modoTransicaoPendente ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

    // 12. Inversão de Polaridade e intervalo automático (rota de ENGENHARIA)
#if FIRMWARE_ENGENHARIA
    server.on("/api/manual/polaridade", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        comandosExecutar(Cmd::INVERTER_POLARIDADE);
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"inversao_iniciada\":true,\"polaridade_direta\":%s}", (!polaridadeDireta) ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });
#endif

    // 13. Controle separado de Bomba (LIGA/DESLIGA independente do Ionizador)
    server.on("/api/manual/bomba", HTTP_POST, []() {
        if (!autenticado()) return;
        if (!origemConfiavel()) { server.send(403, "application/json", "{\"status\":\"erro\",\"mensagem\":\"Origem nao permitida\"}"); return; }
        if (estadoSistema == SystemState::FAULT) {
            server.send(409, "application/json",
                        "{\"status\":\"erro\",\"mensagem\":\"Falha ativa: use /api/reset\"}");
            return;
        }
        if (server.hasArg("plain")) {
            String corpoStr = server.arg("plain");
            const char* corpo = corpoStr.c_str();
            int ligar = jsonBooleano(corpo, "ligar");
            int acao = jsonBooleano(corpo, "acao");
            if (ligar >= 0) {
                comandosExecutar(ligar ? Cmd::BOMBA : Cmd::BOMBA, (uint8_t)(ligar == 1));
            } else if (acao >= 0) {
                comandosExecutar(Cmd::BOMBA, (uint8_t)(acao == 1));
            } else {
                comandosExecutar(Cmd::BOMBA_TOGGLE);
            }
        }
        snprintf(jsonBufferEstatico, sizeof(jsonBufferEstatico), "{\"bomba_ligada\":%s,\"bomba_por_agenda\":%s}",
                 bombaLigada ? "true" : "false",
                 bombaLigadaPorAgenda ? "true" : "false");
        server.send(200, "application/json", jsonBufferEstatico);
    });

}
