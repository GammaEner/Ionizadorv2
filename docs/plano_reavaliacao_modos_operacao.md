# Plano — Reavaliação dos Modos de Operação (Ionizador Smart V1 / v05.1)

**Status:** APENAS PLANEJAMENTO. Nenhum arquivo de código foi alterado.  
**Autor:** agente Pi (Acode) — a pedido do usuário ("planejar somente, não alterar").  
**Base:** código atual em `src/` + `include/` (FSM, agenda, modos, comandos, rotas, estado).

---

## 1. Contexto — como está hoje

### 1.1 Modos existentes (`include/estado.h`)

| Tipo | Enum | Valores | Uso |
|---|---|---|---|
| Origem da run | `ModoOperacao` | `MANUAL`, `SEMANAL`, `CHOQUE` | rótulo de auditoria/limpeza; persistido |
| Escolha do usuário | `ModoUsuario` | `ACOMPANHA_BOMBA`, `AGENDADO`, `MANUAL` | modo de operação principal + persistido em `modo_user` |

### 1.2 Fluxo atual resumido

- `aplicarModoUsuario()` (`src/modos.cpp`): trata cada um dos 3 modos. Em `ACOMPANHA_BOMBA` inicia ionização sem relé (bomba externa); em `AGENDADO` abre janela se houver; em `MANUAL` fica em repouso aguardando comando.
- Controle manual ionizador: `POST /api/manual/pwm` → `Cmd::AJUSTE_MANUAL` → define `potenciaManualPct`, `modoManualAtivo = true`, `correnteTargetPct`, marca a janela da agenda como "consumida" (`registrarJanelaConsumidaAgora`) e chama `solicitarInicioIonizacao(...)`. Com `pwm = 0` desliga (`RAMP_DOWN` + histerese).
- Bomba manual: `POST /api/manual/bomba` → `Cmd::BOMBA_TOGGLE` → `ligarBombaAux()` / `desligarBombaAux()` (relé GPIO 26, active-low). Independente do ionizador, mas hoje existe fora da "função Manual" unificada.
- Bomba auxiliar na FSM: `solicitarInicioIonizacao(bombaAuxAtiva)` com `configPerifericos.bomba_aux_ativa` controla pré-fluxo (`WAIT_PUMP_PRE`) e pós-purga (`WAIT_PUMP_POST`) via relé.
- Agenda: 7 dias × 6 janelas (`JanelaOperacao`: `habilitada`, `hora_inicio`, `minuto_inicio`, `hora_fim`, `minuto_fim`, `potencia_pwm`), avaliada a 1 s, histerese de "janela consumida" por override manual (`agendaJanelaConsumidaDia/Slot`), `AGENDA_HISTERESE_S = 30 s`.
- Limpeza 1:2:1 é mutuamente exclusiva com `modoManualAtivo`.

### 1.3 O que o plano precisa mudar (sem tocar em proteções, PID, cobre, limpeza 1:2:1, sensores)

Apenas a camada de modos/agenda/comandos e o estado associado.

---

## 2. Requisitos e decisões de design propostas

### Req 1 — Dois modos de operação principais: Acompanha Bomba e Agendado

**Mudança:** `ModoUsuario` passa a ter apenas dois valores:

```cpp
enum class ModoUsuario {
    ACOMPANHA_BOMBA, // segue a bomba externa (opto GPIO 33)
    AGENDADO,        // opera apenas nas janelas semanais habilitadas
};
```

O valor `MANUAL` deixa de existir como modo principal. `aplicarModoUsuario()` deixa de ter o caso `MANUAL` (fica em repouso/standby como já acontece hoje para AGENDADO sem janela).

`ModoOperacao` (rótulo de origem da run, usado por limpeza/auditoria) é deixado como está (`MANUAL`, `SEMANAL`, `CHOQUE`) — fora do escopo desta reavaliação, exceto se o usuário quiser renomear `CHOQUE` → `LIMPEZA` (decisão aberta, item A).

### Req 2 — Manual não é modo separado; é uma função ativável em qualquer um dos dois modos principais

**Mudança:** introduzir um estado de função manual independente do modo principal:

```cpp
bool modoManualFuncaoAtiva = false;   // a "função manual" ligada/desligada
uint8_t potenciaManualPct = 100;      // nível já existente
```

- A função pode ser ligada com o usuário em `ACOMPANHA_BOMBA` ou `AGENDADO`.
- Enquanto ativa, define `correnteTargetPct` e assume o controle da ionização (mesma transição de `Cmd::AJUSTE_MANUAL` de hoje).
- Desligar a função (pwm = 0 ou botão dedicado) desfaz o `correnteTargetPct` e libera o controle de volta para o modo principal.

**Efeito no modo principal:**
- `ACOMPANHA_BOMBA`: manual sobrepõe a corrente alvo enquanto a bomba externa estiver energizada. Borda de descida da bomba externa ainda encerra via `RAMP_DOWN`.
- `AGENDADO`: manual sobrepõe a janela aberta (ver Req 3).

### Req 3 — Prioridade da função manual sobre janela ativa; agenda retoma na PRÓXIMA janela

Regras:

1. **Prioridade:** se uma janela de agenda está ativa e o usuário liga a função manual, a manual vence: `correnteTargetPct` = nível manual, `agendaRodando = false`, e a janela em curso é marcada como **consumida** (mecanismo já existente: `agendaJanelaConsumidaDia/Slot` + `registrarJanelaConsumidaAgora()`).
2. **Não retoma a janela consumida:** ao desligar a função manual, a agenda NÃO volta na janela atual; aguarda a próxima janela habilitada (comportamento já parcialmente presente hoje via `agendaJanelaConsumida*`).
3. **Liberação também por entrada de Acompanha Bomba:** quando o sistema recebe a entrada de Acompanha Bomba (interpretação em aberto, item B — borda do opto GPIO 33 ou troca do modo principal para `ACOMPANHA_BOMBA`), a função manual é desligada automaticamente e o controle passa para o modo Acompanha Bomba; a agenda retoma na próxima janela (ou não retoma enquanto o modo for Acompanha Bomba, já que `atualizarAgendaSemanal()` só comanda em `AGENDADO`).

**Nota sobre histerese existente:** hoje `registrarHistereseManual()` já suprime a próxima janela quando o manual termina perto do início dela. Esse mecanismo deve continuar servindo ao Req 3.

### Req 4 — Função para acionar a BOMBA separadamente do IONIZADOR (manual)

Objetivo: ligar/desligar o relé da bomba (GPIO 26) sem iniciar sequência de ionização.

**Estado atual parcial (manter e integrar):** `/api/manual/bomba` → `Cmd::BOMBA_TOGGLE` já existe; `ligarBombaAux()` / `desligarBombaAux()` já existem em `src/hw_potencia.cpp`.

Duas opções a avaliar (decisão em aberto, item C):

| Opção | Descrição |
|---|---|
| **4.1** | A função Manual tem **dois botões independentes**: um para Ionizador (liga/desliga + nível %) e um para Bomba (liga/desliga relé). Controles totalmente separados. |
| **4.2** | A função Manual controla Ionizador **e** Bomba conforme a aba de Configuração (`configPerifericos.bomba_aux_ativa`), e deixa **um botão separado só para Bomba**. |

**Recomendação de plano:** adotar o modelo **4.1** como base (botões separados, já parcialmente implementados) e integrá-los sob a mesma "função Manual" da UI. A opção 4.2 fica como alternativa se o usuário preferir acoplamento com a aba Configuração.

Regras de segurança para o controle manual da bomba:
- Bomba manual só é aceita se o sistema não estiver em `FAULT` (reutilizar guard existente).
- Se `configPerifericos.bomba_aux_ativa` for true e a FSM estiver em sequência de pré-fluxo/purga (`WAIT_PUMP_PRE` / `WAIT_PUMP_POST`), o botão manual da bomba não interfere na sequência do relé (ou é recusado — item D).
- Feedback de tensão da bomba (`E_BOMBA_SEM_TENSAO`) continua valendo para relé comandado pelo sistema.

### Req 5 — Modo Agendado: opção de acionar SOMENTE a bomba, sem ionização, por janela

**Mudança no modelo de janela (`include/config.h`):**

```cpp
struct JanelaOperacao {
    bool habilitada;
    bool bomba_sem_ionizacao;   // NOVO: só bomba, sem ionização
    uint8_t hora_inicio;
    uint8_t minuto_inicio;
    uint8_t hora_fim;
    uint8_t minuto_fim;
    uint8_t potencia_pwm;       // ignorado quando bomba_sem_ionizacao == true
};
```

- A opção só fica ativa se "acionar BOMBA" estiver selecionado (item E: gate global `configPerifericos.bomba_aux_ativa` ou um novo campo por janela — decisão em aberto).
- JSON da agenda ganha campo, ex: `"bomba_sem_ion": true` (parser tolerante, ausente = false).
- GET/POST `/api/semanal` expõem o novo campo.

**Comportamento em tempo de execução (`src/agenda.cpp`):**

- Janela comum (`bomba_sem_ionizacao == false`): `iniciarJanelaAgenda()` como hoje (pré-fluxo → ionização se `bomba_aux_ativa`).
- Janela "somente bomba":
  - Ao abrir: se `configPerifericos.bomba_aux_ativa` (ou gate selecionado) → `ligarBombaAux()` e marca `bombaLigadaPorAgenda = true` (novo flag de rastreio de propriedade); `correnteTargetPct` mantido em 0; **não** chama `solicitarInicioIonizacao()`; sem sequência de ionização.
  - Ao fechar: `desligarBombaAux()` apenas se `bombaLigadaPorAgenda` for true; limpa o flag.
- Conflito: se janela "somente bomba" abrir enquanto há ionização manual ou de outra janela ativa — decisão em aberto (item F): (a) liga bomba de qualquer caso (bomba e ionização podem coexistir) e desliga só se não houver ionização em curso; ou (b) rejeita/adía.

**Adaptação da FSM (`src/fsm.cpp`):** quando a bomba for ligada pela agenda fora da sequência de ionização, `aplicarSaidaPotencia` não é chamada (corrente 0) e o `WAIT_PUMP_POST` da FSM não deve desligar uma bomba que não iniciou via FSM. Rastrear por meio de `bombaLigadaPorAgenda` ou semelhante.

---

## 3. Mudanças propostas por arquivo (plano, sem edição)

### `include/estado.h` + `src/estado.cpp`
- `ModoUsuario`: remover `MANUAL` (manter `ACOMPANHA_BOMBA`, `AGENDADO`).
- Manter `modoManualAtivo`? Redefinir: passa a significar "função Manual (ionizador) ativa" em qualquer modo principal. Nome sugerido: `modoManualFuncaoAtiva` para não confundir com o modo antigo.
- Novo flag: `bool bombaLigadaPorAgenda;` (rastreia bomba ligada por janela "somente bomba").
- `JanelaOperacao` (em `config.h`): adicionar `bool bomba_sem_ionizacao;`.

### `include/config.h`
- Struct `JanelaOperacao`: novo campo `bomba_sem_ionizacao`.
- Novos defaults/limiares se necessário (ex.: gate de "acionar bomba").

### `include/modos.h` + `src/modos.cpp`
- `aplicarModoUsuario()`: remover caso `MANUAL`; manter `ACOMPANHA_BOMBA` e `AGENDADO`.
- No caso `AGENDADO`, ao iniciar janela, respeitar `bomba_sem_ionizacao` (delegar para `agenda.cpp`).
- Função auxiliar para ativar/desativar a função manual (ligada ao comando `AJUSTE_MANUAL`).

### `src/agenda.cpp`
- `iniciarJanelaAgenda(dia, slot)`: ler `j.bomba_sem_ionizacao`; se true e bomba habilitada → `ligarBombaAux()`, `bombaLigadaPorAgenda = true`, sem `solicitarInicioIonizacao`.
- `atualizarAgendaSemanal()`: ao fechar uma janela que era "somente bomba" → `desligarBombaAux()` se `bombaLigadaPorAgenda`; limpar flag.
- Parser `parsearAgendaJSON`: ler novo campo tolerante (ausente = false).
- Histerese de janela consumida continua valendo para override manual.

### `src/comandos.cpp`
- `Cmd::AJUSTE_MANUAL`: `a > 0` liga a função manual (`modoManualFuncaoAtiva = true`, `correnteTargetPct = a`, marca janela consumida se em AGENDADO); `a == 0` desliga a função manual (`RAMP_DOWN` se nada mais estiver ativo), NÃO retoma janela consumida.
- `Cmd::MODO_USUARIO`: aceitar apenas `ACOMPANHA_BOMBA` / `AGENDADO`; ao entrar em `ACOMPANHA_BOMBA`, desligar a função manual (Req 3, liberação por entrada de Acompanha Bomba).
- `Cmd::BOMBA_TOGGLE` (ou novo `Cmd::BOMBA_ACIONAR a=0/1`): liga/desliga relé manualmente, independente do ionizador, com guard de FAULT e de sequência FSM em curso.

### `src/fsm.cpp`
- `solicitarInicioIonizacao()`: inalterado (continua sequenciando bomba+ionização).
- `atualizarRampaCorrente()`: em `WAIT_PUMP_POST`, desligar bomba apenas se `bombaLigada` && !`bombaLigadaPorAgenda` (ou equivalente), para não desligar bomba acionada por janela "somente bomba".

### `src/rotas_manual.cpp`
- `POST /api/modo`: aceitar apenas `"ACOMPANHA_BOMBA"` / `"AGENDADO"`.
- `POST /api/manual/pwm`: continuar chamando `Cmd::AJUSTE_MANUAL` (agora interpreta como "ativar/desativar função manual").
- `POST /api/manual/bomba`: continuar `Cmd::BOMBA_TOGGLE` (ou expor liga/desliga explícito).
- Resposta JSON: incluir `funcao_manual_ativa`, `modo`, `bomba_ligada`, `bomba_por_agenda`.

### `src/rotas_semanal.cpp`
- GET/POST `/api/semanal`: incluir campo `bomba_sem_ion` na serialização e aceitá-lo no parser (já tolerante em `agenda.cpp`).
- Validação: janela `bomba_sem_ionizacao == true` exige `bomba_aux_ativa` selecionado (gate — item E).

### `include/web_pages.h` (frontend)
- Atualizar página de controle: remover seletor de 3º modo; adicionar toggle "Função Manual (Ionizador)" e botão separado "Bomba"; página da agenda adicionar checkbox "Somente bomba" por janela. (Escopo de UI a confirmar com o usuário.)

---

## 4. Decisões em aberto — precisam da sua confirmação antes de implementar

| Item | Pergunta | Opções |
|---|---|---|
| **A** | Renomear `ModoOperacao::CHOQUE` → `LIMPEZA` (consistência com a tela)? | Sim / Não (deixar legado) |
| **B** | "Entrada de Acompanha Bomba" que libera a manual (Req 3) é: borda do opto GPIO 33 (bomba externa energizada) **ou** troca do modo principal para `ACOMPANHA_BOMBA`? | Borda opto / Troca de modo / Ambos |
| **C** | Escolha entre opção 4.1 (dois botões separados) e 4.2 (integrado na aba Configuração + botão bomba separado)? | 4.1 / 4.2 / Híbrido |
| **D** | Botão manual da bomba enquanto FSM está em pré-fluxo/purga (`WAIT_PUMP_PRE`/`WAIT_PUMP_POST`): recusar ou ignorar? | Recusar (409) / Ignorar / Permitir |
| **E** | Gate da janela "somente bomba": chave global `configPerifericos.bomba_aux_ativa` (aba Configuração) ou campo próprio por janela? | Global / Por janela |
| **F** | Janela "somente bomba" aberta com ionização manual/agendada em curso: liga bomba de qualquer forma e desliga apenas se sem ionização, ou rejeita? | Coexistir / Rejeitar |
| **G** | Persistir `modoManualFuncaoAtiva` na NVS entre reinícios? | Sim / Não (começa desligado) |
| **H** | Mudanças na `web_pages.html` estão em escopo agora ou só firmware? | Sim / Não |

---

## 5. Critérios de aceitação (testes funcionais planejados)

1. **Modos principais:** apenas `ACOMPANHA_BOMBA` e `AGENDADO` aparecem em `/api/modo`; selecionar qualquer um persiste em `modo_user`.
2. **Manual sobre Agendado:** com janela aberta e ionização da agenda em curso, ativar função manual (pwm > 0) → corrente alvo vira o nível manual; janela marcada consumida; `agendaRodando = false`. Desligar manual → nada retoma naquela janela; próxima janela habilitada inicia normalmente.
3. **Manual sobre Acompanha Bomba:** função manual ativa + bomba externa desenergizada → manual controla corrente; borda de subida da bomba externa → ionização segue modo Acompanha Bomba (sem relé).
4. **Liberação por Acompanha Bomba:** conforme item B, a entrada de Acompanha Bomba desliga a função manual e agenda retoma na próxima janela.
5. **Bomba separada:** botão bomba liga/desliga relé GPIO 26 com ionizador desligado (`correnteTargetPct = 0`) e com ionizador ligado (ambos funcionam simultâneo).
6. **Janela somente bomba:** em Agendado, janela com `bomba_sem_ionizacao` aberta → relé liga, corrente 0, sem sequência de ionização; fechamento → relé desliga. Só funciona se "acionar bomba" selecionado (item E).
7. **Segurança:** `FAULT` desliga tudo (ionizador e bomba); Limpeza 1:2:1 bloqueia função manual; pré-fluxo e pós-purga respeitados quando bomba aux comanda a sequência.
8. **Compatibilidade:** parser da agenda ignora `bomba_sem_ion` ausente (agendas antigas continuam válidas).

---

## 6. Riscos e intertravamentos conhecidos

- **Propriedade do relé:** se a bomba for ligada por janela "somente bomba" e, ao mesmo tempo, uma janela comum ou modo Acompanha Bomba quiser iniciar ionização (pré-fluxo com relé), há risco de desligamento precoce. Mitigação: flag `bombaLigadaPorAgenda` e `WAIT_PUMP_POST` condicional (item de implementação).
- **Histerese vs. Req 3:** o mecanismo de "janela consumida" existe, mas deve ser revisado para garantir que não suprime janelas além da desejada quando a manual é ligada/desligada repetidamente.
- **Boot autônomo:** `BOOT_WAIT` de 5 min chama `aplicarModoUsuario(true)` só em `ACOMPANHA_BOMBA`; revisar se com o novo modelo o `AGENDADO` entra direto em `OFF`/standby (já acontece hoje).
- **UI vs. backend:** qualquer novo botão na página exige alteração em `web_pages.h`; o plano de firmware não depende disso.

---

## 7. Próximos passos (após sua aprovação do plano)

1. Confirmar itens A–H (decisões em aberto).
2. Implementar em ordem: estado → config → modos → agenda → comandos → fsm → rotas → UI.
3. Cada mudança sem alterar lógica das proteções/PID/limpeza; validar compilação PlatformIO.
4. Testes funcionais pelos critérios da seção 5.

---

**Arquitetura de referência:** `docs/arquitetura-software.md`, `docs/arquitetura.md`, `include/estado.h`, `src/{modos,agenda,comandos,fsm,limpeza}.cpp`, `include/config.h`.