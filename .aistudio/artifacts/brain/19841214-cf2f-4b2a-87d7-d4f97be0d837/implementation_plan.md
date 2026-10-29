# Plano de Implementação — Ionizador Smart V1

## 1. Contexto e Objetivos
Atender às cinco novas solicitações do projeto com rigor de sistemas embarcados (ESP32) e interface web responsiva otimizada para operação em celulares:
1. **I2C Heartbeat & Barramento**: Monitorar leituras do INA226; ao acumular mais de 5 falhas consecutivas de ciclo, acionar rotina de recuperação por firmware (9 pulsos em SCL + STOP condition) e, caso persista, disparar a falha crítica `E_I2C_FAILURE` com corte imediato de potência.
2. **Periféricos Independentes na Programação Semanal**: Adicionar na aba Semanal seletores próprios para fluxostato, sensor de temperatura e bomba auxiliar, desacoplados dos seletores da aba Manual.
3. **Modo Choque (Semanal e Manual)**: Permitir ativação de choque (100% PWM com duração configurável em horas) em ambas as abas, com temporizador regressivo e bloqueio automático de sobrecarga.
4. **Botão Salvar Volume da Piscina**: Implementar botão de gravação com feedback tátil e visual de confirmação (animação de cor, ícone de verificação e texto de sucesso que retorna ao estado padrão).
5. **Leitura Manual de PPM de Cobre (Fases Inicial e Manutenção)**: Desenvolver calculadora e registrador de PPM de cobre, estimando as horas de ionização necessárias com base no volume da piscina e no déficit de cobre até a faixa ideal (0,2 a 0,4 ppm).

---

## 2. Decisões Técnicas Alinhadas com o Usuário
- **Cálculo de PPM**: Estimativa fundamentada na massa de cobre necessária ($\Delta \text{ppm} \times \text{Volume}$) dividida pela taxa de liberação eletrolítica teórica dos eletrodos em corrente nominal, gerando a recomendação exata de horas de ciclo para a Fase Inicial (elevação) e Fase de Manutenção (compensação).
- **Modo Choque**: 100% de PWM temporizado (ajustável de 1h a 6h), garantindo que a piscina receba super-ionização sem risco de permanecer esquecida em potência máxima.
- **I2C Heartbeat**: Se o ciclo de reset de 9 pulsos não restaurar a comunicação, o sistema bloqueia em `E_I2C_FAILURE` mantendo PWM em 0% e LED/relé seguros, sem reinicializar abruptamente o ESP32.

---

## 3. Modificações Propostas por Arquivo

### `include/config.h`
- Definição do novo código de falha `E_I2C_FAILURE` e parâmetros de temporização do heartbeat (`MAX_I2C_FAILURES = 5`).
- Parâmetros eletrolíticos para estimativa de PPM (massa atômica do cobre, constante de Faraday aproximada para eletrodos de liga de cobre comercial, taxa de liberação ~1,18 g/Ah).
- Limites recomendados de PPM: mínimo 0,20 ppm, alvo 0,30 ppm, máximo 0,40 ppm.
- Faixa de duração do Modo Choque: 1 a 6 horas (padrão 2 horas).

### `src/main.cpp`
- **Rotina de Recuperação de Barramento I2C (`recoverI2CBus`)**: Tenta destravar linhas SDA/SCL presas com 9 pulsos de clock no pino SCL em modo open-drain/output antes de reinicializar o `Wire.begin(I2C_SDA, I2C_SCL)`.
- **Contador de Heartbeat**: Incrementa a cada falha de leitura do INA226; ao atingir 5 ciclos, executa a recuperação; se persistir, comuta o estado para `FAULT` com código `E_I2C_FAILURE`.
- **Estruturas de Periféricos Desacopladas**:
  - `struct PerifericosConfig` instanciada para `manualPerifericos` e `semanalPerifericos`.
- **Lógica do Modo Choque**:
  - Variáveis de estado do choque (`modoChoqueAtivo`, `tempoRestanteChoqueMs`, `duracaoChoqueHoras`).
  - Override temporário do PWM para 100% com contagem de tempo real.
- **Cálculo e Registro de PPM**:
  - Função `calcularHorasIonizacao(float ppmAtual, float ppmAlvo, uint32_t volumeLitros, float correnteNominalA)`.
  - Tratamento das Fases Inicial e Manutenção.
- **Volume da Piscina**:
  - Gravação dedicada do volume com confirmação.

### `simulador/parametros.py` e `simulador/protecao.py` (Suíte Python)
- Adição de `E_I2C_FAILURE` às falhas reconhecidas do sistema, com política de bloqueio seguro.
- Atualização dos testes automatizados em `test/` para cobrir o novo código de erro.

### `src/firmwareCode.ts`
- Atualização do espelho em string do código C++ completo para que o botão "Copiar Código Completo" no celular continue entregando 100% do firmware compilável e limpo.

### `src/App.tsx` & Interface Web
- **Aba Semanal**:
  - Adição da seção "Entradas e Periféricos Independentes (Semanal)" com seletores para Fluxostato, Sensor de Temperatura e Bomba Auxiliar.
  - Botão e configuração do "Modo Choque Semanal" com slider de duração (1h a 6h).
- **Aba Manual**:
  - Seção do "Modo Choque Manual" com ativação rápida, slider de duração e tempo decorrido.
- **Volume da Piscina**:
  - Botão dedicado "Salvar Volume" com animação de feedback (mudança para verde/ícone de check/texto "Volume Salvo!") por 2,5 segundos.
- **Nova Seção: Monitoramento e Ajuste de PPM de Cobre**:
  - Seleção de Fase: "Fase Inicial (Sem Cobre)" vs "Fase de Manutenção".
  - Entrada do PPM medido no fotômetro/kit de teste (ex: 0,05 ppm).
  - Cálculo instantâneo das horas sugeridas de funcionamento diário ou de ciclo para atingir a faixa ideal de 0,2 a 0,4 ppm.
- **Card de Diagnóstico I2C**:
  - Exibição do status do I2C Heartbeat, contador de falhas consecutivas e botão de teste para simular falha no barramento.

---

## 4. Plano de Verificação e Testes
1. **Compilação do Frontend**: Executar `compile_applet` e `lint_applet` para garantir TypeScript livre de erros.
2. **Suíte de Testes Python**: Executar `python3 -m unittest discover -s test -v` para certificar que todos os 47 testes passam sem regressões.
3. **Validação Funcional no Navegador**:
   - Testar o botão "Salvar Volume" e conferir animação visual de sucesso.
   - Testar calculadora de PPM nas duas fases e validar consistência dos cálculos matemáticos.
   - Testar ativação do Modo Choque em ambas as abas com contagem regressiva.
   - Testar independência dos seletores de periféricos da aba Semanal versus Manual.
   - Testar simulação de falha I2C (5 leituras seguidas) e transição para `E_I2C_FAILURE`.
4. **Entrega Código Limpo**: Fornecer arquivos integrais prontos para copiar no celular.
