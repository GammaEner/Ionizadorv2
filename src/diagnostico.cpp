#include "diagnostico.h"

#include "config.h"

#if FIRMWARE_ENGENHARIA

#include "estado.h"
#include "pid.h"
#include "tempo_ntp.h"

#include <SPIFFS.h>
#include <FS.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <time.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace {
constexpr uint8_t RESUMO_VERSAO = 1;
constexpr uint8_t EVENTO_VERSAO = 1;
constexpr uint8_t RESUMOS_SEGMENTOS = 2;
constexpr uint8_t RESUMOS_SEGMENTOS_LEGADO = 7;
constexpr uint16_t RESUMOS_POR_SEGMENTO = 288; // 24 h em passos de 5 min
constexpr uint8_t EVENTOS_SEGMENTOS = 4;
constexpr uint8_t EVENTOS_POR_SEGMENTO = 32;
constexpr uint16_t FILA_RESUMOS = 8;
constexpr uint8_t FILA_EVENTOS = 16;
constexpr uint32_t PERIODO_AMOSTRA_MS = 1000;
constexpr uint32_t PERIODO_RESUMO_MS = 300000;
constexpr uint16_t PID_CAPTURA_AMOSTRAS = DIAGNOSTICO_PID_AMOSTRAS_MAX;
constexpr uint32_t PID_CAPTURA_PASSO_MS = 100;
constexpr uint32_t PID_CAPTURA_RESERVA_BYTES = 10U * 1024U;
constexpr uint8_t FLAG_INA_VALIDA = 1U << 0;
constexpr uint8_t FLAG_TEMP_CTRL_VALIDA = 1U << 1;
constexpr uint8_t FLAG_TEMP_TERM_VALIDA = 1U << 2;
constexpr uint8_t FLAG_POLARIDADE_REVERSA = 1U << 3;
constexpr uint8_t FLAG_POLARIDADE_MISTA = 1U << 4;
constexpr uint8_t FLAG_BOMBA_ATIVA = 1U << 5;
constexpr uint8_t FLAG_POTENCIA_ATIVA = 1U << 6;

static_assert(sizeof(DiagnosticoResumo) == 47, "Formato do resumo mudou sem atualizar a versao");
static_assert(sizeof(DiagnosticoEvento) == 93, "Formato do evento mudou sem atualizar a versao");
static_assert(sizeof(DiagnosticoPidAmostra) == 12, "Formato da captura PID mudou sem atualizar a versao");

struct __attribute__((packed)) CabecalhoCapturaPid {
    char magic[4];
    uint8_t versao;
    uint16_t amostras;
    uint32_t inicioEpoch;
    uint32_t inicioUptime;
    float kp, ki, kd, inomA;
};
static_assert(sizeof(CabecalhoCapturaPid) == 31, "Formato do cabecalho PID inesperado");
static_assert(sizeof(CabecalhoCapturaPid) + PID_CAPTURA_AMOSTRAS * sizeof(DiagnosticoPidAmostra) <= DIAGNOSTICO_PID_MAX_BYTES,
              "Captura PID excede o limite de 8 KiB");

struct SegmentoResumo {
    uint16_t validos = 0;
    uint32_t primeiroSeq = 0;
    uint32_t ultimoSeq = 0;
    uint32_t ultimoEpoch = 0;
    bool anexavel = true;
};

struct SegmentoEvento {
    uint8_t validos = 0;
    uint32_t primeiroSeq = 0;
    uint32_t ultimoSeq = 0;
    bool anexavel = true;
};

struct Acumulador {
    uint32_t inicioMs = 0;
    uint32_t proximaAmostraMs = 0;
    uint32_t ultimaAmostraMs = 0;
    uint32_t amostras = 0;
    uint32_t inaCount = 0;
    uint64_t somaIma = 0;
    uint64_t somaVmv = 0;
    uint64_t somaSetpointMa = 0;
    uint64_t somaPwm = 0;
    int64_t somaTempCtrlDc = 0;
    int64_t somaTempTermDc = 0;
    uint16_t iMinMa = UINT16_MAX, iMaxMa = 0;
    uint16_t vMinMv = UINT16_MAX, vMaxMv = 0;
    int16_t tempCtrlMaxDc = INT16_MIN, tempTermMaxDc = INT16_MIN;
    uint16_t tempCtrlCount = 0, tempTermCount = 0;
    float cargaMah = 0.0f;
    uint8_t flags = 0;
    uint8_t estado = 0, modo = 0;
    bool polaridadeInicializada = false;
    bool polaridadeInicialDireta = true;
};

DiagnosticoPidAmostra pidBuffer[PID_CAPTURA_AMOSTRAS];
bool pidCapturaAtiva = false;
bool pidCapturaPendente = false;
bool pidCapturaDisponivel = false;
uint16_t pidCapturaCount = 0;
uint32_t pidCapturaInicioMs = 0;
uint32_t pidCapturaProximaMs = 0;
CabecalhoCapturaPid pidCapturaCabecalho{};

static constexpr const char* ARQUIVO_CAPTURA_PID = "/diag_pid.bin";

QueueHandle_t filaResumos = nullptr;
QueueHandle_t filaEventos = nullptr;
SegmentoResumo segmentosResumo[RESUMOS_SEGMENTOS];
SegmentoEvento segmentosEvento[EVENTOS_SEGMENTOS];
Acumulador acum;
bool montado = false;
int8_t resumoAtual = -1;
int8_t eventoAtual = -1;
uint32_t sequenciaResumo = 1;
uint32_t sequenciaEvento = 1;
uint16_t totalResumos = 0;
uint16_t totalEventos = 0;
uint32_t descartes = 0;
uint32_t errosEscrita = 0;
SystemState estadoAnterior = SystemState::BOOT_WAIT;
ModoOperacao modoAnterior = ModoOperacao::MANUAL;
bool polaridadeAnterior = true;
bool estadoInicializado = false;

uint16_t crc16(const uint8_t* dados, size_t tamanho) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < tamanho; ++i) {
        crc ^= (uint16_t)dados[i] << 8;
        for (uint8_t b = 0; b < 8; ++b) crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
    }
    return crc;
}

void nomeArquivoResumo(uint8_t idx, char* destino, size_t tamanho) {
    snprintf(destino, tamanho, "/diag_s%u.bin", (unsigned)idx);
}

void nomeArquivoEvento(uint8_t idx, char* destino, size_t tamanho) {
    snprintf(destino, tamanho, "/diag_e%u.bin", (unsigned)idx);
}

uint32_t epochAgora() {
    return horaValida() ? (uint32_t)time(nullptr) : 0;
}

uint16_t paraU16(float valor, float escala) {
    if (!isfinite(valor) || valor <= 0.0f) return 0;
    float q = valor * escala;
    return (q >= 65535.0f) ? UINT16_MAX : (uint16_t)(q + 0.5f);
}

int16_t paraI16(float valor, float escala) {
    if (!isfinite(valor)) return 0;
    float q = valor * escala;
    if (q > 32767.0f) q = 32767.0f;
    if (q < -32768.0f) q = -32768.0f;
    return (int16_t)(q + ((q >= 0.0f) ? 0.5f : -0.5f));
}

const char* nomeEstado(uint8_t estado) {
    switch ((SystemState)estado) {
        case SystemState::BOOT_WAIT: return "BOOT_WAIT";
        case SystemState::OFF: return "OFF";
        case SystemState::WAIT_PUMP_PRE: return "WAIT_PUMP_PRE";
        case SystemState::RUNNING: return "RUNNING";
        case SystemState::RAMP_UP: return "RAMP_UP";
        case SystemState::RAMP_DOWN: return "RAMP_DOWN";
        case SystemState::WAIT_PUMP_POST: return "WAIT_PUMP_POST";
        case SystemState::OVERTEMP_HOLD: return "OVERTEMP_HOLD";
        case SystemState::PROBING_OVERCURRENT: return "PROBING";
        case SystemState::WAIT_VOLTAGE_STABILIZATION: return "STABILIZING";
        case SystemState::FAULT: return "FAULT";
        default: return "UNKNOWN";
    }
}

void copiarTextoSeguro(char* destino, size_t tamanho, const char* origem) {
    if (!tamanho) return;
    size_t n = 0;
    if (origem) {
        while (origem[n] && n + 1 < tamanho) {
            char c = origem[n];
            destino[n] = (c == ';' || c == '\r' || c == '\n') ? ',' : c;
            ++n;
        }
    }
    destino[n] = '\0';
}

bool lerRegistro(fs::File& arquivo, DiagnosticoResumo& r) {
    if (arquivo.read((uint8_t*)&r, sizeof(r)) != sizeof(r)) return false;
    return r.versao == RESUMO_VERSAO && r.crc == crc16((const uint8_t*)&r, sizeof(r) - sizeof(r.crc));
}

bool lerRegistro(fs::File& arquivo, DiagnosticoEvento& r) {
    if (arquivo.read((uint8_t*)&r, sizeof(r)) != sizeof(r)) return false;
    return r.versao == EVENTO_VERSAO && r.crc == crc16((const uint8_t*)&r, sizeof(r) - sizeof(r.crc));
}

void varrerResumos() {
    totalResumos = 0;
    uint32_t maiorSeq = 0;
    for (uint8_t i = 0; i < RESUMOS_SEGMENTOS; ++i) {
        char path[20]; nomeArquivoResumo(i, path, sizeof(path));
        SegmentoResumo& meta = segmentosResumo[i];
        meta = SegmentoResumo{};
        fs::File f = SPIFFS.open(path, FILE_READ);
        if (!f) continue;
        uint32_t tamanho = f.size();
        DiagnosticoResumo r;
        while (lerRegistro(f, r)) {
            if (!meta.validos) meta.primeiroSeq = r.sequencia;
            meta.ultimoSeq = r.sequencia;
            meta.ultimoEpoch = r.epoch;
            ++meta.validos;
            if (r.sequencia > maiorSeq) { maiorSeq = r.sequencia; resumoAtual = i; }
        }
        meta.anexavel = (tamanho == (uint32_t)meta.validos * sizeof(DiagnosticoResumo));
        totalResumos += meta.validos;
        f.close();
    }
    sequenciaResumo = maiorSeq + 1;
    if (!maiorSeq) resumoAtual = -1;
}

void varrerEventos() {
    totalEventos = 0;
    uint32_t maiorSeq = 0;
    for (uint8_t i = 0; i < EVENTOS_SEGMENTOS; ++i) {
        char path[20]; nomeArquivoEvento(i, path, sizeof(path));
        SegmentoEvento& meta = segmentosEvento[i];
        meta = SegmentoEvento{};
        fs::File f = SPIFFS.open(path, FILE_READ);
        if (!f) continue;
        uint32_t tamanho = f.size();
        DiagnosticoEvento r;
        while (lerRegistro(f, r)) {
            if (!meta.validos) meta.primeiroSeq = r.sequencia;
            meta.ultimoSeq = r.sequencia;
            ++meta.validos;
            if (r.sequencia > maiorSeq) { maiorSeq = r.sequencia; eventoAtual = i; }
        }
        meta.anexavel = (tamanho == (uint32_t)meta.validos * sizeof(DiagnosticoEvento));
        totalEventos += meta.validos;
        f.close();
    }
    sequenciaEvento = maiorSeq + 1;
    if (!maiorSeq) eventoAtual = -1;
}

void prepararResumo(DiagnosticoResumo& r) {
    if (resumoAtual < 0) { resumoAtual = 0; segmentosResumo[0] = SegmentoResumo{}; }
    SegmentoResumo& atual = segmentosResumo[(uint8_t)resumoAtual];
    uint32_t epoch = epochAgora();
    bool mudouDia = epoch && atual.ultimoEpoch && epoch / 86400U != atual.ultimoEpoch / 86400U;
    if (atual.validos >= RESUMOS_POR_SEGMENTO || !atual.anexavel || mudouDia) {
        uint8_t proximo = ((uint8_t)resumoAtual + 1U) % RESUMOS_SEGMENTOS;
        char path[20]; nomeArquivoResumo(proximo, path, sizeof(path));
        if (segmentosResumo[proximo].validos) totalResumos -= segmentosResumo[proximo].validos;
        SPIFFS.remove(path);
        segmentosResumo[proximo] = SegmentoResumo{};
        resumoAtual = (int8_t)proximo;
    }
    r.sequencia = sequenciaResumo++;
    r.epoch = epoch;
    r.uptime_s = millis() / 1000U;
    r.versao = RESUMO_VERSAO;
    r.crc = crc16((const uint8_t*)&r, sizeof(r) - sizeof(r.crc));
}

void prepararEvento(DiagnosticoEvento& r) {
    if (eventoAtual < 0) { eventoAtual = 0; segmentosEvento[0] = SegmentoEvento{}; }
    SegmentoEvento& atual = segmentosEvento[(uint8_t)eventoAtual];
    if (atual.validos >= EVENTOS_POR_SEGMENTO || !atual.anexavel) {
        uint8_t proximo = ((uint8_t)eventoAtual + 1U) % EVENTOS_SEGMENTOS;
        char path[20]; nomeArquivoEvento(proximo, path, sizeof(path));
        if (segmentosEvento[proximo].validos) totalEventos -= segmentosEvento[proximo].validos;
        SPIFFS.remove(path);
        segmentosEvento[proximo] = SegmentoEvento{};
        eventoAtual = (int8_t)proximo;
    }
    r.sequencia = sequenciaEvento++;
    r.epoch = epochAgora();
    r.uptime_s = millis() / 1000U;
    r.versao = EVENTO_VERSAO;
    r.crc = crc16((const uint8_t*)&r, sizeof(r) - sizeof(r.crc));
}

bool gravarResumo(DiagnosticoResumo& r) {
    prepararResumo(r);
    char path[20]; nomeArquivoResumo((uint8_t)resumoAtual, path, sizeof(path));
    fs::File f = SPIFFS.open(path, FILE_APPEND);
    if (!f) return false;
    size_t n = f.write((const uint8_t*)&r, sizeof(r));
    f.flush(); f.close();
    if (n != sizeof(r)) return false;
    SegmentoResumo& m = segmentosResumo[(uint8_t)resumoAtual];
    if (!m.validos) m.primeiroSeq = r.sequencia;
    m.ultimoSeq = r.sequencia; m.ultimoEpoch = r.epoch; m.anexavel = true;
    ++m.validos; ++totalResumos;
    return true;
}

bool gravarEvento(DiagnosticoEvento& r) {
    prepararEvento(r);
    char path[20]; nomeArquivoEvento((uint8_t)eventoAtual, path, sizeof(path));
    fs::File f = SPIFFS.open(path, FILE_APPEND);
    if (!f) return false;
    size_t n = f.write((const uint8_t*)&r, sizeof(r));
    f.flush(); f.close();
    if (n != sizeof(r)) return false;
    SegmentoEvento& m = segmentosEvento[(uint8_t)eventoAtual];
    if (!m.validos) m.primeiroSeq = r.sequencia;
    m.ultimoSeq = r.sequencia; m.anexavel = true;
    ++m.validos; ++totalEventos;
    return true;
}

uint8_t flagsAtuais() {
    uint8_t flags = 0;
    if (leituraSensorValida) flags |= FLAG_INA_VALIDA;
    if (sensorTempHabilitado && !sensorTempInvalido) flags |= FLAG_TEMP_CTRL_VALIDA;
    if (sensorTermHabilitado && !fluxoTermicoInvalido) flags |= FLAG_TEMP_TERM_VALIDA;
    if (!polaridadeDireta) flags |= FLAG_POLARIDADE_REVERSA;
    if (bombaLigada || bombaExternaLigada) flags |= FLAG_BOMBA_ATIVA;
    if (saidaPotenciaHabilitada && correnteAtualPct > 0) flags |= FLAG_POTENCIA_ATIVA;
    return flags;
}

void emitirResumo() {
    if (!filaResumos) return;
    DiagnosticoResumo r{};
    r.amostras_total = (acum.amostras > UINT16_MAX) ? UINT16_MAX : (uint16_t)acum.amostras;
    if (acum.inaCount) {
        r.amostras_ina = (acum.inaCount > UINT16_MAX) ? UINT16_MAX : (uint16_t)acum.inaCount;
        r.corrente_media_ma = (uint16_t)(acum.somaIma / acum.inaCount);
        r.corrente_min_ma = acum.iMinMa; r.corrente_max_ma = acum.iMaxMa;
        r.vbus_media_mv = (uint16_t)(acum.somaVmv / acum.inaCount);
        r.vbus_min_mv = acum.vMinMv; r.vbus_max_mv = acum.vMaxMv;
        r.setpoint_medio_ma = (uint16_t)(acum.somaSetpointMa / acum.inaCount);
        r.flags |= FLAG_INA_VALIDA;
    }
    if (acum.tempCtrlCount) {
        r.temp_ctrl_media_dc = (int16_t)(acum.somaTempCtrlDc / acum.tempCtrlCount);
        r.temp_ctrl_max_dc = acum.tempCtrlMaxDc;
        r.flags |= FLAG_TEMP_CTRL_VALIDA;
    }
    if (acum.tempTermCount) {
        r.temp_term_media_dc = (int16_t)(acum.somaTempTermDc / acum.tempTermCount);
        r.temp_term_max_dc = acum.tempTermMaxDc;
        r.flags |= FLAG_TEMP_TERM_VALIDA;
    }
    r.carga_intervalo_mah = (acum.cargaMah >= 65535.0f) ? UINT16_MAX : (uint16_t)(acum.cargaMah + 0.5f);
    r.pwm_medio_pct = acum.amostras ? (uint8_t)(acum.somaPwm / acum.amostras) : 0;
    r.estado = acum.estado; r.modo = acum.modo; r.flags |= acum.flags;
    if (!xQueueSend(filaResumos, &r, 0)) ++descartes;
    acum = Acumulador{};
    acum.inicioMs = millis();
    acum.proximaAmostraMs = acum.inicioMs + PERIODO_AMOSTRA_MS;
    acum.ultimaAmostraMs = acum.inicioMs;
}

int compararSeqResumo(const void* a, const void* b) {
    uint8_t ia = *(const uint8_t*)a, ib = *(const uint8_t*)b;
    uint32_t sa = segmentosResumo[ia].primeiroSeq, sb = segmentosResumo[ib].primeiroSeq;
    return (sa > sb) - (sa < sb);
}

int compararSeqEvento(const void* a, const void* b) {
    uint8_t ia = *(const uint8_t*)a, ib = *(const uint8_t*)b;
    uint32_t sa = segmentosEvento[ia].primeiroSeq, sb = segmentosEvento[ib].primeiroSeq;
    return (sa > sb) - (sa < sb);
}

bool reservarEspacoCapturaPid(size_t bytesReaproveitados) {
    while (SPIFFS.totalBytes() - SPIFFS.usedBytes() + bytesReaproveitados < PID_CAPTURA_RESERVA_BYTES) {
        int8_t maisAntigo = -1;
        for (uint8_t i = 0; i < RESUMOS_SEGMENTOS; ++i) {
            if (!segmentosResumo[i].validos || i == (uint8_t)resumoAtual) continue;
            if (maisAntigo < 0 || segmentosResumo[i].primeiroSeq < segmentosResumo[(uint8_t)maisAntigo].primeiroSeq)
                maisAntigo = (int8_t)i;
        }
        if (maisAntigo < 0) return false;
        char path[20]; nomeArquivoResumo((uint8_t)maisAntigo, path, sizeof(path));
        if (!SPIFFS.remove(path)) return false;
        totalResumos = (totalResumos >= segmentosResumo[(uint8_t)maisAntigo].validos)
            ? totalResumos - segmentosResumo[(uint8_t)maisAntigo].validos : 0;
        segmentosResumo[(uint8_t)maisAntigo] = SegmentoResumo{};
    }
    return true;
}

void persistirCapturaPid() {
    if (!pidCapturaPendente || !montado) return;
    pidCapturaPendente = false;
    pidCapturaCabecalho.amostras = pidCapturaCount;
    SPIFFS.remove(ARQUIVO_CAPTURA_PID);
    fs::File f = SPIFFS.open(ARQUIVO_CAPTURA_PID, FILE_WRITE);
    if (!f) { ++errosEscrita; pidCapturaDisponivel = false; return; }
    size_t n = f.write((const uint8_t*)&pidCapturaCabecalho, sizeof(pidCapturaCabecalho));
    n += f.write((const uint8_t*)pidBuffer, (size_t)pidCapturaCount * sizeof(DiagnosticoPidAmostra));
    f.flush(); f.close();
    const size_t esperado = sizeof(pidCapturaCabecalho) + (size_t)pidCapturaCount * sizeof(DiagnosticoPidAmostra);
    if (n != esperado) { ++errosEscrita; SPIFFS.remove(ARQUIVO_CAPTURA_PID); pidCapturaDisponivel = false; return; }
    pidCapturaDisponivel = true;
    char detalhe[32];
    snprintf(detalhe, sizeof(detalhe), "Captura salva; amostras=%u", (unsigned)pidCapturaCount);
    diagnosticoRegistrarEvento("PID_CAPTURE_OK", detalhe);
}
} // namespace

void diagnosticoIniciar() {
    filaResumos = xQueueCreate(FILA_RESUMOS, sizeof(DiagnosticoResumo));
    filaEventos = xQueueCreate(FILA_EVENTOS, sizeof(DiagnosticoEvento));
    if (!filaResumos || !filaEventos) { ++errosEscrita; return; }
    // A particao SPIFFS e dedicada aos logs; formata somente se ainda nao houver
    // filesystem montavel (primeiro uso ou filesystem corrompido).
    montado = SPIFFS.begin(true);
    if (!montado) { ++errosEscrita; Serial.println("[DIAG-LOG] SPIFFS indisponivel; logs persistentes desativados."); return; }
    // Remove os segmentos extras do layout anterior, caso o filesystem monte
    // sem precisar ser formatado após a redução da retenção.
    for (uint8_t i = RESUMOS_SEGMENTOS; i < RESUMOS_SEGMENTOS_LEGADO; ++i) {
        char path[20]; nomeArquivoResumo(i, path, sizeof(path));
        SPIFFS.remove(path);
    }
    resumoAtual = eventoAtual = -1;
    varrerResumos(); varrerEventos();
    fs::File pidFile = SPIFFS.open(ARQUIVO_CAPTURA_PID, FILE_READ);
    if (pidFile) {
        CabecalhoCapturaPid h{};
        if (pidFile.read((uint8_t*)&h, sizeof(h)) == sizeof(h) &&
            memcmp(h.magic, "PID1", 4) == 0 && h.versao == 1 &&
            h.amostras <= PID_CAPTURA_AMOSTRAS &&
            pidFile.size() == sizeof(h) + (size_t)h.amostras * sizeof(DiagnosticoPidAmostra) &&
            pidFile.size() <= DIAGNOSTICO_PID_MAX_BYTES) {
            pidCapturaCabecalho = h;
            pidCapturaCount = h.amostras;
            pidCapturaDisponivel = h.amostras > 0;
        }
        pidFile.close();
    }
    acum.inicioMs = millis();
    acum.proximaAmostraMs = acum.inicioMs + PERIODO_AMOSTRA_MS;
    acum.ultimaAmostraMs = acum.inicioMs;
    Serial.printf("[DIAG-LOG] SPIFFS pronto: %u resumos, %u eventos, %u/%u bytes livres.\n",
                  totalResumos, totalEventos, (unsigned)(SPIFFS.totalBytes() - SPIFFS.usedBytes()),
                  (unsigned)SPIFFS.totalBytes());
}

void diagnosticoAmostraControle() {
    if (!montado || !filaResumos) return;
    uint32_t agora = millis();
    if ((int32_t)(agora - acum.proximaAmostraMs) < 0) return;
    acum.proximaAmostraMs = agora + PERIODO_AMOSTRA_MS;
    uint32_t dt = agora - acum.ultimaAmostraMs;
    acum.ultimaAmostraMs = agora;
    ++acum.amostras;
    acum.estado = (uint8_t)estadoSistema;
    acum.modo = (uint8_t)modoAtivo;
    acum.somaPwm += correnteAtualPct;
    if (!polaridadeDireta) acum.flags |= FLAG_POLARIDADE_REVERSA;
    if (acum.polaridadeInicializada && acum.polaridadeInicialDireta != polaridadeDireta)
        acum.flags |= FLAG_POLARIDADE_MISTA;
    if (!acum.polaridadeInicializada) { acum.polaridadeInicializada = true; acum.polaridadeInicialDireta = polaridadeDireta; }
    if (bombaLigada || bombaExternaLigada) acum.flags |= FLAG_BOMBA_ATIVA;
    if (saidaPotenciaHabilitada && correnteAtualPct > 0) acum.flags |= FLAG_POTENCIA_ATIVA;

    if (leituraSensorValida) {
        uint16_t i = paraU16(sensorCorrenteA, 1000.0f);
        uint16_t v = paraU16(sensorTensaoV, 1000.0f);
        uint16_t sp = paraU16(pidSetpointEfetivoA(), 1000.0f);
        ++acum.inaCount; acum.somaIma += i; acum.somaVmv += v; acum.somaSetpointMa += sp;
                                                                                                                                                                                                                                                                                                                                                                                                                                                    if (i < acum.iMinMa) acum.iMinMa = i;
        if (i > acum.iMaxMa) acum.iMaxMa = i;
        if (v < acum.vMinMv) acum.vMinMv = v;
        if (v > acum.vMaxMv) acum.vMaxMv = v;
        if (estadoSistema == SystemState::RUNNING) acum.cargaMah += sensorCorrenteA * dt * (1000.0f / 3600000.0f);
    }
    if (sensorTempHabilitado && !sensorTempInvalido) {
        int16_t t = paraI16(sensorTemperaturaC, 10.0f);
        acum.somaTempCtrlDc += t; ++acum.tempCtrlCount;
        if (t > acum.tempCtrlMaxDc) acum.tempCtrlMaxDc = t;
    }
    if (sensorTermHabilitado && !fluxoTermicoInvalido) {
        int16_t t = paraI16(sensorTempTerminalC, 10.0f);
        acum.somaTempTermDc += t; ++acum.tempTermCount;
        if (t > acum.tempTermMaxDc) acum.tempTermMaxDc = t;
    }
    if ((uint32_t)(agora - acum.inicioMs) >= PERIODO_RESUMO_MS) emitirResumo();
}

void diagnosticoObservarEstado() {
    if (!montado) return;
    if (!estadoInicializado) {
        estadoAnterior = estadoSistema; modoAnterior = modoAtivo; polaridadeAnterior = polaridadeDireta;
        estadoInicializado = true; return;
    }
    if (estadoAnterior != estadoSistema || modoAnterior != modoAtivo || polaridadeAnterior != polaridadeDireta) {
        char detalhe[28];
        snprintf(detalhe, sizeof(detalhe), "%s>%s pol=%s",
                 nomeEstado((uint8_t)estadoAnterior), nomeEstado((uint8_t)estadoSistema),
                 polaridadeDireta ? "direta" : "reversa");
        diagnosticoRegistrarEvento("ESTADO", detalhe);
        estadoAnterior = estadoSistema; modoAnterior = modoAtivo; polaridadeAnterior = polaridadeDireta;
    }
}

void diagnosticoRegistrarEvento(const char* tipo, const char* detalhe) {
    if (!montado || !filaEventos) return;
    DiagnosticoEvento e{};
    copiarTextoSeguro(e.tipo, sizeof(e.tipo), tipo);
    copiarTextoSeguro(e.detalhe, sizeof(e.detalhe), detalhe);
    e.corrente_ma = paraU16(sensorCorrenteA, 1000.0f);
    e.setpoint_ma = paraU16(pidSetpointEfetivoA(), 1000.0f);
    e.vbus_mv = paraU16(sensorTensaoV, 1000.0f);
    e.temperatura_dc = paraI16(sensorTemperaturaC, 10.0f);
    float r = (sensorCorrenteA > 0.01f) ? sensorTensaoV / sensorCorrenteA : 0.0f;
    e.resistencia_aparente_x10 = paraU16(r, 10.0f);
    e.estado = (uint8_t)estadoSistema; e.modo = (uint8_t)modoAtivo;
    e.flags = flagsAtuais(); e.pwm_pct = correnteAtualPct;
    if (!xQueueSend(filaEventos, &e, 0)) ++descartes;
}

void diagnosticoPersistirPendentes() {
    if (!montado) return;
    persistirCapturaPid();
    DiagnosticoEvento e;
    for (uint8_t i = 0; i < 2 && xQueueReceive(filaEventos, &e, 0) == pdTRUE; ++i) {
        if (!gravarEvento(e)) ++errosEscrita;
    }
    DiagnosticoResumo r;
    if (xQueueReceive(filaResumos, &r, 0) == pdTRUE && !gravarResumo(r)) ++errosEscrita;
}

bool diagnosticoPidIniciarCaptura() {
    if (!montado || pidCapturaAtiva || pidCapturaPendente) return false;
    fs::File antiga = SPIFFS.open(ARQUIVO_CAPTURA_PID, FILE_READ);
    size_t tamanhoAntigo = antiga ? antiga.size() : 0;
    if (antiga) antiga.close();
    if (!reservarEspacoCapturaPid(tamanhoAntigo)) return false;
    if (tamanhoAntigo && !SPIFFS.remove(ARQUIVO_CAPTURA_PID)) return false;
    pidCapturaDisponivel = false;

    pidCapturaCount = 0;
    pidCapturaInicioMs = millis();
    pidCapturaProximaMs = pidCapturaInicioMs;
    pidCapturaCabecalho = {};
    memcpy(pidCapturaCabecalho.magic, "PID1", 4);
    pidCapturaCabecalho.versao = 1;
    pidCapturaCabecalho.inicioEpoch = epochAgora();
    pidCapturaCabecalho.inicioUptime = pidCapturaInicioMs / 1000U;
    pidCapturaCabecalho.kp = pidKp; pidCapturaCabecalho.ki = pidKi;
    pidCapturaCabecalho.kd = pidKd; pidCapturaCabecalho.inomA = pidINominalA;
    pidCapturaAtiva = true;
    return true;
}

void diagnosticoPidAmostraControle() {
    if (!pidCapturaAtiva) return;
    uint32_t agora = millis();
    if ((int32_t)(agora - pidCapturaProximaMs) < 0) return;
    if ((uint32_t)(agora - pidCapturaInicioMs) >= (uint32_t)DIAGNOSTICO_PID_DURACAO_S * 1000U ||
        pidCapturaCount >= PID_CAPTURA_AMOSTRAS) {
        pidCapturaAtiva = false;
        pidCapturaPendente = pidCapturaCount > 0;
        return;
    }
    pidCapturaProximaMs = agora + PID_CAPTURA_PASSO_MS;
    DiagnosticoPidAmostra& a = pidBuffer[pidCapturaCount++];
    a.tempo_100ms = (uint16_t)((agora - pidCapturaInicioMs) / PID_CAPTURA_PASSO_MS);
    a.corrente_ma = paraU16(sensorCorrenteA, 1000.0f);
    a.setpoint_ma = paraU16(pidSetpointEfetivoA(), 1000.0f);
    a.integral_deci_as = paraI16(pidIntegral, 10.0f);
    a.pwm_pct = correnteAtualPct;
    a.estado = (uint8_t)estadoSistema;
    a.modo = (uint8_t)modoAtivo;
    a.flags = (leituraSensorValida ? 1U : 0U) | (pidPodeAtuar() ? 2U : 0U) |
              (saidaPotenciaHabilitada ? 4U : 0U) | (!polaridadeDireta ? 8U : 0U);
}

DiagnosticoPidCapturaInfo diagnosticoPidObterInfo() {
    DiagnosticoPidCapturaInfo i{};
    i.ativa = pidCapturaAtiva || pidCapturaPendente;
    i.disponivel = pidCapturaDisponivel;
    i.amostras = pidCapturaCount;
    i.inicio_epoch = pidCapturaCabecalho.inicioEpoch;
    i.inicio_uptime_s = pidCapturaCabecalho.inicioUptime;
    i.kp = pidCapturaCabecalho.kp; i.ki = pidCapturaCabecalho.ki;
    i.kd = pidCapturaCabecalho.kd; i.inom_a = pidCapturaCabecalho.inomA;
    return i;
}

void diagnosticoPidPercorrer(DiagnosticoPidVisitor visitor, void* contexto) {
    if (!montado || !visitor || !pidCapturaDisponivel || pidCapturaAtiva) return;
    fs::File f = SPIFFS.open(ARQUIVO_CAPTURA_PID, FILE_READ);
    if (!f) return;
    CabecalhoCapturaPid h{};
    if (f.read((uint8_t*)&h, sizeof(h)) == sizeof(h) && memcmp(h.magic, "PID1", 4) == 0 && h.versao == 1) {
        DiagnosticoPidAmostra a{};
        for (uint16_t n = 0; n < h.amostras; ++n) {
            if (f.read((uint8_t*)&a, sizeof(a)) != sizeof(a)) break;
            visitor(a, contexto);
        }
    }
    f.close();
}

DiagnosticoStatus diagnosticoObterStatus() {
    DiagnosticoStatus s{}; s.montado = montado; s.resumos = totalResumos; s.eventos = totalEventos;
    s.descartes_fila = descartes; s.erros_escrita = errosEscrita;
    if (montado) { s.bytes_total = SPIFFS.totalBytes(); s.bytes_livres = s.bytes_total - SPIFFS.usedBytes(); }
    return s;
}

void diagnosticoPercorrerResumos(DiagnosticoResumoVisitor visitor, void* contexto) {
    if (!montado || !visitor) return;
    uint8_t ordem[RESUMOS_SEGMENTOS], n = 0;
    for (uint8_t i = 0; i < RESUMOS_SEGMENTOS; ++i) if (segmentosResumo[i].validos) ordem[n++] = i;
    qsort(ordem, n, sizeof(ordem[0]), compararSeqResumo);
    for (uint8_t o = 0; o < n; ++o) {
        char path[20]; nomeArquivoResumo(ordem[o], path, sizeof(path));
        fs::File f = SPIFFS.open(path, FILE_READ); if (!f) continue;
        DiagnosticoResumo r;
        while (lerRegistro(f, r)) visitor(r, contexto);
        f.close();
    }
}

void diagnosticoPercorrerEventos(DiagnosticoEventoVisitor visitor, void* contexto) {
    if (!montado || !visitor) return;
    uint8_t ordem[EVENTOS_SEGMENTOS], n = 0;
    for (uint8_t i = 0; i < EVENTOS_SEGMENTOS; ++i) if (segmentosEvento[i].validos) ordem[n++] = i;
    qsort(ordem, n, sizeof(ordem[0]), compararSeqEvento);
    for (uint8_t o = 0; o < n; ++o) {
        char path[20]; nomeArquivoEvento(ordem[o], path, sizeof(path));
        fs::File f = SPIFFS.open(path, FILE_READ); if (!f) continue;
        DiagnosticoEvento e;
        while (lerRegistro(f, e)) visitor(e, contexto);
        f.close();
    }
}

#else

void diagnosticoIniciar() {}
void diagnosticoAmostraControle() {}
void diagnosticoObservarEstado() {}
void diagnosticoRegistrarEvento(const char*, const char*) {}
void diagnosticoPersistirPendentes() {}
bool diagnosticoPidIniciarCaptura() { return false; }
void diagnosticoPidAmostraControle() {}
DiagnosticoPidCapturaInfo diagnosticoPidObterInfo() { return {}; }
void diagnosticoPidPercorrer(DiagnosticoPidVisitor, void*) {}
DiagnosticoStatus diagnosticoObterStatus() { return {}; }
void diagnosticoPercorrerResumos(DiagnosticoResumoVisitor, void*) {}
void diagnosticoPercorrerEventos(DiagnosticoEventoVisitor, void*) {}

#endif
