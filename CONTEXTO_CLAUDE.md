# CONTEXTO PARA CLAUDE — Projeto Ionizador Smart V1 (ESP32 / PlatformIO)

> Copie e cole este conteúdo no Claude. Ele resume o projeto, a estrutura, a
> arquitetura e os arquivos-chave. Se precisar de mais detalhes de algum módulo,
> peça o nome do arquivo (ex.: "qual o conteúdo de src/fsm.cpp?").

---

## 1. Visão geral

- **Produto:** Ionizador Smart V1 — firmware de controle de ionização de piscina.
- **MCU:** ESP32 DevKit 38 pinos (Arduino-ESP32 core 3.x via PlatformIO).
- **Plataforma:** PlatformIO (`platformio.ini`), framework Arduino.
- **Linguagem:** C++.
- **Hardware principal:** INA226 (I2C, shunt 10 mΩ), NTC 10k opcional (ADC1), Ponte H DRV8871 (inversão de polaridade), Buck/LD24AJTA (controle de corrente), relé bomba aux., Wi-Fi STA + AP, mDNS `ionizador.local`.
- **Branch/contexto:** pasta `V403` do workspace.

---

## 2. Estrutura de pastas (árvore resumida)

```
V403/
├── platformio.ini          # Configuração de build (ESP32, partitions min_spiffs)
├── .gitignore
├── compile_commands.json
├── index.html
├── engenharia.html
├── include/                # Cabeçalhos C++
│   ├── config.h            # Limiares, pinos, versão, constantes de hardware
│   ├── estado.h            # Estado global compartilhado (extern)
│   ├── fsm.h, pid.h, protecoes.h, limpeza.h, modos.h
│   ├── agenda.h, cobre.h, horimetro.h
│   ├── rede.h, tempo_ntp.h, persistencia.h, comandos.h
│   ├── sensores.h, util_json.h
│   ├── hw_gpio.h, hw_potencia.h, hw_ina226.h, hw_ntc.h, hw_potencia.h
│   ├── web_base.h, web_pages.h, web_rotas.h
│   └── web/                # páginas em PROGMEM
├── src/                    # Implementação C++
│   ├── main.cpp            # setup() e loop() — composição da aplicação
│   ├── estado.cpp          # definições do estado global
│   ├── fsm.cpp             # máquina de estados (sequenciamento da bomba)
│   ├── pid.cpp             # malha fechada de corrente
│   ├── protecoes.cpp       # falhas, latch FAULT, auditoria
│   ├── limpeza.cpp         # sessão 1:2:1, balanceamento de eletrodo
│   ├── modos.cpp           # Bomba / Agendado / Manual
│   ├── rede.cpp            # Wi-Fi, watchdog de rede, AP
│   ├── tempo_ntp.cpp       # NTP e relógio
│   ├── persistencia.cpp    # Preferences/NVS, reset de fábrica
│   ├── comandos.cpp        # contrato de comandos HTTP
│   ├── web_base.cpp        # WebServer, auth, anti-CSRF, buffer JSON
│   ├── rotas_*.cpp         # endpoints HTTP (estado, manual, semanal, config, cobre, auditoria, eng)
│   ├── sensores.cpp        # leituras a 10 Hz, EMA de resistividade
│   ├── util_json.cpp
│   ├── hw_*.cpp            # drivers de hardware (GPIO, potência, INA226, NTC)
│   ├── agenda.cpp, cobre.cpp, horimetro.cpp, eng.cpp
│   └── rotas_auditoria.cpp, rotas_cobre.cpp, rotas_config.cpp, rotas_eng.cpp,
│       rotas_estado.cpp, rotas_manual.cpp, rotas_semanal.cpp
├── docs/
│   ├── arquitetura.md              # comportamento: FSM, PID, proteções, limpeza
│   ├── arquitetura-software.md     # mapa de módulos e contratos de divisão
│   ├── HARDWARE_PROTOTIPO.md
│   └── preview-regen.md
├── scripts/
│   ├── regen-previews.mjs
│   └── _tmp_check_mock.py
└── mock/
```

---

## 3. platformio.ini (completo)

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino

monitor_speed = 115200
upload_speed = 921600

; Particionamento: o binário com o core Arduino-ESP32 3.x (IDF 5) não cabe no
; esquema "default" (app0 de 1,25 MB — overflow em ~105%). "min_spiffs" oferece
; 1,87 MB por slot OTA (binário atual ~1,32 MB, folga ~30%) e mantém a OTA;
; SPIFFS reduzido a 128 KB, que o firmware não usa (persistência via NVS).
board_build.partitions = min_spiffs.csv

; O platformio-build.py do core Arduino-ESP32 injeta (CORE_DEBUG_LEVEL, 0) no fim
; da lista de defines e a última definição vence no pré-processador — o que anulava
; o -D do build_flags (origem do warning "'CORE_DEBUG_LEVEL' redefined" e do nível
; efetivo 0). O ProcessUnFlags roda DEPOIS do BuildFrameworks e remove a tupla
; exata ("CORE_DEBUG_LEVEL", 0), deixando somente o nível desejado do build_flags.
build_unflags =
    -D CORE_DEBUG_LEVEL=0

build_flags =
    -D CORE_DEBUG_LEVEL=1
```

---

## 4. Arquitetura de software (resumo)

### Contratos principais
- **Estado compartilhado:** declarado em `include/estado.h` (`extern`) e definido uma única vez em `src/estado.cpp`. Nenhum módulo declara estado global próprio.
- **Tipos e limiares:** `include/config.h` namespace `IonizadorConfig::*` (pinos, tempos, versão, limites).
- **Independência de driver:** drivers `hw_*.h` não leem a FSM; quem chama informa o que aplicar.
- **`src/main.cpp`:** contém APENAS `setup()` (ordem de inicialização + carga da NVS) e `loop()` (tabela de cadências). Lógica de domínio vive nos módulos.

### Módulos mais importantes
| Arquivo | Responsabilidade |
|---------|------------------|
| `src/main.cpp` | Composição: `setup()` e `loop()`, task de rede no core 0 |
| `include/estado.h` / `src/estado.cpp` | Estado global compartilhado |
| `include/fsm.h` / `src/fsm.cpp` | Máquina de estados não-bloqueante da bomba/ionização |
| `include/pid.h` / `src/pid.cpp` | Malha fechada de corrente (anti-windup) |
| `include/protecoes.h` / `src/protecoes.cpp` | Sobrecorrente, tensão, térmica, latch FAULT, auditoria circular |
| `include/limpeza.h` / `src/limpeza.cpp` | Ciclo limpeza 1:2:1, balanceamento de eletrodo |
| `include/web_base.h` / `src/web_base.cpp` + `rotas_*.cpp` | Servidor HTTP, API, páginas, rotas de bancada (`#if FIRMWARE_ENGENHARIA`) |
| `include/rede.h` / `src/rede.cpp` | Wi-Fi, watchdog inteligente de rede |
| `include/persistencia.h` / `src/persistencia.cpp` | NVS/Preferences, reset de fábrica por botão |

### Estados da FSM (resumo)
`BOOT_WAIT` → `OFF` → `WAIT_PUMP_PRE` → `PROBING_OVERCURRENT` → `WAIT_VOLTAGE_STABILIZATION` → `RAMP_UP` → `RUNNING` → (`INVERSÃO` com dead-time, `OVERTEMP_HOLD`, `FAULT` latch, `RAMP_DOWN`).

---

## 5. Conteúdo de arquivos-chave

### include/config.h (trecho — pinos, limites e versão)

```cpp
#pragma once

#ifndef FIRMWARE_ENGENHARIA
#define FIRMWARE_ENGENHARIA 1
#endif

#ifndef WATCHDOG_HARDWARE_ENABLED
#define WATCHDOG_HARDWARE_ENABLED 1
#endif

namespace IonizadorConfig {
    constexpr unsigned long SERIAL_BAUD = 115200;
    constexpr const char* FIRMWARE_VERSION = "1.1.1"; // branch V03.1

    constexpr uint32_t TEMPO_PRE_FLUXO_MIN_S   = 0;
    constexpr uint32_t TEMPO_PRE_FLUXO_MAX_S   = 600;
    constexpr uint32_t TEMPO_POS_PURGA_MIN_S   = 0;
    constexpr uint32_t TEMPO_POS_PURGA_MAX_S   = 600;
    constexpr uint32_t SONDAGEM_MIN_MS         = 200;
    constexpr uint32_t SONDAGEM_MAX_MS         = 30000;
    constexpr uint32_t ESTABILIZACAO_MIN_MS    = 200;
    constexpr uint32_t ESTABILIZACAO_MAX_MS    = 30000;
    constexpr uint32_t DEAD_TIME_MIN_MS        = 50;
    constexpr uint32_t DEAD_TIME_MAX_MS        = 5000;

    constexpr uint8_t PIN_DRV8871_IN1          = 18;
    constexpr uint8_t PIN_DRV8871_IN2          = 19;
    constexpr uint8_t PIN_BUCK_CORRENTE_CTRL   = 25;
    constexpr uint8_t PIN_BUCK_FUTURO_CTRL     = 27;
    constexpr uint8_t PIN_I2C_SDA              = 21;
    constexpr uint8_t PIN_I2C_SCL              = 22;
    constexpr uint8_t INA226_I2C_ADDR          = 0x40;
    constexpr float   INA226_SHUNT_OHM         = 0.010f;
    constexpr uint8_t PIN_SENSOR_TEMP          = 32;
    // ... (mais defines de pinos e limiares no arquivo completo)
}
```

### src/main.cpp (início — composição e task de rede)

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <Wire.h>
#include <time.h>
#include <sys/time.h>
#include <string.h>
#include <stdlib.h>
#include <esp_task_wdt.h>
#include <esp_arduino_version.h>

#include "config.h"
#include "estado.h"
// ... inclui hw_*, fsm, pid, protecoes, limpeza, agenda, modos, cobre, horimetro,
// rede, tempo_ntp, persistencia, comandos, web_base, util_json, eng (se engenharia)

// IONIZADOR SMART V1 — FIRMWARE DE PRODUÇÃO ESP32
// Hardware: Módulo LD24AJTA (Protótipo) / Driver Buck + DRV8871 + INA226
// Topologia: Corrente Contínua Pura + Inversão 0 Hz na Ponte H
// Este arquivo contém APENAS a composição: setup() e loop().

static void taskRede(void *param) {
    for (;;) {
        server.handleClient();
        gerenciarConectividadeRede();
        gerenciarAP();
        gerenciarHorario();
        atualizarAgendaSemanal();
        nvsFlushSeSujo();
#if WATCHDOG_HARDWARE_ENABLED
        esp_task_wdt_reset();
#endif
        vTaskDelay(1);
    }
}

void setup() {
    Serial.begin(IonizadorConfig::SERIAL_BAUD);
    inicializarHardware();
    inicializarLEDC();
    inicializarINA226();
    prefs.begin("ionizador", false);
    verificarResetFabrica();
    // ... carga de NVS (hr_ativas, r_med, vol_piscina, sta_ok, etc)
    // ... inicialização de módulos
}

void loop() {
    // tabela de cadências: leitura de sensores, FSM, PID, proteções, etc.
}
```

### docs/arquitetura.md (resumo da FSM e controle)

> Ver documento completo na pasta `docs/`. Resume: FSM não-bloqueante, PID malha fechada (Kp=40, Ki=10, Kd=0), inversão anti-desgaste da Ponte H com dead-time, watchdog de tarefa (30 s) e watchdog inteligente de rede (15 min–48 h).

---

## 6. Como usar este contexto com o Claude

1. Cole este conteúdo numa nova conversa no Claude.
2. Diga: "Analise este firmware ESP32. Aqui está o resumo de estrutura e arquitetura. Tenho interesse em X" (substitua X por: segurança, refatoração, correção de bug, documentação, otimização de flash, etc).
3. Se precisar que o Claude leia um módulo específico, forneça o nome do arquivo (ex.: `src/protecoes.cpp`) e peça o conteúdo, ou cole o conteúdo desse arquivo na conversa.

---

## 7. Arquivo complementar para manter atualizado

Use `atualizar_contexto_claude.sh` (script shell) para regenerar este arquivo automaticamente sempre que mudar o projeto.

```bash
# No terminal do Acode / Termux, dentro da pasta V403:
chmod +x atualizar_contexto_claude.sh
./atualizar_contexto_claude.sh
```
