#include "fsm.h"
#include "estado.h"
#include "hw_potencia.h"
#include "pid.h"
#include "protecoes.h"

// ============================================================================
// FSM de potência — movida de src/main.cpp na Fase A3 (mecânica).
// ============================================================================

// Inicia a ionização respeitando o atraso de pré-fluxo da bomba.
// Se a bomba já estiver ligada / o sistema já em operação, apenas ajusta o alvo.
void solicitarInicioIonizacao(bool bombaAuxAtiva) {
    // O GPIO25 está temporariamente reservado ao teste DAC de Engenharia.
    // Não permita que agenda/modos iniciem uma sequência enquanto esse modo
    // estiver ativo; a saída de potência continua fisicamente bloqueada.
    if (dacTesteAtivo()) return;
    // Já em sequência de partida ou em espera térmica: não reiniciar
    if (estadoSistema == SystemState::WAIT_PUMP_PRE ||
        estadoSistema == SystemState::PROBING_OVERCURRENT ||
        estadoSistema == SystemState::WAIT_VOLTAGE_STABILIZATION ||
        estadoSistema == SystemState::OVERTEMP_HOLD) {
        return;
    }

    bool jaEmOperacao = bombaLigada ||
                        estadoSistema == SystemState::RUNNING ||
                        estadoSistema == SystemState::RAMP_UP ||
                        estadoSistema == SystemState::RAMP_DOWN;
    if (jaEmOperacao) {
        estadoSistema = SystemState::RAMP_UP; // apenas ajuste de nível
        ligarXL4015();
        return;
    }

    // Nova sessão de ionização: reinicia o ciclo de inversão de polaridade
    msIonizacaoAcumulada = 0;
    cargaAcumuladaAh = 0.0f;
    correnteRampaPct = 0;

    if (bombaAuxAtiva) {
        desligarXL4015(); // a bomba executa o pré-fluxo antes de habilitar o XL4015
        ligarBombaAux();
        msInicioFaseBomba = millis();
        estadoSistema = SystemState::WAIT_PUMP_PRE;
        Serial.printf("[SEQ] Bomba ligada. Aguardando %us antes de ionizar...\n",
                      (unsigned)tempoPreFluxoS);
    } else {
        // Sem bomba auxiliar: inicia direto pela sondagem de sobrecorrente
        correnteAtualPct = IonizadorConfig::PROBE_PWM_PERCENT;
        msInicioProbe = millis();
        estadoSistema = SystemState::PROBING_OVERCURRENT;
        ligarXL4015();
    }
}

// Acumula tempo de ionização efetiva (para o ciclo de inversão de polaridade).
void atualizarTempoIonizacao() {
    unsigned long agora = millis();
    unsigned long delta = agora - msUltimoTickIonizacao;
    msUltimoTickIonizacao = agora;
    if (estadoSistema == SystemState::RUNNING && correnteAtualPct > 0 &&
        !emDeadTimeInversao && delta < 2000) {
        msIonizacaoAcumulada += delta;
        // Carga transferida (Ah) no sentido atual: I * dt(h)
        float cargaAh = sensorCorrenteA * (delta / 3600000.0f);
        cargaAcumuladaAh += cargaAh;
        // Contabilidade de cobre (Faraday): massa dissolvida real, com eficiência ajustável
        massaCuAcumuladaG += cargaAh * IonizadorConfig::CU_RELEASE_RATE_G_PER_AH * cuEficiencia;
        cuCargaDesdeMedidaAh += cargaAh;
        // Intervalo da limpeza periódica (modo Acompanha a Bomba): horas ionizadas
        horasDesdeLimpeza += delta / 3600000.0f;
    }
}

void atualizarRampaCorrente() {
    unsigned long agora = millis();
    bool avancarRampa = (agora - msUltimaRampa >= rampaPassoMs);
    if (avancarRampa) msUltimaRampa = agora;

    // --- Fases de sequenciamento da bomba (ionização sempre em zero) ---
    if (estadoSistema == SystemState::WAIT_PUMP_PRE) {
        aplicarSaidaPotencia(0);
        if (millis() - msInicioFaseBomba >= tempoPreFluxoS * 1000UL) {
            Serial.println("[SEQ] Atraso pre-ionizacao concluido. Sondando celula...");
            correnteAtualPct = IonizadorConfig::PROBE_PWM_PERCENT;
            msInicioProbe = millis();
            estadoSistema = SystemState::PROBING_OVERCURRENT;
            ligarXL4015();
        }
        return;
    }
    if (estadoSistema == SystemState::WAIT_PUMP_POST) {
        aplicarSaidaPotencia(0);
        if (millis() - msInicioFaseBomba >= tempoPospurgaS * 1000UL) {
            // Só desliga o relé se a FSM foi quem iniciou a bomba (msInicioFaseBomba != 0)
            // e a bomba não foi ligada por janela "somente bomba" da agenda.
            if (bombaLigada && !bombaLigadaPorAgenda && msInicioFaseBomba != 0) {
                desligarBombaAux();
            }
            estadoSistema = SystemState::OFF;
            Serial.println("[SEQ] Purga concluida. Sistema em Standby.");
        }
        return;
    }

    // --- Sondagem: corrente baixa antes de rampar (detecta curto E célula sem água) ---
    if (estadoSistema == SystemState::PROBING_OVERCURRENT) {
        correnteAtualPct = IonizadorConfig::PROBE_PWM_PERCENT;
        aplicarSaidaPotencia(correnteAtualPct);
        // Deteccao eletrica (SUBSTITUI O FLUXOSTATO): com potencia liberada e duty
        // de sondagem aplicado, compara a corrente medida com a ESPERADA - o menor
        // dos dois modelos disponiveis: (1) cadeia calibrada duty x pidINominalA
        // e (2) modelo resistivo duty x V/resistividadeMedia. Dispara
        // E_CELULA_SEMA_AGUA se a medida cair abaixo de 50% da esperada (celula
        // fora d'agua / circuito aberto). O limiar relativo nao dispara falso
        // positivo com celulas de alta resistencia; sem modelo confiavel
        // (limiar < 2 mA) a deteccao e simplesmente suspensa (fail-safe).
        if (!IonizadorConfig::MODO_CARACTERIZACAO_CELULA &&
            saidaPotenciaHabilitada && leituraSensorValida &&
            (millis() - msInicioProbe > 1000)) {
            float esperadaDutyA = ((float)IonizadorConfig::PROBE_PWM_PERCENT / 100.0f) * pidINominalA;
            float esperadaResistivaA = 0.0f;
            if (resistividadeMediaOhm > 0.5f && sensorTensaoV > 1.0f) {
                esperadaResistivaA = ((float)IonizadorConfig::PROBE_PWM_PERCENT / 100.0f) *
                                     (sensorTensaoV / resistividadeMediaOhm);
            }
            float esperadaProbeA = (esperadaResistivaA > 0.0f) ?
                                   ((esperadaDutyA < esperadaResistivaA) ? esperadaDutyA : esperadaResistivaA) :
                                   esperadaDutyA;
            float limiarProbeA = IonizadorConfig::PROBE_FALHA_FRACAO_ESPERADA * esperadaProbeA;
            if (limiarProbeA >= IonizadorConfig::PROBE_FALHA_LIMIAR_MIN_A &&
                sensorCorrenteA < limiarProbeA) {
                registrarFalha("E_CELULA_SEMA_AGUA", "Corrente muito abaixo da esperada na sondagem: celula sem agua ou circuito aberto");
                return;
            }
        }
        if (leituraSensorValida && sensorCorrenteA > protCorrenteMaxA) {
            registrarFalha("E_SHORT_CIRCUIT", "Sobrecorrente na sondagem inicial (possivel curto-circuito)");
            return;
        }
        if (millis() - msInicioProbe >= duracaoSondagemMs) {
            msInicioProbe = millis();
            estadoSistema = SystemState::WAIT_VOLTAGE_STABILIZATION;
        }
        return;
    }

    // --- Estabilização da tensão/corrente antes da rampa completa ---
    if (estadoSistema == SystemState::WAIT_VOLTAGE_STABILIZATION) {
        correnteAtualPct = IonizadorConfig::PROBE_PWM_PERCENT;
        aplicarSaidaPotencia(correnteAtualPct);
        if (millis() - msInicioProbe >= tempoEstabilizacaoMs) {
            Serial.println("[SEQ] Estabilizacao concluida. Iniciando rampa de ionizacao.");
            estadoSistema = SystemState::RAMP_UP;
        }
        return;
    }

    // --- Espera térmica: potência em zero até esfriar (rearme automático) ---
    if (estadoSistema == SystemState::OVERTEMP_HOLD) {
        correnteAtualPct = 0;
        aplicarSaidaPotencia(0);
        if (sensorTemperaturaC < IonizadorConfig::TEMP_AUTO_RESET_C_PADRAO) {
            if (modoTransicaoPendente) {
                correnteRampaPct = 0;
                pidResetar();
                estadoSistema = SystemState::OFF;
                return;
            }
            Serial.println("[TEMP] Temperatura abaixo do limiar de rearme. Retomando ionizacao.");
            digitalWrite(IonizadorConfig::PIN_LED_FALHA, LOW);
            correnteRampaPct = 0;
            pidResetar();
            estadoSistema = SystemState::RAMP_UP;
            ligarXL4015();
        }
        return;
    }

    // Inversão anti-desgaste: dispara ao atingir a CARGA ALVO (Ah) por sentido OU
    // o tempo máximo de ionização, o que vier primeiro — sempre com corrente efetiva
    // (não inverte com corrente em zero / intertravamento de fluxo).
    if (estadoSistema == SystemState::RUNNING && !emDeadTimeInversao && correnteAtualPct > 0 &&
        !limpezaSessaoAtiva &&
        (cargaAcumuladaAh >= alvoCargaAh || msIonizacaoAcumulada >= inversaoIntervaloSeg * 1000UL)) {
        emDeadTimeInversao = true;
        msInicioDeadTime = millis();
    }

    // Tratamento de Dead-Time de Inversão da Ponte H DRV8871
    if (emDeadTimeInversao) {
        // Reduz corrente a zero no LD24AJTA e desliga ambos os lados da ponte H
        correnteAtualPct = 0;
        aplicarSaidaPotencia(0);

        if (millis() - msInicioDeadTime >= deadTimeInversaoMs) {
            emDeadTimeInversao = false;
            polaridadeDireta = !polaridadeDireta; // Inverte o lado
            msIonizacaoAcumulada = 0;             // reinicia o ciclo de inversão
            cargaAcumuladaAh = 0.0f;              // zera a carga do sentido (equilíbrio)
        }
        return;
    }

    // A rampa atua no setpoint de corrente, nunca na saída PWM do PID.
    if (avancarRampa) {
        if (estadoSistema == SystemState::RAMP_UP || estadoSistema == SystemState::RUNNING) {
            if (correnteRampaPct < correnteTargetPct) {
                uint16_t proximo = (uint16_t)correnteRampaPct + rampaIncSubidaPct;
                correnteRampaPct = (proximo > correnteTargetPct) ? correnteTargetPct : (uint8_t)proximo;
            } else if (correnteRampaPct > correnteTargetPct) {
                correnteRampaPct = (correnteRampaPct - correnteTargetPct <= rampaIncDescidaPct)
                                   ? correnteTargetPct : (correnteRampaPct - rampaIncDescidaPct);
            }
        } else if (estadoSistema == SystemState::RAMP_DOWN) {
            correnteRampaPct = (correnteRampaPct <= rampaIncDescidaPct)
                               ? 0 : (correnteRampaPct - rampaIncDescidaPct);
        }
    }

    // Transições baseadas no setpoint de corrente interpolado, não no PWM de saída.
    if (estadoSistema == SystemState::RAMP_UP && correnteRampaPct == correnteTargetPct) {
        estadoSistema = SystemState::RUNNING;
    } else if (estadoSistema == SystemState::RAMP_DOWN && correnteRampaPct == 0) {
        correnteAtualPct = 0;
        pidResetar();
        aplicarSaidaPotencia(0);
        desligarXL4015();
        // Sequência de desligamento: ionização já em zero; purga a bomba antes de desligá-la.
        // No modo Acompanha a Bomba a purga vira timer de espera (a bomba é
        // externa e pode já ter sido desenergizada pelo timer/contator).
        if (bombaLigada || modoUsuario == ModoUsuario::ACOMPANHA_BOMBA || modoTransicaoPurgaPendente) {
            msInicioFaseBomba = millis();
            estadoSistema = SystemState::WAIT_PUMP_POST;
            Serial.println("[SEQ] Ionizacao desligada. Aguardando purga pos-ionizacao...");
        } else {
            estadoSistema = SystemState::OFF;
        }
    }

    // Malha fechada regula o setpoint já limitado pela rampa em ACOMPANHAMENTO,
    // subida e descida. correnteAtualPct contém apenas a saída PWM do controlador.
    bool cicloPidVenceu = (msUltimoPid == 0 || millis() - msUltimoPid >= IonizadorConfig::PID_UPDATE_MS);
    bool pidAtivo = pidPodeAtuar();
    if (pidAtivo && cicloPidVenceu) {
        correnteAtualPct = pidPasso(sensorCorrenteA);
    } else if (!pidAtivo) {
        pidResetar();
        if (estadoSistema == SystemState::RAMP_UP || estadoSistema == SystemState::RUNNING ||
            estadoSistema == SystemState::RAMP_DOWN) {
            correnteAtualPct = correnteRampaPct;
        }
    }

    aplicarSaidaPotencia(correnteAtualPct);
}
