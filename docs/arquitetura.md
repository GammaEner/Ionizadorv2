# Arquitetura do Firmware — Ionizador Smart V1

> Documento técnico de referência da arquitetura de software do firmware ESP32.
> Baseado no código de `src/main.cpp`, `include/config.h` e `include/web_pages.h`.

---

## 1. Visão Geral

| Item | Detalhe |
|------|---------|
| **MCU** | ESP32 DevKit 38 pinos (Arduino-ESP32 core 3.x) |
| **Topologia** | Corrente Contínua pura (PWM 20 kHz no **LD24AJTA — apenas protótipo**; futuro: conversor Buck dedicado, modelo a definir — alternativa provável **MP1584EN**) + Inversão estática 0 Hz na Ponte H DRV8874PWPR |
| **Sensores** | INA226 (tensão/corrente high-side, shunt 10 mΩ, I2C 400 kHz), NTC 10k opcional (ADC1 GPIO 32) + **NTC terminal lado seco (GPIO 34, fluxo indireto — v1.2)** + **opto PC817 detecção de bomba 110/220 VAC (GPIO 33 — v1.2)** — conversão ratiométrica Beta (B=3950 K padrão, **validar em bancada**) |
| **Atuadores** | **LD24AJTA (corrente — protótipo temporário)**, DRV8874PWPR (polaridade), Relé bomba aux. (active-low), LEDs status/falha |
| **Conectividade** | Wi-Fi STA + AP fallback, mDNS `ionizador.local`, API HTTP Basic Auth, WebServer embarcado |
| **Persistência** | Preferences (NVS): Wi-Fi, senha API/AP, agenda, volume, PID, tempos, calibrações, histórico Cu |
| **Watchdogs** | Task WDT (30 s), Rede refinado (15 min–48 h, cessa >48 h, inativo em AP) |
| **Segurança** | Zero strapping pins em acionamento, pull-downs 10k externos, dry-run default, latch FAULT, bloqueio por falha LEDC (E_LEDC_INIT), liberação de potência auditável (só Engenharia) |

---

## 2. Máquina de Estados (FSM) — Não-Bloqueante

```
BOOT_WAIT (300 s autônomo sem Internet)
    │
    ▼
OFF ◄──────────────────────────────────────────────┐
    │                                              │
    ▼                                              │
WAIT_PUMP_PRE (pre-fluxo 0–600 s)                  │
    │                                              │
    ▼                                              │
PROBING_OVERCURRENT (5% duty, 200–30 000 ms)       │
    │  • Corrente ≈ 0 → E_CELULA_SEMA_AGUA         │
    │  • Sobrecorrente → E_SHORT_CIRCUIT           │
    ▼                                              │
WAIT_VOLTAGE_STABILIZATION (200–30 000 ms)         │
    │                                              │
    ▼                                              │
RAMP_UP (1% a cada 50 ms, ajustável)               │
    │                                              │
    ▼                                              │
RUNNING ──┬──► RAMP_DOWN (alvo 0%) ──► WAIT_PUMP_POST ──► OFF
          │
          ├─► INVERSÃO (carga Ah alvo OU tempo máx)
          │       dead-time 500 ms (corrente 0, Hi-Z)
          │       inverte polaridade, zera carga/tempo
          │
          ├─► OVERTEMP_HOLD (temp > 60°C) ──► auto-reset < 50°C
          │
          └─► FAULT (latch: I2C, freeze, sobrecorrente, tensão, temp, célula seca)
                  └─► Reset só via botão/API + confirmação segurança
```

**Estados de potência zero**: `OFF`, `WAIT_PUMP_PRE`, `WAIT_PUMP_POST`, `OVERTEMP_HOLD`, `FAULT`, `PROBING*`, `WAIT_VOLTAGE*`, `RAMP_DOWN` (até 0%), dead-time inversão.

---

## 3. Controle de Corrente (PID Malha Fechada)

- **Loop**: chamado a cada `RAMP_STEP_MS` (padrão 50 ms) em `RUNNING`
- **Setpoint efetivo**: `sp_A = (targetPct / 100) × I_nominal` (padrão 1.2 A)
- **Durante limpeza**: `sp_A = LIMPEZA_INOM_A` (padrão 1.5 A)
- **Saída**: duty 0–100% → LEDC canal BUCK_CTRL (GPIO 25, 20 kHz)
- **Anti-windup**: integral limitado a `±100/Ki`
- **Ganhos padrão**: Kp=40 %/A, Ki=10 %/(A·s), Kd=0
- **Persistência**: NVS (só firmware engenharia expõe ajuste)
- **Teste A/B**: flag `pidMalhaAbertaTeste` (só engenharia) suspende PID

---

## 4. Inversão Anti-Desgaste (Ponte H DRV8874PWPR)

| Gatilho | Ação |
|---------|------|
| `cargaAcumuladaAh >= INVERSAO_CARGA_ALVO_AH` (padrão 1.0 Ah) | Inicia dead-time |
| `msIonizacaoAcumulada >= INVERSAO_INTERVALO_PADRAO_S` (padrão 3600 s) | Inicia dead-time |
| **Dead-time** | Corrente 0 no LD24AJTA, IN1=IN2=0 (Hi-Z), espera 2000 ms |
| **Pós dead-time** | Inverte `polaridadeDireta`, zera `cargaAcumuladaAh` e `msIonizacaoAcumulada` |
| **Durante limpeza** | Inversão interna 1:2:1 gerenciada à parte (não usa este mecanismo) |

---

## 5. Limpeza de Eletrodos (Substitui "Modo Choque")

### 5.1 Sessão 1:2:1

```
Sessão 1:2:1 (duração total configurável 1–30 min, padrão 10 min)
├── Fase 1 (25%): polaridade original, corrente LIMPEZA_INOM_A
├── Dead-time 2000 ms
├── Fase 2 (50%): polaridade INVERTIDA, mesma corrente
├── Dead-time 2000 ms
├── Fase 3 (25%): polaridade original, mesma corrente
└── FIM: garante polaridade original (mesmo se abortada no meio)
```

- **Origem**: manual (botão/API) ou purga semanal (agenda)
- **Mutuamente exclusiva** com controle Manual
- **A partir do repouso**: sequência completa bomba→sondagem→estabilização→rampa→limpeza→desliga
- **Durante operação**: injeta sessão, retoma corrente normal ao final

### 5.2 Balanceamento de Limpeza entre Eletrodos

O equipamento inverte a polaridade a cada ciclo operacional, e a limpeza só pode iniciar no primeiro ciclo do dia (dentro de janelas semanais). Isso fazia o eletrodo limpo depender do número de ciclos por dia (par/ímpar) e da sorte da janela semanal, resultando em um eletrodo sempre limpo e outro nunca limpo.

Para garantir **balanceamento determinístico e independente de ciclos/dia ou janela semanal**, o firmware mantém um estado próprio de limpeza:

| Variável | Significado | Persistência |
|----------|-------------|--------------|
| `proximoEletrodoLimpezaDireta` | Qual eletrodo está devido na próxima limpeza **bem-sucedida** (`true` = direta/A, `false` = reversa/B) | **NVS** (chave `lim_pol_dir`), sobrevive a reinício e queda de energia |

**Lógica:**

1. **Antes de cada purga da agenda** (`iniciarJanelaAgenda`): se `polaridadeDireta` não corresponder ao eletrodo devido (`proximoEletrodoLimpezaDireta`), a polaridade é **forçada** para o eletrodo devido antes de armar a limpeza. A agenda só inicia a partir do repouso (`OFF`), portanto é seguro definir `polaridadeDireta` diretamente; a FSM aplica ao energizar.
2. **Ao concluir uma limpeza com sucesso** (`encerrarSessaoLimpeza(false)`): alterna `proximoEletrodoLimpezaDireta` (A → B → A …) e grava na NVS.
3. **Se a limpeza for abortada/interrompida** (`encerrarSessaoLimpeza(true)`): o estado **não** é alterado. O mesmo eletrodo permanece devido até que uma limpeza seja concluída com sucesso.
4. **Boot / queda de energia**: o estado é restaurado da NVS. Se a chave não existir (primeiro boot / NVS apagada), o default é eletrodo A (direta).

**Resultado:** ao longo do tempo, a diferença entre o número de limpezas dos dois eletrodos é sempre de no máximo 1, determinística e não depende de coincidência entre a polaridade vigente e o horário de início da limpeza.

### 5.3 API de Balanceamento

| Rota | Método | Auth | Descrição |
|------|--------|------|-----------|
| `/api/limpeza/balanceamento` | GET | Basic | Retorna o eletrodo devido (`direta`/`reversa`), a polaridade atual e se há limpeza ativa |
| `/api/limpeza/balanceamento` | POST | Basic | Define o eletrodo devido: `{"eletrodo":"direta"|"reversa"}`. Útil para comissionamento ou ajuste manual |


---

## 6. Proteções e Intertravamentos

| Código | Gatilho | Ação |
|--------|---------|------|
| `E_I2C_FAILURE` | 5 falhas consecutivas OU 25% janela 10s OU 2 s sem leitura válida | 9 pulsos SCL → retry → latch FAULT + corte potência |
| `E_SENSOR_FREEZE` | Par V/I bit-exato 30 s com potência aplicada | Latch FAULT |
| `E_SHORT_CIRCUIT` | Corrente > 1.5 A na sondagem (5% duty) | Latch FAULT |
| `E_CELULA_SEMA_AGUA` | Corrente < 0.02 A após 1 s na sondagem | Latch FAULT |
| `E_OVERCURRENT` | Corrente > 1.5 A em RUNNING | Latch FAULT |
| `E_OVERTEMP` | Temp > 60°C (se sensor ativo) | `OVERTEMP_HOLD` → auto-reset < 50°C |
| `E_TEMP_SENSOR` | ADC nos extremos (0 ou 4095) | Flag invalido, fallback 25°C |

**Resistência aparente**: `VBUS/I` (EMA α=0.05), usando a tensão de barramento pós-buck; indicador de tendência, não tensão diferencial ou resistência intrínseca dos eletrodos. Alerta se desvio > 50% da média.

---

## 7. Dosagem de Cobre (Modelo Faraday + Decaimento)

- **Taxa teórica**: 1.185 g/Ah (Faraday, Cu²⁺, n=2)
- **Eficiência real**: `cuEficiência` (padrão 0.90, NVS)
- **Decaimento diário**: `cuDecaimentoPctDia` (padrão 10%, NVS)
- **Estimativa ppm**: `ppm_ultima × (1-decay)^dias + massa_acum / (vol/1000)`
- **Histórico**: 60 registros NVS (epoch, uptime, ppm medido/estimado, massa, corrente)
- **Calculadora web**: 2 fases (Inicial 0.40 ppm alvo / Manutenção 0.30 ppm) → massa g + horas a 1.0 A

---

## 8. Agendamento Semanal

- **7 dias × 6 janelas** (não sobrepostas por construção)
- **Janelas padrão** fixas sem conflito: 08-10, 11-13, 14-16, 17-19, 20-21:30, 22-23
- **Por janela**: habilitada, início/fim, potência PWM (0-100%)
- **Periféricos comuns** (temp, bomba) — iguais para Manual e Semanal
- **Purga semanal**: modo 0=off, 1=primeira janela do dia, 2=todas; duração 0-15 min
- **Avaliação**: a cada 1 s (`AGENDA_CHECK_MS`)
- **NTP + relógio interno**: fallback offline, persistência hora a cada 10 min

---

## 9. Interface Web (Embarcada em PROGMEM)

| Aba | Funcionalidades |
|-----|-----------------|
| **Manual** | Slider PWM (armado), botão Ligar/Parar, reset falha, limpeza 1:2:1 com timer regressivo |
| **Semanal** | 7 abas dia, 6 janelas editáveis, validação anti-conflito, cópia semana, botão status dinâmico |
| **Configuração** | Wi-Fi scan/conectar/esquecer, senha AP, periféricos, volume piscina, calculadora PPM, resistividade, horímetro |
| **Auditoria** | Tabela 50 falhas (timestamp, código, motivo, V, A, °C, Ω), export CSV |

**UX**: Toasts não-bloqueantes, indicador conexão com contador tempo, badges coloridos, bloqueio mútuo Manual↔Limpeza, animações press/touch.

**Segurança API**: HTTP Basic Auth (`admin` + senha NVS) + verificação `Origin` anti-CSRF.

---

## 10. Persistência (NVS / Preferences)

| Chave | Conteúdo |
|-------|----------|
| `wifi_ssid`, `wifi_pass` | Credenciais STA |
| `api_pass` | Senha API (padrão `ionizador`) |
| `ap_pass` | Senha AP (padrão `12345678`) |
| `agenda` | `JanelaOperacao[7][6]` binário |
| `volume_l` | Volume piscina (litros) |
| `pid_kp/ki/kd/inom` | Ganhos PID + I nominal |
| `tempo_pre/pos/probe/stab/dead` | Tempos bomba/sondagem/estabilização/dead-time |
| `rampa_inc_sub/des/passo` | Parâmetros rampa |
| `inversao_int/carga` | Intervalo inversão + carga alvo |
| `limpeza_dur/inom/purga_janela/modo` | Limpeza + purga semanal |
| `lim_pol_dir` | Eletrodo devido na próxima limpeza (balanceamento; `true`=direta/A, `false`=reversa/B) |
| `cu_eficiencia/decay/historico` | Modelo cobre |
| `falha_*` | Limites proteções |
| `horas_ativas` | Horímetro |
| `ms_queda_acumulada` | Watchdog rede |

---

## 11. Watchdogs

| Watchdog | Condição | Ação |
|----------|----------|------|
| **Task WDT** | Loop travado > 30 s | Reset hardware |
| **Rede (STA)** | Desconectado 15 min–48 h **E** já conectou antes | Reset ESP |
| **Rede (STA)** | Desconectado > 48 h contínuas | **Cessa resets**, opera offline indefinidamente |
| **Rede (AP)** | Sempre | **Nunca reseta** |
| **Reconexão** | Primeira 48 h: 15 s; depois: 5 min | Backoff exponencial |

---

## 12. Pinagem Resumida (Blindada)

| GPIO | Função | Proteção |
|------|--------|----------|
| 18 | DRV8874PWPR IN1 | Pull-down 10k externo |
| 19 | DRV8874PWPR IN2 | Pull-down 10k externo |
| 25 | **LD24AJTA VI/ADJ (PWM 20kHz) — PROTÓTIPO TEMPORÁRIO** | Pull-down 10k externo |
| 27 | **Buck dedicado futuro FB (PWM 50kHz + filtro RC)** | Modelo a definir, pull-down 10k |
| 21 | I2C SDA | Pull-up 4k7 externo |
| 22 | I2C SCL | Pull-up 4k7 externo |
| 32 | NTC Temp (ADC1_CH4) | Divisor 10k + 100nF, opcional |
| 26 | Relé bomba (active-low) | Pull-up 10k + optoacoplador |
| 23 | LED Status (verde) | Livre strapping |
| 4 | LED Falha (vermelho) | Seguro |
| 2 | LED Onboard (azul) | Status Wi-Fi |
| 13 | Reset fábrica (hold 3 s) | Livre strapping |
| 34/35 | Backup tensão/corrente (ADC1) | Opcionais |

**NÃO USADOS (strapping)**: GPIO 0, 2, 12, 15 — mantidos livres para boot seguro.

---

## 13. Fluxo de Inicialização (Boot)

```
1. Preferences::begin("ionizador")
2. Carrega NVS: Wi-Fi, API, AP, agenda, volume, PID, tempos, Cu, limites, horímetro
3. PinMode seguros: saídas em estado DESLIGADO antes de OUTPUT (inclui GPIO 18/19/25/27)
4. LEDC attach: IN1/IN2 (5kHz), BUCK_CTRL (20kHz), BUCK_FUTURO (50kHz) → duty 0;
   falha de attach em canal de potência → latch E_LEDC_INIT (saída bloqueada)
5. I2C begin 400kHz → INA226 config (0x4527: média 16, shunt 1,1ms, bus 332µs) → Manufacturer ID check (0x5449)
6. Wi-Fi: tenta STA (credenciais salvas) → timeout 10s → fallback AP
7. mDNS `ionizador.local` + WebServer rotas
8. Task WDT enable (30s)
9. BOOT_WAIT 300s (autônomo sem Internet) → OFF
```

---

## 14. Rotas API Principais

| Rota | Método | Auth | Descrição |
|------|--------|------|-----------|
| `/api/estado` | GET | Basic | Snapshot completo (sensores, estado, config, agenda) |
| `/api/manual/pwm` | POST | Basic | `{pwm, acao?}` — controla Manual |
| `/api/choque` | POST | Basic | `{ativo, duracao_min?, origem?}` — limpeza 1:2:1 |
| `/api/limpeza/balanceamento` | GET | Basic | Consulta eletrodo devido e polaridade atual |
| `/api/limpeza/balanceamento` | POST | Basic | `{"eletrodo":"direta"|"reversa"}` — define eletrodo devido (comissionamento/ajuste manual) |
| `/api/perifericos` | POST | Basic | `{temp, bomba}` — comum Manual/Semanal |
| `/api/wifi/config` | POST | Basic | `{ssid, senha}` ou `{esquecer:true}` |
| `/api/wifi/scan` | GET | Basic | Lista redes (RSSI, criptografia) |
| `/api/wifi/ap` | POST | Basic | `{senha}` — senha AP |
| `/api/ppm/calcular` | POST | Basic | `{ppm_atual, ppm_alvo, fase}` → massa/horas |
| `/api/eng/*` | GET/POST | Basic | Página Engenharia: pid, tempos, inversao, limpeza, cobre, **protecoes**, **sensores (NTC beta)**, **eletrodo (calculadora)**, diagnostico, relatorio, reset_fabrica, leds, bomba (só com `FIRMWARE_ENGENHARIA=1`) |
| `/api/teste/potencia_hab` | POST | Basic | `{habilitada}` — libera/bloqueia potência física (só Engenharia); registra evento na auditoria; recusa com FAULT ativo |
| `/api/auditoria/exportar.csv` | GET | Basic | CSV histórico falhas |
| `/api/reset` | POST | Basic | Tenta limpar latch FAULT (valida condições elétricas/térmicas) |
| `/api/auth/senha` | POST | Basic | `{atual, nova}` — troca senha API |

> Nota: o registro de medição de cobre usa `POST /api/eng/cobre` com `ppm_medido` (não existe `/api/ppm/registrar`).

---

## 15. Nota sobre Evolução do Hardware de Potência

> **Estado Atual (v1.1):** O controle de corrente utiliza o módulo **LD24AJTA (prototipagem)** via PWM 20 kHz no GPIO 25 (LEDC Ch 2). Esta é uma solução **temporária** para validação de firmware, algoritmo PID, proteções e interface web.
>
> **Próxima Evolução (v2.0 / Circuito Final):** Substituição por **conversor Buck dedicado (modelo a definir)** com:
> - PWM 50 kHz no GPIO 27 (LEDC Ch 3) + filtro RC injetando offset no pino **FB** do regulador
> - Maior precisão de corrente, melhor eficiência, menor ripple, integração mecânica customizada
> - Eliminação de módulo externo (LD24AJTA) — tudo em PCB próprio
> - **Alternativa provável na China:** **MP1584EN** (3 A, 1,5 MHz, current-mode, SOIC-8/EPSOP8, baixo custo na LCSC/JLCPCB). Outras opções: AP63203 (3 A, 1,4 MHz) e TPS54331 (mesma família TI do TPS5450).
> - Pinagem já reservada no firmware (GPIO 27, `PIN_BUCK_FUTURO_CTRL`, `LEDC_CH_BUCK_FUTURO`, `PWM_BUCK_FUTURO_FREQ_HZ = 50000`)
> - Transição de firmware: apenas troca de canal LEDC e calibração `PID_INOMINAL_A`; PID, FSM, proteções e web **permanecem inalterados**

---

## 16. Convenções de Código

- **Zero heap fragmentation**: `jsonBufferEstatico[1536]`, `char` buffers fixos, parser JSON tolerante sem `String`
- **Non-blocking**: `millis()` deltas, sem `delay()` no loop principal
- **SRAM estática**: `historicoFalhas[50]`, `historicoCobre[60]`, `agendaSemanal[7][6]`
- **Namespaces**: `IonizadorConfig` para todos `constexpr`
- **Enums**: `SystemState`, `ModoOperacao` (type-safe)
- **Logs**: `Serial.printf` com tags `[SEQ]`, `[PID]`, `[I2C HEARTBEAT]`, `[LIMPEZA]`, `[WATCHDOG]`

---

## 17. Build Profiles

| Define | Valor | Efeito |
|--------|-------|--------|
| `FIRMWARE_ENGENHARIA` | `1` (dev) / `0` (prod) | Habilita página Engenharia, rotas teste, ajustes NVS em runtime |
| `WATCHDOG_HARDWARE_ENABLED` | `1` / `0` | Task WDT 30s |

> **Produção**: `FIRMWARE_ENGENHARIA=0` remove ~40 KB flash, não expõe controles de bancada.

---

## 18. Detecção de Bomba Externa e Fluxo Indireto (v1.2)

### 18.1 Módulos novos

| Módulo | Responsabilidade |
|---|---|
| `hw_sense_bomba.{h,cpp}` | Leitura do opto PC817 (GPIO 33, LOW = AC presente) + debounce de 400 ms com exigência de estabilidade; publica `bombaSenseBruta`/`bombaExternaLigada` |
| `fluxo_termico.{h,cpp}` | Monitor de fluxo indireto: EMA do NTC terminal (GPIO 34), taxa °C/min em janela de 1 min, alarme sustentado por 3 min → `E_SEM_FLUXO_TERMICO`; armado só em `RUNNING` com I ≥ 0,3 A, inerte durante limpeza |
| `modos.cpp :: atualizarModoBomba()` | Bordas da bomba detectada (ACOMPANHA_BOMBA segue o opto; relé GPIO 26 inativo) e timeout de feedback do relé (Manual/Semanal → `E_BOMBA_SEM_TENSAO`) |

### 18.2 Comportamento da FSM no modo ACOMPANHA_BOMBA

- **Borda de subida** do opto → `solicitarInicioIonizacao(false)` (a bomba é externa; o relé não é acionado).
- **Borda de descida** → `RAMP_DOWN`; a purga pós-ionização (`WAIT_PUMP_POST`) vira **timer de espera** (sem `desligarBombaAux()` — o relé só é tocado quando comanda a bomba).

### 18.3 Matriz de intertravamento (fusão de sinais)

| Bomba (opto) | Corrente | Térmica terminal | Diagnóstico | Ação |
|---|---|---|---|---|
| OFF | 0 | — | Ciclo encerrado | Normal |
| ON | OK | estável | Operação normal | Normal |
| ON | OK | subida sustentada 3 min | **Sem fluxo real** | `E_SEM_FLUXO_TERMICO` (FAULT latch) |
| ON (Manual/Semanal, relé) | — | — | Relé sem rede AC | `E_BOMBA_SEM_TENSAO` (FAULT latch, timeout 10 s) |
| ON | ≈0 (sondagem) | — | Célula sem água | `E_CELULA_SEMA_AGUA` (existente) |

### 18.4 Campos novos em `GET /api/estado`

`bomba_sense` (bruto), `bomba_externa_ligada` (filtrado), `temp_terminal_c` (EMA), `taxa_terminal_c_min`. Buffer JSON: `BUFFER_JSON_ESTATICO_BYTES = 1664`.

### 18.5 Calculadora de eletrodos (v1.2)

`calcularDimensionamentoEletrodo()` (função pura em `cobre.cpp`): dimensiona corrente/PWM por densidade de corrente (alvo 8 mA/cm²) para a bitola/comprimento/pares configurados, verifica demanda de manutenção (decay × ppm_alvo × volume) e estima vida útil. Rotas `/api/eng/eletrodo[*/calc]` (Engenharia) + card na página. `CU_DECAY_PADRAO_PCT_DIA = 5%` com **auto-ajuste** pelas medições PPM (`registrarMedicaoCobre`, EMA α=0.3, clamp 0,5–15%). Estudo completo: `docs/HARDWARE_PROTOTIPO.md` seção 12.

### 18.6 Parâmetros ajustáveis na Engenharia (v1.2)

Constantes de fábrica promovidas a variáveis NVS + rotas/cards (sem recompilar):
- **`/api/eng/protecoes`** — corrente máx, tensão mín/máx, temp corte/rearme, freeze INA226, feedback da bomba, limiares do fluxo térmico (rate/abs/margem/I mín) e J alvo/máx da calculadora (`prot_*`/`term_*`/`el_j*` na NVS);
- **`/api/eng/sensores`** — NTC Beta (calibração em bancada dos 2 NTCs, `ntc_beta`);
- **Alpha por polaridade** — `resistenciaAlphaDireta/Reversa` (NVS `res_al_dir`/`res_al_rev`; `alpha_media` legado aplica aos dois); `calcularTempNTC_C(raw, ok, betaK)` recebe o beta por parâmetro;
- **Card "Volume da Piscina"** na Engenharia (mesmo parâmetro da aba Configuração, `/api/volume`); a calculadora mostra o volume usado.
- Pré-existentes: tempos/FSM, rampa, inversão, PID, limpeza, cobre (eficiência/decay), resistência (limiares/calib), modo acompanha, eletrodo (bitola/pares).

> Detalhes de hardware e BoM/custos: `docs/HARDWARE_PROTOTIPO.md`, seções 9–11.