# Guia de Hardware e Montagem de Bancada: Protótipo Ionizador Smart V1

## 1. Mapeamento de Pinos Físicos (ESP32 DevKit 38 Pinos)

| Função | Pino ESP32 | Tipo / Sinal | Conexão no Módulo / Hardware |
| :--- | :--- | :--- | :--- |
| **PWM Buck LD24AJTA (Protótipo)** | **GPIO 25** | Saída LEDC Ch 2 (20 kHz) | Pino **VI / ADJ** do módulo LD24AJTA |
| **PWM Buck Dedicado (Futuro/Final)** | **GPIO 27** | Saída LEDC Ch 3 (50 kHz) | Injeção via filtro RC no pino **FB** do Buck dedicado |
| **Ponte H IN1** | **GPIO 18** | Saída Digital (0 Hz) | Pino **IN1** do módulo DRV8871 |
| **Ponte H IN2** | **GPIO 19** | Saída Digital (0 Hz) | Pino **IN2** do módulo DRV8871 |
| **I2C SDA (INA226)** | **GPIO 21** | I2C Dados (Pull-up 4k7) | Pino **SDA** do sensor INA226 |
| **I2C SCL (INA226)** | **GPIO 22** | I2C Clock (Pull-up 4k7) | Pino **SCL** do sensor INA226 |
| **Fluxostato** | **GPIO 33** | Entrada Digital (INPUT_PULLUP) | Contato seco do fluxostato para o GND |
| **Sensor Temp (NTC)** | **GPIO 32** | Entrada Analógica ADC1 | Divisor NTC 10k para 3.3V / resistor 10k GND |
| **Relé Bomba Auxiliar** | **GPIO 26** | Saída Digital (Aciona Bobina) | Módulo Relé 5V/12V com optoacoplador |
| **LED Status Onboard** | **GPIO 2** | Saída Digital | LED Azul na placa ESP32 |
| **LED Falha Externo** | **GPIO 4** | Saída Digital (Ativo Alto) | LED Vermelho no painel via resistor 330Ω |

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
           │ +3.3V / GND                 │ +OUT     │ PWM (VI)
           ▼                             ▼          │
┌───────────────────────┐           ┌──────────┐    │
│  ESP32 DevKit         │           │ INA226   │    │
│                       │           │ Sensor   │    │
│  GPIO 25 (PWM 20kHz) ─┼───────────┼──────────┼────┘
│  GPIO 21 (SDA) ───────┼──────────►│ SDA      │
│  GPIO 22 (SCL) ───────┼──────────►│ SCL      │
│  GPIO 18 (IN1) ───────┼──────┐    │ Shunt 10m│
│  GPIO 19 (IN2) ───────┼─┐    │    └────┬─────┘
│  GPIO 33 (Fluxo) ◄────┼─┼────┼─────────┼────────── [Fluxostato]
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

### 3.1 Módulo LD24AJTA (Driver Buck CC)
* **VCC / VIN:** Conectado diretamente nos +12V da fonte principal.
* **GND:** Ponto comum com o terra do ESP32 e da fonte 12V.
* **VI / ADJ:** Conectado diretamente ao **GPIO 25** do ESP32.
  * O sinal PWM de 20 kHz modula linearmente a corrente entregue.
  * *Dica de bancada:* Se o módulo emitir pequeno ruído ou oscilação na corrente, adicione um capacitor de $100\text{ nF}$ cerâmico entre o pino VI e o GND próximo ao módulo.
* **Saída (+ / -):** A corrente regulada vai para a entrada do sensor INA226.

### 3.2 Sensor de Tensão e Corrente INA226
* Conectado em **high-side** (linha positiva da saída do LD24AJTA passa pelo shunt $R_s = 10\text{ m}\Omega$).
* Os pinos $IN+$ e $IN-$ medem a queda diferencial no shunt.
* Pino $VBUS$ conectado a montante para monitorar a tensão real aplicada na célula (permitindo cálculo contínuo de $R = \frac{V}{I}$).
* Pinos SDA e SCL ligados com resistores de pull-up de $4.7\text{ k}\Omega$ para a linha de 3.3V.

### 3.3 Módulo Ponte H DRV8871
* **VM:** Recebe a linha positiva já regulada em corrente que sai do INA226.
* **GND:** Retorno ao terra de potência.
* **IN1 e IN2:** Conectados aos **GPIO 18 e GPIO 19**.
  * Operação estática: nível lógico estável em uma direção durante a janela horária.
  * Inversão periódica suave com rampa de corrente zero e dead-time de 500 ms.
* **OUT1 e OUT2:** Conectados diretamente aos dois eletrodos de cobre da tubulação.

---

## 4. Procedimento Seguro de Teste em Bancada

1. **Teste Sem Carga (Dry-Run):**
   * Manter `POWER_STAGE_ENABLED = false` no firmware.
   * Conectar via Wi-Fi ao AP `IONIZADOR-SMART-AP` ou rede local.
   * Verificar leituras do painel web: sensores zerados, fluxostato respondendo ao jumper físico.
2. **Teste com Carga Resistiva Dummy (Sem Água):**
   * Habilitar saída de potência via interface web.
   * Conectar um resistor de potência ($10\text{ }\Omega$ ou $15\text{ }\Omega$ de $25\text{ W}$ a $50\text{ W}$) entre OUT1 e OUT2.
   * Ajustar a corrente na interface para 500 mA:
     * Confirmar no multímetro a corrente de 500 mA.
     * Confirmar que o INA226 reporta $I \approx 0.50\text{ A}$ e $V \approx 5.0\text{ V}$ a $7.5\text{ V}$.
     * Confirmar que o cálculo de resistividade reporta o valor nominal da carga resistiva.
3. **Teste de Inversão de Polaridade:**
   * Clicar no botão de inversão manual na página de diagnóstico.
   * Observar a corrente cair suavemente até 0 A, aguardar 500 ms de pausa e inverter a polaridade no resistor sem centelhas nem picos de sobrecorrente.
4. **Teste de Proteção do Fluxostato:**
   * Abrir o contato do GPIO 33 com a corrente ligada: a saída PWM deve ir imediatamente a zero e a ponte H desligar em menos de 50 ms.
