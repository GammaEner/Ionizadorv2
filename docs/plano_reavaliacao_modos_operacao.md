# Plano — Reavaliação dos Modos de Operação (Ionizador Smart V1 / v05.1)

**Status:** APENAS PLANEJAMENTO. Nenhum arquivo de código foi alterado.  
**Autor:** agente Pi (Acode) — a pedido do usuário ("planejar somente, não alterar").  
**Base:** código atual em `src/` + `include/` (FSM, agenda, modos, comandos, rotas, estado).  
**Documentos afetados:** `docs/plano_reavaliacao_modos_operacao.md`, `docs/arquitetura-software.md`.

---

## 1. Contexto — como está hoje

### 1.1 Modos existentes (`include/estado.h`)

| Tipo | Enum | Valores | Uso |
|---|---|---|---|
| Origem da run | `ModoOperacao` | `MANUAL`, `SEMANAL`, `CHOQUE` | rótulo de auditoria/limpeza; persistido |
| Escolha do usuário | `ModoUsuario` | `ACOMPANHA_BOMBA`, `AGENDADO`, `MANUAL` | modo de operação principal + persistido em `modo_user` |

### 1.2 Fluxo atual resumido

- `aplicarModoUsuario()` (`src/modos.cpp`): trata cada um dos 3 modos. Em `ACOMPANHA_BOMBA` inicia ionização sem relé (bomba externa); em `AGENDADO` abre janela se houver; em `MANUAL` fica em repouso aguardando comando.
- Controle manual ionizador: `POST /api/manual/pwm` → `Cmd::AJUSTE_MANUAL` → define `potenciaManualPct`, `modoManualAtivo = true`, `correnteTargetPct`, marca a janela da agenda como "consumida" e chama `solicitarInicioIonizacao(...)`. Com `pwm = 0` desliga (`RAMP_DOWN` + histerese).
- Bomba manual: `POST /api/manual/bomba` → `Cmd::BOMBA_TOGGLE` → `ligarBombaAux()` / `desligarBombaAux()` (relé GPIO 26, active-low). Independente do ionizador.
- Bomba auxiliar na FSM: `solicitarInicioIonizacao(bombaAuxAtiva)` com `configPerifericos.bomba_aux_ativa` controla pré-fluxo (`WAIT_PUMP_PRE`) e pós-purga (`WAIT_PUMP_POST`) via relé.
- Agenda: 7 dias × 6 janelas (`JanelaOperacao`: `habilitada`, `hora_inicio`, `minuto_inicio`, `hora_fim`, `minuto_fim`, `potencia_pwm`), avaliada a 1 s, histerese de "janela consumida" por override manual.
- Limpeza 1:2:1 é mutuamente exclusiva com `modoManualAtivo`.

### 1.3 O que o plano muda (sem tocar em proteções, PID, cobre, limpeza 1:2:1, sensores)

Apenas a camada de modos/agenda/comandos e o estado associado. Sem criar arquivos novos. Sem alterar arquivos de preview HTML.

---

## 2. Decisões tomadas (consolidadas)

| Item | Decisão |
|------|---------|
| **Modos principais** | Apenas `ACOMPANHA_BOMBA` e `AGENDADO`. `MANUAL` removido como modo principal. |
| **Função Manual** | Não é modo separado; é uma função ativável em qualquer um dos dois modos principais. |
| **Botão Iniciar Manual** | Mantém a lógica atual: se "Bomba" selecionado na aba Config (`configPerifericos.bomba_aux_ativa`), liga **Ionizador + Bomba** juntos. |
| **Botão separado Bomba** | Novo botão **LIGA BOMBA / DESLIGA BOMBA** aciona só o relé GPIO 26, independente do ionizador. |
| **Limpeza (ex-CHOQUE)** | Renomear `ModoOperacao::CHOQUE` → `LIMPEZA`. Limpeza continua na ABA Manual como função separada, com prioridade sobre "Acompanha" e "Agendado", seguindo mesma lógica de acionamento manual. |
| **Janela "Somente Bomba"** | Checkbox por janela no modo Agendado. Só ativo se "acionar BOMBA" selecionado na aba Config. |
| **Conflito janela somente bomba + ionização** | Coexistem (bomba e ionização podem funcionar simultâneo). |
| **UI** | Alterações apenas em `web_pages.h`. Não alterar previews HTML. Não criar arquivos novos. |
| **Persistência Manual NVS** | Item em aberto — manter comportamento atual (não persistir função manual entre reinícios, começa desligada). |

---

## 3. Regras do modo Acompanha Bomba (definidas pelo usuário)

### 3.1 Modo Agendado → GPIO 33 ignorado
Quando `modoUsuario == AGENDADO`, a entrada do opto GPIO 33 é **ignorada**. A ionização só acontece por janela de agenda.

### 3.2 Modo Acompanha Bomba → GPIO 33 aciona ionização
Quando `modoUsuario == ACOMPANHA_BOMBA` e a entrada do GPIO 33 está ativa (bomba externa energizada), o sistema inicia a ionização (sem acionar o relé, pois a bomba é externa). Borda de descida da bomba externa encerra via `RAMP_DOWN`.

### 3.3 Troca para Acompanha Bomba → desliga Função Manual
Se o usuário trocar o modo principal para `ACOMPANHA_BOMBA`:
- A **Função Manual de Ionização** é desligada (`modoManualFuncaoAtiva = false`, `correnteTargetPct = 0` se nada mais estiver ativo).
- O **botão separado de Bomba** (LIGA/DESLIGA BOMBA) também é desligado (relé desligado, se não houver outra razão para mantê-lo ligado).

### 3.4 Troca para Acompanha Bomba com Limpeza ativa → termina limpeza primeiro
Cenário: sistema em `AGENDADO`, Limpeza em execução. Usuário troca para `ACOMPANHA_BOMBA`:

| Sub-caso | Condição do GPIO 33 | Ação |
|----------|---------------------|------|
| **3.4.1** | Inativo | Termina a limpeza, desliga tudo (ionização e bomba), entra em espera. Aguarda a entrada do GPIO 33 ativar para iniciar Acompanha Bomba. |
| **3.4.2** | Ativo | Termina a limpeza, depois mantém a **ionização ativa** enquanto o GPIO 33 permanecer ativo (comportamento normal do Acompanha Bomba). |

---

## 4. Requisitos detalhados

### Req 1 — Dois modos de operação principais: Acompanha Bomba e Agendado

`ModoUsuario` passa a ter apenas dois valores:

```cpp
enum class ModoUsuario {
    ACOMPANHA_BOMBA, // segue a bomba externa (opto GPIO 33)
    AGENDADO,        // opera apenas nas janelas semanais habilitadas
};
```

`aplicarModoUsuario()` deixa de ter o caso `MANUAL`.  
`ModoOperacao` (rótulo de origem da run): `CHOQUE` renomeado para `LIMPEZA` (manter `MANUAL`, `SEMANAL`, `LIMPEZA`).

### Req 2 — Função Manual (não é modo separado)

Introduzir estado de função manual independente do modo principal:

```cpp
bool modoManualFuncaoAtiva = false;   // função manual ligada/desligada
uint8_t potenciaManualPct = 100;      // nível já existente
```

- Pode ser ligada com o usuário em `ACOMPANHA_BOMBA` ou `AGENDADO`.
- Enquanto ativa, define `correnteTargetPct` e assume o controle da ionização.
- Desligar (pwm = 0 ou botão dedicado) desfaz `correnteTargetPct` e libera o controle de volta para o modo principal.
- Em `ACOMPANHA_BOMBA`: manual sobrepõe a corrente alvo enquanto a bomba externa estiver energizada.
- Em `AGENDADO`: manual sobrepõe a janela aberta.

### Req 3 — Prioridade da função manual sobre janela ativa; agenda retoma na PRÓXIMA janela

1. **Prioridade:** se uma janela de agenda está ativa e o usuário liga a função manual, a manual vence: `correnteTargetPct` = nível manual, `agendaRodando = false`, janela marcada como **consumida**.
2. **Não retoma a janela consumida:** ao desligar a função manual, a agenda NÃO volta na janela atual; aguarda a próxima janela habilitada.
3. **Liberação por troca para Acompanha Bomba:** conforme seção 3.3 e 3.4 acima.

### Req 4 — Bomba separada do Ionizador (manual)

- Botão Iniciar Manual: mantém lógica atual (Ionizador + Bomba se `bomba_aux_ativa` selecionado na Config).
- Novo botão separado **LIGA BOMBA / DESLIGA BOMBA**: aciona só o relé GPIO 26, independente do ionizador.
- Segurança: bomba manual não aceita se `FAULT`; não interfere na sequência de pré-fluxo/purga da FSM quando `bomba_aux_ativa` comanda a sequência.

### Req 5 — Modo Agendado: opção SOMENTE bomba, sem ionização, por janela

**Mudança em `include/config.h`:**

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

- JSON da agenda ganha campo tolerante: `"bomba_sem_ion": true` (ausente = false).
- GET/POST `/api/semanal` expõem o novo campo.
- Só ativo se `configPerifericos.bomba_aux_ativa` selecionado na aba Config.

**Tempo de execução (`src/agenda.cpp`):**
- Janela comum: `iniciarJanelaAgenda()` como hoje.
- Janela "somente bomba": ao abrir, `ligarBombaAux()`, marca `bombaLigadaPorAgenda = true`, `correnteTargetPct` = 0, **não** chama `solicitarInicioIonizacao()`. Ao fechar, `desligarBombaAux()` se `bombaLigadaPorAgenda`.
- Conflito com ionização em curso: **coexistem** (bomba liga e não desliga enquanto houver ionização).

### Req 6 — Limpeza (ex-CHOQUE) renomeada para LIMPEZA

- `ModoOperacao::CHOQUE` → `ModoOperacao::LIMPEZA` em todo o código.
- Limpeza continua na ABA Manual como função separada, com prioridade sobre "Acompanha" e "Agendado".
- Limpeza bloqueia Função Manual (mutuamente exclusivo, já existente).
- Regras da seção 3.4 se aplicam ao trocar para Acompanha Bomba com limpeza ativa.

---

## 5. Mudanças propostas por arquivo (edições, sem arquivos novos)

### `include/estado.h` + `src/estado.cpp`
- `ModoUsuario`: remover `MANUAL` (manter `ACOMPANHA_BOMBA`, `AGENDADO`).
- `modoManualAtivo` → redefinir como `modoManualFuncaoAtiva` (função manual ativa em qualquer modo principal).
- `ModoOperacao::CHOQUE` → `LIMPEZA`.
- Novo flag: `bool bombaLigadaPorAgenda;` (bomba ligada por janela "somente bomba").
- `JanelaOperacao` (em `config.h`): adicionar `bool bomba_sem_ionizacao;`.

### `include/config.h`
- Struct `JanelaOperacao`: novo campo `bomba_sem_ionizacao`.

### `include/modos.h` + `src/modos.cpp`
- `aplicarModoUsuario()`: remover caso `MANUAL`; manter `ACOMPANHA_BOMBA` e `AGENDADO`.
- Ao entrar em `ACOMPANHA_BOMBA`: desligar função Manual e botão separado de Bomba (seção 3.3).
- Ao entrar em `ACOMPANHA_BOMBA` com limpeza ativa: aplicar regras da seção 3.4 (terminar limpeza primeiro, depois comportamento por GPIO 33).

### `src/agenda.cpp`
- `iniciarJanelaAgenda(dia, slot)`: ler `j.bomba_sem_ionizacao`; se true e bomba habilitada → `ligarBombaAux()`, `bombaLigadaPorAgenda = true`, sem `solicitarInicioIonizacao`.
- `atualizarAgendaSemanal()`: ao fechar janela "somente bomba" → `desligarBombaAux()` se `bombaLigadaPorAgenda`; limpar flag.
- Parser `parsearAgendaJSON`: ler novo campo tolerante (ausente = false).
- Histerese de janela consumida mantida para override manual.

### `src/comandos.cpp`
- `Cmd::AJUSTE_MANUAL`: `a > 0` liga função manual; `a == 0` desliga função manual (`RAMP_DOWN` se nada mais ativo), NÃO retoma janela consumida.
- `Cmd::MODO_USUARIO`: aceitar apenas `ACOMPANHA_BOMBA` / `AGENDADO`; ao entrar em `ACOMPANHA_BOMBA`, desligar função manual e botão bomba separado (seção 3.3); aplicar regras de limpeza ativa (seção 3.4).
- `Cmd::BOMBA` (novo parâmetro 0/1 ou reutilizar `BOMBA_TOGGLE`): liga/desliga relé manualmente, independente do ionizador, com guard de FAULT e de sequência FSM em curso.
- `Cmd::LIMPEZA_INICIAR` (antes `CHOQUE`): renomear internamente.

### `src/fsm.cpp`
- `atualizarRampaCorrente()`: em `WAIT_PUMP_POST`, desligar bomba apenas se `bombaLigada` && !`bombaLigadaPorAgenda` (não desligar bomba acionada por janela "somente bomba" ou botão separado).

### `src/rotas_manual.cpp`
- `POST /api/modo`: aceitar apenas `"ACOMPANHA_BOMBA"` / `"AGENDADO"`.
- `POST /api/manual/pwm`: continuar `Cmd::AJUSTE_MANUAL` (ativar/desativar função manual).
- `POST /api/manual/bomba`: expor liga/desliga separado do relé.
- Resposta JSON: incluir `funcao_manual_ativa`, `modo`, `bomba_ligada`, `bomba_por_agenda`.
- `POST /api/choque`: manter para compatibilidade, internamente refere-se a `LIMPEZA`.

### `src/rotas_semanal.cpp`
- GET/POST `/api/semanal`: incluir campo `bomba_sem_ion` na serialização e aceitá-lo no parser.

### `include/web_pages.h`
- UI: remover seletor de 3º modo; adicionar toggle "Função Manual (Ionizador)" e botão separado "LIGA BOMBA / DESLIGA BOMBA"; página da agenda adicionar checkbox "Somente bomba" por janela.
- Não alterar arquivos de preview HTML.

---

## 6. Critérios de aceitação (testes funcionais planejados)

1. **Modos principais:** apenas `ACOMPANHA_BOMBA` e `AGENDADO` em `/api/modo`.
2. **Manual sobre Agendado:** janela aberta + ativar manual → corrente alvo = nível manual; janela consumida; desligar manual não retoma janela.
3. **Manual sobre Acompanha Bomba:** manual ativa + bomba externa desenergizada → manual controla corrente; borda de subida da bomba externa → ionização segue Acompanha Bomba.
4. **Troca para Acompanha Bomba:** desliga Função Manual e botão Bomba separado.
5. **Troca para Acompanha Bomba + Limpeza ativa + GPIO inativo:** termina limpeza, desliga tudo, aguarda GPIO.
6. **Troca para Acompanha Bomba + Limpeza ativa + GPIO ativo:** termina limpeza, mantém ionização enquanto GPIO ativo.
7. **Bomba separada:** botão bomba liga/desliga relé com ionizador desligado e ligado (coexistem).
8. **Janela somente bomba:** relé liga, corrente 0, sem ionização; fechamento desliga relé. Só se "acionar bomba" na Config.
9. **GPIO 33 ignorado em Agendado:** entrada do opto não dispara nada no modo Agendado.
10. **Segurança:** `FAULT` desliga tudo; Limpeza bloqueia Manual; pré-fluxo/pós-purga respeitados.

---

## 7. Atualização dos documentos de projeto (.md)

### `docs/arquitetura-software.md`
- Atualizar seção "Modos do usuário": remover `MANUAL` de `ModoUsuario`; documentar "Função Manual" como função separada ativável em qualquer modo.
- Atualizar seção "Limpeza de Eletrodos": renomear referência de `CHOQUE` para `LIMPEZA`.
- Atualizar seção "Cadências do loop" se houver impacto nas regras de GPIO 33 no modo Agendado.
- Adicionar nota sobre `bomba_sem_ionizacao` no struct `JanelaOperacao`.
- Atualizar seção "Fronteira de comandos" se `Cmd::MODO_USUARIO` e `Cmd::AJUSTE_MANUAL` mudarem de semântica.

### `docs/plano_reavaliacao_modos_operacao.md`
- Este documento já contém o plano completo consolidado.

---

## 8. Riscos e intertravamentos conhecidos

- **Propriedade do relé:** bomba ligada por janela "somente bomba" + modo Acompanha Bomba querendo iniciar ionização (pré-fluxo com relé) → risco de desligamento precoce. Mitigação: flag `bombaLigadaPorAgenda` e `WAIT_PUMP_POST` condicional.
- **Histerese vs. Req 3:** mecanismo de "janela consumida" deve ser revisado para não suprimir janelas além da desejada.
- **Boot autônomo:** `BOOT_WAIT` de 5 min chama `aplicarModoUsuario(true)` só em `ACOMPANHA_BOMBA`; revisar se `AGENDADO` entra direto em `OFF`/standby.
- **Transição com limpeza ativa:** encerrar limpeza antes de ativar Acompanha Bomba pode deixar o sistema em estado indefinido por curto período; garantir que `encerrarSessaoLimpeza()` seja chamada antes de `aplicarModoUsuario()`.

---

## 9. Próximos passos (após aprovação)

1. Atualizar `docs/arquitetura-software.md` refletindo as decisões deste plano.
2. Implementar em ordem: estado → config → modos → agenda → comandos → fsm → rotas → UI.
3. Cada mudança sem alterar lógica das proteções/PID/limpeza; validar compilação PlatformIO.
4. Testes funcionais pelos critérios da seção 6.

---

**Arquitetura de referência:** `docs/arquitetura-software.md`, `docs/arquitetura.md`, `include/estado.h`, `src/{modos,agenda,comandos,fsm,limpeza}.cpp`, `include/config.h`.