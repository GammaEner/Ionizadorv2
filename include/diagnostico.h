#pragma once

#include <Arduino.h>

constexpr uint16_t DIAGNOSTICO_PID_AMOSTRAS_MAX = 680;
constexpr uint16_t DIAGNOSTICO_PID_DURACAO_S = 68;
constexpr size_t DIAGNOSTICO_PID_MAX_BYTES = 8U * 1024U;

// Records persistidos em formato compacto. A rota de Engenharia os converte
// para CSV em streaming; estes tipos fazem parte do formato local v1.
struct __attribute__((packed)) DiagnosticoResumo {
    uint32_t sequencia;
    uint32_t epoch;
    uint32_t uptime_s;
    uint16_t amostras_total;
    uint16_t amostras_ina;
    uint16_t corrente_media_ma;
    uint16_t corrente_min_ma;
    uint16_t corrente_max_ma;
    uint16_t vbus_media_mv;
    uint16_t vbus_min_mv;
    uint16_t vbus_max_mv;
    uint16_t setpoint_medio_ma;
    uint16_t carga_intervalo_mah;
    int16_t temp_ctrl_media_dc;
    int16_t temp_ctrl_max_dc;
    int16_t temp_term_media_dc;
    int16_t temp_term_max_dc;
    uint8_t pwm_medio_pct;
    uint8_t estado;
    uint8_t modo;
    uint8_t flags;
    uint8_t versao;
    uint16_t crc;
};

struct __attribute__((packed)) DiagnosticoEvento {
    uint32_t sequencia;
    uint32_t epoch;
    uint32_t uptime_s;
    char tipo[20];
    char detalhe[44];
    uint16_t corrente_ma;
    uint16_t setpoint_ma;
    uint16_t vbus_mv;
    int16_t temperatura_dc;
    uint16_t resistencia_aparente_x10;
    uint8_t estado;
    uint8_t modo;
    uint8_t flags;
    uint8_t pwm_pct;
    uint8_t versao;
    uint16_t crc;
};

struct DiagnosticoStatus {
    bool montado;
    uint16_t resumos;
    uint16_t eventos;
    uint32_t bytes_livres;
    uint32_t bytes_total;
    uint32_t descartes_fila;
    uint32_t erros_escrita;
};

struct __attribute__((packed)) DiagnosticoPidAmostra {
    uint16_t tempo_100ms;
    uint16_t corrente_ma;
    uint16_t setpoint_ma;
    int16_t integral_deci_as;
    uint8_t pwm_pct;
    uint8_t estado;
    uint8_t modo;
    uint8_t flags; // INA valida, PID fechado, potencia ativa, polaridade reversa
};

struct DiagnosticoPidCapturaInfo {
    bool ativa;
    bool disponivel;
    uint16_t amostras;
    uint32_t inicio_epoch;
    uint32_t inicio_uptime_s;
    float kp, ki, kd, inom_a;
};

using DiagnosticoResumoVisitor = void (*)(const DiagnosticoResumo&, void*);
using DiagnosticoEventoVisitor = void (*)(const DiagnosticoEvento&, void*);

void diagnosticoIniciar();
void diagnosticoAmostraControle();
void diagnosticoObservarEstado();
void diagnosticoRegistrarEvento(const char* tipo, const char* detalhe);
void diagnosticoPersistirPendentes();
bool diagnosticoPidIniciarCaptura();
void diagnosticoPidAmostraControle();
DiagnosticoPidCapturaInfo diagnosticoPidObterInfo();
using DiagnosticoPidVisitor = void (*)(const DiagnosticoPidAmostra&, void*);
void diagnosticoPidPercorrer(DiagnosticoPidVisitor visitor, void* contexto);
DiagnosticoStatus diagnosticoObterStatus();
void diagnosticoPercorrerResumos(DiagnosticoResumoVisitor visitor, void* contexto);
void diagnosticoPercorrerEventos(DiagnosticoEventoVisitor visitor, void* contexto);
