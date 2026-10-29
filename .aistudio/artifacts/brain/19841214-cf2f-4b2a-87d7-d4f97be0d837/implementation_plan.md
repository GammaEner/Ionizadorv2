# Plano de Engenharia Revisado: Estágio de Corrente Contínua CC/CV com Buck e Ponte H DRV8871

## 1. Visão Geral da Arquitetura em Cascata

A ionização eletrolítica na célula de placas de cobre exige **corrente contínua (DC) estável** (0,2 A a 1,2 A) para evitar desgaste mecânico prematuro dos eletrodos e perdas por capacitância de dupla camada.

A topologia em cascata adotada desacopla a **regulação de magnitude** da **comutação de polaridade**:

```
[ Fonte 12V 2A ]
       │
       ▼
[ Módulo Buck LD24AJTA ] ── (Regula amplitude de Corrente DC: 0 a 1.2A via PWM no pino VI)
       │
       ▼
[ Sensor INA226 ] ───────── (Monitoramento I2C em tempo real de Tensão e Corrente)
       │
       ▼
[ Ponte H DRV8871 ] ─────── (Comutador de Polaridade ESTÁTICO: 0 Hz, sem PWM na água)
       │
       ▼
[ Eletrodos de Cobre ] ──── (Célula de ionização na tubulação com intertravamento por fluxostato)
```

---

## 2. Implementação do Protótipo: Módulo LD24AJTA via PWM

### 2.1 Características do Pino VI (ADJ / PWM) do LD24AJTA
O módulo LD24AJTA possui circuito integrado com entrada multifuncional de dimerização/ajuste (pino **VI** / **ADJ**):
* **Compatibilidade Lógica Direta:** O pino VI aceita níveis lógicos de $3.3\text{ V}$ do ESP32 diretamente, sem necessidade de conversores de nível lógico (*level shifters*).
* **Controle por Ciclo de Trabalho (Duty Cycle):**
  A corrente de saída média entregue pelo módulo é diretamente proporcional ao ciclo de trabalho $D$ do sinal PWM:
  $$I_{out} = I_{max} \times D = I_{max} \times \frac{T_{ON}}{T_{periodo}}$$
  Onde $I_{max}$ é definido pelo resistor de shunt de corrente interno da placa ($R_{cs}$, tipicamente ajustado para $1.2\text{ A}$ a $1.5\text{ A}$).
* **Faixa de Frequência Recomendada:**
  * **Modo A — PWM Direto de Média Frequência (1 kHz a 20 kHz):** O controlador interno do módulo faz a integração da corrente com ondulação suave.
  * **Modo B — PWM Filtrado por RC Local (Opcional):** Se for necessário eliminar qualquer resíduo de chaveamento no pino VI, um resistor de $1\text{ k}\Omega$ e um capacitor de $100\text{ nF}$ formam um filtro passa-baixa analógico na entrada do pino.

### 2.2 Configuração do ESP32 (Firmware / Hardware)
* **Pino de Saída PWM:** **GPIO 25** (utilizando o periférico de hardware **LEDC** do ESP32).
* **Parâmetros do LEDC:**
  * Canal: LEDC Channel 2
  * Frequência: **20.000 Hz** (20 kHz, acima da faixa audível, eliminando zumbidos acústicos).
  * Resolução: **10 bits** (0 a 1023 passos), permitindo resolução de controle fino de corrente de $\approx 1.2\text{ mA}$ por passo.
* **Malha Fechada com INA226 (I2C):**
  * O sensor INA226 lê a corrente real entregue pelo LD24AJTA a cada 100 ms.
  * Se a condutividade da água subir (ex: aumento de sais ou temperatura), a malha lenta do ESP32 reduz o duty cycle para manter o setpoint (ex: 800 mA).
  * Se a condutividade cair, a malha eleva o duty cycle até a tensão de teto (12V) ser atingida.

---

## 3. Comutação de Polaridade: Módulo DRV8871 (0 Hz Estático)

### 3.1 Função Exclusiva de Reversão Estática
* A ponte H DRV8871 **NÃO opera com chaveamento PWM**. O chaveamento de potência já é realizado em alta frequência e filtrado pelo indutor/capacitores do LD24AJTA.
* O DRV8871 opera puramente como um inversor de sentido de corrente a **0 Hz**:
  * **Polaridade Direta:** `IN1 = HIGH`, `IN2 = LOW` (mantido estático por 1 a 4 horas).
  * **Polaridade Reversa:** `IN1 = LOW`, `IN2 = HIGH` (mantido estático por 1 a 4 horas).
  * **Standby / Desligado:** `IN1 = LOW`, `IN2 = LOW` (alta impedância, corrente zero).

### 3.2 Sequenciamento Seguro de Inversão (Zero Transiente)
A inversão periódica ocorre para autolimpeza dos eletrodos sem estresse de arco elétrico:
1. **Rampa de Descida (Soft-Down):** O ESP32 reduz o duty cycle do PWM do LD24AJTA para 0% suavemente ao longo de 500 ms.
2. **Corte da Ponte H:** Com a corrente em zero, coloca `IN1 = LOW` e `IN2 = LOW`.
3. **Dead-Time de Descarga:** Aguarda **500 ms** em circuito aberto para descarga de potencial residual dos eletrodos.
4. **Comutação da Ponte:** Inverte os níveis lógicos (ex: ativa `IN2 = HIGH`).
5. **Rampa de Subida (Soft-Start):** O ESP32 eleva gradualmente o PWM do LD24AJTA até atingir a corrente nominal de trabalho.

---

## 4. Circuito Final Dedicado (Decisão Pós-Bancada)

Conforme alinhado, a seleção do circuito integrado definitivo para a placa de produção (PCB única) será realizada **após os ensaios práticos do protótipo**, com base nos seguintes dados coletados na bancada:
* Eficiência térmica e aquecimento em regime de 1.0 A a 1.2 A contínuos.
* Faixa de excursão de tensão necessária para diferentes tipos e temperaturas de água.
* Resposta da malha de feedback (se optaremos por controlador síncrono com injeção de offset no pino FB ou CI dedicado de corrente constante).

---

## 5. Plano de Testes e Validação em Bancada

### 5.1 Ensaio 1: Linearidade PWM vs. Corrente no LD24AJTA
* Conectar carga resistiva de potência ($10\text{ }\Omega$ / $25\text{ W}$) na saída do LD24AJTA.
* Variar o duty cycle do GPIO 25 de 0% a 100% em passos de 10%.
* Medir com amperímetro e comparar com a leitura do INA226 para calibrar o ganho da malha.

### 5.2 Ensaio 2: Comutação Sem Arco com DRV8871
* Conectar osciloscópio nos terminais de saída do DRV8871 e no resistor shunt do INA226.
* Acionar o comando de reversão manual na página web do ESP32.
* Confirmar a rampa descendente de corrente a zero, o intervalo de dead-time de 500 ms e a ausência de picos transitórios de tensão.

### 5.3 Ensaio 3: Intertravamento por Fluxostato e Alarme de Resistividade
* Simular desconexão do fluxostato (GPIO 33 em nível HIGH): a ionização deve cessar imediatamente.
* Simular variação de resistividade da água: confirmar cálculo de $R = \frac{V}{I}$ e disparo do alarme caso ultrapasse a tolerância de 50% da média histórica.
