#pragma once

#include <Arduino.h>

// Componentes CSS compartilhados
#include "components/css/vars.h"
#include "components/css/components.h"
#include "components/css/modal.h"

// Ícones inline do Tabler
#include "components/icons.h"

// Componentes JS compartilhados
#include "components/js/modal.h"
#include "components/js/utils.h"
#include "components/js/connection.h"
#include "components/js/theme.h"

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
    .box { background: var(--card); border: 1px solid var(--border); border-radius: 16px; padding: 18px; margin-bottom: 14px; }
    .btn-lock { padding: 12px; border-radius: 12px; font-weight: 800; width: 100%; min-height: 48px; margin-bottom: 6px; cursor: pointer; }
    .locked { background: var(--warning-bg); color: var(--warning-text); border: 2px solid var(--warning-border); }
    .unlocked { background: var(--success-bg); color: var(--success-text); border: 2px solid var(--success-border); }
    a { color: var(--cyan); text-decoration: none; font-size: 0.86rem; font-weight: 700; }
    h2 { font-size: 1.35rem; letter-spacing: -0.035em; }
    h3 { font-size: 0.95rem; font-weight: 600; text-transform: uppercase; color: var(--cyan); letter-spacing: 0.025em; margin-bottom: 12px; }
    input, button { font-family: inherit; }
    .row { display: flex; justify-content: space-between; align-items: center; gap: 12px; margin-bottom: 8px; font-size: 0.94rem; }
    .grid2 { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; }
    button.act { background: var(--card-raised); color: var(--text); border: 1px solid var(--border); padding: 10px; min-height: 44px; border-radius: 10px; font-weight: 700; cursor: pointer; }
    button.act.control-action.btn-start { background: var(--accent-gradient); color: #fff; border-color: var(--accent); }
    button.act.control-action.btn-start:disabled { background: var(--surface-muted); color: var(--muted); border-color: var(--border); opacity: 0.82; }
    input[type=number] { background: var(--surface); border: 1px solid var(--border); color: var(--text); border-radius: 10px; padding: 8px 10px; min-height: 42px; width: 100%; font-family: inherit; font-size: 0.88rem; }
    .kv { font-family: ui-monospace, SFMono-Regular, Consolas, monospace; font-size: 0.82rem; }
    .chip { font-size: 0.78rem; font-weight: 600; padding: 4px 9px; border-radius: 999px; white-space: nowrap; }
    .chip.pend { background: var(--card-raised); color: var(--muted); }
    .chip.exec { background: var(--info-bg); color: var(--info-text); }
    .chip.ok { background: var(--success-bg); color: var(--success-text); }
    .chip.fail { background: var(--danger-bg); color: var(--danger-text); }
    .btn-mini { padding: 6px 10px; min-height: 36px; font-size: 0.78rem; border-radius: 8px; font-weight: 700; cursor: pointer; background: var(--surface); color: var(--text); border: 1px solid var(--border); }
    .aviso { background: var(--warning-bg); border: 1px solid var(--warning-border); color: var(--warning-text); padding: 10px 12px; border-radius: 12px; font-size: 0.8rem; line-height: 1.5; margin-top: 10px; }
    .det { font-size: 0.84rem; color: var(--text-subtle); line-height: 1.55; font-weight: 400; margin-top: 3px; }
    .box p { font-size: 0.88rem !important; color: var(--text-subtle); font-weight: 400; line-height: 1.55; }
    #pwm-slider { background: transparent; height: 24px; }
    #pwm-slider::-webkit-slider-runnable-track { height: 8px; border: 0; border-radius: 999px; background: var(--track); }
    #pwm-slider::-moz-range-track { height: 8px; border: 0; border-radius: 999px; background: var(--track); }
    #pwm-slider::-webkit-slider-thumb { -webkit-appearance: none; appearance: none; width: 22px; height: 22px; margin-top: -7px; border: 0; border-radius: 50%; background: var(--cyan); cursor: pointer; box-shadow: 0 0 0 4px var(--cyan-glow); }
    #pwm-slider::-moz-range-thumb { width: 22px; height: 22px; border: 0; border-radius: 50%; background: var(--cyan); cursor: pointer; box-shadow: 0 0 0 4px var(--cyan-glow); }
  </style>
)rawliteral"
    JS_MODAL
    JS_UTILS
    JS_CONNECTION
    JS_THEME
    R"rawliteral(
</head>
<body>
  )rawliteral"
    TABLER_ICON_SPRITE
    R"rawliteral(
  <div class="page-header-actions" style="justify-content:space-between; margin-bottom:12px;">
    <h2>Engenharia <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-tool"></use></svg></h2>
    <div class="page-header-actions">
      <a href="/"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-arrow-left"></use></svg> Voltar ao Painel</a>
    </div>
  </div>

  <!-- BOTÃO DE RESET DE FALHA — visível apenas quando há falha ativa -->
  <button id="btn-reset-falha" style="display:none; width:100%; margin-bottom:12px; padding:12px; border-radius:10px; border:none; background:var(--amber); color:#111827; font-weight:800; font-size:0.85rem; cursor:pointer;" onclick="resetarFalhaUI()"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-alert-triangle"></use></svg> Resetar Falha e Reativar Sistema</button>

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
    <button class="btn-lock locked" id="btn-lock" onclick="toggleLock()"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-lock"></use></svg> POTÊNCIA: BLOQUEADO (DRY-RUN)</button>
    <p style="font-size:0.72rem; color:var(--muted);">Comissionamento não-destrutivo: libera a corrente física nos eletrodos.</p>
  </div>

  <div class="box">
    <h3>Controle de potência automático</h3>
    <div style="display:flex; justify-content:space-between; font-size:0.75rem; font-weight:700; margin-bottom:6px;">
      <span>Potência:</span>
      <span class="kv" style="color:var(--cyan); font-size:1rem;" id="pwm-val">0%</span>
    </div>
    <input type="range" id="pwm-slider" min="0" max="100" value="0"
      oninput="atualizarSliderPWM(this.value)"
      onchange="mudarSliderPWM(this.value)">
    <div class="grid2 control-actions" style="margin-top:8px;">
      <button class="act control-action btn-start" id="btn-iniciar" onclick="iniciarManual()"><span class="control-icon" aria-hidden="true"><svg class="icon" width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-player-play"></use></svg></span><span>Iniciar</span></button>
      <button class="act control-action btn-stop" id="btn-parar" onclick="pararManual()" disabled><span class="control-icon" aria-hidden="true"><svg class="icon" width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-player-stop"></use></svg></span><span>Parar</span></button>
    </div>
    <div style="margin-top:10px; padding-top:8px; border-top:1px solid var(--border);">
      <div class="row"><span>Alvo final de corrente:</span><strong class="kv"><span id="p-alvo">—</span> % nominal</strong></div>
      <div class="row"><span>Setpoint após rampa:</span><strong class="kv"><span id="p-rampa">—</span> % nominal</strong></div>
      <div class="row"><span>Comando PWM aplicado:</span><strong class="kv"><span id="p-atual">—</span> %</strong></div>
      <div class="row"><span>Corrente estimada (V/R):</span><strong class="kv"><span id="p-iest">—</span> A</strong></div>
      <div class="row"><span>Corrente medida:</span><strong class="kv"><span id="p-ireal">—</span> A</strong></div>
      <div class="row"><span>Setpoint PID (alvo × I nom):</span><strong class="kv"><span id="p-sp">—</span> A</strong></div>
      <div class="row"><span>Estado da malha:</span><strong id="p-malha">—</strong></div>
    </div>
    <button class="act" id="btn-malha" onclick="alternarMalha()" style="width:100%; margin-top:8px; color:var(--muted);"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-test-pipe"></use></svg> Teste malha aberta (bypass PID)</button>
    <div style="margin-top:10px; padding-top:8px; border-top:1px solid var(--border);">
      <div class="row"><span>Corrente nominal a 100% (A):</span><div style="width:110px;"><input type="number" id="pid-inom" min="0.1" max="1.5" step="0.05"></div></div>
      <div class="row"><span>Kp (%/A):</span><div style="width:110px;"><input type="number" id="pid-kp" min="0" max="200" step="0.5"></div></div>
      <div class="grid2">
        <div class="row"><span>Ki (%/A·s):</span><div style="width:80px;"><input type="number" id="pid-ki" min="0" max="100" step="0.5"></div></div>
        <div class="row"><span>Kd (%/(A/s)):</span><div style="width:80px;"><input type="number" id="pid-kd" min="0" max="100" step="0.5"></div></div>
      </div>
      <div class="grid2" style="margin-top:6px;">
        <button class="act" onclick="salvarPid(false)"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-device-floppy"></use></svg> Salvar PID</button>
        <button class="act" onclick="salvarPid(true)" style="color:var(--warning-text);"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-rotate"></use></svg> Restaurar padrões</button>
      </div>
    </div>
    <div class="aviso">Nesta versão de caracterização, a corrente é ajustada manualmente no XL4015 e o PID não atua. A agenda comanda a janela e a polaridade; INA, sobrecorrente e proteção térmica continuam ativos. A detecção automática de célula sem água fica suspensa.</div>
    <div style="margin-top:10px; padding:10px; border:1px solid var(--border); border-radius:8px;">
      <strong style="font-size:0.78rem;">Captura rápida do PID (68 s; até 8 KiB)</strong>
      <p class="det">Amostragem a 10 Hz. Ao iniciar, substitui a captura anterior e pode descartar os resumos diários mais antigos para reservar espaço.</p>
      <div class="row"><span>Status:</span><strong class="kv" id="pid-cap-status">Carregando...</strong></div>
      <div class="grid2" style="margin-top:6px;">
        <button class="act" id="pid-cap-start" onclick="iniciarCapturaPid()">Iniciar captura (68 s)</button>
        <a id="pid-cap-export" download class="act" aria-disabled="true" style="text-align:center; display:block; padding:8px; text-decoration:none; opacity:.5;">Exportar captura CSV</a>
      </div>
    </div>
  </div>

  <div class="box">
    <h3>Volume da Piscina</h3>
    <div class="row"><span>Volume (litros):</span><div style="width:130px;"><input type="text" id="eng-vol" inputmode="numeric" placeholder="Ex.: 40.000" oninput="formatarMilhar(this); atualizarBtnVolumeEng()" style="text-align:right;"></div></div>
    <button id="btn-salvar-vol-eng" onclick="salvarVolumeEng()" style="background:var(--accent-gradient); color:#fff; border:1px solid var(--accent); padding:10px; border-radius:8px; width:100%; font-weight:800; margin-top:8px;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-device-floppy"></use></svg> Salvar volume</button>
    <p style="font-size:0.75rem; color:var(--muted); margin-top:6px;">Mesmo parâmetro da aba Configuração — usado pela calculadora de eletrodos, calculadora PPM e modelo de decaimento.</p>
  </div>

  <div class="box">
    <h3>Proteções e Limites (segurança)</h3>
    <div class="row"><span>Corrente máx (A):</span><div style="width:110px;"><input type="number" id="prot-imax" min="0.3" max="5" step="0.05"></div></div>
    <div class="row"><span>Temp corte (°C):</span><div style="width:110px;"><input type="number" id="prot-tmax" min="30" max="95" step="1"></div></div>
    <div class="row"><span>Temp rearme (°C):</span><div style="width:110px;"><input type="number" id="prot-trst" min="20" max="90" step="1"></div></div>
    <div class="row"><span>Freeze INA226 (s):</span><div style="width:110px;"><input type="number" id="prot-frz" min="5" max="300" step="5"></div></div>
    <div class="row"><span>Feedback bomba (s):</span><div style="width:110px;"><input type="number" id="prot-bfb" min="3" max="120" step="1"></div></div>
    <div class="row"><span>Fluxo térmico (°C/min):</span><div style="width:110px;"><input type="number" id="prot-trate" min="0.1" max="10" step="0.1"></div></div>
    <div class="row"><span>Fluxo térmico abs (°C):</span><div style="width:110px;"><input type="number" id="prot-tabs" min="30" max="90" step="1"></div></div>
    <div class="row"><span>Fluxo margem (°C):</span><div style="width:110px;"><input type="number" id="prot-tbase" min="0.5" max="30" step="0.5"></div></div>
    <div class="row"><span>Fluxo I mín (A):</span><div style="width:110px;"><input type="number" id="prot-timin" min="0.05" max="2" step="0.05"></div></div>
    <div class="row"><span>Eletrodo J alvo (mA/cm²):</span><div style="width:110px;"><input type="number" id="prot-jalvo" min="1" max="15" step="0.5"></div></div>
    <div class="row"><span>Eletrodo J máx (mA/cm²):</span><div style="width:110px;"><input type="number" id="prot-jmax" min="2" max="25" step="0.5"></div></div>
    <div class="grid2" style="margin-top:6px;">
      <button class="act" onclick="salvarProtecoes(false)"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-device-floppy"></use></svg> Salvar</button>
      <button class="act" onclick="salvarProtecoes(true)" style="color:var(--warning-text);"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-rotate"></use></svg> Restaurar padrões</button>
    </div>
    <div class="aviso">Estes valores são limites de segurança para corrente, temperatura e sensores. Valide alterações em bancada. Gravados na NVS.</div>
  </div>

  <div class="box">
    <h3>Sensores de Temperatura (NTC)</h3>
    <div class="row"><span>NTC Beta (K):</span><div style="width:110px;"><input type="number" id="sen-beta" min="2000" max="6000" step="25"></div></div>
    <div class="grid2" style="margin-top:6px;">
      <button class="act" onclick="salvarSensores(false)"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-device-floppy"></use></svg> Salvar beta</button>
      <button class="act" onclick="salvarSensores(true)" style="color:var(--warning-text);"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-rotate"></use></svg> Padrão (3950)</button>
    </div>
    <div style="margin-top:8px; padding-top:8px; border-top:1px solid var(--border);">
      <div class="row"><span>Temp controlador (GPIO 32):</span><strong class="kv" id="sen-tctrl">—</strong></div>
      <div class="row"><span>Temp terminal (GPIO 34):</span><strong class="kv" id="sen-tterm">—</strong></div>
    </div>
    <p style="font-size:0.75rem; color:var(--muted); margin-top:6px;">Calibração em bancada: banho quente vs termômetro, ajuste o Beta até as leituras coincidirem (vale para os 2 NTCs).</p>
  </div>

  <div class="box">
    <h3>Saídas Físicas (bancada)</h3>
    <div class="grid2">
      <button class="act" id="btn-bomba" onclick="cmdBomba(true)" style="color:var(--cyan);"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-droplet"></use></svg> Bomba: LIGAR</button>
      <button class="act" onclick="cmdBomba(false)"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-droplet"></use></svg> Bomba: DESLIGAR</button>
      <button class="act" id="btn-strobe" onclick="cmdStrobe()" style="color:var(--purple-muted); grid-column:span 2;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-bulb"></use></svg> STROBE LEDs (status + falha)</button>
    </div>
    <div class="row" style="margin-top:8px;"><span>Bomba agora:</span><strong id="st-bomba">—</strong></div>
    <div class="row"><span>Relé XL4015 (GPIO 14):</span><strong id="st-xl4015">—</strong></div>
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
      <button class="act" onclick="salvarIntervalo()"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-device-floppy"></use></svg> Salvar</button>
      <button class="act" onclick="inverterAgora()"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-rotate"></use></svg> Inverter agora</button>
    </div>
    <p style="font-size:0.78rem; color:var(--muted); margin-top:8px;">A inversão ocorre ao atingir a CARGA ALVO (equilibra o desgaste dos eletrodos) ou o TEMPO MÁXIMO, o que vier primeiro — sempre com corrente ativa.</p>
  </div>

  <div class="box">
    <h3>Calculadora de Eletrodos</h3>
    <p style="color:var(--muted); font-size:0.7rem; margin-bottom:10px; line-height:1.4;">Estimativa preliminar de corrente e dosagem para análise de engenharia. Condutividade padrão: 1.500 µS/cm; fonte padrão: 12 V. Os dois valores podem ser ajustados abaixo.</p>

    <div class="row">
      <span>Bitola da barra:</span>
      <select id="el-diam" style="width:170px;">
        <option value="9.5">3/8" (9,5 mm)</option>
        <option value="12.7">1/2" (12,7 mm)</option>
        <option value="15.875" selected>5/8" (15,9 mm)</option>
        <option value="19.1">3/4" (19,1 mm)</option>
      </select>
    </div>
    <div class="row">
      <span>Comprimento imerso (mm):</span>
      <div style="width:110px;"><input type="number" id="el-comp" min="50" max="600" step="10" value="150"></div>
    </div>
    <div class="row">
      <span>Pares de eletrodos (2 barras/par):</span>
      <div style="width:110px;"><input type="number" id="el-pares" min="1" max="8" step="1" value="1"></div>
    </div>
    <div class="row">
      <span>Volume da simulação (L):</span>
      <div style="width:140px;"><input type="number" id="el-volume-sim" min="1000" max="1000000" step="1000" placeholder="volume configurado"></div>
    </div>
    <div class="row">
      <span>Área imersa efetivamente ativa (%):</span>
      <div style="width:110px;"><input type="number" id="el-area-efetiva" min="1" max="100" step="5" value="100"></div>
    </div>
    <div class="row">
      <span>Limite de corrente do cenário (A, vazio = instalado):</span>
      <div style="width:140px;"><input type="number" id="el-corrente-projeto" min="0.1" max="3" step="0.1" placeholder="corrente atual"></div>
    </div>
    <div class="row">
      <span>Espaçamento entre eletrodos (mm):</span>
      <div style="width:110px;"><input type="number" id="el-gap" min="5" max="100" step="1" value="20"></div>
    </div>
    <div class="row">
      <span>Tensão da fonte da célula (V):</span>
      <div style="width:110px;"><input type="number" id="el-fonte" min="6" max="48" step="1" value="12"></div>
    </div>
    <div class="row">
      <span>Condutividade da água (µS/cm):</span>
      <div style="width:130px;"><input type="number" id="el-kappa" min="200" max="20000" step="100" value="1500"></div>
    </div>
    <div class="row">
      <span>Tensão fixa estimada da célula (V):</span>
      <div style="width:110px;"><input type="number" id="el-e0" min="0" max="5" step="0.1" value="1.0"></div>
    </div>
    <p style="font-size:0.68rem; color:var(--muted); margin:2px 0 8px; line-height:1.35;">Premissa simplificada somada à queda resistiva da água; não é uma medição da célula. Padrão de engenharia: 1,0 V.</p>
    <div class="row">
      <span>Horas de bomba/dia:</span>
      <div style="width:110px;"><input type="number" id="el-horas" min="1" max="24" step="0.5" value="4.5"></div>
    </div>
    <div class="row">
      <span>PPM alvo:</span>
      <div style="width:110px;"><input type="number" id="el-ppm" min="0.2" max="0.4" step="0.05" value="0.3"></div>
    </div>
    <div style="display:flex; gap:12px; margin-top:6px;">
      <button class="act" onclick="calcEletrodo()" style="flex:1; margin:0;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-settings"></use></svg> Calcular</button>
      <button class="act" onclick="salvarEletrodo()" style="color:var(--cyan); flex:1; margin:0;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-device-floppy"></use></svg> Salvar eletrodo</button>
    </div>
    <div class="aviso" id="el-salvo-aviso" style="display:none; margin-top:8px;"></div>
    <div class="row"><span>Volume usado nas contas:</span><strong class="kv" id="el-vol-usado">—</strong></div>
    <div id="el-resultado" style="margin-top:8px; font-size:0.8rem; line-height:1.5; display:none;"></div>
    <p style="font-size:0.75rem; color:var(--muted); margin-top:8px;">Estimativa consultiva. A área usa a superfície geométrica imersa (lateral e pontas) com o fator efetivo escolhido; a distribuição real de corrente e os limites de densidade ainda precisam ser validados na célula. A resistência medida tem prioridade sobre a estimativa por condutividade.</p>
  </div>

  <div class="box">
    <h3>Diagnóstico do sensor</h3>
    <div class="row"><span>Tensão bruta:</span><strong class="kv"><span id="d-tensao">—</span> V</strong></div>
    <div class="row"><span>Corrente bruta:</span><strong class="kv"><span id="d-corrente">—</span> A</strong></div>
    <div class="row"><span>Leitura válida:</span><strong id="d-valida">—</strong></div>
    <div class="row"><span>Identificação do sensor:</span><strong class="kv" id="d-mfg">—</strong></div>
    <div class="row"><span>Janela de comunicação — amostras / falhas:</span><strong class="kv"><span id="d-amostras">—</span> / <span id="d-falhas">—</span></strong></div>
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
      <button class="act" onclick="salvarTempos(false)"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-device-floppy"></use></svg> Salvar tempos</button>
      <button class="act" onclick="salvarTempos(true)" style="color:var(--warning-text);"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-rotate"></use></svg> Restaurar padrões</button>
    </div>
    <div class="aviso"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-alert-triangle"></use></svg> VALOR TEMPORÁRIO DE TESTE: estes parâmetros ficam na NVS e sobrescrevem os padrões de fábrica do firmware de produção. RESTAURE OS PADRÕES antes de compilar/liberar a versão final!</div>
    <div class="aviso" id="aviso-alterado" style="display:none;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-alert-triangle"></use></svg> ATENÇÃO: os valores atuais DIFEREM dos padrões de fábrica.</div>
  </div>

  <div class="box">
    <h3>Limpeza de Eletrodos (bancada)</h3>
    <p class="det" style="margin-bottom:8px;">Corrente regulada pelo PID com polaridade 1:2:1 (25% polo atual → 50% invertida → 25% polo atual), terminando na polaridade original. Purga automática no início das janelas semanais.</p>
    <div class="row"><span>Corrente da limpeza (A):</span><div style="width:110px;"><input type="number" id="lim-inom" min="0.8" max="1.5" step="0.05"></div></div>
    <div class="row"><span>Duração da limpeza (min):</span><div style="width:110px;"><input type="number" id="lim-min" min="1" max="30" step="1"></div></div>
    <div class="row"><span>Purga semanal (min/janela):</span><div style="width:110px;"><input type="number" id="purg-min" min="0" max="15" step="1"></div></div>
    <div class="row"><span>Quando purgar:</span>
      <div style="width:150px;">
        <select id="purg-modo" style="background:var(--surface); border:1px solid var(--border); color:var(--text); border-radius:10px; padding:8px 10px; width:100%; min-height:42px; font-size:0.88rem;">
          <option value="0">Desativada</option>
          <option value="1">1ª janela do dia</option>
          <option value="2">Todas as janelas</option>
        </select>
      </div>
    </div>
    <div class="row"><span>Limpeza periódica (h ionizadas):</span><div style="width:110px;"><input type="number" id="lim-int-h" min="0" max="100" step="1"></div></div>
    <div class="grid2" style="margin-top:6px;">
      <button class="act" onclick="salvarLimpeza(false)"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-device-floppy"></use></svg> Salvar</button>
      <button class="act" onclick="salvarLimpeza(true)" style="color:var(--warning-text);"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-rotate"></use></svg> Restaurar padrões</button>
    </div>
    <div class="grid2" style="margin-top:6px;">
      <button class="act" id="btn-lim-iniciar" onclick="iniciarLimpezaUI()" style="color:var(--success-text);"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-wash"></use></svg> Iniciar limpeza agora</button>
      <button class="act" id="btn-lim-cancelar" onclick="cancelarLimpezaUI()" style="color:var(--danger-text);"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-player-stop"></use></svg> Cancelar sessão</button>
    </div>
    <div style="margin-top:8px; padding-top:8px; border-top:1px solid var(--border);">
      <div class="row"><span>Sessão:</span><strong id="lim-sessao">—</strong></div>
      <div class="row"><span>Fase (1:2:1):</span><strong class="kv" id="lim-fase">—</strong></div>
      <div class="row"><span>Polaridade original:</span><strong id="lim-pol">—</strong></div>
      <div class="row"><span>Restante:</span><strong class="kv"><span id="lim-rest">—</span> s</strong></div>
    </div>
    <div class="aviso">A limpeza usa corrente regulada pelo PID; as proteções de sobrecorrente e térmica continuam ativas.</div>
  </div>

  <div class="box">
    <h3>Modo "Acompanha a Bomba"</h3>
    <p class="det" style="margin-bottom:8px;">Modo default: o ionizador segue a energização (timer externo em paralelo com a bomba). Corrente alvo aplicada ao iniciar.</p>
    <div class="row"><span>Corrente do modo (%):</span><div style="width:110px;"><input type="number" id="modo-ac-pct" min="0" max="100" step="5"></div></div>
    <div class="grid2" style="margin-top:6px;">
      <button class="act" onclick="salvarModoEng()"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-device-floppy"></use></svg> Salvar</button>
      <button class="act" onclick="lerEstado()"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-rotate"></use></svg> Atualizar</button>
    </div>
    <div class="aviso"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-info-circle"></use></svg> A limpeza periódica (intervalo em horas ionizadas, na seção acima) vale para este modo. 0 = desativada.</div>
  </div>

  <div class="box">
    <h3>Parâmetros de Dosagem de Cobre</h3>
    <div class="row"><span>Eficiência faradaica:</span><div style="width:110px;"><input type="number" id="cu-ef" min="0.8" max="1" step="0.01"></div></div>
    <div class="row"><span>Decaimento (%/dia):</span><div style="width:110px;"><input type="number" id="cu-dec" min="0" max="50" step="0.5"></div></div>
    <div class="grid2" style="margin-top:6px;">
      <button class="act" onclick="salvarCobre(false)"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-device-floppy"></use></svg> Salvar parâmetros</button>
      <button class="act" onclick="salvarCobre(true)" style="color:var(--warning-text);"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-rotate"></use></svg> Restaurar padrões</button>
    </div>
  </div>

  <div class="box">
    <h3>Resistência da Célula por Polaridade (Engenharia)</h3>
    <p class="det" style="margin-bottom:8px;">Resistência aparente estimada por VBUS/I por polaridade. VBUS é medida antes da ponte H; o valor não representa a tensão diferencial nos eletrodos. As médias servem para acompanhar tendências.</p>
    <div class="row"><span>Alpha EMA direta:</span><div style="width:110px;"><input type="number" id="res-alpha-dir" min="0.001" max="1" step="0.001"></div></div>
    <div class="row"><span>Alpha EMA reversa:</span><div style="width:110px;"><input type="number" id="res-alpha-rev" min="0.001" max="1" step="0.001"></div></div>
    <div class="row"><span>Limiar divergência absoluta (%):</span><div style="width:110px;"><input type="number" id="res-limiar-div" min="1" max="200" step="1"></div></div>
    <div class="row"><span>Limiar delta entre polaridades (%):</span><div style="width:110px;"><input type="number" id="res-limiar-delta-pol" min="1" max="200" step="1"></div></div>
    <div class="row"><span>Tempo mínimo calibração (h):</span><div style="width:110px;"><input type="number" id="res-tempo-calib-h" min="0.1" max="24" step="0.1"></div></div>
    <div class="grid2" style="margin-top:6px;">
      <button class="act" onclick="salvarResistencia(false)"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-device-floppy"></use></svg> Salvar</button>
      <button class="act" onclick="salvarResistencia(true)" style="color:var(--warning-text);"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-rotate"></use></svg> Restaurar padrões</button>
    </div>
    <div class="grid2" style="margin-top:6px;">
      <button class="act" onclick="resetarReferenciaEng()" style="width:100%; color:var(--success-text);"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-rotate"></use></svg> Reiniciar referência dos eletrodos</button>
    </div>
    <div style="margin-top:8px; padding-top:8px; border-top:1px solid var(--border);">
      <div class="row"><span>Alpha atual (dir/rev):</span><strong class="kv" id="res-alpha-atual">—</strong></div>
      <div class="row"><span>R média direta:</span><strong class="kv" id="res-media-direta">—</strong> Ω</div>
      <div class="row"><span>R média reversa:</span><strong class="kv" id="res-media-reversa">—</strong> Ω</div>
      <div class="row"><span>Delta entre polaridades:</span><strong class="kv" id="res-delta-pol">—</strong> %</div>
      <div class="row"><span>Calibrado:</span><strong class="kv" id="res-calibrado">—</strong></div>
      <div class="row"><span>ms ionização p/ calibração:</span><strong class="kv" id="res-ms-calib">—</strong></div>
    </div>
    <div class="aviso"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-alert-triangle"></use></svg> Alterar alpha/limiares afeta a detecção de incrustação e o alarme de desgaste assimétrico. Valide em bancada antes de usar em produção.</div>
  </div>

  <div class="box">
    <h3>Recuperação da comunicação com o sensor</h3>
    <p style="font-size:0.78rem; color:var(--muted); margin-bottom:8px;">Utilize se a comunicação com o sensor falhar. O sistema tenta recuperar a conexão automaticamente.</p>
    <button class="act" id="btn-i2c" onclick="resetI2C()" style="width:100%; color:var(--warning-text); border-color:var(--warning-border);"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-rotate"></use></svg> Recuperar comunicação</button>
  </div>

  <div class="box">
    <h3>Injeção de Cenários Virtuais</h3>
    <div class="grid2">
      <button class="act" onclick="cenario('normal')" style="color:var(--success-text);">Normal</button>
      <button class="act" onclick="cenario('sobrecorrente')" style="color:var(--danger-text);">Sobrecorrente 2.85A</button>
      <button class="act" onclick="cenario('sobretemperatura')" style="color:var(--danger-text);">Sobretemp 68°C</button>
      <button class="act" onclick="cenario('calcificacao')" style="color:var(--purple-muted); grid-column:span 2;">Incrustação (42Ω)</button>
    </div>
  </div>

  <div class="box">
    <h3>Reset de Fábrica</h3>
    <p style="font-size:0.78rem; color:var(--muted); margin-bottom:8px;">Apaga TODA a NVS (Wi-Fi, senhas, agenda, volume, tempos de bancada) e reinicia — mesmo efeito do botão físico.</p>
    <button class="act" onclick="resetFabrica()" style="width:100%; color:var(--danger-text); border-color:var(--danger-border);"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-trash"></use></svg> RESET DE FÁBRICA (dupla confirmação)</button>
  </div>

  <div class="box">
    <h3>Logs de Diagnostico (SPIFFS)</h3>
    <p class="det">Resumo operacional a cada 5 min e eventos persistidos em memoria flash. O INA226 e VBUS aparecem como invalidos quando a leitura do sensor nao esta habilitada.</p>
    <div class="row"><span>Status / retencao:</span><strong class="kv" id="diag-log-status">Carregando...</strong></div>
    <div class="grid2" style="margin-top:6px;">
      <a href="/api/eng/logs/resumos.csv" download class="act" style="text-align:center; display:block; padding:8px; text-decoration:none;">Exportar resumos CSV</a>
      <a href="/api/eng/logs/eventos.csv" download class="act" style="text-align:center; display:block; padding:8px; text-decoration:none;">Exportar eventos CSV</a>
    </div>
  </div>

  <div class="box">
    <h3>Atualização de Firmware via Wi-Fi</h3>
    <p class="det">Selecione o arquivo .bin compilado para este equipamento. A atualização interrompe as saídas e reinicia o controlador ao terminar.</p>
    <input type="file" id="ota-firmware-file" accept=".bin,application/octet-stream" style="width:100%; margin:8px 0;">
    <button class="act" id="ota-firmware-send" onclick="enviarFirmwareOTA()" style="width:100%; color:var(--warning-text); border-color:var(--warning-border);">Enviar e atualizar firmware</button>
    <div class="det" id="ota-firmware-status" role="status" style="margin-top:8px;"></div>
  </div>

  <script>
    const $ = id => document.getElementById(id);
    let est = null, diag = null;
    let ultimoStatusLogsMs = 0;
    async function enviarFirmwareOTA(){
      const campo = $('ota-firmware-file');
      const arquivo = campo && campo.files && campo.files[0];
      if (!arquivo || !arquivo.name.toLowerCase().endsWith('.bin')) {
        await showAlert('Selecione um arquivo .bin de firmware.');
        return;
      }
      const confirmado = await showConfirm('A atualização vai cortar a potência e reiniciar o equipamento. Enviar ' + arquivo.name + '?');
      if (!confirmado) return;
      const botao = $('ota-firmware-send'), status = $('ota-firmware-status');
      botao.disabled = true;
      status.textContent = 'Enviando firmware. Não feche esta página nem desligue o equipamento.';
      try {
        const dados = new FormData();
        dados.append('firmware', arquivo, arquivo.name);
        const resposta = await fetch('/api/eng/firmware', {method:'POST', body:dados, credentials:'same-origin'});
        const resultado = await resposta.json();
        if (!resposta.ok || resultado.status !== 'ok') throw new Error(resultado.mensagem || 'Falha na atualização.');
        status.textContent = 'Firmware gravado. Reconectando ao equipamento...';
        setTimeout(() => window.location.reload(), 8000);
      } catch(e) {
        botao.disabled = false;
        status.textContent = 'Atualização interrompida ou recusada: ' + (e.message || e);
      }
    }
    async function lerCapturaPid(){
      try {
        const c = await jget('/api/eng/pid/captura');
        const el = $('pid-cap-status');
        if (el) el.textContent = c.ativa ? ('Capturando — ' + c.amostras + ' amostras')
          : c.disponivel ? ('Pronta — ' + c.amostras + ' amostras; Kp/Ki/Kd ' + c.kp.toFixed(1) + '/' + c.ki.toFixed(1) + '/' + c.kd.toFixed(1))
          : 'Sem captura disponível';
        const b = $('pid-cap-start'); if (b) b.disabled = c.ativa;
        const ex = $('pid-cap-export');
        if (ex) {
          if (c.disponivel && !c.ativa) { ex.href = '/api/eng/pid/captura.csv'; ex.style.opacity = '1'; ex.setAttribute('aria-disabled','false'); }
          else { ex.removeAttribute('href'); ex.style.opacity = '.5'; ex.setAttribute('aria-disabled','true'); }
        }
      } catch(e) { const el = $('pid-cap-status'); if (el) el.textContent = 'Sem comunicação'; }
    }
    async function iniciarCapturaPid(){
      try {
        const r = await fetch('/api/eng/pid/captura', {method:'POST', headers:{'Content-Type':'application/json'}, body:'{}'});
        const d = await r.json();
        if (!r.ok) { await showAlert(d.mensagem || 'Não foi possível iniciar a captura.'); return; }
        await showAlert('Captura PID iniciada. A coleta termina em 68 segundos.');
        lerCapturaPid();
      } catch(e) { await showAlert('Falha ao iniciar a captura PID.'); }
    }
    setInterval(lerCapturaPid, 2000);
    let eletrodoSalvo = null;
    let eletrodoCarregado = false;
    let eletrodoEditado = false;
    let versaoEletrodoSalvo = 0;
    let volumeSalvoEng = null;
    const camposEletrodo = [['el-diam','diam_mm'],['el-comp','comp_mm'],['el-pares','pares']];
    function atualizarAvisoEletrodo(){
      const aviso = $('el-salvo-aviso');
      if (!aviso || !eletrodoSalvo) return;
      const diferente = camposEletrodo.some(([id,k]) => {
        const valor = $(id).value.trim();
        const num = valor === '' ? null : Number(valor);
        if (id === 'el-diam' && num !== null && eletrodoSalvo[k] !== null)
          return Math.abs(num - eletrodoSalvo[k]) > 0.05;
        return num !== eletrodoSalvo[k];
      });
      aviso.style.display = diferente ? 'block' : 'none';
      if (diferente) {
        aviso.textContent = 'Seleção não salva. Atualmente gravado: ' +
          eletrodoSalvo.diam_mm.toLocaleString('pt-BR') + ' mm, ' +
          eletrodoSalvo.comp_mm.toLocaleString('pt-BR') + ' mm, ' +
          eletrodoSalvo.pares + ' par(es). Use “Salvar eletrodo” para gravar a seleção.';
      }
    }
    function registrarEletrodoSalvo(config, aplicarSelecao){
      eletrodoSalvo = {};
      camposEletrodo.forEach(([id,k]) => {
        if (config[k] == null) return;
        eletrodoSalvo[k] = Number(config[k]);
        if (aplicarSelecao) {
            if (id === 'el-diam') {
              const sel = $(id);
              let melhor = null, melhorDiff = Infinity;
              for (let i = 0; i < sel.options.length; i++) {
                const d = Math.abs(Number(sel.options[i].value) - config[k]);
                if (d < melhorDiff) { melhorDiff = d; melhor = sel.options[i].value; }
              }
              if (melhorDiff <= 0.05) sel.value = melhor;
            } else {
              $(id).value = config[k];
            }
          }
      });
      eletrodoCarregado = true;
      if (aplicarSelecao) eletrodoEditado = false;
      atualizarAvisoEletrodo();
    }
    camposEletrodo.forEach(([id]) => {
      const campo = $(id);
      ['input','change'].forEach(evento => campo.addEventListener(evento, () => {
        eletrodoEditado = true;
        atualizarAvisoEletrodo();
      }));
    });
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
    async function resetI2C(){ await jpost('/api/i2c/reset', {}); await showAlert('Comunicação com o sensor recuperada.'); }
    async function cenario(n){ await jpost('/api/teste/cenario', {cenario:n}); await showAlert('Cenário injetado: ' + n); }

    // ===== Calculadora de Eletrodos =====
    let elRec = null;
    async function salvarVolumeEng(){
      const v = lerMilharEng('eng-vol');
      if (v < 5000 || v > 400000) { await showAlert('Volume deve estar entre 5.000 e 400.000 L.'); return; }
      await jpost('/api/volume', { volume_litros: v });
      volumeSalvoEng = v;
      await showAlert('Volume salvo: ' + v.toLocaleString('pt-BR') + ' L.');
      lerEstado();
      atualizarBtnVolumeEng();
    }
    function atualizarBtnVolumeEng(){
      const btn = $('btn-salvar-vol-eng');
      const inp = $('eng-vol');
      if (!btn || !inp) return;
      const v = lerMilharEng('eng-vol');
      const igual = volumeSalvoEng != null && v === volumeSalvoEng;
      btn.disabled = igual;
      if (igual) {
        btn.innerHTML = '<svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-device-floppy"></use></svg> Volume salvo';
        btn.style.opacity = '0.6';
      } else {
        btn.innerHTML = '<svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-device-floppy"></use></svg> Salvar volume';
        btn.style.opacity = '1';
      }
    }
    function lerMilharEng(id){
      const el = document.getElementById(id);
      if (!el) return 0;
      const digitos = (el.value || '').replace(/\D/g, '');
      return digitos ? parseInt(digitos, 10) : 0;
    }
    async function salvarProtecoes(padrao){
      const corpo = padrao ? {padrao_fabrica: true} : {
        corrente_max_a: parseFloat($('prot-imax').value)||0,
        temp_max_c: parseFloat($('prot-tmax').value)||0,
        temp_autoreset_c: parseFloat($('prot-trst').value)||0,
        sensor_freeze_s: parseInt($('prot-frz').value)||0,
        bomba_feedback_s: parseInt($('prot-bfb').value)||0,
        term_rate_c_min: parseFloat($('prot-trate').value)||0,
        term_abs_c: parseFloat($('prot-tabs').value)||0,
        term_margem_c: parseFloat($('prot-tbase').value)||0,
        term_imin_a: parseFloat($('prot-timin').value)||0,
        eletrodo_j_alvo: parseFloat($('prot-jalvo').value)||0,
        eletrodo_j_max: parseFloat($('prot-jmax').value)||0
      };
      await jpost('/api/eng/protecoes', corpo);
      await showAlert(padrao ? 'Proteções restauradas aos padrões.' : 'Proteções e limites salvos (NVS).');
      lerEstado();
    }
    async function salvarSensores(padrao){
      const corpo = padrao ? {padrao_fabrica: true} : { ntc_beta_k: parseFloat($('sen-beta').value)||0 };
      await jpost('/api/eng/sensores', corpo);
      await showAlert(padrao ? 'Beta restaurado ao padrão (3950 K).' : 'NTC Beta salvo (NVS).');
      lerEstado();
    }
    async function salvarEletrodo(){
      const b = { diam_mm: parseFloat($('el-diam').value), comp_mm: parseFloat($('el-comp').value), pares: parseInt($('el-pares').value) };
      const r = await jpost('/api/eng/eletrodo', b);
      if (r && r.status === 'ok') {
        versaoEletrodoSalvo++;
        registrarEletrodoSalvo(r, true);
      }
      await showAlert(r && r.status === 'ok' ? 'Eletrodo salvo (NVS).' : 'Erro ao salvar');
      lerEstado();
    }
    async function calcEletrodo(){
      const el = $('el-resultado');
      el.style.display = 'block';
      const num = (id, fb) => { const v = parseFloat($(id).value); return isNaN(v) ? fb : v; };
      let q = 'diam_mm=' + num('el-diam', 12.7) +
              '&comp_mm=' + num('el-comp', 150) +
              '&pares=' + (parseInt($('el-pares').value) || 1) +
              '&area_efetiva_pct=' + num('el-area-efetiva', 100) +
              '&h_bomba=' + num('el-horas', 4.5) +
              '&ppm_alvo=' + num('el-ppm', 0.3);
      const volumeSim = num('el-volume-sim', 0);
      const volumeCalc = volumeSim > 0 ? volumeSim : (est && est.volume_litros > 0 ? est.volume_litros : 0);
      if (volumeCalc > 0) q += '&volume_l=' + volumeCalc;
      q += '&gap_mm=' + num('el-gap', 20) +
           '&fonte_v=' + num('el-fonte', 12) +
           '&kappa_ms=' + (num('el-kappa', 1500) / 1000) +
           '&e0_celula_v=' + num('el-e0', 1.0);
      const correnteProjeto = num('el-corrente-projeto', 0);
      if (correnteProjeto > 0) q += '&corrente_projeto_a=' + correnteProjeto;
      let r = null;
      try {
        const resp = await fetch('/api/eng/eletrodo/calc?' + q, {cache:'no-store'});
        r = await resp.json();
        if (resp.status !== 200 && !('ok' in r)) { el.innerHTML = '<div class="aviso">⚠️ Servidor respondeu HTTP ' + resp.status + ' — build do firmware desatualizado?</div>'; return; }
      } catch(e) {
        el.innerHTML = '<div class="aviso">⚠️ Falha na requisição: ' + e.message + '</div>'; return;
      }
      if (!r || !r.ok){
        const eco = r && r.eco ? ' — recebido: ' + JSON.stringify(r.eco) : '';
        el.innerHTML = '<div class="aviso">⚠️ ' + ((r && r.motivo) || 'Parâmetros inválidos') + eco + '</div>';
        return;
      }
      elRec = r;
      const vu = $('el-vol-usado'); if (vu) vu.textContent = Math.round(r.volume_litros).toLocaleString('pt-BR') + ' L';
      const jOk1 = r.j_demanda_ma_cm2 <= r.j_limite_ma_cm2 ? '✅' : '⚠️';
      const jOk2 = r.j_recomendado_ma_cm2 <= r.j_limite_ma_cm2 ? '✅' : '⚠️ J alta!';

      const fonteInicialAviso = !r.fonte_inicial_ok ? '<div class="aviso">⚠️ Fonte não cobre a corrente inicial com eletrodo novo (duty > 90%): reduza bitola/pares ou aumente a fonte.</div>' : '';
      const horasAlerta = r.inicial_horas_alerta ? '<div class="aviso">⚠️ Fase inicial estimada em mais de 84 h (> 2 semanas @ 6 h/dia): considere aumentar corrente ou pares/bitola.</div>' : '';
      const fonteAviso = !r.fonte_ok ? '<div class="aviso">⚠️ Fonte de ' + r.fonte_v.toFixed(0) + ' V não cobre essa corrente no pior caso (eletrodo envelhecido, duty > 90%): reduza corrente ou aumente pares/bitola.</div>' : '';
      const demandaAviso = !r.demanda_ok ? '<div class="aviso">⚠️ Nas ' + r.h_bomba.toFixed(1) + ' h/dia a capacidade não cobre a demanda de manutenção. Seriam necessárias ' + r.horas_necessarias.toFixed(1) + ' h/dia de bomba na corrente da fase inicial — ou aumente pares/bitola.</div>' : '';
      const jAltaAviso = r.j_recomendado_ma_cm2 > r.j_limite_ma_cm2 ? '<div class="aviso">⚠️ Densidade de corrente inicial acima do limite configurado: aumente a área efetiva (pares/bitola) ou reduza a corrente.</div>' : '';
      const deficitAviso = r.demanda_deficit_g_dia > 0.01 ? '<div class="aviso">⚠️ Déficit de manutenção com fonte limitada: faltam ' + r.demanda_deficit_g_dia.toFixed(1) + ' g/dia (corrente viável: ' + r.corrente_manutencao_max_a.toFixed(2) + ' A).</div>' : '';
      el.innerHTML =
        '<div class="row"><span>Área geométrica × fator efetivo:</span><strong>' + r.area_barra_cm2.toFixed(1) + ' × ' + r.area_efetiva_pct.toFixed(0) + '% cm²/barra</strong></div>' +
        (r.limite_corrente_simulado ? '<div class="aviso">SIMULAÇÃO de corrente de projeto: ' + r.corrente_maxima_a.toFixed(2) + ' A máx. Isso não altera o limite atual do firmware.</div>' : '') +
        `<div class="row"><span>Eletrodo (${r.pares} par(es), ${r.area_anodo_cm2.toFixed(0)} cm² anódicos):</span><strong>${r.massa_util_g.toFixed(0)} g úteis</strong></div>` +
        '<div style="display:grid; grid-template-columns:1fr 1fr; gap:8px;">' +
        '<div style="background:var(--surface-deep); border:1px solid var(--border); border-radius:8px; padding:10px;">' +
        '<div style="font-size:0.62rem; color:var(--cyan); text-transform:uppercase; font-weight:700;">▶ Fase Inicial — eletrodo novo</div>' +
        '<div style="font-size:1.1rem; font-weight:900; font-family:monospace; color:var(--cyan); margin-top:4px;">PWM equivalente: ' + r.pwm_inicial_pct.toFixed(0) + '%</div>' +
        '<div style="font-size:0.7rem; color:var(--text-subtle); margin-top:2px;">PWM equivalente = corrente calculada ÷ corrente nominal do PID; não é o duty da fonte.</div>' +
        '<div style="font-size:0.7rem; color:var(--text-subtle); margin-top:2px;">Duty elétrico estimado da fonte: ' + r.duty_inicial_pct.toFixed(0) + '% (limite de cálculo 90%; parcela fixa da célula ' + r.e0_celula_v.toFixed(1) + ' V) ' + (r.fonte_inicial_ok ? '✅' : '⚠️') + '</div>' +
        '<div style="font-size:0.7rem; color:var(--text-subtle); margin-top:2px;">' + r.corrente_recomendada_a.toFixed(2) + ' A → J=' + r.j_recomendado_ma_cm2.toFixed(1) + ' mA/cm² ' + jOk2 + '</div>' +
        '<div style="font-size:0.7rem; color:var(--text-subtle); margin-top:2px;">Horas para atingir ' + r.ppm_alvo.toFixed(2) + ' ppm: <strong>' + r.horas_fase_inicial.toFixed(1) + ' h</strong> acumuladas</div>' +
        '<div style="font-size:0.7rem; color:var(--text-subtle); margin-top:2px;">PPM inicial estimado: ' + r.ppm_atual.toFixed(3) + ' ppm</div>' +
        '<div style="display:flex; gap:8px; margin-top:8px;"><button class="act" onclick="aplicarEletrodo(\'inicial\')" style="flex:1; margin:0;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-bolt"></use></svg> Aplicar FASE INICIAL</button></div>' +
        '</div>' +
        horasAlerta +
        '<div style="background:var(--surface-deep); border:1px solid var(--border); border-radius:8px; padding:10px;">' +
        '<div style="font-size:0.62rem; color:var(--success-text); text-transform:uppercase; font-weight:700;">▶ Manutenção — resistência envelhecida estimada</div>' +
        '<div style="font-size:1.1rem; font-weight:900; font-family:monospace; color:var(--success-text); margin-top:4px;">' + (r.demanda_ok ? 'PWM equivalente: ' + r.pwm_demanda_pct.toFixed(0) + '%' : 'PWM aplicável: não viável') + '</div>' +
        (!r.demanda_ok ? '<div style="font-size:0.7rem; color:var(--text-subtle); margin-top:2px;">O PWM fica indisponível porque o cenário não atende à demanda dentro dos limites calculados de corrente, tensão, densidade J ou faixa controlável.</div>' : '') +
        '<div style="font-size:0.7rem; color:var(--text-subtle); margin-top:2px;">Duty elétrico (R envelhecido): ' + r.duty_manutencao_pct.toFixed(0) + '% ' + (r.manutencao_fonte_ok ? '✅' : '⚠️') + '</div>' +
        '<div style="font-size:0.7rem; color:var(--text-subtle); margin-top:2px;">' + r.corrente_demanda_a.toFixed(2) + ' A → J=' + r.j_demanda_ma_cm2.toFixed(1) + ' mA/cm² ' + jOk1 + '</div>' +
        '<div style="font-size:0.7rem; color:var(--text-subtle); margin-top:2px;">Horas de bomba/dia: <strong>' + r.h_bomba.toFixed(1) + ' h</strong></div>' +
        '<div style="font-size:0.7rem; color:var(--text-subtle); margin-top:2px;">Dosagem / demanda: <strong>' + r.capacidade_g_dia.toFixed(1) + ' / ' + r.demanda_g_dia.toFixed(1) + ' g/dia ' + (r.demanda_ok ? '✅' : '⚠️') + '</strong></div>' +
        '<div style="font-size:0.7rem; color:var(--text-subtle); margin-top:2px;">Vida útil: <strong>' + r.vida_meses.toFixed(1) + ' meses</strong> (decay ' + r.decay_pct.toFixed(1) + '%/dia)</div>' +
        '<div style="display:flex; gap:8px; margin-top:8px;"><button class="act" onclick="aplicarEletrodo(\'demanda\')" style="flex:1; margin:0;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-check"></use></svg> Aplicar MANUTENÇÃO</button></div>' +
        '</div>' +
        '</div>' +
        '<div style="background:var(--surface-deep); border:1px solid var(--border); border-radius:8px; padding:10px; margin-top:8px;">' +
        '<div style="font-size:0.62rem; color:var(--cyan); text-transform:uppercase; font-weight:700; margin-bottom:6px;">⚡ Estimativa elétrica (fonte ' + r.fonte_v.toFixed(0) + ' V; duty máximo do conversor considerado: 90%)</div>' +
        '<div style="font-size:0.7rem; color:var(--text-subtle); margin-top:2px;">Fonte R: <strong>' + (r.fonte_resistencia === 'medido_pior_caso' ? 'medido (pior caso)' : 'teórico (fallback)') + '</strong></div>' +
        '<div style="font-size:0.7rem; color:var(--text-subtle); margin-top:2px;">Eletrodo novo / atual: <strong>' + r.tensao_nova_v.toFixed(1) + ' V</strong> → duty <strong>' + r.duty_novo_pct.toFixed(0) + '%</strong> ' + (r.fonte_nova_ok ? '✅' : '⚠️') + '</div>' +
        '<div style="font-size:0.7rem; color:var(--text-subtle); margin-top:2px;">Envelhecido (R ×1,5): <strong>' + r.tensao_prevista_v.toFixed(1) + ' V</strong> → duty <strong>' + r.duty_previsto_pct.toFixed(0) + '%</strong> ' + (r.fonte_ok ? '✅' : '⚠️') + ' <span style="font-size:0.65rem; color:var(--text-subtle);">reserva manutenção</span></div>' +
        '<div style="font-size:0.7rem; color:var(--text-subtle); margin-top:2px;">R base: <strong>' + r.resistencia_base_ohm.toFixed(1) + ' Ω</strong> → R envelhecido: <strong>' + r.resistencia_estimada_ohm.toFixed(1) + ' Ω</strong></div>' +
        '<div style="font-size:0.7rem; color:var(--text-subtle); margin-top:2px;">Polaridades: dir <strong>' + r.resistencia_direta_ohm.toFixed(1) + ' Ω</strong> / rev <strong>' + r.resistencia_reversa_ohm.toFixed(1) + ' Ω</strong> | limitante: <strong>' + r.polaridade_limitante + '</strong></div>' +
        '</div>' +
        fonteInicialAviso + horasAlerta + fonteAviso + demandaAviso + jAltaAviso + deficitAviso +
        '<div class="aviso">O tempo da fase inicial é estimado em horas acumuladas com corrente aplicada; não é o tempo diário da bomba. As horas de bomba/dia servem somente ao cálculo de manutenção. Confirme o PPM com o kit de teste.</div>';
      el.style.display = 'grid';
    }
    async function aplicarEletrodo(tipo){
      if (!elRec) return;
      const inom = (diag && diag.pid && diag.pid.inom) ? diag.pid.inom : ((diag && diag.inom_a) ? diag.inom_a : 1.2);
      const alvo = (tipo === 'inicial') ? elRec.corrente_recomendada_a : elRec.corrente_demanda_a;
      const rotulo = (tipo === 'inicial') ? 'FASE INICIAL' : 'MANUTENÇÃO';
      if (alvo > inom + 0.001) { await showAlert('Este cenário excede a corrente nominal instalada (' + inom.toFixed(2) + ' A). A simulação não pode ser aplicada ao equipamento atual.'); return; }
      const pct = Math.max(0, Math.min(100, Math.round(alvo / inom * 100)));
      await jpost('/api/eng/modo', { acompanha_corrente_pct: pct });
      await showAlert(`Modo Acompanha ajustado p/ ${rotulo}: ${pct}% (${alvo.toFixed(2)} A de ${inom.toFixed(2)} A nominal).`);
      lerEstado();
    }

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
    // em operação; parado, o valor fica apenas "armado" — liga pelo botão Iniciar
    function mudarSliderPWM(v){
      atualizarSliderPWM(v);
      if (est && est.manual_ativo) enviarPWM(v);
    }
    async function iniciarManual(){
      const v = parseInt($('pwm-slider').value)||0;
      if (v === 0) { await showAlert('Ajuste o nível de potência antes de iniciar (0% = parado).'); return; }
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
        alpha_direta: parseFloat($('res-alpha-dir').value)||0,
        alpha_reversa: parseFloat($('res-alpha-rev').value)||0,
        limiar_div_pct: parseFloat($('res-limiar-div').value)||0,
        limiar_delta_pol_pct: parseFloat($('res-limiar-delta-pol').value)||0,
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

    // ---- Parâmetros do modelo de Dosagem de Cobre ----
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
    function fmtUptime(s){
      s = Math.round(s||0);
      const h = Math.floor(s/3600), m = Math.floor((s%3600)/60);
      return h + 'h ' + m + 'min ' + (s%60) + 's';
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
      if (Date.now() - ultimoStatusLogsMs >= 30000) {
        ultimoStatusLogsMs = Date.now();
        try {
          const l = await jget('/api/eng/logs/status');
          const el = $('diag-log-status');
          if (el) el.textContent = l.montado
            ? (l.resumos + ' resumos de 5 min / ' + l.eventos + ' eventos (limite 128); ' + Math.round(l.bytes_livres / 1024) + ' KiB livres; perdidos/erros ' + (l.descartes_fila + l.erros_escrita))
            : 'SPIFFS indisponivel';
        } catch(e) {
          const el = $('diag-log-status'); if (el) el.textContent = 'Sem comunicacao';
        }
      }
      try { est = await jget('/api/estado'); } catch(e){}
      try { diag = await jget('/api/eng/diagnostico'); } catch(e){}

      if (est) {
        const iniciar = $('btn-iniciar');
        const parar = $('btn-parar');
        if (typeof est.manual_ativo === 'boolean') {
          if (iniciar) iniciar.disabled = est.manual_ativo;
          if (parar) parar.disabled = !est.manual_ativo;
        }
        const b = $('btn-lock');
        if (est.potencia_habilitada) { b.className='btn-lock unlocked'; setTablerLabel(b, 'bolt', 'POTÊNCIA: LIBERADO'); }
        else { b.className='btn-lock locked'; setTablerLabel(b, 'lock', 'POTÊNCIA: BLOQUEADO (DRY-RUN)'); }
        $('st-bomba').textContent = est.bomba_ligada ? 'LIGADA' : 'DESLIGADA';
        $('st-xl4015').textContent = est.xl4015_rele_ligado ? 'LIGADO' : 'DESLIGADO';
        const btnResetFalha = $('btn-reset-falha');
        const temFalha = (est.estado === 'FAULT') || !!(est.falha_codigo);
        if (btnResetFalha) btnResetFalha.style.display = temFalha ? 'block' : 'none';
        const ev = $('eng-vol');
        if (ev && !ev.matches(':focus') && est.volume_litros) ev.value = est.volume_litros.toLocaleString('pt-BR');
      }
      try {
        const versaoLida = versaoEletrodoSalvo;
        const ec = await jget('/api/eng/eletrodo');
        if (versaoLida === versaoEletrodoSalvo) {
          const aplicarSelecao = !eletrodoCarregado &&
            !eletrodoEditado &&
            camposEletrodo.every(([id]) => !$(id).matches(':focus'));
          registrarEletrodoSalvo(ec, aplicarSelecao);
        }
      } catch(e){}
      if (diag) {
        const si = diag.sistema || {};
        $('d-tensao').textContent = (diag.tensao_v||0).toFixed(3);
        $('d-corrente').textContent = (diag.corrente_a||0).toFixed(4);
        $('d-valida').textContent = diag.leitura_valida ? 'SIM' : 'NÃO';
        $('d-valida').style.color = diag.leitura_valida ? 'var(--success-text)' : 'var(--danger-text)';
        setTablerLabel($('d-mfg'), diag.mfg_ok ? 'check' : 'x', diag.mfg_ok ? 'Reconhecido' : 'Não reconhecido', 18);
        $('d-mfg').style.color = diag.mfg_ok ? 'var(--success-text)' : 'var(--danger-text)';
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
        $('st-strobe').style.color = si.strobe_ativo ? 'var(--purple-muted)' : 'var(--text)';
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
        $('p-rampa').textContent = (p.pwm_rampa_pct != null) ? p.pwm_rampa_pct : '—';
        $('p-atual').textContent = (p.pwm_atual_pct != null) ? p.pwm_atual_pct : '—';
        $('p-iest').textContent = (p.corrente_estimada_a != null) ? p.corrente_estimada_a.toFixed(3) : '—';
        $('p-ireal').textContent = (p.corrente_real_a != null) ? p.corrente_real_a.toFixed(3) : '—';
        $('p-sp').textContent = (p.setpoint_a != null) ? p.setpoint_a.toFixed(2) : '—';
        const pm = $('p-malha');
        if (p.malha_aberta_teste) { pm.textContent = 'MALHA ABERTA (TESTE A/B)'; pm.style.color = 'var(--warning-text)'; }
        else { pm.textContent = 'ATIVA (produção)'; pm.style.color = 'var(--success-text)'; }
        const bm = $('btn-malha');
        if (p.malha_aberta_teste) { setTablerLabel(bm, 'player-play', 'Reativar malha fechada (PID)'); bm.style.color = 'var(--success-text)'; }
        else { setTablerLabel(bm, 'test-pipe', 'Teste malha aberta (bypass PID)'); bm.style.color = 'var(--muted)'; }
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
        if (l.sessao_ativa) { ls.textContent = 'EM ANDAMENTO'; ls.style.color = 'var(--success-text)'; }
        else if (l.modo_unico) { ls.textContent = 'solicitada (aguardando regime)'; ls.style.color = 'var(--warning-text)'; }
        else { ls.textContent = 'inativa'; ls.style.color = 'var(--text)'; }
        const fases = {1:'1/3 — polo atual', 2:'2/3 — invertida', 3:'3/3 — polo atual'};
        $('lim-fase').textContent = l.sessao_ativa ? (fases[l.fase] || ('fase ' + l.fase)) : '—';
        const lp = $('lim-pol');
        if (l.polaridade_ok) { lp.textContent = 'SIM'; lp.style.color = 'var(--success-text)'; }
        else { lp.textContent = 'NÃO (restaurando)'; lp.style.color = 'var(--warning-text)'; }
        $('lim-rest').textContent = l.sessao_ativa ? (l.restante_s != null ? l.restante_s : '—') : '—';
      } catch(e){}
      try {
        const pr = await jget('/api/eng/protecoes');
        [['prot-imax','corrente_max_a'],
         ['prot-tmax','temp_max_c'],['prot-trst','temp_autoreset_c'],['prot-frz','sensor_freeze_s'],
         ['prot-bfb','bomba_feedback_s'],['prot-trate','term_rate_c_min'],['prot-tabs','term_abs_c'],
         ['prot-tbase','term_margem_c'],['prot-timin','term_imin_a'],['prot-jalvo','eletrodo_j_alvo'],
         ['prot-jmax','eletrodo_j_max']]
          .forEach(([id,k]) => { const c=$(id); if (c && !c.matches(':focus') && pr[k]!=null) c.value = pr[k]; });
      } catch(e){}
      try {
        const se = await jget('/api/eng/sensores');
        const sb = $('sen-beta');
        if (sb && !sb.matches(':focus') && se.ntc_beta_k != null) sb.value = se.ntc_beta_k;
        const tc = $('sen-tctrl'); if (tc) tc.textContent = (se.temp_controlador_c != null) ? se.temp_controlador_c.toFixed(1) + ' °C' : '—';
        const tt = $('sen-tterm'); if (tt) tt.textContent = (se.temp_terminal_c != null) ? se.temp_terminal_c.toFixed(1) + ' °C' : '—';
      } catch(e){}
      try {
        const m = await jget('/api/eng/modo');
        const mp = $('modo-ac-pct');
        if (mp && !mp.matches(':focus') && m.acompanha_corrente_pct != null) mp.value = m.acompanha_corrente_pct;
      } catch(e){}
      try {
        const c = await jget('/api/eng/cobre');
        [['cu-ef','eficiencia'],['cu-dec','decaimento_pct']]
          .forEach(([id,k]) => { const el=$(id); if (el && !el.matches(':focus') && c[k]!=null) el.value = c[k]; });
      } catch(e){}
      try {
        const r = await jget('/api/eng/resistencia');
        [['res-alpha-dir','alpha_direta'],['res-alpha-rev','alpha_reversa'],['res-limiar-div','limiar_div_pct'],['res-limiar-delta-pol','limiar_delta_pol_pct'],['res-tempo-calib-h','tempo_calib_h']]
          .forEach(([id,k]) => { const el=$(id); if (el && !el.matches(':focus') && r[k]!=null) el.value = r[k]; });
        $('res-alpha-atual').textContent = ((r && r.alpha_direta != null) ? r.alpha_direta.toFixed(3) : '—') + ' / ' + ((r && r.alpha_reversa != null) ? r.alpha_reversa.toFixed(3) : '—');
        $('res-media-direta').textContent = (est && est.resistencia_media_direta_ohm != null) ? est.resistencia_media_direta_ohm.toFixed(1) + ' Ω' : '—';
        $('res-media-reversa').textContent = (est && est.resistencia_media_reversa_ohm != null) ? est.resistencia_media_reversa_ohm.toFixed(1) + ' Ω' : '—';
        $('res-delta-pol').textContent = (est && est.delta_polaridade_pct != null) ? est.delta_polaridade_pct.toFixed(1) + ' %' : '—';
        $('res-calibrado').textContent = (est && est.resistencia_calibrado !== undefined) ? (est.resistencia_calibrado ? 'SIM' : 'NÃO') : '—';
        $('res-ms-calib').textContent = (est && est.ms_ionizacao_calibracao != null) ? est.ms_ionizacao_calibracao.toLocaleString('pt-BR') + ' ms' : '—';
      } catch(e){}
    }

    lerEstado();
    setInterval(lerEstado, 2000);
  </script>
  <div class="theme-footer">
    <button type="button" class="theme-toggle" onclick="alternarTema()" aria-label="Mudar tema"></button>
  </div>
)rawliteral";
#endif
