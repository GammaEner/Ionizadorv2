# Guia de Hardware e Montagem de Bancada: Protótipo Ionizador Smart V1

> **Versão alinhada ao firmware `src/main.cpp` v1.1.1 (branch V03.1)** — Pinagem, topologia, módulos e procedimentos de teste reflentem o código de produção.

---

## 1. Mapeamento de Pinos Físicos (ESP32 DevKit 38 Pinos)

| Função | Pino ESP32 | Tipo / Sinal | Conexão no Módulo / Hardware | Proteção Obrigatória |
| :--- | :--- | :--- | :--- | :--- |
| **PWM Buck LD24AJTA (Protótipo)** | **GPIO 25** | Saída LEDC Ch 2 (20 kHz) | Pino **VI / ADJ** do módulo LD24AJTA | Pull-down 10 kΩ externo ao GND |
| **PWM Buck Dedicado (Futuro/Final)** | **GPIO 27** | Saída LEDC Ch 3 (50 kHz) | Injeção via filtro RC no pino **FB** do Buck dedicado | Pull-down 10 kΩ externo ao GND (reservado) |
| **Ponte H IN1** | **GPIO 18** | Saída LEDC Ch 0 (5 kHz / 0 Hz estático) | Pino **IN1** do módulo DRV8871 | Pull-down 10 kΩ externo ao GND |
| **Ponte H IN2** | **GPIO 19** | Saída LEDC Ch 1 (5 kHz / 0 Hz estático) | Pino **IN2** do módulo DRV8871 | Pull-down 10 kΩ externo ao GND |
| **I2C SDA (INA226)** | **GPIO 21** | I2C Dados (400 kHz) | Pino **SDA** do sensor INA226 | Pull-up 4.7 kΩ externo ao +3.3V |
| **I2C SCL (INA226)** | **GPIO 22** | I2C Clock (400 kHz) | Pino **SCL** do sensor INA226 | Pull-up 4.7 kΩ externo ao +3.3V |
| **Sensor Temp (NTC)** | **GPIO 32** | Entrada Analógica ADC1_CH4 | Divisor NTC 10k ao +3.3V / resistor fixo 10k ao GND + 100 nF cerâmico | **Opcional** (desativável via web → fallback 25°C). Conversão: modelo Beta ratiométrico (B=3950 K padrão — **validar em bancada**) |
| **Relé Bomba Auxiliar** | **GPIO 26** | Saída Digital (Active-Low) | Módulo Relé 5V/12V com optoacoplador | Pull-up 10 kΩ ao +3.3V no pino do opto |
| **LED Status Onboard** | **GPIO 2** | Saída Digital | LED Azul na placa ESP32 | — |
| **LED Status Operacional** | **GPIO 23** | Saída Digital | LED Verde no painel via resistor 330Ω | Pino **livre de strapping** |
| **LED Falha Externo** | **GPIO 4** | Saída Digital (Ativo Alto) | LED Vermelho no painel via resistor 330Ω | — |
| **Reset Fábrica (NVS)** | **GPIO 13** | Entrada Digital (INPUT_PULLUP) | Botão para GND (segurar 3 s no boot) | Pino **livre de strapping** |

> **⚠️ Strapping Pins Proibidos em Acionamento**: GPIO 0, 2, 12, 15 **não são usados** para nenhum periférico de potência/sinalização, garantindo boot seguro sempre.

---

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
└───────────────────────┘ │    │         │
                          │    │         ▼
                          │    │    ┌─────────────────────┐
                          │    └───►│ IN1                 │
                          └────────►│ IN2   Módulo Ponte H│
                                    │       DRV8871       │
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
* Pino $VBUS$ conectado a montante para monitorar tensão real na célula (cálculo $R = V/I$ contínuo).
* **I2C Heartbeat & Recuperação** (firmware):
  * 5 falhas consecutivas **OU** taxa ≥ 25% em janela 10 s **OU** 2 s sem leitura válida → dispara 9 pulsos clock em SCL (GPIO 22) + condição STOP → retry → se persistir: latch `E_I2C_FAILURE` + corte potência imediato.
  * Detecção de leitura **congelada**: par V/I bit-exato sem variação por 30 s com potência aplicada → `E_SENSOR_FREEZE`.

### 3.3 Módulo Ponte H DRV8871
* **VM:** Recebe a linha positiva já regulada em corrente que sai do INA226 (pós-shunt).
* **GND:** Retorno ao terra de potência (comum com ESP32 e fonte 12V).
* **IN1 (GPIO 18) e IN2 (GPIO 19):** Comutação **estática a 0 Hz** durante o ciclo de ionização (nível lógico estável).
  * Pull-downs 10 kΩ externos garantem Hi-Z (desligado) durante boot/reset.
  * **Inversão de polaridade** com dead-time 2000 ms:
    1. Corrente → 0 no LD24AJTA (duty 0%)
    2. IN1=0, IN2=0 (Hi-Z) por 2000 ms
    3. Inverte lado ativo (IN1↔IN2)
    4. Retoma rampa de corrente
* **OUT1 e OUT2:** Conectados diretamente aos dois eletrodos de cobre da tubulação.

---

## 4. Topologia de Controle (Resumo Firmware)

| Camada | Descrição |
|--------|-----------|
| **FSM Principal** | 10 estados não-bloqueantes: `BOOT_WAIT` → `OFF` → `WAIT_PUMP_PRE` → `PROBING_OVERCURRENT` → `WAIT_VOLTAGE_STABILIZATION` → `RAMP_UP` → `RUNNING` ↔ `RAMP_DOWN` → `WAIT_PUMP_POST` → `OFF`; estados de falha: `OVERTEMP_HOLD`, `FAULT` (latch) |
| **PID Malha Fechada** | Loop 50 ms (ajustável). Setpoint = `targetPct% × I_nominal` (padrão 1.2 A). Kp=40, Ki=10, Kd=0. Anti-windup. Durante **Limpeza**: setpoint = `LIMPEZA_INOM_A` (1.5 A). Saída: duty 0–100% → LD24AJTA via GPIO 25. |
| **Inversão Anti-Desgaste** | Gatilho: carga acumulada ≥ 1.0 Ah **OU** tempo ionizando ≥ 3600 s. Dead-time 500 ms (corrente 0 + Hi-Z ponte H). Zera contadores de carga/tempo ao inverter. |
| **Limpeza Eletrodos (1:2:1)** | Corrente regulada PID (1.5 A) por 1–30 min (padrão 10 min). Fases: 25% polo original → dead-time → 50% invertido → dead-time → 25% polo original. **Sempre termina no polo original**. Mutuamente exclusiva com Modo Manual. |
| **Proteção Elétrica** | Sobrecorrente >1.5 A (sondagem e RUNNING), tensão <10.5 V / >13.8 V, temperatura >60°C (auto-reset <50°C), célula sem água (corrente <20 mA na sondagem), I2C heartbeat/freeze. |
| **Dosagem Cobre** | Modelo Faraday (1.185 g/Ah) × eficiência (0.90 padrão) − decaimento diário (10% padrão). Histórico 60 medições NVS. Calculadora web 2 fases (Inicial 0.40 ppm / Manutenção 0.30 ppm). |

---

## 5. Procedimento Seguro de Teste em Bancada

### 5.1 Preparação Física
1. **Verifique pull-downs 10 kΩ** em GPIO 18, 19, 25, 27 (para GND).
2. **Verifique pull-ups 4.7 kΩ** em GPIO 21 (SDA), 22 (SCL) para +3.3V.
3. **Verifique pull-up 10 kΩ** no pino do optoacoplador do relé (GPIO 26 → +3.3V).
4. **Conferir shunt 10 mΩ** no INA226 (marcação R010 ou 0.010).
5. **NTC 10k + 100 nF** em GPIO 32 (se usar sensor temp; caso contrário, desative na web).
6. **Carga resistiva dummy**: resistor 10–15 Ω / 25–50 W entre OUT1 e OUT2 do DRV8871.

### 5.2 Teste Sem Carga (Dry-Run) — `POWER_STAGE_ENABLED = false` (padrão)
1. Alimente com 12V. ESP32 sobe AP `IONIZADOR-SMART-AP` (senha `12345678`).
2. Conecte no `192.168.4.1` ou `http://ionizador.local` (mDNS).
3. **Página Engenharia** (se firmware engenharia): verifique leituras INA226 zeradas, Manufacturer ID `0x5449`, NTC respondendo (ou fallback 25°C).
4. Teste LED status (GPIO 23), LED falha (GPIO 4), relé bomba (GPIO 26 — click audível).
5. Teste botão reset fábrica (GPIO 13, segurar 3 s no boot → apaga NVS).

### 5.3 Teste com Carga Resistiva Dummy (Sem Água)
1. Na web, **habilite saída de potência** (chave "Liberar Potência" na página Engenharia ou via API).
2. Ajuste PWM manual para 50% → rampa suave 1%/50ms.
3. **Confirme no multímetro**: corrente ≈ 500 mA (resistor 10 Ω @ ~5 V).
4. **Confirme INA226**: `I ≈ 0.50 A`, `V ≈ 5.0 V`, `R ≈ 10 Ω` (card resistividade).
5. Teste **inversão manual** (botão na Engenharia): corrente cai a 0, 500 ms pausa, polaridade inverte, rampa sobe — sem centelhas nem picos.
6. Teste **proteção célula sem água**: desconecte carga → prossiga para sondagem (5% duty) → após 1 s corrente abaixo de 50% da esperada (mínimo entre 5%×I_nominal e 5%×V/R_média) → deve travar `E_CELULA_SEMA_AGUA`.

### 5.4 Teste de Proteções
| Proteção | Como Provocar | Esperado |
|----------|---------------|----------|
| `E_SHORT_CIRCUIT` | Curto-circuitar OUT1-OUT2 na sondagem | Latch FAULT imediato, potência cortada |
| `E_OVERCURRENT` | Reduzir resistor dummy p/ < 8 Ω em RUNNING | Latch FAULT |
| `E_OVERVOLTAGE` | Aumentar fonte p/ > 13.8 V | Latch FAULT |
| `E_UNDERVOLTAGE` | Baixar fonte p/ < 10.5 V | Latch FAULT |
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

## 6. Checklist de Comissionamento (Produção)

- [ ] Pull-downs 10k: GPIO 18, 19, 25, 27 medidos < 1 Ω para GND
- [ ] Pull-ups 4k7: GPIO 21, 22 medidos 4.7 kΩ para +3.3V
- [ ] Pull-up 10k: GPIO 26 (opto relé) medido 10 kΩ para +3.3V
- [ ] Shunt INA226: 10 mΩ confirmado (multímetro 4 fios)
- [ ] NTC 10k + 100nF em GPIO 32 (ou desativado na web)
- [ ] **Validar conversão de temperatura em bancada** (banho quente vs. termômetro; B=3950 K é padrão não confirmado do componente)
- [ ] Fonte 12V estável 11.5–13.5 V sob carga
- [ ] DRV8871 VM conectado **pós-INA226** (lado alto do shunt)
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
TENSAO_MIN_V_PADRAO = 10.5f;
TENSAO_MAX_V_PADRAO = 13.8f;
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
| Modo Choque | 100% PWM bruto, 1–6 h | **Limpeza 1:2:1** corrente regulada PID, 1–30 min |
| PID | Apenas página Engenharia | **Loop de controle normal** (Manual + Semanal + Limpeza) |
| I2C Proteção | Contador simples | **Heartbeat janela deslizante + 9 pulsos SCL + freeze detection** |
| Watchdog Rede | Reset fixo 15 min | **Refinado: 15 min–48 h, cessa >48 h, inativo em AP** |
| Pinagem LED Status | GPIO 2 (onboard) | **GPIO 23 (livre strapping)** + onboard GPIO 2 mantido para Wi-Fi |
| Calculadora PPM | Não existia | **2 fases (Inicial/Manutenção) + autocalibração + histórico NVS** |
| Auditoria | 20 registros | **50 registros + export CSV** |
| JSON Parser | ArduinoJson (heap) | **Parser tolerante zero-heap (buffers estáticos)** |

---

> **Documento vivo** — Atualize a cada release de firmware. Próxima revisão planejada: circuito final Buck dedicado (GPIO 27, 50 kHz + filtro RC no FB) e NTC terminal lado seco (GPIO 33 reservado).