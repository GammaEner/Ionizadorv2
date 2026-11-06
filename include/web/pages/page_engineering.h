#pragma once

#include <Arduino.h>

// Componentes CSS compartilhados
#include "components/css/vars.h"
#include "components/css/components.h"
#include "components/css/modal.h"

// Componentes JS compartilhados
#include "components/js/modal.h"
#include "components/js/utils.h"
#include "components/js/connection.h"

#if FIRMWARE_ENGENHARIA
static const char PAGE_TESTE[] PROGMEM =
    CSS_VARS
    CSS_COMPONENTS
    CSS_MODAL
    R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
  <title>Engenharia - Ionizador Smart V1</title>
  <style>
    .box { background: #121927; border: 1px solid #1f2a3f; border-radius: 12px; padding: 14px; margin-bottom: 12px; }
    .btn-lock { padding: 12px; border-radius: 10px; font-weight: 800; width: 100%; margin-bottom: 6px; cursor: pointer; }
    .locked { background: #451a03; color: #fde68a; border: 2px solid #f59e0b; }
    .unlocked { background: #064e3b; color: #a7f3d0; border: 2px solid #10b981; }
    a { color: #06b6d4; text-decoration: none; font-size: 0.8rem; font-weight: 700; }
    h3 { font-size: 0.85rem; text-transform: uppercase; color: #06b6d4; margin-bottom: 8px; }
    input, button { font-family: inherit; }
    .row { display: flex; justify-content: space-between; align-items: center; margin-bottom: 8px; font-size: 0.8rem; }
    .grid2 { display: grid; grid-template-columns: 1fr 1fr; gap: 6px; }
    button.act { background: #1e293b; color: #e2e8f0; border: 1px solid #1f2a3f; padding: 8px; border-radius: 8px; font-weight: 700; cursor: pointer; }
    input[type=number] { background: #0a0f1b; border: 1px solid #1f2a3f; color: #e2e8f0; border-radius: 6px; padding: 6px 8px; width: 100%; font-family: monospace; }
    .kv { font-family: monospace; font-size: 0.75rem; }
    .chip { font-size: 0.62rem; font-weight: 800; padding: 3px 8px; border-radius: 999px; white-space: nowrap; }
    .chip.pend { background: #1e293b; color: #94a3b8; }
    .chip.exec { background: #172554; color: #93c5fd; }
    .chip.ok { background: #064e3b; color: #6ee7b7; }
    .chip.fail { background: #450a0a; color: #fca5a5; }
    .btn-mini { padding: 4px 8px; font-size: 0.7rem; border-radius: 6px; font-weight: 700; cursor: pointer; background: #0a0f1b; color: #e2e8f0; border: 1px solid #1f2a3f; }
    .aviso { background: #451a03; border: 1px solid #d97706; color: #fde68a; padding: 8px; border-radius: 8px; font-size: 0.7rem; margin-top: 8px; }
    .det { font-size: 0.65rem; color: #94a3b8; margin-top: 2px; }
    input[type=range] { -webkit-appearance: none; width: 100%; height: 8px; border-radius: 5px; background: #1e293b; outline: none; }
    input[type=range]::-webkit-slider-thumb { -webkit-appearance: none; appearance: none; width: 22px; height: 22px; border-radius: 50%; background: #06b6d4; cursor: pointer; box-shadow: 0 0 10px rgba(6,182,212,0.3); }
  </style>

  <!-- MODAL CUSTOMIZADO (CSS) — substitui alert/confirm nativos -->
  <style>
    #modal-backdrop {
      position: fixed; inset: 0;
      background: rgba(2, 6, 23, 0.55);
      backdrop-filter: blur(6px); -webkit-backdrop-filter: blur(6px);
      z-index: 100000; display: none; align-items: center; justify-content: center;
      padding: 16px; opacity: 0; transition: opacity 0.22s ease;
    }
    #modal-backdrop.open { display: flex; opacity: 1; }
    #modal-box {
      background: #121927; border: 1px solid #1f2a3f; border-radius: 16px;
      width: 100%; max-width: 380px; max-height: 85vh; overflow: hidden;
      box-shadow: 0 20px 40px rgba(0,0,0,0.45);
      transform: translateY(20px) scale(0.96); opacity: 0;
      transition: transform 0.24s ease, opacity 0.22s ease;
    }
    #modal-backdrop.open #modal-box { transform: translateY(0) scale(1); opacity: 1; }
    #modal-header {
      padding: 14px 16px 10px; border-bottom: 1px solid #1f2a3f;
      display: flex; align-items: center; gap: 10px;
    }
    #modal-title { margin: 0; font-size: 0.85rem; font-weight: 800; color: #e2e8f0; flex: 1; }
    #modal-close {
      background: transparent; border: none; color: #94a3b8; font-size: 1.15rem;
      cursor: pointer; padding: 4px; border-radius: 8px; line-height: 1;
    }
    #modal-close:hover { background: #1e293b; color: #e2e8f0; }
    #modal-body { padding: 16px; font-size: 0.82rem; color: #e2e8f0; line-height: 1.45; word-break: break-word; }
    #modal-input {
      width: 100%; margin-top: 10px; padding: 10px; border: 1px solid #1f2a3f;
      border-radius: 10px; background: #0a0f1b; color: #e2e8f0; font-size: 0.85rem; box-sizing: border-box; display: none;
    }
    #modal-input:focus { outline: 2px solid #06b6d4; }
    #modal-footer {
      display: flex; gap: 8px; padding: 10px 16px 16px; border-top: 1px solid #1f2a3f;
    }
    #modal-btn-cancel, #modal-btn-ok {
      flex: 1; border: none; border-radius: 10px; padding: 11px; font-size: 0.82rem;
      font-weight: 800; cursor: pointer; transition: 0.15s; min-height: 44px;
    }
    #modal-btn-cancel { background: #1e293b; color: #e2e8f0; border: 1px solid #1f2a3f; }
    #modal-btn-cancel:active { background: #334155; }
    #modal-btn-ok { background: #06b6d4; color: #020617; box-shadow: 0 0 12px rgba(6,182,212,0.3); }
    #modal-btn-ok:active { background: #0891b2; }
  </style>
</head>
<body>
  <div style="display:flex; justify-content:space-between; align-items:center; margin-bottom:12px;">
    <h2>Engenharia 🛠️</h2>
    <a href="/">← Voltar ao Painel</a>
  </div>

  <!-- BOTÃO DE RESET DE FALHA — visível apenas quando há falha ativa -->
  <button id="btn-reset-falha" style="display:none; width:100%; margin-bottom:12px; padding:12px; border-radius:10px; border:none; background:#f59e0b; color:#020617; font-weight:800; font-size:0.85rem; cursor:pointer;" onclick="resetarFalhaUI()">⚠️ Resetar Falha e Reativar Sistema</button>

  <!-- MODAL CUSTOMIZADO (HTML) — substitui alert/confirm nativos -->
  <div id="modal-backdrop" role="dialog" aria-modal="true" aria-labelledby="modal-title">
    <div id="modal-box">
      <div id="modal-header">
        <h3 id="modal-title">Atenção</h3>
        <button id="modal-close" aria-label="Fechar">×</button>
      </div>
      <div id="modal-body"><div id="modal-message"></div></div>
      <input type="text" id="modal-input" placeholder="">
      <div id="modal-footer">
        <button id="modal-btn-cancel">Cancelar</button>
        <button id="modal-btn-ok">OK</button>
      </div>
    </div>
  </div>

  <div class="box">
    <h3>Estágio de Potência</h3>
    <button class="btn-lock locked" id="btn-lock" onclick="toggleLock()">🔒 POTÊNCIA: BLOQUEADO (DRY-RUN)</button>
    <p style="font-size:0.72rem; color:#94a3b8;">Comissionamento não-destrutivo: libera a corrente física nos eletrodos.</p>
  </div>

  <div class="box">
    <h3>Controle de PWM + PID (malha fechada)</h3>
    <div style="display:flex; justify-content:space-between; font-size:0.75rem; font-weight:700; margin-bottom:6px;">
      <span>Potência (PWM):</span>
      <span class="kv" style="color:#06b6d4; font-size:1rem;" id="pwm-val">0%</span>
    </div>
    <input type="range" id="pwm-slider" min="0" max="100" value="0"
      oninput="atualizarSliderPWM(this.value)"
      onchange="mudarSliderPWM(this.value)">
    <div class="grid2" style="margin-top:8px;">
      <button class="act" id="btn-iniciar" onclick="iniciarManual()" style="color:#10b981;">▶ Iniciar</button>
      <button class="act" id="btn-parar" onclick="pararManual()" style="color:#ef4444;">⏹ Parar</button>
    </div>
    <div style="margin-top:10px; padding-top:8px; border-top:1px solid #1f2a3f;">
      <div class="row"><span>PWM alvo (FSM):</span><strong class="kv"><span id="p-alvo">—</span> %</strong></div>
      <div class="row"><span>PWM aplicado (duty PID):</span><strong class="kv"><span id="p-atual">—</span> %</strong></div>
      <div class="row"><span>Corrente estimada (V/R):</span><strong class="kv"><span id="p-iest">—</span> A</strong></div>
      <div class="row"><span>Corrente real (INA226):</span><strong class="kv"><span id="p-ireal">—</span> A</strong></div>
      <div class="row"><span>Setpoint PID (alvo × I nom):</span><strong class="kv"><span id="p-sp">—</span> A</strong></div>
      <div class="row"><span>Estado da malha:</span><strong id="p-malha">—</strong></div>
    </div>
    <button class="act" id="btn-malha" onclick="alternarMalha()" style="width:100%; margin-top:8px; color:#94a3b8;">🧪 Teste malha aberta (bypass PID)</button>
    <div style="margin-top:10px; padding-top:8px; border-top:1px solid #1f2a3f;">
      <div class="row"><span>Corrente nominal a 100% (A):</span><div style="width:110px;"><input type="number" id="pid-inom" min="0.1" max="1.5" step="0.05"></div></div>
      <div class="row"><span>Kp (%/A):</span><div style="width:110px;"><input type="number" id="pid-kp" min="0" max="200" step="0.5"></div></div>
      <div class="grid2">
        <div class="row"><span>Ki (%/A·s):</span><div style="width:80px;"><input type="number" id="pid-ki" min="0" max="100" step="0.5"></div></div>
        <div class="row"><span>Kd (%/(A/s)):</span><div style="width:80px;"><input type="number" id="pid-kd" min="0" max="100" step="0.5"></div></div>
      </div>
      <div class="grid2" style="margin-top:6px;">
        <button class="act" onclick="salvarPid(false)">💾 Salvar PID</button>
        <button class="act" onclick="salvarPid(true)" style="color:#f59e0b;">↺ Restaurar padrões</button>
      </div>
    </div>
    <div class="aviso">⚠️ O PID é o MESMO controlador da aplicação geral (ganhos na NVS, compartilhados). As proteções de sobrecorrente (1,5 A), subtensão, sobretensão e térmica CONTINUAM ativas. Restaura os padrões antes de liberar o firmware de produção!</div>
  </div>

  <div class="box">
    <h3>Saídas Físicas (bancada)</h3>
    <div class="grid2">
      <button class="act" id="btn-bomba" onclick="cmdBomba(true)" style="color:#06b6d4;">💧 Bomba: LIGAR</button>
      <button class="act" onclick="cmdBomba(false)">💧 Bomba: DESLIGAR</button>
      <button class="act" id="btn-strobe" onclick="cmdStrobe()" style="color:#a855f7; grid-column:span 2;">💡 STROBE LEDs (status + falha)</button>
    </div>
    <div class="row" style="margin-top:8px;"><span>Bomba agora:</span><strong id="st-bomba">—</strong></div>
    <div class="row"><span>Strobe:</span><strong id="st-strobe">—</strong></div>
    <p class="det">Bomba: acionamento DIRETO do relé (bypass da sequência automática) — só funciona em repouso. Strobe: alterna os LEDs a 4 Hz até você parar.</p>
  </div>

  <div class="box">
    <h3>Inversão de Polaridade (anti-desgaste)</h3>
    <div class="row"><span>Polaridade atual:</span><strong id="pol-atual">—</strong></div>
    <div class="row"><span>Carga acumulada (sentido atual):</span><strong><span id="inv-carga-atual">0</span> mAh</strong></div>
    <div class="row"><span>Tempo ionizado no ciclo:</span><strong><span id="inv-tempo">0</span> min</strong></div>
    <div class="row">
      <span>Carga alvo (mAh):</span>
      <div style="width:110px;"><input type="number" id="inv-mah" min="10" max="100000" step="10" value="1000"></div>
    </div>
    <div class="row">
      <span>Tempo máximo (min):</span>
      <div style="width:110px;"><input type="number" id="inv-min" min="1" max="1440" step="1" value="60"></div>
    </div>
    <div class="grid2" style="margin-top:6px;">
      <button class="act" onclick="salvarIntervalo()">💾 Salvar</button>
      <button class="act" onclick="inverterAgora()">🔄 Inverter agora</button>
    </div>
    <p style="font-size:0.68rem; color:#94a3b8; margin-top:8px;">A inversão ocorre ao atingir a CARGA ALVO (equilibra o desgaste dos eletrodos) ou o TEMPO MÁXIMO, o que vier primeiro — sempre com corrente ativa.</p>
  </div>

  <div class="box">
    <h3>Diagnóstico INA226 / Barramento I2C</h3>
    <div class="row"><span>Tensão bruta:</span><strong class="kv"><span id="d-tensao">—</span> V</strong></div>
    <div class="row"><span>Corrente bruta:</span><strong class="kv"><span id="d-corrente">—</span> A</strong></div>
    <div class="row"><span>Leitura válida:</span><strong id="d-valida">—</strong></div>
    <div class="row"><span>Manufacturer ID (boot):</span><strong class="kv" id="d-mfg">—</strong></div>
    <div class="row"><span>Janela I2C — amostras / falhas:</span><strong class="kv"><span id="d-amostras">—</span> / <span id="d-falhas">—</span></strong></div>
    <div class="row"><span>Taxa de falha na janela:</span><strong class="kv"><span id="d-taxa">—</span> %</strong></div>
    <div class="row"><span>Falhas consecutivas:</span><strong class="kv" id="d-consec">—</strong></div>
    <div class="row"><span>Idade da última leitura:</span><strong class="kv"><span id="d-idade">—</span> ms</strong></div>
  </div>

  <div class="box">
    <h3>Informações do Sistema</h3>
    <div class="row"><span>Versão do firmware:</span><strong class="kv" id="s-versao">—</strong></div>
    <div class="row"><span>Uptime:</span><strong class="kv" id="s-uptime">—</strong></div>
    <div class="row"><span>Heap livre:</span><strong class="kv"><span id="s-heap">—</span> bytes</strong></div>
    <div class="row"><span>RSSI Wi-Fi:</span><strong class="kv"><span id="s-rssi">—</span> dBm</strong></div>
    <div class="row"><span>Rede:</span><strong class="kv" id="s-rede">—</strong></div>
    <div class="row"><span>IP:</span><strong class="kv" id="s-ip">—</strong></div>
  </div>

  <div class="box">
    <h3>Parâmetros de Tempo (bancada)</h3>
    <div class="row"><span>Pré-fluxo da bomba (s):</span><div style="width:110px;"><input type="number" id="t-pre" min="0" max="600" step="1"></div></div>
    <div class="row"><span>Pós-purga da bomba (s):</span><div style="width:110px;"><input type="number" id="t-pos" min="0" max="600" step="1"></div></div>
    <div class="row"><span>Sondagem de sobrecorrente (ms):</span><div style="width:110px;"><input type="number" id="t-probe" min="200" max="30000" step="100"></div></div>
    <div class="row"><span>Estabilização (ms):</span><div style="width:110px;"><input type="number" id="t-estab" min="200" max="30000" step="100"></div></div>
    <div class="row"><span>Dead-time da inversão (ms):</span><div style="width:110px;"><input type="number" id="t-dead" min="50" max="5000" step="50"></div></div>
    <div class="row"><span>Rampa de subida (%/passo):</span><div style="width:110px;"><input type="number" id="t-rup" min="1" max="25" step="1"></div></div>
    <div class="row"><span>Rampa de descida (%/passo):</span><div style="width:110px;"><input type="number" id="t-rdn" min="1" max="25" step="1"></div></div>
    <div class="row"><span>Passo da rampa (ms):</span><div style="width:110px;"><input type="number" id="t-rms" min="10" max="1000" step="10"></div></div>
    <div class="grid2" style="margin-top:6px;">
      <button class="act" onclick="salvarTempos(false)">💾 Salvar tempos</button>
      <button class="act" onclick="salvarTempos(true)" style="color:#f59e0b;">↺ Restaurar padrões</button>
    </div>
    <div class="aviso">⚠️ VALOR TEMPORÁRIO DE TESTE: estes parâmetros ficam na NVS e sobrescrevem os padrões de fábrica do firmware de produção. RESTAURE OS PADRÕES antes de compilar/liberar a versão final!</div>
    <div class="aviso" id="aviso-alterado" style="display:none;">⚠️ ATENÇÃO: os valores atuais DIFEREM dos padrões de fábrica.</div>
  </div>

  <div class="box">
    <h3>Limpeza de Eletrodos (bancada)</h3>
    <p class="det" style="margin-bottom:8px;">Corrente regulada pelo PID com polaridade 1:2:1 (25% polo atual → 50% invertida → 25% polo atual), terminando na polaridade original. Purga automática no início das janelas semanais.</p>
    <div class="row"><span>Corrente da limpeza (A):</span><div style="width:110px;"><input type="number" id="lim-inom" min="0.8" max="1.5" step="0.05"></div></div>
    <div class="row"><span>Duração da limpeza (min):</span><div style="width:110px;"><input type="number" id="lim-min" min="1" max="30" step="1"></div></div>
    <div class="row"><span>Purga semanal (min/janela):</span><div style="width:110px;"><input type="number" id="purg-min" min="0" max="15" step="1"></div></div>
    <div class="row"><span>Quando purgar:</span>
      <div style="width:150px;">
        <select id="purg-modo" style="background:#0a0f1b; border:1px solid #1f2a3f; color:#e2e8f0; border-radius:6px; padding:6px 8px; width:100%; font-size:0.75rem;">
          <option value="0">Desativada</option>
          <option value="1">1ª janela do dia</option>
          <option value="2">Todas as janelas</option>
        </select>
      </div>
    </div>
    <div class="row"><span>Limpeza periódica (h ionizadas):</span><div style="width:110px;"><input type="number" id="lim-int-h" min="0" max="100" step="1"></div></div>
    <div class="grid2" style="margin-top:6px;">
      <button class="act" onclick="salvarLimpeza(false)">💾 Salvar</button>
      <button class="act" onclick="salvarLimpeza(true)" style="color:#f59e0b;">↺ Restaurar padrões</button>
    </div>
    <div class="grid2" style="margin-top:6px;">
      <button class="act" id="btn-lim-iniciar" onclick="iniciarLimpezaUI()" style="color:#10b981;">🧹 Iniciar limpeza agora</button>
      <button class="act" id="btn-lim-cancelar" onclick="cancelarLimpezaUI()" style="color:#ef4444;">⏹ Cancelar sessão</button>
    </div>
    <div style="margin-top:8px; padding-top:8px; border-top:1px solid #1f2a3f;">
      <div class="row"><span>Sessão:</span><strong id="lim-sessao">—</strong></div>
      <div class="row"><span>Fase (1:2:1):</span><strong class="kv" id="lim-fase">—</strong></div>
      <div class="row"><span>Polaridade original:</span><strong id="lim-pol">—</strong></div>
      <div class="row"><span>Restante:</span><strong class="kv"><span id="lim-rest">—</span> s</strong></div>
    </div>
    <div class="aviso">⚠️ A limpeza usa corrente elevada (até 1,5 A) REGULADA pelo PID. As proteções de sobrecorrente, subtensão, sobretensão e térmica CONTINUAM ativas. Uso frequente aumenta o desgaste dos eletrodos.</div>
  </div>

  <div class="box">
    <h3>Modo "Acompanha a Bomba"</h3>
    <p class="det" style="margin-bottom:8px;">Modo default: o ionizador segue a energização (timer externo em paralelo com a bomba). Corrente alvo aplicada ao iniciar.</p>
    <div class="row"><span>Corrente do modo (%):</span><div style="width:110px;"><input type="number" id="modo-ac-pct" min="0" max="100" step="5"></div></div>
    <div class="grid2" style="margin-top:6px;">
      <button class="act" onclick="salvarModoEng()">💾 Salvar</button>
      <button class="act" onclick="lerEstado()">↻ Atualizar</button>
    </div>
    <div class="aviso">ℹ️ A limpeza periódica (intervalo em horas ionizadas, na seção acima) vale para este modo. 0 = desativada.</div>
  </div>

  <div class="box">
    <h3>Dosagem de Cobre (modelo + medições)</h3>
    <div class="row"><span>PPM estimado hoje:</span><strong class="kv"><span id="cu-est">—</span> ppm</strong></div>
    <div class="row"><span>Última medição (kit de teste):</span><strong class="kv" id="cu-med">—</strong></div>
    <div class="row"><span>Dias desde a medição:</span><strong class="kv" id="cu-dias">—</strong></div>
    <div class="row"><span>Cu dissolvido (acumul.):</span><strong class="kv"><span id="cu-massa">—</span> g</strong></div>
    <div class="row"><span>Carga desde a medição:</span><strong class="kv"><span id="cu-carga">—</span> Ah</strong></div>
    <div style="margin-top:8px; padding-top:8px; border-top:1px solid #1f2a3f;">
      <div class="row"><span>Nova medição (ppm):</span><div style="width:110px;"><input type="number" id="cu-novo" min="0" max="5" step="0.01"></div></div>
      <button class="act" onclick="registrarMedicao()" style="width:100%; margin-top:4px; color:#10b981;">📥 Registrar medição</button>
      <div class="row" style="margin-top:8px;"><span>Eficiência faradaica:</span><div style="width:110px;"><input type="number" id="cu-ef" min="0.8" max="1" step="0.01"></div></div>
      <div class="row"><span>Decaimento (%/dia):</span><div style="width:110px;"><input type="number" id="cu-dec" min="0" max="50" step="0.5"></div></div>
      <div class="grid2" style="margin-top:6px;">
        <button class="act" onclick="salvarCobre(false)">💾 Salvar</button>
        <button class="act" onclick="salvarCobre(true)" style="color:#f59e0b;">↺ Restaurar padrões</button>
      </div>
      <div class="grid2" style="margin-top:6px;">
        <button class="act" onclick="carregarHistoricoCobre()">📋 Ver histórico</button>
        <a href="/api/eng/cobre/exportar.csv" download class="act" style="text-align:center; display:block; padding:8px; text-decoration:none;">⬇️ Exportar CSV</a>
      </div>
      <div id="cu-hist" style="margin-top:8px; font-size:0.65rem; color:#94a3b8; display:none;"></div>
    </div>
    <div class="aviso">⚠️ Estimativa de modelo: valide SEMPRE com o kit de teste e registre a medição — o modelo se autocalibra com ela. A eficiência real depende da água (dureza, cloretos) e do desgaste dos eletrodos.</div>
  </div>

  <div class="box">
    <h3>Resistência da Célula por Polaridade (Engenharia)</h3>
    <p class="det" style="margin-bottom:8px;">R = V/I por polaridade, com EMA independente e delta entre polaridades para avaliar desgaste assimétrico dos eletrodos. Parâmetros gravados na NVS.</p>
    <div class="row"><span>Alpha EMA (suavização):</span><div style="width:110px;"><input type="number" id="res-alpha" min="0.001" max="1" step="0.001"></div></div>
    <div class="row"><span>Limiar divergência absoluta (%):</span><div style="width:110px;"><input type="number" id="res-limiar-div" min="1" max="200" step="1"></div></div>
    <div class="row"><span>Limiar delta entre polaridades (%):</span><div style="width:110px;"><input type="number" id="res-limiar-delta-pol" min="1" max="200" step="1"></div></div>
    <div class="row"><span>Tempo mínimo calibração (h):</span><div style="width:110px;"><input type="number" id="res-tempo-calib-h" min="0.1" max="24" step="0.1"></div></div>
    <div class="grid2" style="margin-top:6px;">
      <button class="act" onclick="salvarResistencia(false)">💾 Salvar</button>
      <button class="act" onclick="salvarResistencia(true)" style="color:#f59e0b;">↺ Restaurar padrões</button>
    </div>
    <div class="grid2" style="margin-top:6px;">
      <button class="act" onclick="resetarReferenciaEng()" style="width:100%; color:#10b981;">🔁 Reiniciar referência dos eletrodos</button>
    </div>
    <div style="margin-top:8px; padding-top:8px; border-top:1px solid #1f2a3f;">
      <div class="row"><span>Alpha EMA (direta/reversa):</span><strong class="kv" id="res-alpha-atual">—</strong></div>
      <div class="row"><span>R média direta:</span><strong class="kv" id="res-media-direta">—</strong> Ω</div>
      <div class="row"><span>R média reversa:</span><strong class="kv" id="res-media-reversa">—</strong> Ω</div>
      <div class="row"><span>Delta entre polaridades:</span><strong class="kv" id="res-delta-pol">—</strong> %</div>
      <div class="row"><span>Calibrado:</span><strong class="kv" id="res-calibrado">—</strong></div>
      <div class="row"><span>ms ionização p/ calibração:</span><strong class="kv" id="res-ms-calib">—</strong></div>
    </div>
    <div class="aviso">⚠️ Alterar alpha/limiares afeta a detecção de incrustação e o alarme de desgaste assimétrico. Valide em bancada antes de usar em produção.</div>
  </div>

  <div class="box">
    <h3>Recuperação do Barramento I2C</h3>
    <p style="font-size:0.68rem; color:#94a3b8; margin-bottom:8px;">Utilize após <code>E_I2C_FAILURE</code> (INA226, SDA=21/SCL=22). Dispara 9 pulsos de clock.</p>
    <button class="act" id="btn-i2c" onclick="resetI2C()" style="width:100%; color:#f59e0b; border-color:#d97706;">🔄 Executar Reset I2C</button>
  </div>

  <div class="box">
    <h3>Injeção de Cenários Virtuais</h3>
    <div class="grid2">
      <button class="act" onclick="cenario('normal')" style="color:#10b981;">Normal</button>
      <button class="act" onclick="cenario('subtensao')" style="color:#f59e0b;">Subtensão 9.2V</button>
      <button class="act" onclick="cenario('sobretensao')" style="color:#f59e0b;">Sobretensão 14.5V</button>
      <button class="act" onclick="cenario('sobrecorrente')" style="color:#ef4444;">Sobrecorrente 2.85A</button>
      <button class="act" onclick="cenario('sobretemperatura')" style="color:#ef4444;">Sobretemp 68°C</button>
      <button class="act" onclick="cenario('calcificacao')" style="color:#a855f7; grid-column:span 2;">Incrustação (42Ω)</button>
    </div>
  </div>

  <div class="box">
    <h3>Checklist de Comissionamento</h3>
    <p class="det" style="margin-bottom:8px;">Execute os passos EM ORDEM. ▶ executa o teste automático (quando aplicável); ✔/✖ registram confirmação manual (ex.: clique do relé). O resultado entra no relatório final.</p>
    <div id="chk-list"></div>
  </div>

  <div class="box">
    <h3>Relatório de Comissionamento</h3>
    <button class="act" onclick="gerarRelatorio()" style="width:100%; color:#6ee7b7; border-color:#10b981;">📄 Gerar Relatório de Comissionamento (JSON)</button>
    <p class="det" style="margin-top:6px;">Baixa um JSON com o status de cada passo do checklist + valores medidos (sensores, I2C, tempos, histórico de falhas).</p>
  </div>

  <div class="box">
    <h3>Reset de Fábrica</h3>
    <p style="font-size:0.68rem; color:#94a3b8; margin-bottom:8px;">Apaga TODA a NVS (Wi-Fi, senhas, agenda, volume, tempos de bancada) e reinicia — mesmo efeito do botão físico.</p>
    <button class="act" onclick="resetFabrica()" style="width:100%; color:#fca5a5; border-color:#ef4444;">🗑️ RESET DE FÁBRICA (dupla confirmação)</button>
  </div>

  <script>
    const $ = id => document.getElementById(id);
    let est = null, diag = null;
    async function jget(u){ const r = await fetch(u, {cache:'no-store'}); return r.json(); }
    async function jpost(u,b){ const r = await fetch(u, {method:'POST', headers:{'Content-Type':'application/json'}, body: JSON.stringify(b||{})}); return r.json(); }

    async function toggleLock(){
      const b = $('btn-lock');
      const ligado = b.classList.contains('unlocked');
      await jpost('/api/teste/potencia_hab', {habilitada: !ligado});
      lerEstado();
    }
    async function inverterAgora(){ await jpost('/api/manual/polaridade', {}); setTimeout(lerEstado, 700); }
    async function salvarIntervalo(){
      const min = Math.max(1, Math.min(1440, parseInt($('inv-min').value)||60));
      const mah = Math.max(10, Math.min(100000, parseInt($('inv-mah').value)||1000));
      await jpost('/api/eng/inversao', {intervalo_s: min*60, carga_alvo_mah: mah});
      await showAlert('Salvo: carga alvo ' + mah + ' mAh / tempo máximo ' + min + ' min');
    }
    async function resetI2C(){ await jpost('/api/i2c/reset', {}); await showAlert('Reset I2C executado (9 pulsos SCL).'); }
    async function cenario(n){ await jpost('/api/teste/cenario', {cenario:n}); await showAlert('Cenário injetado: ' + n); }

    async function cmdBomba(ligar){
      try { const r = await jpost('/api/eng/bomba', {ligar: ligar}); if (r && r.status === 'erro') await showAlert(r.mensagem || 'Recusado'); } catch(e){}
      lerEstado();
    }
    async function cmdStrobe(){
      const ativo = !!(diag && diag.sistema && diag.sistema.strobe_ativo);
      await jpost('/api/eng/leds', {ativo: !ativo});
      setTimeout(lerEstado, 300);
    }

    async function salvarTempos(padrao){
      let corpo;
      if (padrao) corpo = {padrao_fabrica: true};
      else corpo = {
        pre_fluxo_s: parseInt($('t-pre').value)||0,
        pos_purga_s: parseInt($('t-pos').value)||0,
        sondagem_ms: parseInt($('t-probe').value)||3000,
        estabilizacao_ms: parseInt($('t-estab').value)||2000,
        dead_time_ms: parseInt($('t-dead').value)||500,
        rampa_subida_pct: parseInt($('t-rup').value)||1,
        rampa_descida_pct: parseInt($('t-rdn').value)||1,
        rampa_passo_ms: parseInt($('t-rms').value)||50
      };
      await jpost('/api/eng/tempos', corpo);
      await showAlert(padrao ? 'Padrões de fábrica restaurados.' : 'Salvo! LEMBRETE: valor temporário de teste — restaure os padrões antes de liberar o firmware de produção.');
      lerEstado();
    }

    async function alternarMalha(){
      try {
        const p = await jget('/api/eng/pid');
        await jpost('/api/eng/pid', {malha_aberta_teste: !p.malha_aberta_teste});
      } catch(e){}
      lerEstado();
    }
    async function salvarPid(padrao){
      let corpo;
      if (padrao) corpo = {padrao_fabrica: true};
      else corpo = {
        kp: parseFloat($('pid-kp').value)||0,
        ki: parseFloat($('pid-ki').value)||0,
        kd: parseFloat($('pid-kd').value)||0,
        inom_a: parseFloat($('pid-inom').value)||0
      };
      await jpost('/api/eng/pid', corpo);
      await showAlert(padrao ? 'Padrões do PID restaurados.' : 'PID salvo! LEMBRETE: parâmetros de bancada — restaure os padrões antes da produção.');
      lerEstado();
    }

    // ---- Controle manual de PWM (MESMA rota da aba Manual: /api/manual/pwm) ----
    let pwmArrastando = false;
    function atualizarSliderPWM(v){
      $('pwm-val').textContent = v + '%';
    }
    async function enviarPWM(v){
      try { await jpost('/api/manual/pwm', {pwm: parseInt(v)||0}); } catch(e){}
      lerEstado();
    }

    // Igual à aba Manual: o slider só envia ao servidor quando o manual JÁ está
    // em operação; parado, o valor fica apenas "armado" — liga pelo botão ▶ Iniciar
    function mudarSliderPWM(v){
      atualizarSliderPWM(v);
      if (est && est.manual_ativo) enviarPWM(v);
    }
    async function iniciarManual(){
      const v = parseInt($('pwm-slider').value)||0;
      if (v === 0) { await showAlert('Ajuste o slider de PWM antes de iniciar (0% = parado).'); return; }
      await enviarPWM(v);
    }
    async function pararManual(){
      $('pwm-slider').value = 0;
      atualizarSliderPWM(0);
      await enviarPWM(0);
    }
    (function(){
      const sl = $('pwm-slider');
      if (!sl) return;
      sl.addEventListener('touchstart', function(){ pwmArrastando = true; });
      sl.addEventListener('mousedown', function(){ pwmArrastando = true; });
      sl.addEventListener('change', function(){ pwmArrastando = false; });
      sl.addEventListener('touchend', function(){ pwmArrastando = false; });
    })();

    // ============ CHECKLIST GUIADO DE COMISSIONAMENTO ============
    const passos = [
      {id:'alim',    nome:'1. Alimentação / boot do controlador', auto:true},
      {id:'i2c',     nome:'2. Leitura I2C do INA226 (Manufacturer ID 0x5449)', auto:true},
      {id:'fluxo',   nome:'3. Célula submersa (corrente > 0,05 A em operação)', auto:true},
      {id:'temp',    nome:'4. Sensor de temperatura (leitura plausível)', auto:true},
      {id:'rele',    nome:'5. Relé da bomba auxiliar (clique físico)', auto:false},
      {id:'rampa',   nome:'6. Rampa de corrente 0 → 100% (liberar potência)', auto:false},
      {id:'inv',     nome:'7. Inversão de polaridade + dead-time', auto:false},
      {id:'cenario', nome:'8. Cenários de falha + reset', auto:false},
      {id:'choque',  nome:'9. Limpeza de eletrodos curta (ligar e desligar)', auto:false},
      {id:'wifi',    nome:'10. Wi-Fi STA / Ponto de Acesso (AP)', auto:true}
    ];
    let chk = {}; passos.forEach(p => chk[p.id] = {s:'pend', d:''});

    function renderChk(){
      $('chk-list').innerHTML = passos.map(p => {
        const x = chk[p.id];
        const rot = {pend:'Pendente', exec:'Executando…', ok:'OK', fail:'FALHOU'}[x.s];
        return '<div class="row" style="align-items:flex-start; border-top:1px solid #1f2a3f; padding-top:8px;">'
          + '<div style="flex:1; min-width:0;"><div>' + p.nome + '</div><div class="det">' + (x.d||'') + '</div></div>'
          + '<div style="display:flex; gap:4px; align-items:center; flex-shrink:0;">'
          + '<span class="chip ' + x.s + '">' + rot + '</span>'
          + '<button class="btn-mini" onclick="testar(\'' + p.id + '\')">▶</button>'
          + '<button class="btn-mini" onclick="marcar(\'' + p.id + '\',\'ok\')" style="color:#6ee7b7;">✔</button>'
          + '<button class="btn-mini" onclick="marcar(\'' + p.id + '\',\'fail\')" style="color:#fca5a5;">✖</button>'
          + '</div></div>';
      }).join('');
    }
    function marcar(id, s){ chk[id].s = s; renderChk(); }

    async function testar(id){
      if (id === 'alim') {
        chk.alim = diag ? {s:'ok', d:'Uptime ' + Math.round(diag.sistema.uptime_s) + 's, heap ' + diag.sistema.heap_livre} : {s:'fail', d:'Sem resposta do controlador'};
      } else if (id === 'i2c') {
        chk.i2c = (diag && diag.mfg_ok && diag.leitura_valida)
          ? {s:'ok', d:'ID ' + diag.mfg_id + ', leitura válida'}
          : {s:'fail', d:'ID ' + (diag?diag.mfg_id:'?') + ' / leitura ' + (diag && diag.leitura_valida ? 'válida' : 'inválida')};
      } else if (id === 'fluxo') {
        if (est && est.corrente_a > 0.05) chk.fluxo = {s:'ok', d:'Corrente ' + est.corrente_a.toFixed(2) + ' A — célula condutindo'};
        else chk.fluxo = {s:'pend', d:'Inicie a ionização (bomba + água na célula) para validar'};
      } else if (id === 'temp') {
        const t = est ? est.temperatura_c : null;
        chk.temp = (est && est.sensor_temp_hab && t !== null && t >= 0 && t <= 80)
          ? {s:'ok', d:t.toFixed(1) + '°C'} : {s:'fail', d:'Leitura implausível ou sensor desativado'};
      } else if (id === 'rele') {
        chk.rele = {s:'exec', d:'Ciclo LIGA (1,2s) → DESLIGA executado; confirme ✔/✖'};
        renderChk();
        const r1 = await jpost('/api/eng/bomba', {ligar:true});
        if (r1 && r1.status === 'erro') { chk.rele = {s:'fail', d:r1.mensagem || 'Recusado'}; renderChk(); return; }
        await new Promise(r=>setTimeout(r,1200));
        await jpost('/api/eng/bomba', {ligar:false});
        lerEstado();
      } else if (id === 'rampa') await testarRampa();
      else if (id === 'inv') await testarInversao();
      else if (id === 'cenario') await testarCenario();
      else if (id === 'choque') await testarChoque();
      else if (id === 'wifi') {
        chk.wifi = (est && est.wifi_conectado)
          ? {s:'ok', d:'STA conectado a "' + est.wifi_ssid + '"'}
          : {s:'ok', d:'Via AP (STA offline) — página acessível'};
      }
      renderChk();
    }

    async function testarRampa(){
      if (!est || !est.potencia_habilitada) { chk.rampa = {s:'fail', d:'Libere a POTÊNCIA física antes'}; renderChk(); return; }
      chk.rampa = {s:'exec', d:'Subindo rampa a 100% (~8 s)...'}; renderChk();
      await jpost('/api/manual/pwm', {pwm:100});
      await new Promise(r=>setTimeout(r,9500));
      const e2 = await jget('/api/estado');
      if (e2.estado === 'FAULT') { chk.rampa = {s:'fail', d:'Falha durante a rampa: ' + e2.falha_codigo}; renderChk(); return; }
      chk.rampa = {s:'exec', d:'Rampa OK. Desligando...'}; renderChk();
      await jpost('/api/manual/pwm', {pwm:0});
      await new Promise(r=>setTimeout(r,1500));
      const e3 = await jget('/api/estado');
      chk.rampa = (e3.estado === 'FAULT') ? {s:'fail', d:'Falha: ' + e3.falha_codigo} : {s:'ok', d:'0→100→0% sem falhas'};
      renderChk();
    }
    async function testarInversao(){
      const a = await jget('/api/eng/inversao');
      chk.inv = {s:'exec', d:'Disparando inversão (dead-time)...'}; renderChk();
      await jpost('/api/manual/polaridade', {});
      await new Promise(r=>setTimeout(r,900));
      const b = await jget('/api/eng/inversao');
      chk.inv = (a.polaridade_direta !== b.polaridade_direta)
        ? {s:'ok', d:'Polaridade alternada com sucesso'} : {s:'fail', d:'Polaridade NÃO alternou'};
      renderChk();
    }
    async function testarCenario(){
      chk.cenario = {s:'exec', d:'Injetando sobrecorrente...'}; renderChk();
      await jpost('/api/teste/cenario', {cenario:'sobrecorrente'});
      const e1 = await jget('/api/estado');
      if (e1.estado !== 'FAULT') { chk.cenario = {s:'fail', d:'Falha não latcheou'}; renderChk(); return; }
      chk.cenario = {s:'exec', d:'Falha OK. Normalizando + reset...'}; renderChk();
      await jpost('/api/teste/cenario', {cenario:'normal'});
      await jpost('/api/reset', {});
      await new Promise(r=>setTimeout(r,400));
      const e2 = await jget('/api/estado');
      chk.cenario = (e2.estado !== 'FAULT') ? {s:'ok', d:'Cenário + reset OK'} : {s:'fail', d:'Reset não liberou a falha'};
      renderChk();
    }
    async function salvarLimpeza(padrao){
      let corpo;
      if (padrao) corpo = {padrao_fabrica: true};
      else corpo = {
        inom_a: parseFloat($('lim-inom').value)||0,
        duracao_min: parseInt($('lim-min').value)||0,
        purga_janela_min: parseInt($('purg-min').value)||0,
        purga_modo: parseInt($('purg-modo').value)||0,
        intervalo_h: parseFloat($('lim-int-h').value)||0
      };
      await jpost('/api/eng/limpeza', corpo);
      await showAlert(padrao ? 'Padrões de limpeza restaurados.' : 'Parâmetros de limpeza salvos!');
      lerEstado();
    }
    async function iniciarLimpezaUI(){
      await jpost('/api/eng/limpeza', {iniciar: true});
      await showAlert('Limpeza solicitada: a sessão 1:2:1 inicia quando o sistema estiver em regime (RUNNING).');
      lerEstado();
    }
    async function cancelarLimpezaUI(){
      await jpost('/api/eng/limpeza', {cancelar: true});
      lerEstado();
    }
    async function salvarModoEng(){
      await jpost('/api/eng/modo', { acompanha_corrente_pct: parseInt($('modo-ac-pct').value)||0 });
      await showAlert('Corrente do modo “Acompanha a Bomba” salva!');
      lerEstado();
    }

    // ===== RESISTÊNCIA DA CÉLULA POR POLARIDADE (ENGENHARIA) =====
    async function salvarResistencia(padrao){
      let corpo;
      if (padrao) corpo = {padrao_fabrica: true};
      else corpo = {
        alpha_media: parseFloat($('res-alpha').value)||0,
        limiar_div: parseFloat($('res-limiar-div').value)||0,
        limiar_delta_pol: parseFloat($('res-limiar-delta-pol').value)||0,
        tempo_calib_h: parseFloat($('res-tempo-calib-h').value)||0
      };
      await jpost('/api/eng/resistencia', corpo);
      await showAlert(padrao ? 'Padrões de resistência restaurados.' : 'Parâmetros de resistência salvos!');
      lerEstado();
    }
    async function resetarReferenciaEng(){
      if (!(await showConfirm('Reiniciar a referência de resistência dos eletrodos?\n\nIsto zera a linha de tendência (direta e reversa) e o sistema recalibrará automaticamente após o tempo mínimo de ionização.'))) return;
      await jpost('/api/eng/reset_resistencia', {});
      await showAlert('Referência dos eletrodos reiniciada (nova calibração automática).');
      lerEstado();
    }

    // ---- Dosagem de Cobre: modelo + registro de medições ----
    async function salvarCobre(padrao){
      let corpo;
      if (padrao) corpo = {padrao_fabrica: true};
      else corpo = {
        eficiencia: parseFloat($('cu-ef').value)||0,
        decaimento_pct: parseFloat($('cu-dec').value)||0
      };
      await jpost('/api/eng/cobre', corpo);
      await showAlert(padrao ? 'Padrões de cobre restaurados.' : 'Parâmetros de cobre salvos!');
      lerEstado();
    }
    async function registrarMedicao(){
      const ppm = parseFloat($('cu-novo').value);
      if (!(ppm >= 0)) { await showAlert('Informe o ppm medido no kit de teste.'); return; }
      await jpost('/api/eng/cobre', {ppm_medido: ppm});
      $('cu-novo').value = '';
      await showAlert('Medição registrada (' + ppm.toFixed(2) + ' ppm). Modelo recalibrado.');
      lerEstado();
    }
    async function carregarHistoricoCobre(){
      try {
        const h = await jget('/api/eng/cobre/historico');
        const div = $('cu-hist');
        div.style.display = 'block';
        if (!h.length) { div.textContent = 'Sem medições registradas.'; return; }
        div.innerHTML = h.slice(-10).reverse().map(function(m){
          const d = (m.epoch > 0) ? new Date(m.epoch*1000).toLocaleString('pt-BR') : ('boot+' + m.uptime_s + 's');
          return '<div style="margin-bottom:4px;">' + d + ' — medido <b>' + m.ppm_medido.toFixed(2) + '</b> ppm (modelo ' + m.ppm_estimado.toFixed(2) + ', ' + m.massa_acum_g.toFixed(2) + ' g)</div>';
        }).join('');
      } catch(e){ await showAlert('Falha ao carregar histórico: ' + e); }
    }

    async function testarChoque(){
      chk.choque = {s:'exec', d:'Iniciando Limpeza de eletrodos (1 min)...'}; renderChk();
      await jpost('/api/choque', {ativo:true, duracao_min:1});
      const e1 = await jget('/api/estado');
      if (!e1.modo_choque) { chk.choque = {s:'fail', d:'Limpeza não ativou (falha ativa ou manual ligado?)'}; renderChk(); return; }
      await jpost('/api/choque', {ativo:false});
      await new Promise(r=>setTimeout(r,400));
      const e2 = await jget('/api/estado');
      chk.choque = (!e2.modo_choque) ? {s:'ok', d:'Ativação e cancelamento OK'} : {s:'fail', d:'Limpeza não cancelou'};
      renderChk();
    }

    // Passos automáticos: atualizados a cada ciclo de leitura (não sobrescreve manual/exec)
    function autoCheck(){
      ['alim','i2c','fluxo','temp','wifi'].forEach(id => {
        if (chk[id].s === 'exec') return;
        const antes = chk[id].s;
        testar(id);
        chk[id].s = (chk[id].s === 'fail' && antes === 'ok') ? 'ok' : chk[id].s;
      });
      renderChk();
    }

    function fmtUptime(s){
      s = Math.round(s||0);
      const h = Math.floor(s/3600), m = Math.floor((s%3600)/60);
      return h + 'h ' + m + 'min ' + (s%60) + 's';
    }

    async function gerarRelatorio(){
      try {
        const rep = await jget('/api/eng/relatorio');
        rep.checklist = passos.map(p => ({
          passo: p.nome,
          status: chk[p.id].s === 'ok' ? 'OK' : (chk[p.id].s === 'fail' ? 'FALHOU' : 'PENDENTE'),
          detalhe: chk[p.id].d || ''
        }));
        const blob = new Blob([JSON.stringify(rep, null, 2)], {type:'application/json'});
        const a = document.createElement('a');
        a.href = URL.createObjectURL(blob);
        a.download = 'relatorio_comissionamento.json';
        a.click();
        URL.revokeObjectURL(a.href);
      } catch(e) { await showAlert('Falha ao gerar relatório: ' + e); }
    }

    async function resetFabrica(){
      if (!(await showConfirm('ATENÇÃO: isto apaga TODA a NVS (Wi-Fi, senhas, agenda, volume, tempos de bancada) e reinicia o equipamento. Continuar?'))) return;
      if (!(await showConfirm('Confirmação dupla: tem CERTEZA ABSOLUTA? Esta ação não pode ser desfeita.'))) return;
      await jpost('/api/eng/reset_fabrica', {confirmar:'SIM'});
      await showAlert('Reset de fábrica executado. O equipamento vai reiniciar em instantes.');
    }

    async function resetarFalhaUI(){
      if (!(await showConfirm('Confirmar reset de falha e reativar o sistema?'))) return;
      try {
        await jpost('/api/reset', {});
        await lerEstado();
      } catch (e) {
        await showAlert('Falha ao enviar reset: ' + (e.message || e));
      }
    }

    async function lerEstado(){
      try { est = await jget('/api/estado'); } catch(e){}
      try { diag = await jget('/api/eng/diagnostico'); } catch(e){}

      if (est) {
        const b = $('btn-lock');
        if (est.potencia_habilitada) { b.className='btn-lock unlocked'; b.textContent='⚡ POTÊNCIA: LIBERADO'; }
        else { b.className='btn-lock locked'; b.textContent='🔒 POTÊNCIA: BLOQUEADO (DRY-RUN)'; }
        $('st-bomba').textContent = est.bomba_ligada ? 'LIGADA' : 'DESLIGADA';
        const btnResetFalha = $('btn-reset-falha');
        const temFalha = (est.estado === 'FAULT') || !!(est.falha_codigo);
        if (btnResetFalha) btnResetFalha.style.display = temFalha ? 'block' : 'none';
      }
      if (diag) {
        const si = diag.sistema || {};
        $('d-tensao').textContent = (diag.tensao_v||0).toFixed(3);
        $('d-corrente').textContent = (diag.corrente_a||0).toFixed(4);
        $('d-valida').textContent = diag.leitura_valida ? 'SIM' : 'NÃO';
        $('d-valida').style.color = diag.leitura_valida ? '#6ee7b7' : '#fca5a5';
        $('d-mfg').textContent = diag.mfg_id + (diag.mfg_ok ? ' ✓' : ' ✗ (esperado 0x5449)');
        $('d-mfg').style.color = diag.mfg_ok ? '#6ee7b7' : '#fca5a5';
        const ic = diag.i2c || {};
        $('d-amostras').textContent = ic.amostras != null ? ic.amostras : '—';
        $('d-falhas').textContent = ic.falhas != null ? ic.falhas : '—';
        $('d-taxa').textContent = ic.taxa_falha_pct != null ? ic.taxa_falha_pct : '—';
        $('d-consec').textContent = ic.falhas_consecutivas != null ? ic.falhas_consecutivas : '—';
        $('d-idade').textContent = ic.idade_ultima_leitura_ms != null ? ic.idade_ultima_leitura_ms : '—';
        $('s-versao').textContent = si.versao || '—';
        $('s-uptime').textContent = fmtUptime(si.uptime_s);
        $('s-heap').textContent = si.heap_livre != null ? si.heap_livre.toLocaleString('pt-BR') : '—';
        $('s-rssi').textContent = si.wifi_conectado ? si.rssi_dbm : 'n/a (AP)';
        $('s-rede').textContent = si.wifi_conectado ? 'STA conectado' : (si.ap_ativo ? 'AP ativo (STA offline)' : '—');
        $('s-ip').textContent = si.ip || '—';
        $('st-strobe').textContent = si.strobe_ativo ? 'ATIVO (clique p/ parar)' : 'inativo';
        $('st-strobe').style.color = si.strobe_ativo ? '#c084fc' : '#e2e8f0';
      }
      try {
        const t = await jget('/api/eng/tempos');
        [['t-pre','pre_fluxo_s'],['t-pos','pos_purga_s'],['t-probe','sondagem_ms'],['t-estab','estabilizacao_ms'],['t-dead','dead_time_ms'],
         ['t-rup','rampa_subida_pct'],['t-rdn','rampa_descida_pct'],['t-rms','rampa_passo_ms']]
          .forEach(([id,k]) => { const c=$(id); if (c && !c.matches(':focus') && t[k]!=null) c.value = t[k]; });
        $('aviso-alterado').style.display = t.alterado_do_padrao ? 'block' : 'none';
      } catch(e){}
      try {
        const p = await jget('/api/eng/pid');
        $('p-alvo').textContent = (p.pwm_alvo_pct != null) ? p.pwm_alvo_pct : '—';
        $('p-atual').textContent = (p.pwm_atual_pct != null) ? p.pwm_atual_pct : '—';
        $('p-iest').textContent = (p.corrente_estimada_a != null) ? p.corrente_estimada_a.toFixed(3) : '—';
        $('p-ireal').textContent = (p.corrente_real_a != null) ? p.corrente_real_a.toFixed(3) : '—';
        $('p-sp').textContent = (p.setpoint_a != null) ? p.setpoint_a.toFixed(2) : '—';
        const pm = $('p-malha');
        if (p.malha_aberta_teste) { pm.textContent = 'MALHA ABERTA (TESTE A/B)'; pm.style.color = '#f59e0b'; }
        else { pm.textContent = 'ATIVA (produção)'; pm.style.color = '#6ee7b7'; }
        const bm = $('btn-malha');
        if (p.malha_aberta_teste) { bm.textContent = '▶ Reativar malha fechada (PID)'; bm.style.color = '#6ee7b7'; }
        else { bm.textContent = '🧪 Teste malha aberta (bypass PID)'; bm.style.color = '#94a3b8'; }
        [['pid-inom','inom_a'],['pid-kp','kp'],['pid-ki','ki'],['pid-kd','kd']]
          .forEach(([id,k]) => { const c=$(id); if (c && !c.matches(':focus') && p[k]!=null) c.value = p[k]; });
      } catch(e){}
      try {
        const iv = await jget('/api/eng/inversao');
        $('pol-atual').textContent = iv.polaridade_direta ? 'DIRETA (IN1)' : 'REVERSA (IN2)';
        $('inv-carga-atual').textContent = Math.round(iv.carga_atual_mah || 0);
        $('inv-tempo').textContent = Math.round((iv.tempo_ion_s || 0)/60);
        const campo = $('inv-min');
        if (campo && !campo.matches(':focus')) campo.value = Math.round((iv.intervalo_s || 3600)/60);
        const cmah = $('inv-mah');
        if (cmah && !cmah.matches(':focus')) cmah.value = Math.round(iv.carga_alvo_mah || 1000);
      } catch(e){}
      try {
        const l = await jget('/api/eng/limpeza');
        [['lim-inom','inom_a'],['lim-min','duracao_min'],['purg-min','purga_janela_min'],['lim-int-h','intervalo_h']]
          .forEach(([id,k]) => { const c=$(id); if (c && !c.matches(':focus') && l[k]!=null) c.value = l[k]; });
        const selM = $('purg-modo');
        if (selM && !selM.matches(':focus') && l.purga_modo != null) selM.value = String(l.purga_modo);
        const ls = $('lim-sessao');
        if (l.sessao_ativa) { ls.textContent = 'EM ANDAMENTO'; ls.style.color = '#6ee7b7'; }
        else if (l.modo_unico) { ls.textContent = 'solicitada (aguardando regime)'; ls.style.color = '#f59e0b'; }
        else { ls.textContent = 'inativa'; ls.style.color = '#e2e8f0'; }
        const fases = {1:'1/3 — polo atual', 2:'2/3 — invertida', 3:'3/3 — polo atual'};
        $('lim-fase').textContent = l.sessao_ativa ? (fases[l.fase] || ('fase ' + l.fase)) : '—';
        const lp = $('lim-pol');
        if (l.polaridade_ok) { lp.textContent = 'SIM'; lp.style.color = '#6ee7b7'; }
        else { lp.textContent = 'NÃO (restaurando)'; lp.style.color = '#f59e0b'; }
        $('lim-rest').textContent = l.sessao_ativa ? (l.restante_s != null ? l.restante_s : '—') : '—';
      } catch(e){}
      try {
        const m = await jget('/api/eng/modo');
        const mp = $('modo-ac-pct');
        if (mp && !mp.matches(':focus') && m.acompanha_corrente_pct != null) mp.value = m.acompanha_corrente_pct;
      } catch(e){}
      try {
        const c = await jget('/api/eng/cobre');
        $('cu-est').textContent = (c.ppm_estimado != null) ? c.ppm_estimado.toFixed(3) : '—';
        $('cu-med').textContent = c.tem_medicao ? (c.ppm_ultima_medida.toFixed(2) + ' ppm') : 'nenhuma';
        $('cu-dias').textContent = c.tem_medicao ? c.dias_desde_medida.toFixed(1) : '—';
        $('cu-massa').textContent = (c.massa_acum_g != null) ? c.massa_acum_g.toFixed(2) : '—';
        $('cu-carga').textContent = (c.carga_desde_medida_ah != null) ? c.carga_desde_medida_ah.toFixed(3) : '—';
        [['cu-ef','eficiencia'],['cu-dec','decaimento_pct']]
          .forEach(([id,k]) => { const el=$(id); if (el && !el.matches(':focus') && c[k]!=null) el.value = c[k]; });
      } catch(e){}
      try {
        const r = await jget('/api/eng/resistencia');
        [['res-alpha','alpha_media'],['res-limiar-div','limiar_div_pct'],['res-limiar-delta-pol','limiar_delta_pol_pct'],['res-tempo-calib-h','tempo_calib_h']]
          .forEach(([id,k]) => { const el=$(id); if (el && !el.matches(':focus') && r[k]!=null) el.value = r[k]; });
        $('res-alpha-atual').textContent = (r && r.alpha_media != null) ? r.alpha_media.toFixed(3) : '—';
        $('res-media-direta').textContent = (est && est.resistencia_media_direta_ohm != null) ? est.resistencia_media_direta_ohm.toFixed(1) + ' Ω' : '—';
        $('res-media-reversa').textContent = (est && est.resistencia_media_reversa_ohm != null) ? est.resistencia_media_reversa_ohm.toFixed(1) + ' Ω' : '—';
        $('res-delta-pol').textContent = (est && est.delta_polaridade_pct != null) ? est.delta_polaridade_pct.toFixed(1) + ' %' : '—';
        $('res-calibrado').textContent = (est && est.resistencia_calibrado !== undefined) ? (est.resistencia_calibrado ? 'SIM' : 'NÃO') : '—';
        $('res-ms-calib').textContent = (est && est.ms_ionizacao_calibracao != null) ? est.ms_ionizacao_calibracao.toLocaleString('pt-BR') + ' ms' : '—';
      } catch(e){}
      autoCheck();
    }

    renderChk();
    lerEstado();
    setInterval(lerEstado, 2000);

    // =========================================================================
    // MODAL CUSTOMIZADO — substitui alert/confirm nativos (mobile-first, dark/light)
    // =========================================================================
    const $m = id => document.getElementById(id);
    let modalResolve = null;

    function modalShow({title = 'Atenção', message = '', type = 'alert', input = false, okText = 'OK', cancelText = 'Cancelar'}){
      return new Promise((resolve) => {
        modalResolve = resolve;
        const backdrop = $m('modal-backdrop');
        const titleEl = $m('modal-title');
        const bodyEl = $m('modal-message');
        const inputEl = $m('modal-input');
        const btnCancel = $m('modal-btn-cancel');
        const btnOk = $m('modal-btn-ok');
        const btnClose = $m('modal-close');

        titleEl.textContent = title;
        bodyEl.textContent = message;
        inputEl.style.display = input ? 'block' : 'none';
        inputEl.value = '';
        btnOk.textContent = okText;
        btnCancel.textContent = cancelText;

        btnCancel.style.display = type === 'confirm' ? 'block' : 'none';

        const novoOk = btnOk.cloneNode(true);
        const novoCancel = btnCancel.cloneNode(true);
        const novoClose = btnClose.cloneNode(true);
        btnOk.parentNode.replaceChild(novoOk, btnOk);
        btnCancel.parentNode.replaceChild(novoCancel, btnCancel);
        btnClose.parentNode.replaceChild(novoClose, btnClose);

        const cleanup = () => {
          backdrop.classList.remove('open');
          document.removeEventListener('keydown', onKey);
          modalResolve = null;
        };

        const onKey = (e) => { if (e.key === 'Escape') { cleanup(); resolve(type === 'confirm' ? false : null); } };

        novoOk.onclick = (e) => { e.preventDefault(); const val = input ? inputEl.value : null; cleanup(); resolve(type === 'prompt' ? val : true); };
        novoCancel.onclick = (e) => { e.preventDefault(); cleanup(); resolve(false); };
        novoClose.onclick = (e) => { e.preventDefault(); cleanup(); resolve(type === 'confirm' ? false : null); };
        backdrop.onclick = (e) => { if (e.target === backdrop) { cleanup(); resolve(type === 'confirm' ? false : null); } };

        backdrop.classList.add('open');
        document.addEventListener('keydown', onKey);
        if (input) setTimeout(() => inputEl.focus(), 150);

        // Timeout automático de 60 segundos — fecha o modal sem fazer nada
        const timerId = setTimeout(() => {
          cleanup();
          resolve(type === 'confirm' ? false : null);
        }, 60000);

        // Se o usuário interagir antes, cancela o timer
        const _origResolve = resolve;
        resolve = (val) => {
          clearTimeout(timerId);
          _origResolve(val);
        };
      });
    }

    window.showAlert = (msg, title = 'Atenção') => modalShow({title, message: msg, type: 'alert'});
    window.showConfirm = (msg, title = 'Confirmação') => modalShow({title, message: msg, type: 'confirm'});
    window.showPrompt = (msg, title = 'Entrada', def = '') => modalShow({title, message: msg, type: 'prompt', input: true});
  </script>
)rawliteral";
#endif