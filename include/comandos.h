#pragma once
// ============================================================================
// COMANDOS — fronteira única entre a camada de apresentação (HTTP/API) e o
// estado de ATUAÇÃO do controle (potência, polaridade, bomba, limpeza, modo).
//
// Motivo de existir: hoje os handlers mutam estado do controle diretamente.
// Isso é aceitável com 1 task, mas impede a separação controle/rede, porque a
// task de rede escreveria nas mesmas variáveis que a malha de controle lê.
// Com este seam, o conjunto de transições que vêm de fora fica enumerado,
// auditável em um arquivo, e trocar "aplicar" por "enfileirar" no Nível 1 não
// exige tocar em nenhum handler.
//
// FORA do escopo (deliberado, ver docs/arquitetura-software.md §5):
//   - parâmetros de ajuste (ganhos do PID, tempos de bancada, rampa, inversão,
//     parâmetros de cobre/limpeza): escrita de palavra única, corrida benigna;
//   - dados de configuração (volume, agenda, senhas, Wi-Fi) e as chaves da NVS;
//   - sequência de corte do reset de fábrica (o SoC reinicia em seguida).
// ============================================================================
#include <Arduino.h>

enum class Cmd : uint8_t {
    AJUSTE_MANUAL,        // a = pct 0-100: assume o manual (alvo, modo, override da agenda)
    MODO_USUARIO,         // a = (uint8_t)ModoUsuario: seleciona e aplica o modo
    ALVO_CORRENTE,        // a = pct 0-100: apenas o alvo (compatibilidade /api/eng/pid)
    ALVO_ACOMPANHA,       // a = pct 0-100: alvo do modo "Acompanha a Bomba" (bancada)
    INVERTER_POLARIDADE,  // força dead-time de inversão (bancada)
    BOMBA_TOGGLE,         // alterna o relé da bomba auxiliar (botão manual)
    BOMBA,                // a = 0/1: acionamento direto, bypass da sequência (bancada)
    RESET_FALHA,          // aplica o reset seguro do latch FAULT
    PERIFERICO_TEMP,      // a = 0/1: sensor de temperatura ativo
    PERIFERICO_BOMBA,     // a = 0/1: bomba auxiliar habilitada
    POTENCIA_HABILITAR,   // a = 0/1: libera/bloqueia fisicamente a potência (bancada)
    LIMPEZA_INICIAR,      // a = (uint8_t)ModoOperacao origem, b = duração min (0 = manter)
    LIMPEZA_CANCELAR,     // encerra a limpeza única
    STROBE_LEDS,          // a = 0/1: strobe dos LEDs de bancada
    AGENDA_INICIAR,       // a = dia (0-6), b = slot: inicia a janela (só a partir do repouso)
    AGENDA_ENCERROU,      // janela terminou: alvo 0 + rampa de descida
    CORTE_SEGURO,         // corte imediato (reset de fábrica/reboot)
    OTA_MODO_SEGURO,      // corta saídas e suspende controle durante gravação OTA
    RESET_RESISTENCIA,    // zera a referência da linha de tendência de resistência (botão eletrodos)
    PID_RESET,            // reinicia estado interno do PID após alterar seus parâmetros
    TOTAL
};

// Registra a task CHAMADORA como a task de controle (dona da fila). Chamado no
// setup(), que roda no loopTask do Arduino — o mesmo que passa a ser o controle.
void comandosRegistrarTaskControle();

// Enfileira um comando. Retorna false se a fila estiver cheia (comando perdido —
// consultável em comandosDescartados()). NÃO aplica: use comandosExecutar().
bool comandosEnfileirar(Cmd tipo, uint8_t a = 0, uint8_t b = 0);

// Enfileira e espera (bounded) que a task de controle aplique o comando.
// Se quem chama já É a task de controle, aplica na hora. Retorna false no timeout.
bool comandosExecutarEAguardar(Cmd tipo, uint8_t a = 0, uint8_t b = 0, uint32_t timeoutMs = 100);

// Drena a fila aplicando cada comando na ordem de chegada.
// Fase 1 (1 task): chamada por comandosExecutar(). No Nível 1 passa a ser
// chamada exclusivamente pela task de controle.
bool comandosProcessar();

// Executa um comando: enfileira e aguarda o controle aplicar (Nível 1). O efeito
// segue síncrono para o handler, mas quem muta o estado é a task de controle.
void comandosExecutar(Cmd tipo, uint8_t a = 0, uint8_t b = 0);

// Quantos comandos foram descartados por fila cheia (diagnóstico).
uint16_t comandosDescartados();
