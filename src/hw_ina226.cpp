#include "hw_ina226.h"
#include "estado.h"
#include "diagnostico.h"

#include <Wire.h>

// ============================================================================
// Driver do INA226 — movido de src/main.cpp na Fase A2 (mudança mecânica:
// nenhuma lógica alterada).
// ============================================================================

void recoverI2CBus() {
    Wire.end();
    pinMode(IonizadorConfig::PIN_I2C_SDA, INPUT_PULLUP);
    pinMode(IonizadorConfig::PIN_I2C_SCL, OUTPUT);

    // 9 pulsos no pino SCL para liberar qualquer periférico que esteja retendo a linha SDA em nível baixo
    for (uint8_t i = 0; i < 9; i++) {
        digitalWrite(IonizadorConfig::PIN_I2C_SCL, HIGH);
        delayMicroseconds(10);
        digitalWrite(IonizadorConfig::PIN_I2C_SCL, LOW);
        delayMicroseconds(10);
    }

    // Condição de STOP I2C: transição de LOW para HIGH em SDA com SCL em nível alto
    pinMode(IonizadorConfig::PIN_I2C_SDA, OUTPUT);
    digitalWrite(IonizadorConfig::PIN_I2C_SDA, LOW);
    digitalWrite(IonizadorConfig::PIN_I2C_SCL, HIGH);
    delayMicroseconds(10);
    digitalWrite(IonizadorConfig::PIN_I2C_SDA, HIGH);
    delayMicroseconds(10);

    // Reconfigura pinos para modo I2C nativo
    Wire.begin(IonizadorConfig::PIN_I2C_SDA, IonizadorConfig::PIN_I2C_SCL);
    Wire.setClock(400000);
    Serial.println("[I2C HEARTBEAT] Procedimento de recuperação de barramento concluído (9 pulsos de clock em SCL).");
}

void inicializarINA226() {
    Wire.begin(IonizadorConfig::PIN_I2C_SDA, IonizadorConfig::PIN_I2C_SCL);
    Wire.setClock(400000); // Fast Mode 400 kHz

    // Configura o INA226 (0x4527): média de 16 amostras, conversão 1,1 ms no
    // shunt e 332 µs no bus - tempo total de conversão ~23 ms (adequado a 10 Hz)
    Wire.beginTransmission(IonizadorConfig::INA226_I2C_ADDR);
    Wire.write(0x00); // Configuration Register
    Wire.write(0x45); // MSB
    Wire.write(0x27); // LSB
    Wire.endTransmission();

    // Verificação de identidade do dispositivo (Manufacturer ID = 0x5449 "TI")
    // Evita aceitar dados de um dispositivo errado que responda em 0x40.
    Wire.beginTransmission(IonizadorConfig::INA226_I2C_ADDR);
    Wire.write(0xFE); // Manufacturer ID
    if (Wire.endTransmission(false) == 0 &&
        Wire.requestFrom((uint8_t)IonizadorConfig::INA226_I2C_ADDR, (uint8_t)2) == 2) {
        uint16_t mfg = (Wire.read() << 8) | Wire.read();
        inaManufacturerId = mfg; // guardado para diagnóstico da página de Engenharia
        if (mfg != 0x5449) {
            Serial.printf("[I2C] AVISO: Manufacturer ID inesperado (0x%04X) no endereco 0x40.\n", mfg);
        } else {
            inaIdentificadoNoBoot = true;
            Serial.println("[I2C] INA226 identificado com sucesso (Manufacturer ID 0x5449).");
        }
    } else {
        Serial.println("[I2C] AVISO: INA226 nao respondeu a leitura de identidade no boot.");
    }
}

static bool tentarLeituraBrutaINA226(float &tensao, float &corrente) {
    // 1. Leitura do Bus Voltage (Registrador 0x02, LSB = 1.25 mV)
    Wire.beginTransmission(IonizadorConfig::INA226_I2C_ADDR);
    Wire.write(0x02);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom((uint8_t)IonizadorConfig::INA226_I2C_ADDR, (uint8_t)2) != 2) return false;

    int16_t rawBus = (Wire.read() << 8) | Wire.read();
    tensao = rawBus * 0.00125f;

    // 2. Leitura do Shunt Voltage (Registrador 0x01, LSB = 2.5 uV)
    Wire.beginTransmission(IonizadorConfig::INA226_I2C_ADDR);
    Wire.write(0x01);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom((uint8_t)IonizadorConfig::INA226_I2C_ADDR, (uint8_t)2) != 2) return false;

    int16_t rawShunt = (Wire.read() << 8) | Wire.read();
    float vShunt = rawShunt * 0.0000025f;
    corrente = fabsf(vShunt / IonizadorConfig::INA226_SHUNT_OHM);

    return true;
}

// Registra uma leitura I2C bem-sucedida e atualiza os marcadores de frescor/variação.
static void confirmarLeituraSensorValida(float tensao, float corrente) {
    leituraSensorValida = true;
    msUltimaLeituraValida = millis();

    // Detecção de leitura CONGELADA: se o par V/I vier bit-exato e repetido com
    // potência aplicada por tempo excessivo, o registrador do INA226 está travado.
    if (tensao != ultimaTensaoConfiavel || corrente != ultimaCorrenteConfiavel) {
        ultimaTensaoConfiavel = tensao;
        ultimaCorrenteConfiavel = corrente;
        msUltimaMudancaSensor = millis();
    }
}

LeituraINA lerINA226(float &tensao, float &corrente) {
    // Registra a amostra (sucesso ou falha) na janela deslizante de diagnóstico
    amostrasJanelaI2C++;

    if (tentarLeituraBrutaINA226(tensao, corrente)) {
        falhasConsecutivasI2C = 0;
        confirmarLeituraSensorValida(tensao, corrente);
        verificarTaxaFalhasI2C();
        return LeituraINA::OK;
    }

    // Leitura falhou: incrementa o heartbeat de falhas consecutivas e a janela
    falhasConsecutivasI2C++;
    falhasJanelaI2C++;
    leituraSensorValida = false;
    Serial.printf("[I2C HEARTBEAT] Falha na comunicacao com o INA226 (%d/%d falhas consecutivas)\n",
                  falhasConsecutivasI2C, IonizadorConfig::I2C_HEARTBEAT_MAX_FAILURES);

    // Mantém os últimos valores válidos (tensao/corrente são referências para
    // sensorTensaoV/sensorCorrenteA — não sobrescrever evita inserir dados falsos)
    tensao = sensorTensaoV;
    corrente = sensorCorrenteA;

    // Condições de bloqueio: falhas consecutivas, barramento instável na janela
    // ou dados obsoletos por tempo excessivo (cobre falha intermitente).
    bool dadosObsoletos = (millis() - msUltimaLeituraValida > IonizadorConfig::I2C_DADOS_OBSOLETOS_MS);
    bool instavel = verificarTaxaFalhasI2C();

    if (falhasConsecutivasI2C >= IonizadorConfig::I2C_HEARTBEAT_MAX_FAILURES || dadosObsoletos || instavel) {
        // Tenta recuperar o barramento via firmware disparando 9 pulsos de clock
        recoverI2CBus();

        // Tenta nova leitura após recuperação
        if (tentarLeituraBrutaINA226(tensao, corrente)) {
            falhasConsecutivasI2C = 0;
            confirmarLeituraSensorValida(tensao, corrente);
            diagnosticoRegistrarEvento("I2C_OK", "Comunicacao INA226 recuperada");
            Serial.println("[I2C HEARTBEAT] Comunicacao restabelecida com sucesso apos recuperacao de clock!");
            return LeituraINA::RECUPERADA;
        }

        // Persistiu: quem chama latcheia E_I2C_FAILURE (política fora do driver)
        return LeituraINA::FALHA_PERSISTENTE;
    }

    return LeituraINA::FALHA;
}

// Avalia a janela deslizante de amostras I2C. Retorna true se a taxa de falhas
// ultrapassar o limiar (barramento instável, mesmo com sucessos esporádicos).
bool verificarTaxaFalhasI2C() {
    unsigned long agora = millis();
    if (msInicioJanelaI2C == 0) msInicioJanelaI2C = agora;
    if (agora - msInicioJanelaI2C < IonizadorConfig::I2C_JANELA_DIAGNOSTICO_MS) {
        return false;
    }

    bool instavel = (amostrasJanelaI2C > 0) &&
                    ((uint32_t)falhasJanelaI2C * 100U / amostrasJanelaI2C >= IonizadorConfig::I2C_TAXA_FALHA_LIMIAR_PCT);

    msInicioJanelaI2C = agora;
    amostrasJanelaI2C = 0;
    falhasJanelaI2C = 0;
    return instavel;
}
