# Arquitetura de Software — Mapa de Módulos

> Mapa do código após a divisão do monolito (`src/main.cpp`, 3.527 linhas → 311 linhas).
> Complementa `docs/arquitetura.md`, que descreve o **comportamento** (FSM, proteções,
> limpeza 1:2:1); este documento descreve a **estrutura do código**.
> Branch: `v03_2`.

---

## 1. Regra geral

`src/main.cpp` contém **apenas a composição da aplicação**: `setup()` (ordem de
inicialização + carga da NVS) e `loop()` (tabela de cadências). Nenhuma lógica de
domínio mora nele.

Três contratos sustentam a divisão:

| Contrato | Onde | Regra |
|---|---|---|
| **Estado compartilhado** | `include/estado.h` + `src/estado.cpp` | Todo o estado mutável é declarado em `estado.h` (`extern`) e definido **uma única vez** em `estado.cpp`. Módulos nunca declaram estado próprio de nível global. |
| **Tipos e limiares** | `include/config.h` | `IonizadorConfig::*` (limiares, tempos, pinos) e as structs (`JanelaOperacao`, `RegistroFalhaAuditoria`, `RegistroCobre`, `PerifericosConfig`, `PpmCalculoResultado`). |
| **Independência de driver** | `include/hw_*.h` | Nenhum driver lê a FSM para decidir se aplica saída: quem chama informa. Ver Fase B (§5). |

---

## 2. Módulos

### Hardware (`hw_*`)

| Arquivo | Responsabilidade | Observações |
|---|---|---|
| `hw_gpio.cpp` | Estado elétrico seguro no boot: relé desligado, LEDs apagados, ADC do NTC com 12 bits/11 dB explícitos | `analogReadResolution` afeta o SoC inteiro — chamar só aqui |
| `hw_potencia.cpp` | LEDC (IN1/IN2/Buck/BuckFuturo), aplicação de potência, relé da bomba | **Dono único** dos canais LEDC. Invariante: flip de polaridade só com duty 0 (dead-time) |
| `hw_ina226.cpp` | I2C + INA226: init, leitura V/I, heartbeat de falhas, janela deslizante e recuperação por 9 pulsos de clock | **Dono único do barramento `Wire`** |
| `hw_ntc.cpp` | Conversão ratiométrica do NTC 10k (modelo Beta) | Função pura — testável no host |
| `sensores.cpp` | Orquestra as leituras a 10 Hz, EMA de resistividade, detecção de leitura congelada | Único lugar que grava `sensorTensaoV/CorrenteA/TemperaturaC` |

### Controle

| Arquivo | Responsabilidade |
|---|---|
| `fsm.cpp` | Sequenciamento da bomba (pré-fluxo/purga), sondagem de célula seca, estabilização, rampa, dead-time de inversão anti-desgaste e acionamento do PID: `solicitarInicioIonizacao`, `atualizarTempoIonizacao`, `atualizarRampaCorrente` |
| `pid.cpp` | Malha fechada de corrente (`pidPasso`, `pidPodeAtuar`, `pidResetar`), anti-windup em ±100/Ki |
| `protecoes.cpp` | Verificação a 100 ms de sobrecorrente/sobre-subtensão/térmica, latch de FAULT com corte imediato, reset seguro, histórico circular de auditoria |
| `limpeza.cpp` | Sessão 1:2:1 (25 % → 50 % invertido → 25 %), polaridade final garantida, aborto por intertravamento, purga periódica, **balanceamento de eletrodo devido** (`proximoEletrodoLimpezaDireta`, alternância só após sucesso, persistido em NVS via `lim_pol_dir`) |
| `modos.cpp` | Acompanha a Bomba / Agendado + Função Manual separada (ativável em qualquer modo) (`nomeModoUsuario`, `aplicarModoUsuario`) |

### Serviços

| Arquivo | Responsabilidade |
|---|---|
| `agenda.cpp` | 7 dias × 6 janelas, avaliação a 1 s, histerese de "janela consumida" por override manual, parser JSON tolerante |
| `tempo_ntp.cpp` | NTP, sincronização pelo cliente web e relógio interno com fallback offline |
| `rede.cpp` | Watchdog inteligente (15 min–48 h, cessa acima de 48 h, inativo em AP puro) e gestão do AP |
| `persistencia.cpp` | Reset de fábrica pelo botão no boot (único `prefs.clear()`) |
| `horimetro.cpp` | Horas de ionização efetiva + flush da NVS a cada 10 min |
| `cobre.cpp` | Modelo Faraday (1,185 g/Ah), decaimento diário, histórico de medições |
| `eng.cpp` | Strobe de LEDs de bancada (`#if FIRMWARE_ENGENHARIA`) |

### Web (`web_base` + `rotas_*`)

| Arquivo | Rotas |
|---|---|
| `web_base.cpp` | Instância do `WebServer`, HTTP Basic (`autenticado`), anti-CSRF (`origemConfiavel`), `jsonBufferEstatico[1536]` e a **composição** `setupServidorWeb()` |
| `rotas_estado.cpp` | `/`, `/engenharia`, `/api/estado`, `/api/diagnostico/config`, `/api/reset` |
| `rotas_manual.cpp` | `/api/volume`, `/api/choque` (compat, internamente `LIMPEZA`), `/api/perifericos`, `/api/manual/pwm` (Função Manual), `/api/modo` (ACOMPANHA_BOMBA / AGENDADO), `/api/manual/polaridade`¹, `/api/manual/bomba` (LIGA/DESLIGA BOMBA separado) |
| `rotas_semanal.cpp` | `/api/semanal` (GET/POST) |
| `rotas_config.cpp` | `/api/ppm/calcular`, `/api/auth/senha`, `/api/wifi/scan`, `/api/wifi/config`, `/api/wifi/ap` |
| `rotas_cobre.cpp` | `/api/cobre/{status,registrar,historico,exportar.csv}` |
| `rotas_auditoria.cpp` | `/api/i2c/reset`¹, `/api/auditoria/falhas`, `/api/auditoria/exportar.csv` |
| `rotas_eng.cpp` | Todo `/api/eng/*` e `/api/teste/*`¹ (corpo inteiro sob `#if FIRMWARE_ENGENHARIA`) |

¹ rotas de bancada, guardadas por `#if FIRMWARE_ENGENHARIA` (mesma cobertura do
arquivo original; reconstruída e validada após a divisão).

`include/web_pages.h` (páginas em PROGMEM) é incluído **apenas** por `rotas_estado.cpp` —
incluí-lo em todos os módulos multiplicaria o tempo de build sem necessidade.
`scripts/regen-previews.mjs` continua válido: o conteúdo das páginas não mudou.

---

## 3. Cadências do `loop()`

O loop é cooperativo e não-bloqueante; cada etapa se auto-limita por `millis()`. Ordem
atual (mantida igual à do monolito original):

| Etapa | Módulo | Cadência | Observação |
|---|---|---|---|
| `server.handleClient()` | web_base | a cada iteração | **sem rate-limit** — é o ponto que pode bloquear o loop (ver §5) |
| `atualizarLeiturasSensores()` | sensores | 100 ms | INA226 com média de 16 (~23 ms de conversão) |
| `atualizarTempoIonizacao()` | fsm | a cada iteração | integra Ah, cobre e horas de limpeza |
| `atualizarRampaCorrente()` (+ PID) | fsm / pid | `rampaPassoMs` = 50 ms | mesma cadência da rampa e do dead-time |
| `verificarProtecoes()` | protecoes | 100 ms | sobrecorrente/sobretensão/térmica |
| `atualizarLimpeza()` / `verificarLimpezaPeriodica()` | limpeza | a cada iteração | |
| `acumularHorimetro()` | horimetro | 1 s (+ NVS a cada 600 s) | |
| `gerenciarConectividadeRede()` / `gerenciarAP()` | rede | a cada iteração | LED de status pisca por `millis()` |
| `gerenciarHorario()` / `atualizarAgendaSemanal()` | tempo_ntp / agenda | 1 s (`AGENDA_CHECK_MS`) | |
| `atualizarStrobeLeds()` | eng | a cada iteração | só em bancada |
| `esp_task_wdt_reset()` | — | 30 s (`WATCHDOG_HW_TIMEOUT_S`) | alimentado no fim do loop |

Ponto aberto conhecido: o PID roda a 20 Hz consumindo amostra que só é renovada a
10 Hz (duas atuações por amostra). Não foi alterado — ver Fase D.

---

## 4. Histórico da divisão

| Fase | Conteúdo | Estado |
|---|---|---|
| A1 | `estado`, `util_json`, `web_base` | concluída |
| A2 | `hw_gpio`, `hw_potencia`, `hw_ina226`, `hw_ntc` | concluída |
| A3 | `sensores`, `pid`, `protecoes`, `fsm` | concluída |
| A4 | `limpeza`, `cobre`, `horimetro`, `rede`, `tempo_ntp`, `agenda`, `modos`, `persistencia`, `eng` | concluída |
| A5 | `rotas_*` (47 rotas em 7 arquivos) + composição em `web_base` | concluída |
| A6 | `main.cpp` reduzido a `setup()` + `loop()` | concluída |
| B | Drivers sem política embutida + invariante de potência nomeada (ver §5) | concluída |
| C | Dono único da NVS (68 pontos de escrita) em `persistencia` | pendente |
| D | Nível 1: 2 tasks (controle no core 1, rede no core 0) | concluída |

**Método**: as fases A1–A6 foram movimentações mecânicas — o texto das funções foi
recortado do arquivo original por âncora e escrito nos módulos sem alteração de lógica
(byte-exato). Os guards `#if FIRMWARE_ENGENHARIA` foram reconstruídos a partir da
posição original das diretivas e os 28 arquivos verificados quanto a balanceamento de
`#if`/`#endif`.

---

## 5. Próximas fases (pendentes)

**Fase B — concluída (escopo revisado).** Três mudanças, todas preservando
comportamento:

1. **O driver do INA226 não decide mais política de falha.** `lerINA226()` devolve
   `LeituraINA` (`OK` / `RECUPERADA` / `FALHA` / `FALHA_PERSISTENTE`) e o latch de
   `E_I2C_FAILURE` passou para `sensores.cpp`, logo após a chamada. O driver deixou de
   incluir `protecoes.h`.
2. **Invariante de potência nomeada.** `saidaPotenciaBloqueada()` concentra as seis
   condições que impedem aplicar potência. `aplicarSaidaPotencia()` a reavalia por
   conta própria — decisão deliberada de manter a checagem no atuador como defesa em
   profundidade: um chamador com bug nunca aplica corrente com sensor inválido.
3. **O PID recebe a medida.** `pidPasso(float medidaA)` — o controlador não lê mais
   `sensorCorrenteA` por conta própria; a entrada é explícita.

**Duas coisas que a Fase B originalmente previa e que eu deliberadamente NÃO fiz:**

- **Não** troquei a checagem interna de `aplicarSaidaPotencia()` por um parâmetro
  `permitido` do chamador: isso transferiria a garantia de segurança para fora do
  atuador e transformaria uma redundância protetiva em dependência de disciplina de
  quem chama. O acoplamento aqui é defesa em profundidade legítima (como os pull-downs
  de 10 kΩ no hardware).
- **Não** removi o acoplamento `limpeza ↔ FSM` (`atualizarLimpeza()` mexendo em
  `estadoSistema`): a sessão 1:2:1 é comando de controle de potência e vive no mesmo
  domínio. O acoplamento que de fato atrapalha o Nível 1 é o **cross-task** (NVS na
  web, handlers mutando estado do controle), e esse é resolvido por C + fila de
  comandos.

**Seam de comando — concluído (Fase 1 do Nível 1).** `include/comandos.h` +
`src/comandos.cpp` passaram a ser a **fronteira única** entre a camada HTTP e o
estado de atuação do controle. Os handlers não mutam mais `correnteTargetPct`,
`estadoSistema`, `modoUsuario`, polaridade, bomba, habilitação de potência nem
periféricos: pedem por `comandosExecutar(Cmd::X, a, b)`.

Estado atual (1 task): `comandosExecutar()` **enfileira e drena na hora**, então o
efeito continua síncrono — vários handlers respondem lendo o estado logo depois da
mudança, e isso é preservado. A fila existe de verdade (ring de 8, sem alocação,
com contador de descartes) para que o split em tasks só precise trocar **quem
drena**: no Nível 1, a task de controle chama `comandosProcessar()` e
`comandosExecutar()` deixa de drenar. Nenhum handler muda.

Ficaram **fora** do seam, deliberadamente: parâmetros de ajuste (ganhos do PID,
tempos, rampa, inversão, cobre, parâmetros de limpeza) — escrita de palavra única,
corrida benigna com o controle; dados de configuração e chaves da NVS; e a
sequência de corte do reset de fábrica (o SoC reinicia em seguida).

**Fase C — dono único da NVS.** Existem 68 pontos de `prefs.*` espalhados (a maioria em
`rotas_*.cpp`). Escrita em NVS é operação de flash (dezenas de ms, trava o cache dos dois
cores) e não é reentrante entre tasks. Centralizar em `persistencia` com flag sujo + flush
periódico é pré-requisito para mover a web para outra task.

**Fase D — snapshot.** `estado.h` já centraliza o estado, então **não** vale agregar tudo
num struct (mudaria toda referência do projeto sem ganho). O que falta é uma função que
produza uma cópia POD do estado para publicação entre tasks (sensores + setpoints), que é
o que o Nível 1 (2 tasks: controle no core 1, rede no core 0) exige.

---

## 6. Nível 1 — Separação em duas tasks

| Task | Core | Prioridade | Conteúdo |
|---|---|---|---|
| **Controle** (`loopTask`) | 1 | 1 | fila de comandos, sensores, FSM/PID, proteções, dead-time, limpeza, horímetro, WDT |
| **Rede** (`taskRede`) | 0 | 2 | `handleClient()`, Wi-Fi/watchdog de rede, AP, NTP, agenda, flush da NVS; fora do TWDT porque o HTTP síncrono pode esperar clientes lentos |

O motivo: antes, um POST lento (página grande, celular com sinal ruim) ou uma
escrita de flash rodavam no mesmo laço das proteções. Agora o controle tem o core 1
só para si; a rede vive no core 0, junto do Wi-Fi/lwIP.

**Contrato entre as tasks**

- **Pedidos**: a rede nunca muta estado de controle — usa `comandos.h`.
  `comandosExecutar()` enfileira e **espera** (bounded, 100 ms) a task de controle
  aplicar, então o efeito segue síncrono para o handler, mas quem muta é o controle.
  `comandosEnfileirar()` (usado pelo agendador, que roda na rede) não espera.
- **Leituras**: telemetria é lida direto das variáveis — palavra única, leitura
  atômica, defasagem ≤ 1 amostra (100 ms). **Não há snapshot POD**: decisão
  consciente. Todas as decisões de segurança vivem no controle; o snapshot compraria
  apenas consistência de exibição ao custo de reescrever ~30 pontos de leitura nas
  rotas.
- **Autoridade**: as pré-condições de segurança são revalidadas **dentro do
  comando**, no controle — não desativar o sensor de temperatura com potência ativa,
  acionamento direto da bomba só em repouso, liberar potência só sem FAULT, manual só
  sem limpeza/falha. As checagens nas rotas passaram a ser só mensagem amigável.
- **NVS**: só a task de rede grava. O controle marca sujo (`nvsMarcarSujo()`); a
  rede grava (`nvsFlushSeSujo()`).
- **Relógio**: NTP é usado quando há conexão STA com acesso à internet. Pela API
  autenticada, o cliente web também pode sincronizar o ESP32 com seu próprio
  relógio quando o NTP não estiver sincronizado; o epoch e a última sincronização são
  persistidos na NVS. Após reiniciar, o relógio restaurado pode estar atrasado
  pelo tempo sem energia e a interface o identifica como restaurado. Um ajuste
  pode iniciar ou interromper uma janela da agenda; a interface apenas avisa e
  não bloqueia a alteração.
- **WDT (30 s)**: as duas tasks se inscrevem e alimentam.

### Corridas conhecidas (estreitas, não-safety)

1. **`agendaSemanal`**: o POST `/api/semanal` escreve o array enquanto o controle
   pode lê-lo em `Cmd::AGENDA_INICIAR`. Consequência: alvo de corrente de uma janela
   errado — e apenas se o usuário salvar a agenda no exato instante do início de uma
   janela. **Correção planejada**: parsear em buffer de *staging* e copiar para o
   array vivo sob `portMUX` curto (nunca segurar o lock durante o parse, que leva ms).
2. **`historicoFalhas`**: o controle grava um registro enquanto a web lê
   (`/api/auditoria/falhas`). Consequência: uma linha malformada na exibição. Mesma
   correção: publicar o índice ao final da gravação e ler por cópia.

---

## 7. Regras para código novo

1. **Nunca** declarar estado global em módulo: use `estado.h`.
2. `Wire` e LEDC têm **dono único** (`hw_ina226`, `hw_potencia`); outro módulo pede, não escreve.
3. NVS só por `persistencia` (após a Fase C); nunca em ISR.
4. Nada de `delay()` em módulo de controle — use `millis()`/`vTaskDelayUntil`.
5. Rotas novas entram no `rotas_*.cpp` do domínio + `registrarRotas*()` correspondente;
   rota de bancada fica sob `#if FIRMWARE_ENGENHARIA`.
6. `web_pages.h` só em quem serve HTML.

---

## 8. Reavaliação dos Modos de Operação — planejado para v05.1

> Este documento descreve o estado atual. As mudanças abaixo estão **planejadas** em
> `docs/plano_reavaliacao_modos_operacao.md` e ainda não foram implementadas no código.

### 8.1 Modos de operação principais

`ModoUsuario` passa a ter apenas dois valores:

| Valor | Comportamento |
|---|---|
| `ACOMPANHA_BOMBA` | Segue a bomba externa (opto GPIO 33). GPIO 33 ativo aciona ionização; inativo encerra via `RAMP_DOWN`. |
| `AGENDADO` | Opera apenas nas janelas semanais habilitadas. GPIO 33 é ignorado. |

O valor `MANUAL` deixa de existir como modo principal. A **Função Manual** (ionização e/ou bomba) é uma função separada que pode ser ativada em qualquer um dos dois modos acima.

### 8.2 Função Manual

- Pode ser ligada em `ACOMPANHA_BOMBA` ou `AGENDADO`.
- Botão Iniciar Manual: mantém a lógica atual — se `configPerifericos.bomba_aux_ativa` estiver selecionado na aba Config, liga **Ionizador + Bomba** juntos.
- Novo botão separado **LIGA BOMBA / DESLIGA BOMBA**: aciona só o relé GPIO 26, independente do ionizador.
- Prioridade sobre janela de agenda ativa: a janela vira "consumida" (mecanismo existente). Ao desligar a Manual, a agenda **não** retoma naquela janela; aguarda a próxima.

### 8.3 Troca para Acompanha Bomba

- Desliga a Função Manual de Ionização e o botão separado de Bomba.
- Se uma **Limpeza** estiver ativa: termina a limpeza primeiro, depois:
  - GPIO 33 inativo → desliga tudo, aguarda GPIO ativar.
  - GPIO 33 ativo → mantém ionização ativa enquanto GPIO estiver ativo.

### 8.4 Limpeza (ex-CHOQUE)

- `ModoOperacao::CHOQUE` renomeado para `LIMPEZA`.
- Continua na ABA Manual como função separada, com prioridade sobre "Acompanha" e "Agendado".
- Mutuamente exclusiva com a Função Manual (lógica já existente).

### 8.5 Agenda — janela "Somente Bomba"

- Novo campo `bomba_sem_ionizacao` em `JanelaOperacao` (`include/config.h`).
- Checkbox por janela na UI (`web_pages.h`). Só ativo se "acionar BOMBA" selecionado na aba Config.
- Janela aberta com este campo: relé liga, corrente 0, sem sequência de ionização. Fechamento desliga o relé.
- Conflito com ionização em curso: **coexistem** (bomba e ionização funcionam simultâneo).

### 8.6 Arquivos impactados (planejados)

`include/estado.h`, `src/estado.cpp`, `include/config.h`, `include/modos.h`, `src/modos.cpp`,
`src/agenda.cpp`, `src/comandos.cpp`, `src/fsm.cpp`, `src/rotas_manual.cpp`,
`src/rotas_semanal.cpp`, `include/web_pages.h`. Sem criar arquivos novos. Sem alterar previews HTML.
