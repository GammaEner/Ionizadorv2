# Guia de Hardware e Montagem de Bancada: Protótipo Ionizador Smart V1

> **Versão alinhada ao firmware v1.1.2 (caracterização de célula)** — Pinagem, topologia, módulos e procedimentos de teste refletem esta variante.

---

## 1. Mapeamento de Pinos Físicos (ESP32 DevKit 38 Pinos)

| Função | Pino ESP32 | Tipo / Sinal | Conexão no Módulo / Hardware | Proteção Obrigatória |
| :--- | :--- | :--- | :--- | :--- |
| **PWM Buck LD24AJTA (Protótipo)** | **GPIO 25** | Saída LEDC Ch 2 (20 kHz) | Pino **VI / ADJ** do módulo LD24AJTA | Pull-down 10 kΩ externo ao GND |
| **PWM Buck Dedicado (Futuro/Final)** | **GPIO 27** | Saída LEDC Ch 3 (50 kHz) | Injeção via filtro RC no pino **FB** do Buck dedicado | Pull-down 10 kΩ externo ao GND (reservado) |
| **Ponte H IN1** | **GPIO 18** | Saída LEDC Ch 0 (5 kHz / 0 Hz estático) | Pino **IN1** do módulo DRV8874PWPR | Pull-down 10 kΩ externo ao GND |
| **Ponte H IN2** | **GPIO 19** | Saída LEDC Ch 1 (5 kHz / 0 Hz estático) | Pino **IN2** do módulo DRV8874PWPR | Pull-down 10 kΩ externo ao GND |
| **I2C SDA (INA226)** | **GPIO 21** | I2C Dados (400 kHz) | Pino **SDA** do sensor INA226 | Pull-up 4.7 kΩ externo ao +3.3V |
| **I2C SCL (INA226)** | **GPIO 22** | I2C Clock (400 kHz) | Pino **SCL** do sensor INA226 | Pull-up 4.7 kΩ externo ao +3.3V |
| **Sensor Temp (NTC)** | **GPIO 32** | Entrada Analógica ADC1_CH4 | Divisor NTC 10k ao +3.3V / resistor fixo 10k ao GND + 100 nF cerâmico | **Opcional** (desativável via web → fallback 25°C). Conversão: modelo Beta ratiométrico (B=3950 K padrão — **validar em bancada**) |
| **Sensor Bomba (Opto PC817)** | **GPIO 33** | Entrada Digital (LOW = AC presente) | Coletor do PC817; lado AC: 2×33 kΩ/1W em série + 1N4007 em antiparalelo nas linhas 110/220 VAC da bomba | Pull-up 10 kΩ ao +3.3V + filtro 10 µF; INPUT_PULLUP interno como redundância (ver seção 9) |
| **NTC Terminal (fluxo indireto)** | **GPIO 34** | Entrada Analógica ADC1_CH6 (input-only) | Divisor NTC 10k ao +3.3V / 10k ao GND + 100 nF, sensor fixado ao terminal do eletrodo (lado seco) | Mesmo flag opcional do NTC principal; isolar eletricamente do cobre energizado (ver seção 10) |
| **Relé Bomba Auxiliar** | **GPIO 26** | Saída Digital (Active-Low) | Módulo Relé 5V/12V com optoacoplador | Pull-up 10 kΩ ao +3.3V no pino do opto |
| **Relé habilitação XL4015** | **GPIO 14** | Saída Digital (Active-Low) | Segundo canal do módulo de relés | Pull-up externo de 10 kΩ ao +3.3V; HIGH mantém o relé desligado no boot/reset |
| **LED Status Onboard** | **GPIO 2** | Saída Digital | LED Azul na placa ESP32 | — |
| **LED Status Operacional** | **GPIO 23** | Saída Digital | LED Verde no painel via resistor 330Ω | Pino **livre de strapping** |
| **LED Falha Externo** | **GPIO 4** | Saída Digital (Ativo Alto) | LED Vermelho no painel via resistor 330Ω | — |
| **Reset Fábrica (NVS)** | **GPIO 13** | Entrada Digital (INPUT_PULLUP) | Botão para GND (segurar 3 s no boot) | Pino **livre de strapping** |

> **⚠️ Strapping Pins Proibidos em Acionamento**: GPIO 0, 2, 12, 15 **não são usados** para nenhum periférico de potência/sinalização, garantindo boot seguro sempre.

Na variante v1.1.2, o GPIO 26 mantém o pré-fluxo/pós-purga da bomba. O GPIO 14 habilita o XL4015 separadamente: liga após o pré-fluxo e desliga ao fim da rampa de descida, antes da pós-purga. Use pull-ups externos de 10 kΩ para 3,3 V nos dois sinais; não aplique 5 V aos GPIOs do ESP32. O XL4015 é ajustado manualmente, o PWM de controle do buck fica em zero e o PID não atua. A leitura do INA226 e as proteções de sobrecorrente e temperatura permanecem ativas; a detecção automática de célula sem água fica suspensa porque depende de uma corrente regulada conhecida.

---

### 1.1 Diagrama de ligação do módulo de relé duplo

O módulo usa CH1 para a bomba auxiliar e CH2 para habilitar o XL4015. Os comandos são ativos em nível baixo: GPIO 26/14 em LOW energiza o respectivo relé; HIGH ou reset mantém o contato normalmente aberto (NO) desligado. Instale um pull-up de 10 kΩ entre cada entrada de comando e 3,3 V, como indicado abaixo.

```mermaid
flowchart LR
    subgraph ESP32[ESP32 DevKit — lado de comando 3,3 V]
        V3[3V3] -->|10 kΩ| IN1[IN1]
        V3 -->|10 kΩ| IN2[IN2]
        G26[GPIO 26 — ativo LOW] --> IN1
        G14[GPIO 14 — ativo LOW] --> IN2
        GND[GND de comando] --- MCOM[GND / referência de entrada*]
    end

    subgraph MOD[ Módulo de relé duplo optoisolado ]
        IN1 --> OP1[Opto CH1]
        IN2 --> OP2[Opto CH2]
        VCC[Alimentação do módulo conforme etiqueta] --> K1[Bobina CH1]
        VCC --> K2[Bobina CH2]
        OP1 -. aciona .-> K1
        OP2 -. aciona .-> K2
        K1 --> C1[Contatos CH1: COM / NO / NC]
        K2 --> C2[Contatos CH2: COM / NO / NC]
    end

    C1 --> LOAD1[Circuito da bomba auxiliar]
    C2 --> LOAD2[Entrada de habilitação do XL4015]
```

`*` Ligue o GND de comando à referência de entrada do módulo somente se o esquema/borne do módulo exigir. Em módulos com alimentação lógica e alimentação das bobinas separadas (por exemplo, VCC/JD-VCC), mantenha o jumper e a ligação de GND conforme o fabricante; não suponha isolamento galvânico com o jumper instalado. Confirme que as entradas aceitam lógica de 3,3 V e que o módulo é ativo em LOW antes de conectar ao ESP32. Use COM–NO para que as cargas fiquem desligadas quando o relé estiver desenergizado; deixe NC sem conexão neste uso. A tensão da carga deve ser ligada somente aos bornes de contato correspondentes, nunca aos pinos GPIO.

| Canal | Comando ESP32 | Estado que energiza o relé | Uso dos contatos |
| :--- | :--- | :--- | :--- |
| CH1 | IN1 ← GPIO 26 | LOW | COM–NO interrompe/alimenta a bomba auxiliar conforme o circuito existente |
| CH2 | IN2 ← GPIO 14 | LOW | COM–NO habilita o XL4015 |

## 2. Diagrama de Interligação de Potência e Sinais

```
                    FONTE CHAVEADA 12V 2A
                    ┌───────────────────┐
                    │  +12V        GND  │
                    └───┬───────────┬───┘
                        │           │
           ┌────────────┴───────────┴──────────┐
           │                                   │
           ▼                                   ▼
┌───────────────────────┐           ┌─────────────────────┐
│  Módulo Buck 3.3V     │           │  Módulo Buck CC     │
│  (Alimenta ESP32)     │           │  LD24AJTA           │
│  IN: 12V -> OUT: 3.3V │           │  IN: 12V -> OUT: CC │
└──────────┬────────────┘           └────┬──────────┬─────┘
           │                             │          │
           │ +3.3V / GND                 │ +OUT     │ PWM 20kHz (VI)
           ▼                             ▼          │
┌───────────────────────┐           ┌──────────┐    │
│  ESP32 DevKit         │           │ INA226   │    │
│                       │           │ Sensor   │    │
│  GPIO 25 (PWM 20kHz) ─┼───────────┼──────────┼────┘  ← **PROTÓTIPO TEMPORÁRIO (LD24AJTA)**
│  GPIO 27 (PWM 50kHz) ─┼───────────┤          │       ← **FUTURO: Buck dedicado (FB + filtro RC)**
│  GPIO 21 (SDA) ───────┼──────────►│ SDA      │
│  GPIO 22 (SCL) ───────┼──────────►│ SCL      │
│  GPIO 18 (IN1) ───────┼──────┐    │ Shunt 10m│
│  GPIO 19 (IN2) ───────┼─┐    │    └────┬─────┘
│  GPIO 32 (NTC) ◄──────┼─┼────┼─────────┼────────── [NTC 10k opcional]
│  GPIO 26 (Relé) ──────┼─┼────┼─────────┼────────── [Módulo Relé Bomba]
│  GPIO 14 (Relé) ──────┼─┼────┼─────────┼────────── [Módulo Relé XL4015]
└───────────────────────┘ │    │         │
                          │    │         ▼
                          │    │    ┌─────────────────────┐
                          │    └───►│ IN1                 │
                          └────────►│ IN2   Módulo Ponte H│
                                    │       DRV8874PWPR   │
                                    │ VM: do INA226       │
                                    └────┬───────────┬────┘
                                         │ OUT1      │ OUT2
                                         ▼           ▼
                                    ┌─────────────────────┐
                                    │  CÉLULA DE IONIZAÇÃO│
                                    │  Barras de Cobre    │
                                    │  (Água da Piscina)  │
                                    └─────────────────────┘
```

---

## 3. Detalhes Específicos dos Módulos no Protótipo

### 3.1 Módulo LD24AJTA (Driver Buck Corrente Constante) — **APENAS PROTÓTIPO / TESTES INICIAIS**

> ⚠️ **Este módulo é uma solução temporária para validação de conceito e bancada.**
> **Futuramente será substituído por um conversor Buck dedicado (modelo a definir),
> com controle via PWM filtrado (RC) injetando offset no pino FB do regulador,
> operando a 50 kHz (GPIO 27, LEDC Ch 3), para maior precisão, eficiência e integração mecânica.**
>
> **Alternativa provável (v2.0):** **MP1584EN** (buck síncrono 3 A, 1,5 MHz, current-mode, SOIC-8/EPSOP8), disponível na LCSC/JLCPCB a baixo custo. Frequência alta permite filtro RC pequeno no FB, mantendo a resposta rápida do PID de corrente fechado pelo INA226. Outras opções na China: AP63203 (Diodes Inc., 3 A, 1,4 MHz) e TPS54331 (TI, mesma família do TPS5450, frequência ajustável).

* **VCC / VIN:** Conectado diretamente nos +12V da fonte principal.
* **GND:** Ponto comum com o terra do ESP32 e da fonte 12V.
* **VI / ADJ:** Conectado diretamente ao **GPIO 25** do ESP32 (LEDC Ch 2, 20 kHz).
  * O sinal PWM de 20 kHz modula linearmente a corrente entregue (0–100% duty ≈ 0–1.2 A nominal).
  * *Dica de bancada:* Se o módulo emitir pequeno ruído ou oscilação na corrente, adicione um capacitor de $100\text{ nF}$ cerâmico entre o pino VI e o GND próximo ao módulo.
* **Saída (+ / -):** A corrente regulada vai para a entrada do sensor INA226 (lado positivo).

### 3.2 Sensor de Tensão e Corrente INA226 (High-Side)
* Conectado em **high-side**: a linha positiva da saída do LD24AJTA passa pelo shunt $R_s = 10\text{ m}\Omega$ (0.010 Ω).
* Registradores: Bus Voltage (0x02, LSB=1.25 mV), Shunt Voltage (0x01, LSB=2.5 µV).
* Configuração firmware: média 16 amostras, tempo conversão 1.1 ms (bus + shunt).
* Pino VBUS mede o barramento pós-buck que alimenta VM da ponte H; não mede a tensão diferencial nos eletrodos nem a fonte de 12 V. VBUS/I é usado somente como resistência aparente para acompanhar tendências.

* **I2C Heartbeat & Recuperação** (firmware):
  * 5 falhas consecutivas **OU** taxa ≥ 25% em janela 10 s **OU** 2 s sem leitura válida → dispara 9 pulsos clock em SCL (GPIO 22) + condição STOP → retry → se persistir: latch `E_I2C_FAILURE` + corte potência imediato.
  * Detecção de leitura **congelada**: par V/I bit-exato sem variação por 30 s com potência aplicada → `E_SENSOR_FREEZE`.

### 3.3 Módulo Ponte H DRV8874PWPR (substituto do DRV8871)
* **VM:** Recebe a linha positiva já regulada em corrente que sai do INA226 (pós-shunt).
* **GND:** Retorno ao terra de potência (comum com ESP32 e fonte 12V).
* **IN1 (GPIO 18) e IN2 (GPIO 19):** Comutação **estática a 0 Hz** durante o ciclo de ionização (nível lógico estável).
  * Pull-downs 10 kΩ externos garantem Hi-Z (desligado) durante boot/reset.
  * **Inversão de polaridade** com dead-time 2000 ms:
    1. Corrente → 0 no módulo buck (duty 0%)
    2. IN1=0, IN2=0 (Hi-Z) por 2000 ms
    3. Inverte lado ativo (IN1↔IN2)
    4. Retoma rampa de corrente
* **OUT1 e OUT2:** Conectados diretamente aos dois eletrodos de cobre da tubulação.
* **Nota:** O DRV8874PWPR usa pacote HTSSOP-20 com PowerPAD; exige vias térmicas e área de cobre para dissipação em PCB própria. Não é drop-in num módulo/mezzanine desenhado para DRV8871.

---

## 4. Topologia de Controle (Resumo Firmware)

| Camada | Descrição |
|--------|-----------|
| **FSM Principal** | 10 estados não-bloqueantes: `BOOT_WAIT` → `OFF` → `WAIT_PUMP_PRE` → `PROBING_OVERCURRENT` → `WAIT_VOLTAGE_STABILIZATION` → `RAMP_UP` → `RUNNING` ↔ `RAMP_DOWN` → `WAIT_PUMP_POST` → `OFF`; estados de falha: `OVERTEMP_HOLD`, `FAULT` (latch) |
| **PID Malha Fechada** | Loop 50 ms (ajustável). Setpoint = `targetPct% × I_nominal` (padrão 1.2 A). Kp=40, Ki=10, Kd=0. Anti-windup. Durante **Limpeza**: setpoint = `LIMPEZA_INOM_A` (1.5 A). Saída: duty 0–100% → LD24AJTA via GPIO 25. |
| **Inversão Anti-Desgaste** | Gatilho: carga acumulada ≥ 1.0 Ah **OU** tempo ionizando ≥ 3600 s. Dead-time 500 ms (corrente 0 + Hi-Z ponte H). Zera contadores de carga/tempo ao inverter. |
| **Limpeza Eletrodos (1:2:1)** | Corrente regulada PID (1.5 A) por 1–30 min (padrão 10 min). Fases: 25% polo original → dead-time → 50% invertido → dead-time → 25% polo original. **Sempre termina no polo original**. Mutuamente exclusiva com Modo Manual. |
| **Proteção elétrica** | Sobrecorrente, temperatura, célula sem água e falhas do INA226. A tensão medida pelo INA226 é o barramento variável pós-buck e não protege a fonte de 12 V. |
| **Dosagem Cobre** | Modelo Faraday (1.185 g/Ah) × eficiência (0.90 padrão) − decaimento diário (5% padrão, ajustável por medições). Histórico 60 medições NVS. Calculadora web de fase inicial e manutenção (alvo padrão 0.30 ppm). |

---

## 5. Procedimento Seguro de Teste em Bancada

### 5.1 Preparação Física
1. **Verifique pull-downs 10 kΩ** em GPIO 18, 19, 25, 27 (para GND).
2. **Verifique pull-ups 4.7 kΩ** em GPIO 21 (SDA), 22 (SCL) para +3.3V.
3. **Verifique pull-ups de 10 kΩ** nas entradas dos relés (GPIO 26 e GPIO 14 → +3.3V).
4. **Conferir shunt 10 mΩ** no INA226 (marcação R010 ou 0.010).
5. **NTC 10k + 100 nF** em GPIO 32 (se usar sensor temp; caso contrário, desative na web).
6. **Carga resistiva dummy**: resistor 10–15 Ω / 25–50 W entre OUT1 e OUT2 do DRV8874PWPR.

### 5.2 Teste Sem Carga (Dry-Run) — `POWER_STAGE_ENABLED = false` (padrão)
1. Alimente com 12V. ESP32 sobe AP `IONIZADOR-SMART-AP` (senha `12345678`).
2. Conecte no `192.168.4.1` ou `http://ionizador.local` (mDNS).
3. **Página Engenharia** (se firmware engenharia): verifique leituras INA226 zeradas, Manufacturer ID `0x5449`, NTC respondendo (ou fallback 25°C).
4. Teste LED status (GPIO 23), LED falha (GPIO 4), relé bomba (GPIO 26) e relé XL4015 (GPIO 14 — click audível).
5. Teste botão reset fábrica (GPIO 13, segurar 3 s no boot → apaga NVS).

### 5.3 Teste com Carga Resistiva Dummy (Sem Água)
1. Na web, **habilite saída de potência** (chave "Liberar Potência" na página Engenharia ou via API).
2. Ajuste PWM manual para 50% → rampa suave 1%/50ms.
3. **Confirme no multímetro**: corrente ≈ 500 mA (resistor 10 Ω @ ~5 V).
4. **Confirme INA226**: `I ≈ 0.50 A`, `V ≈ 5.0 V`, `R ≈ 10 Ω` (card resistividade).
5. Teste **inversão manual** (botão na Engenharia): corrente cai a 0, 500 ms pausa, polaridade inverte, rampa sobe — sem centelhas nem picos.
6. Teste **proteção célula sem água**: desconecte carga → prossiga para sondagem (5% duty) → após 1 s corrente abaixo de 50% da esperada (mínimo entre 5%×I_nominal e 5%×V/R_média) → deve travar `E_CELULA_SEMA_AGUA`.

### 5.4 Teste de Proteções

Durante o teste temporário de interface sem INA226, nenhuma comunicação I2C com
o sensor é iniciada quando `IonizadorConfig::DESATIVAR_INA_TEMPORARIAMENTE`
está `true` em `include/config.h`; assim, não há tentativas de leitura ou
recuperação repetidas. A leitura permanece inválida e a saída de potência
continua bloqueada pela intertrava existente. Após conectar e validar o INA226,
altere a opção para `false` e grave novamente o firmware para restaurar as
leituras e proteções.

| Proteção | Como Provocar | Esperado |
|----------|---------------|----------|
| `E_SHORT_CIRCUIT` | Curto-circuitar OUT1-OUT2 na sondagem | Latch FAULT imediato, potência cortada |
| `E_OVERCURRENT` | Reduzir resistor dummy p/ < 8 Ω em RUNNING | Latch FAULT |
| `E_OVERTEMP` | Aquecer NTC (se ativo) > 60°C | `OVERTEMP_HOLD` → auto-reset < 50°C |
| `E_I2C_FAILURE` | Desconectar SDA/SCL INA226 | 5 falhas → 9 pulsos SCL → retry → latch FAULT |
| `E_SENSOR_FREEZE` | Curto SDA no GND (simula travamento) | 30 s → latch FAULT |
| `E_LEDC_INIT` | Simular falha de attach LEDC (bancada) | Latch FAULT no boot; saída de potência permanentemente bloqueada |

### 5.5 Teste de Limpeza 1:2:1
1. Na aba **Manual**, selecione 5 min, clique **Iniciar Limpeza**.
2. Observe: rampa → fase 1 (25% tempo, polo original) → dead-time 500 ms → fase 2 (50% tempo, invertido) → dead-time → fase 3 (25% tempo, original) → fim.
3. Verifique corrente mantida em 1.5 A (PID) durante todas as fases.
4. Abortar no meio: sistema garante retorno ao polo original antes de desligar.

### 5.6 Teste Agenda Semanal + Purga
1. Configure 1 janela ativa (ex: 08:00–10:00, 100%).
2. `purgaModo = 1` (primeira janela), `purgaJanelaMin = 5`.
3. Aguarde janela: bomba liga → pre-fluxo 30 s → sondagem → estabilização → rampa → **limpeza 5 min 1:2:1** → retoma 100% normal até fim da janela.

### 5.7 Teste Watchdog Rede
1. Conecte em STA (sua rede Wi-Fi). Desconecte roteador.
2. 15 min → reset ESP (reconecta AP). Reconecte roteador → volta STA.
3. Desconecte > 48 h contínuas → **cessa resets**, opera offline indefinidamente (relógio interno mantém agenda).
4. Em modo AP (sem credenciais STA) → **nunca reseta**.

---

## Calibração de bancada do DAC1 (GPIO 25)

> **Status da interface:** esta função está **fora das páginas de engenharia atualmente**. A lógica C++ e as rotas da API permanecem no firmware de Engenharia para possível uso futuro.

O recurso permite testar isoladamente o DAC1 do ESP32 clássico no GPIO 25, aplicar códigos de 0 a 255 e executar uma varredura. A API de Engenharia usa `GET /api/eng/dac` para consultar o estado e `POST /api/eng/dac` para os comandos `iniciar`, `definir`, `varrer`, `parar` e `encerrar`. As rotas exigem autenticação; o POST também valida a origem da requisição.

Para iniciar, o firmware exige o sistema em `OFF` ou `BOOT_WAIT`, potência bloqueada, corrente zerada e bomba/limpeza inativas. O modo inicia com saída DAC em zero, encerra após cinco minutos sem atividade e restaura o controle LEDC do buck ao terminar. Os valores de tensão do divisor são estimativas; a ligação ao XL4015 não é presumida nem deve ser feita sem validação elétrica em bancada.

---

## Retenção de logs de diagnóstico (SPIFFS)

O firmware de Engenharia usa uma partição SPIFFS de **60 KiB** definida em `partitions_60k.csv`. Para caber nesse limite, mantém até **dois segmentos de resumos** de 24 horas (resolução de 5 minutos), até **128 eventos** e uma captura PID de no máximo **8 KiB** (68 segundos a 10 Hz). Ao iniciar uma captura PID, o firmware reserva 10 KiB e pode apagar resumos antigos se faltar espaço. Os dois slots OTA permanecem em **1,875 MiB**: com o coredump de 64 KiB preservado, a redução do SPIFFS não permite aumentar os dois slots em incrementos alinhados de 64 KiB. O novo mapa de partições precisa ser gravado por USB/serial; uma atualização OTA do aplicativo não altera a tabela de partições. Como o tamanho do SPIFFS muda, os logs antigos podem ser perdidos ou o sistema de arquivos pode ser formatado no primeiro boot.

---

## Checklist Guiado de Comissionamento (Engenharia)

Execute os passos em ordem durante a validação do equipamento. Os passos automáticos verificam o estado reportado pelo controlador; os passos manuais exigem confirmação física ou acompanhamento do operador.

1. Alimentação e boot do controlador (automático).
2. Leitura e identificação do sensor (automático).
3. Célula submersa e conduzindo, com corrente acima de 0,05 A em operação (automático).
4. Leitura plausível do sensor de temperatura (automático).
5. Relé da bomba auxiliar: confirmar o clique físico após o ciclo de acionamento (manual).
6. Rampa de corrente de 0 a 100% após liberar potência física (manual/supervisionado).
7. Inversão de polaridade e dead-time (manual/supervisionado).
8. Cenário de falha e reset (manual/supervisionado).
9. Limpeza curta dos eletrodos: confirmar ativação e cancelamento (manual/supervisionado).
10. Conectividade Wi-Fi STA ou acesso pelo Ponto de Acesso (AP) (automático).

---
## 6. Checklist de Comissionamento (Produção)

- [ ] Pull-downs 10k: GPIO 18, 19, 25, 27 medidos < 1 Ω para GND
- [ ] Pull-ups 4k7: GPIO 21, 22 medidos 4.7 kΩ para +3.3V
- [ ] Pull-up 10k: GPIO 26 (opto relé) medido 10 kΩ para +3.3V
- [ ] Shunt INA226: 10 mΩ confirmado (multímetro 4 fios)
- [ ] NTC 10k + 100nF em GPIO 32 (ou desativado na web)
- [ ] **Validar conversão de temperatura em bancada** (banho quente vs. termômetro; B=3950 K é padrão não confirmado do componente)
- [ ] Fonte 12V estável 11.5–13.5 V sob carga
- [ ] DRV8874PWPR VM conectado **pós-INA226** (lado alto do shunt)
- [ ] Eletrodos de cobre: fixação mecânica, sem tensão residual
- [ ] Dry-run: `POWER_STAGE_ENABLED = false` → sensores OK, sem falhas
- [ ] Liberação de potência (Engenharia) registra evento na auditoria e é recusada com FAULT ativo
- [ ] Carga dummy: PID mantém corrente alvo ±5%, inversão limpa
- [ ] Limpeza 1:2:1 executa completa, retorna polo original
- [ ] Agenda NTP + fallback relógio interno OK
- [ ] Volume piscina definido → calculadora PPM funcional
- [ ] Senha API trocada (não usar `ionizador` padrão)
- [ ] Senha AP anotada (sem recuperação via web)
- [ ] Backup NVS: `prefs` exportado (opcional)

---

## 7. Referências Rápidas de Configuração (config.h)

```cpp
// PID (NVS ajustável só engenharia)
PID_KP_PADRAO = 40.0f;      // %/A
PID_KI_PADRAO = 10.0f;      // %/(A·s)
PID_KD_PADRAO = 0.0f;
PID_INOMINAL_PADRAO_A = 1.20f;

// Tempos (NVS ajustável só engenharia)
BOMBA_ATRASO_PRE_FLUXO_PADRAO_S = 30;
BOMBA_ATRASO_POS_PURGA_PADRAO_S = 30;
PROBE_DURATION_MS = 3000;
STABILIZATION_MS = 2000;
DRV8871_DEAD_TIME_MS = 2000;

// Rampa (NVS ajustável só engenharia)
RAMP_STEP_MS = 50;
RAMP_INC_PERCENT = 1;

// Inversão
INVERSAO_INTERVALO_PADRAO_S = 3600;
INVERSAO_CARGA_ALVO_AH = 1.0f;

// Limpeza
LIMPEZA_DURACAO_PADRAO_MIN = 10;
LIMPEZA_INOM_PADRAO_A = 1.50f;
LIMPEZA_FASE1_PCT = 25;  // fixo
LIMPEZA_FASE2_PCT = 50;  // fixo
PURGA_JANELA_PADRAO_MIN = 5;
PURGA_MODO_PADRAO = 1;

// Cobre
CU_EFICIENCIA_PADRAO = 0.90f;
CU_DECAY_PADRAO_PCT_DIA = 10.0f;
CU_RELEASE_RATE_G_PER_AH = 1.185f;

// Proteções
CORRENTE_MAX_A_PADRAO = 1.50f;
TEMP_MAX_OPERA_C_PADRAO = 60.0f;
TEMP_AUTO_RESET_C_PADRAO = 50.0f;
RESISTIVIDADE_DIVERGENCIA_LIMIAR_PCT = 50.0f;
SENSOR_FREEZE_TIMEOUT_MS = 30000;
```

---

## 8. Notas de Evolução (v1.0 → v1.1)

| Item | v1.0 (Antigo) | v1.1 (Atual) |
|------|---------------|--------------|
| Fluxostato | GPIO 33 (contato seco) | **Removido** — intertravamento elétrico via sondagem corrente ≈ 0 |
| Detecção de bomba | — | **v1.2: opto PC817 GPIO 33** (110/220 VAC lado da bomba) + feedback do relé |
| Fluxo | — | **v1.2: fluxo indireto** — NTC terminal lado seco GPIO 34 (era reservado p/ backup de tensão) |
| Modo Choque | 100% PWM bruto, 1–6 h | **Limpeza 1:2:1** corrente regulada PID, 1–30 min |
| PID | Apenas página Engenharia | **Loop de controle normal** (Manual + Semanal + Limpeza) |
| I2C Proteção | Contador simples | **Heartbeat janela deslizante + 9 pulsos SCL + freeze detection** |
| Watchdog Rede | Reset fixo 15 min | **Refinado: 15 min–48 h, cessa >48 h, inativo em AP** |
| Pinagem LED Status | GPIO 2 (onboard) | **GPIO 23 (livre strapping)** + onboard GPIO 2 mantido para Wi-Fi |
| Calculadora PPM | Não existia | **2 fases (Inicial/Manutenção) + autocalibração + histórico NVS** |
| Auditoria | 20 registros | **50 registros + export CSV** |
| JSON Parser | ArduinoJson (heap) | **Parser tolerante zero-heap (buffers estáticos)** |

---

## 9. Detecção de Bomba Externa — Optoacoplador PC817 (GPIO 33)

### 9.1 Circuito

```
 L (linha da bomba 110/220 VAC) ──[R1 33k 1W]──[R2 33k 1W]──►|── pin1 PC817
                                     ┌──|◄── 1N4007 (antiparalelo com o LED)
                                     │            pin2 ◄── N (outro condutor)
                                              3.3V
                                               │
                                              [10k] pull-up
                                               ├────────────► GPIO 33
                                          C do PC817
                                               │
                                          [C1 10 µF]
                                               │
                                              GND
```

### 9.2 Dimensionamento

| Parâmetro | Cálculo | Resultado |
|---|---|---|
| Corrente no LED (220 VAC, pico 311 V) | (311 − 1,2) / 66 kΩ (2×33k) | ≈ 4,7 mA |
| Corrente no LED (110 VAC, pico 156 V) | (156 − 1,2) / 66 kΩ | ≈ 2,3 mA |
| Potência em R1/R2 (220 VAC) | 220² / 66 k ≈ 0,73 W total | 0,37 W por resistor → usar **1 W cada** |
| Saturação do coletor | CTR do PC817 ≥ 50% a 5 mA | ~1 mA de coletor >> 0,33 mA do pull-up de 10 kΩ ✅ |
| Filtro anti-ripple | τ = 10 kΩ × 10 µF = 100 ms; meio ciclo (~10 ms) descarrega <10% | Nível estável LOW entre semiciclos ✅ |
| Debounce digital | `BOMBA_SENSE_DEBOUNCE_MS = 400` (estabilidade exigida) | Imune a repiques de contator ✅ |
| Isolação | PC817: 5 kVrms | **Creepage ≥ 6 mm** entre lado AC e lado ESP32 na PCB |

### 9.3 Papel por modo de operação

| Modo | Papel do opto (GPIO 33) | Papel do relé (GPIO 26) |
|---|---|---|
| **ACOMPANHA_BOMBA** | **Fonte de verdade**: borda de subida → inicia ionização; borda de descida → RAMP_DOWN + timer pós-ionização | Inativo |
| **MANUAL/AGENDADO** com `bomba_aux_ativa` | **Feedback da saída**: relé ligado sem AC confirmada por `BOMBA_FEEDBACK_TIMEOUT_S` (10 s) → `E_BOMBA_SEM_TENSAO` (latch FAULT) | Comanda a bomba |

Com o GPIO 33 aberto, o pull-up mantém a entrada inativa. Após cada boot, o firmware
também exige que esse nível inativo permaneça estável por 400 ms antes de aceitar
uma ativação; se o sinal já estiver ativo durante o boot, ele só será aceito depois
de observar primeiro o estado inativo e, em seguida, uma nova ativação. Em protótipos
sem o circuito do PC817, mantenha um pull-up externo de 10 kΩ entre GPIO 33 e 3,3 V;
nunca aplique 5 V ao GPIO.

### 9.4 Diagnóstico na API

`GET /api/estado` expõe `bomba_sense` (leitura bruta instantânea) e `bomba_externa_ligada` (estado filtrado). Em bancada, energizar/desenergizar a linha AC e observar o log serial `[BOMBA-SENSE]` valida o circuito sem multímetro.

---

## 10. Fluxo Indireto — NTC no Terminal (lado seco, GPIO 34)

**Física**: com fluxo, a água leva o calor da célula; sem fluxo, o calor sobe por condução pelo cobre até o terminal e a temperatura do lado seco sobe de forma sustentada. O firmware (`src/fluxo_termico.cpp`) avalia a **taxa de subida** condicionada à corrente real, não o valor absoluto isolado.

| Parâmetro (`config.h`) | Padrão | Significado |
|---|---|---|
| `TERM_RATE_LIMITE_C_MIN` | 0,8 °C/min | Subida sustentada na janela de 1 min |
| `TERM_ABS_ALARME_C` | 50 °C | Limiar absoluto do lado seco |
| `TERM_CORRENTE_MIN_A` | 0,3 A | Só avalia com a célula conduzindo |
| `TERM_BASELINE_MARGEM_C` | 3,0 °C | Terminal > controlador + margem também arma |
| `TERM_JANELA_SUSTENTADA_MS` | 180 s | Subida sustentada por 3 min → `E_SEM_FLUXO_TERMICO` (latch FAULT) |

**Montagem**: NTC 10k fixado ao terminal/barra de cobre **acima da linha d'água**, com epóxi térmico ou braçadeira + pasta térmica, **isolado eletricamente do cobre** (terminal energizado). Divisor idêntico ao do GPIO 32; conversão reutiliza `calcularTempNTC_C()`. Habilitação atrelada ao mesmo flag opcional do sensor de temperatura (`sensor_temp_ativo`); o monitor fica inerte durante a limpeza 1:2:1 e fora de `RUNNING`.

**⚠️ Validação obrigatória em bancada**: (1) confirmar B=3950 K do NTC em banho quente vs termômetro; (2) calibrar `TERM_RATE_LIMITE_C_MIN` simulando sem-fluxo (bomba ligada, válvula fechada) — os 0,8 °C/min são premissa inicial e dependem da qualidade do acoplamento térmico.

---

## 11. BoM e Estimativa de Custos (protótipo e produção)

### 11.1 Incremento da nova função (opto + NTC terminal)

| Item | Qtde | Preço unit. (R$, varejo BR) | Subtotal |
|---|---|---|---|
| PC817 (DIP-4) | 1 | 1,50 | 1,50 |
| 1N4007 | 1 | 0,20 | 0,20 |
| Resistor 33 kΩ 1 W metalfilme | 2 | 0,50 | 1,00 |
| Resistor 10 kΩ ¼ W | 1 | 0,10 | 0,10 |
| Capacitor 10 µF | 1 | 0,30 | 0,30 |
| NTC 10k (com folha de dados) | 1 | 1,50 | 1,50 |
| Resistor 10 kΩ + cap 100 nF (divisor NTC) | — | 0,50 | 0,50 |
| Conector borna 2 vias (entrada AC) | 1 | 1,50 | 1,50 |
| **Total incremental** | | | **≈ R$ 7–12** |

> Alternativa H11AA1 (opto bidirecional AC): +R$ 5–8, elimina o 1N4007, conduz nos dois semiciclos — **descartada por custo-benefício**; filtro RC + debounce cobrem o meio-ciclo do PC817.

### 11.2 Cenários de produção

**Cenário A — Protótipo com módulos (comprados no Brasil):**

| Item | Fonte | R$ |
|---|---|---|
| ESP32 DevKit 38 pinos | BR | 45–70 |
| Módulo INA226 | BR/AliExpress | 15–25 |
| Módulo DRV8874PWPR | BR/AliExpress | 25–45 |
| LD24AJTA (buck corrente) | AliExpress | 25–40 |
| Módulo relé 5V optoisolado | BR | 8–15 |
| Fonte 12 V 2 A + buck 3,3 V | BR | 33–55 |
| NTCs, passivos, opto, conectores | BR | 15–25 |
| Fios, caixa, fixação | — | 20–40 |
| **Total** | | **≈ R$ 190–320** |

**Cenário B — PCB fabricada na China + montagem manual local (recomendado p/ poucas unidades):**

| Item | R$ |
|---|---|
| PCB 2 camadas 100×80 mm, 5 un. (JLCPCB/PCBWay: US$2–8 + frete US$15–25) | 60–120 (≈12–25/un.) |
| Componentes SMD (kit LCSC ou BR: regulador, PC817, passivos) | 30–60 |
| Partes de potência/through-hole soldadas aqui (DRV8874PWPR HTSSOP-20 com PowerPAD, bornes AC, terminais, relé) | 40–80 |
| ESP32 (DevKit encaixado ou módulo soldado) | 45–70 |
| INA226 + fonte 12 V + NTCs + fixação | 60–95 |
| **Lote 5 un.** | **≈ R$ 235–425 → ≈ 47–85/un.** |

**Cenário C — PCB + PCBA completa na China (montagem na fábrica):**

| Item | R$ |
|---|---|
| PCB | 12–25/un. |
| Setup PCBA + stencil (fixo por lote) | 130–260 |
| Componentes SMD via LCSC + mão de obra | 40–70/un. |
| Through-hole/potência soldados localmente (bornes AC, opto sense, relé) | 15–30/un. |
| ESP32-WROOM | 30–60/un. |
| **A partir de ~30 un. (setup diluído)** | **≈ R$ 110–180/un.** |

### 11.3 Recomendação custo-benefício

| Cenário | Custo/un. | Quando |
|---|---|---|
| A — módulos | 190–320 | Validação de firmware/bancada (fase atual) |
| **B — PCB chinesa + solda manual híbrida** | **47–85** | **Próxima fase: poucas unidades** |
| C — PCBA completa | 110–180 (c/ setup) | Somente > 30 unidades |

> **Recomendação**: Cenário B híbrido — fábrica entrega a placa nua ou com só os SMD críticos (PC817, regulador, INA226); a **parte de 110/220 VAC fica 100% sob inspeção local** (creepage ≥ 6 mm, solda, torque dos bornes). O DRV8874PWPR em HTSSOP-20 com PowerPAD exige vias térmicas na PCB; se for soldar manualmente, use estêncil e pasta de solda no pad térmico, eliminando o setup de PCBA.

---

## 12. Dimensionamento de Eletrodos (Cu 99,9%) — estudo v1.2

### 12.1 Área e massa por bitola comercial (barra cilíndrica, 150 mm imersos)

| Bitola | Ø (mm) | Área/barra (cm²) | Massa/barra (g) |
|---|---|---|---|
| 1/8" | 6,35 | 30 | 38 |
| 3/8" | 9,5 | 45 | 85 |
| 1/2" | 12,7 | 60 | 170 |
| **5/8"** | **15,9** | **75** | **267** |
| 3/4" | 19,1 | 90 | 383 |
| 1" | 25,4 | 120 | 679 |

### 12.2 Densidade de corrente — hipótese de projeto

O firmware calcula `J = I / área anódica geométrica efetiva`. O alvo de 8 mA/cm² e o alerta de 10 mA/cm² são **hipóteses configuráveis para iniciar as simulações**, não limites químicos universais nem resultados validados nesta célula. A distribuição local depende de geometria, espaçamento, fluxo, química e estado superficial. A calculadora usa a superfície lateral e as duas pontas da parte imersa de cada barra, multiplicada por um fator de área efetiva ajustável. Validar a faixa de J, eficiência e aparência/estado dos eletrodos em ensaio controlado.

### 12.3 Piscina de 200.000 L — balanço de massa idealizado

Como 1 ppm ≈ 1 mg/L em água diluída, elevar 200.000 L de 0 para 0,30 ppm representa 60 g de cobre no balanço de massa. Com alvo de 0,30 ppm e decaimento configurado em 5%/dia, a reposição idealizada é 3 g/dia. Pela lei de Faraday, Cu → Cu²⁺ corresponde a aproximadamente 1,185 g/Ah antes da eficiência real. O firmware aplica eficiência ajustável; o cobre que permanece dissolvido após inversão de polaridade ainda precisa ser medido.

Esses balanços não determinam sozinhos o tamanho da piscina atendida: a calculadora também limita corrente pelo controlador, pela fonte, pela resistência estimada/medida, pela densidade configurada e pelas horas de bomba. Consulte a simulação para cada geometria e trate a previsão de concentração como estimativa até validar por medição.

### 12.4 Vida útil do eletrodo

```
Vida (dias) = M_usável ÷ (Cu demandado/dia)
M_usável ≈ 50% da massa geométrica imersa (aproximação até restar 70% do raio: 1 − 0,7² ≈ 51%)
Cu demandado/dia = decay% × ppm_alvo × volume(m³)   [g/dia]
```

O fator de 50% é apenas uma base geométrica para a simulação; não modela linha d'água, desgaste irregular, redeposição no cátodo ou passivação. A vida calculada deve ser considerada indicativa.

| Cenário de decay | Cu/ano (200 m³, alvo 0,30 ppm) | Vida: 2 barras ½" × 150 mm (~170 g úteis) | Vida: 4 pares 5/8" × 200 mm (~1,42 kg úteis) |
|---|---:|---:|---:|
| 1,5%/dia (cenário) | ~0,33 kg | ~6,2 meses | ~51,8 meses |
| 5%/dia (padrão atual) | ~1,10 kg | ~1,9 meses | ~15,5 meses |
| 10%/dia (cenário) | ~2,19 kg | ~0,9 mês | ~7,8 meses |

> Valores são contas geométricas com 50% de massa utilizável, não previsão validada de troca. O firmware parte de **5%/dia** e auto-ajusta a taxa pelas medições de PPM (EMA α=0,3, clamp 0,5–15%/dia); `decay_auto_medicoes` em `/api/estado` conta os ajustes registrados.

### 12.5 Calculadora no firmware (Engenharia)

- `GET /api/eng/eletrodo` — config salva + decay atual; `POST` salva bitola/comprimento/pares (NVS: `el_diam`/`el_comp`/`el_pares`).
- `GET /api/eng/eletrodo/calc?diam_mm=&comp_mm=&pares=&volume_l=&h_bomba=&ppm_alvo=&decay_pct=&gap_mm=&fonte_v=&kappa_ms=&area_efetiva_pct=&corrente_projeto_a=` → corrente recomendada (A), PWM relativo ao PID instalado, J, capacidade vs demanda e vida indicativa. `volume_l`, `fonte_v` (12/24 V), condutividade e área efetiva podem ser alterados para simulação; `corrente_projeto_a` (até 3 A) é exclusivamente cenário de projeto e não aumenta o limite do equipamento atual. A resistência medida nas duas polaridades tem prioridade sobre o modelo geométrico. Função pura: `calcularDimensionamentoEletrodo()` em `src/cobre.cpp`.
- UI: card "Calculadora de Eletrodos" na página de Engenharia, com botão "Aplicar corrente recomendada ao modo Acompanha".
- A calculadora é **consultiva**; modelo geométrico de resistência, fator de envelhecimento, potencial equivalente e densidade de corrente são simplificações a calibrar na célula real.
- **Dois pontos de operação** no resultado: **MANUTENÇÃO** (corrente exata p/ repor a demanda nas horas de bomba indicadas — J resultante ≤ 8) e **FASE INICIAL** (J=8, subir ppm rápido), cada um com botão "Aplicar" que grava o alvo do modo Acompanha. A calculadora estima também as horas acumuladas de ionização para atingir o PPM alvo a partir do PPM atual estimado; as horas de bomba/dia são usadas somente na manutenção. Validar o PPM com kit de teste.
- Erros nunca são 400 cego: `/calc` sempre responde 200 com `motivo` específico + eco dos valores recebidos (o card exibe ambos) — diferenciável de rota inexistente (build desatualizado).
- O preview offline (`engenharia.html`) replica essas rotas em `mock/fetch-mock.js` (`eletrodoCalc()`), incluindo o ponto de manutenção.

---

> **Documento vivo** — Atualize a cada release de firmware. Próxima revisão planejada: circuito final Buck dedicado (GPIO 27, 50 kHz + filtro RC no FB).
