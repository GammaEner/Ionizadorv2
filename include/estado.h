#pragma once
// ============================================================================
// ESTADO GLOBAL COMPARTILHADO — Ionizador Smart V1
// Único ponto de declaração do estado mutável da aplicação. As DEFINIÇÕES
// (e os valores iniciais) ficam em src/estado.cpp; aqui só o contrato que os
// módulos compartilham. Nenhuma lógica de aplicação pertence a este header.
// ============================================================================

#include <Arduino.h>
#include <Preferences.h>
// Bibliotecas C usadas pelos módulos (snprintf, strstr, strtol): declaradas aqui
// para que nenhum módulo dependa de includes implícitos do core.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "config.h"

// Modo de operação escolhido pelo usuário (persistido na NVS).
enum class ModoOperacao {
    MANUAL,
    SEMANAL,
    CHOQUE
};

// Modo de operação escolhido pelo usuário (persistido na NVS). É separado de
// ModoOperacao, que é apenas o rótulo da ORIGEM da run atual (auditoria/limpeza).
enum class ModoUsuario {
    ACOMPANHA_BOMBA, // default: segue a energização (timer externo em paralelo)
    AGENDADO,        // opera apenas nas janelas semanais habilitadas
    MANUAL           // opera somente por comando manual explícito
};

enum class SystemState {
    BOOT_WAIT,
    OFF,
    WAIT_PUMP_PRE,
    RUNNING,
    RAMP_UP,
    RAMP_DOWN,
    WAIT_PUMP_POST,
    OVERTEMP_HOLD,
    PROBING_OVERCURRENT,
    WAIT_VOLTAGE_STABILIZATION,
    FAULT
};

// --- Persistência e credenciais ---
extern Preferences prefs;
extern String apiSenha;
extern char apSenha[64];
extern bool apLigado;

// --- Núcleo de estado da FSM ---
extern SystemState estadoSistema;
extern ModoOperacao modoAtivo;
extern ModoUsuario modoUsuario;

// Sanidade dos canais LEDC de potencia (IN1/IN2/Buck): false se algum falhou no
// attach no boot - bloqueia a aplicacao de potencia (nunca operar com canal morto)
extern bool ledcPotenciaOk;

// Flag de Saída Física de Potência (Dry-Run Seguro Inicial)
extern bool saidaPotenciaHabilitada;

// --- Sensores ---
extern float sensorTensaoV;
extern float sensorCorrenteA;
extern float sensorTemperaturaC;
extern float resistividadeOhm;
extern float resistividadeMediaOhm;
extern float divergenciaResistividadePct;
extern bool alarmeResistividadeDivergente;

// Resistência por polaridade (EMA independente por lado do eletrodo)
extern float resistividadeMediaDiretaOhm;
extern float resistividadeMediaReversaOhm;
extern float deltaPolaridadePct;
extern bool alarmePolaridadeDivergente;

// Calibração automática da linha de tendência (primeira inicialização)
extern bool resistividadeCalibrado;
extern unsigned long msIonizacaoParaCalibracao;

extern bool leituraSensorValida;

// Detecção de dados obsoletos / leitura congelada do INA226
extern float ultimaTensaoConfiavel;
extern float ultimaCorrenteConfiavel;
extern unsigned long msUltimaMudancaSensor;
extern unsigned long msUltimaLeituraValida;
extern bool potenciaEstavaAtiva;

// Diagnóstico de barramento I2C instável (janela deslizante)
extern uint16_t amostrasJanelaI2C;
extern uint16_t falhasJanelaI2C;
extern unsigned long msInicioJanelaI2C;

// Flags de Sensores Opcionais e Periféricos Independentes
extern bool sensorTempHabilitado;
extern bool sensorTempInvalido;

// Configuração de periféricos COMUM aos modos Manual e Semanal
extern PerifericosConfig configPerifericos;

// I2C Heartbeat (INA226) & Recuperação de Barramento
extern uint8_t falhasConsecutivasI2C;

// Identidade do INA226 lida no boot (diagnóstico da página de Engenharia)
extern uint16_t inaManufacturerId;
extern bool inaIdentificadoNoBoot;

// --- Parâmetros de tempo e rampa (NVS; padrões de fábrica em produção) ---
extern uint32_t tempoPreFluxoS;
extern uint32_t tempoPospurgaS;
extern uint32_t duracaoSondagemMs;
extern uint32_t tempoEstabilizacaoMs;
extern uint32_t deadTimeInversaoMs;
extern uint8_t  rampaIncSubidaPct;
extern uint8_t  rampaIncDescidaPct;
extern uint16_t rampaPassoMs;

// Corrente estimada pelo modelo da célula (card de Engenharia)
extern float correnteEstimadaA;

// --- Controlador PID de corrente (malha fechada) ---
extern float pidKp;
extern float pidKi;
extern float pidKd;
extern float pidINominalA;
extern float pidIntegral;
extern float pidErroAnterior;
extern unsigned long msUltimoPid;

#if FIRMWARE_ENGENHARIA
// Teste A/B de bancada: suspende o PID (malha aberta) sem tocar nos ganhos.
extern bool pidMalhaAbertaTeste;

// Strobe dos LEDs de status/falha (teste de saídas na bancada, não-bloqueante)
extern bool engStrobeAtivo;
extern bool engStrobeFase;
extern unsigned long msUltimoStrobe;
#endif

// Parâmetros de resistência da célula (ajustáveis em Engenharia, persistidos na NVS)
extern float resistenciaAlphaMedia;
extern float resistenciaLimiarDivPct;
extern float resistenciaLimiarDeltaPolPct;
extern float resistenciaTempoCalibH;

// --- Balanceamento de limpeza (1:2:1 por eletrodo) ---
// Qual eletrodo deve ser limpo na próxima execução BEM-SUCEDIDA.
// true = polaridade direta (eletrodo A); false = reversa (eletrodo B).
// Persistido na NVS para sobreviver a reinício/queda de energia.
extern bool proximoEletrodoLimpezaDireta;

// --- Limpeza de eletrodos (1:2:1) ---
extern bool modoLimpezaAtivo;
extern bool modoManualAtivo;
extern uint8_t limpezaDuracaoMin;
extern unsigned long msInicioLimpeza;
extern ModoOperacao modoOrigemLimpeza;
extern float limpezaInomA;
extern uint8_t purgaJanelaMin;
extern uint8_t purgaModo;

// Sessão efetiva 1:2:1 (inicia quando o sistema entra em RUNNING)
extern bool limpezaSessaoAtiva;
extern uint8_t limpezaFase;
extern uint8_t limpezaFasePendente;
extern bool limpezaAguardandoFlip;
extern bool limpezaPolaridadeInicial;
extern bool limpezaOrigemManual;
extern bool limpezaPararAoTerminar;
extern bool limpezaRestaurarAposFlip;
extern uint32_t limpezaFase1Ms, limpezaFase2Ms, limpezaFase3Ms;
extern uint32_t limpezaSessaoTotalMs;
extern unsigned long msInicioFaseLimpeza;
extern bool limpezaPendAgenda;
extern bool limpezaPendManual;
extern int8_t limpezaUltimoDia;

// --- Modo "Acompanha a Bomba" e limpeza periódica (persistidos na NVS) ---
extern uint8_t modoAcompanhaCorrentePct;
extern float limpezaIntervaloHoras;
extern float horasDesdeLimpeza;

// --- Histerese da agenda: janela "consumida" por override manual ---
extern int8_t agendaJanelaConsumidaDia;
extern int8_t agendaJanelaConsumidaSlot;

// --- Ponte H / controle de corrente contínua ---
extern bool polaridadeDireta;
extern bool emDeadTimeInversao;
extern unsigned long msInicioDeadTime;

// Inversão automática anti-desgaste: TEMPO DE IONIZAÇÃO acumulado + carga alvo
extern uint32_t inversaoIntervaloSeg;
extern float alvoCargaAh;
extern float cargaAcumuladaAh;
extern unsigned long msIonizacaoAcumulada;
extern unsigned long msUltimoTickIonizacao;

extern uint8_t correnteTargetPct;
extern uint8_t correnteAtualPct;
extern uint8_t potenciaManualPct;

// --- Horímetro e Dimensionamento ---
extern float horasAtivasIonizacao;
extern uint32_t volumePiscinaLitros;
extern bool volumeDefinido;
extern unsigned long msUltimoAcumuloHorimetro;

// --- Dosagem de Cobre: modelo Faraday + decaimento + histórico de medições ---
extern float cuEficiencia;
extern float cuDecaimentoPctDia;
extern float massaCuAcumuladaG;
extern float cuCargaDesdeMedidaAh;
extern float ppmUltimaMedida;
extern uint32_t cuMedidaEpoch;
extern uint32_t cuMedidaUptime;
extern RegistroCobre historicoCobre[IonizadorConfig::CU_HISTORICO_MAX];
extern uint8_t cuHistInd, cuHistTotal;

// --- Intertravamento de Bomba Auxiliar (GPIO 26 - Active-Low) ---
extern bool bombaLigada;
extern unsigned long msInicioFaseBomba;
extern unsigned long msInicioProbe;

// --- Temporizações Não-Bloqueantes ---
extern unsigned long msInicioBoot;
extern unsigned long msUltimaRampa;
extern unsigned long msUltimaLeituraSensores;
extern unsigned long msUltimoLoopProtecoes;
extern unsigned long msUltimoSalvamentoNVS;

// --- Watchdog de Rede Refinado ---
extern bool jaConectouRoteadorAlgumaVez;
extern unsigned long msUltimaConexaoOk;
extern unsigned long msInicioDesconexao;
extern unsigned long msQuedaAcumulada;

// --- Horário e agenda semanal (NTP + relógio interno) ---
extern unsigned long msUltimoSalvamentoHorario;
extern unsigned long msUltimaChecagemAgenda;
extern int8_t agendaDiaAtivo;
extern int8_t agendaJanelaAtiva;
extern bool agendaRodando;
extern unsigned long msUltimaTentativaReconexao;
extern bool watchdogSuspensoPorTempo;

// --- Registro de Falha Ativa ---
extern const char* codigoFalhaAtiva;
extern const char* mensagemFalhaAtiva;

// --- Histórico Circular de Falhas para Auditoria ---
extern RegistroFalhaAuditoria historicoFalhas[IonizadorConfig::MAX_HISTORICO_FALHAS];
extern uint8_t indiceHistoricoFalhas;
extern uint8_t totalFalhasRegistradas;

// --- Programação Semanal: 7 Dias x 6 Janelas ---
extern JanelaOperacao agendaSemanal[7][IonizadorConfig::MAX_JANELAS_POR_DIA];
