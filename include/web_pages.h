#pragma once

#include <Arduino.h>

#if FIRMWARE_ENGENHARIA
static const char PAGE_INDEX_ENG_LINK[] PROGMEM = R"rawliteral(
<div style="text-align:center; margin-top:14px; padding:10px 0 2px; border-top:1px solid #1f2a3f;">
  <a href="/engenharia" style="font-size:0.72rem; color:#f59e0b; font-weight:800;">🛠️ Página de Engenharia / Teste (bancada) →</a>
</div>
)rawliteral";
#endif

static const char PAGE_INDEX[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
  <title>Ionizador Smart V1</title>
  <style>
    :root {
      --bg: #090d16;
      --card: #121927;
      --border: #1f2a3f;
      --text: #e2e8f0;
      --muted: #94a3b8;
      --cyan: #06b6d4;
      --cyan-glow: #06b6d433;
      --green: #10b981;
      --amber: #f59e0b;
      --red: #ef4444;
      --purple: #a855f7;
    }
    * { box-sizing: border-box; margin: 0; padding: 0; -webkit-tap-highlight-color: transparent; }
    body { background: var(--bg); color: var(--text); font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; padding: 12px; }
    
    /* TOPBAR & STATUS DE CONEXÃO */
    .top { display: flex; justify-content: space-between; align-items: center; padding-bottom: 12px; border-bottom: 1px solid var(--border); margin-bottom: 12px; }
    .title { font-size: 1.1rem; font-weight: 800; }
    .title span { color: var(--cyan); }
    .badge-col { display: flex; flex-direction: column; align-items: flex-end; gap: 4px; }
    .badge { font-size: 0.65rem; font-weight: 700; text-transform: uppercase; padding: 3px 8px; border-radius: 999px; background: #083344; color: #67e8f9; border: 1px solid #155e75; white-space: nowrap; }
    
    /* CORES DINÂMICAS DO INDICADOR DE CONEXÃO */
    .conn-ok { background: #064e3b !important; color: #a7f3d0 !important; border: 1px solid #059669 !important; }
    .conn-warn { background: #451a03 !important; color: #fde68a !important; border: 1px solid #d97706 !important; }
    .conn-err { background: #450a0a !important; color: #fca5a5 !important; border: 1px solid #dc2626 !important; }

    /* TOPBAR: SUBTÍTULO (DIA/HORA + MODO) */
    .top-sub { display: flex; align-items: center; gap: 6px; font-size: 0.68rem; color: var(--muted); font-weight: 600; }
    .top-sub #top-modo-nome { color: var(--cyan); }
    .top-dot { color: #334155; }

    /* ÍCONE DE SINAL WI-FI (ESTILO CELULAR, 4 BARRAS) */
    .wifi-signal { display: flex; align-items: flex-end; gap: 2px; height: 18px; padding: 2px 4px; opacity: 0.4; transition: opacity 0.2s; }
    .wifi-signal .bar { width: 4px; border-radius: 1px; background: #334155; }
    .wifi-signal .bar.b1 { height: 5px; }
    .wifi-signal .bar.b2 { height: 8px; }
    .wifi-signal .bar.b3 { height: 12px; }
    .wifi-signal .bar.b4 { height: 16px; }
    .wifi-signal .bar.on { background: var(--green); box-shadow: 0 0 4px rgba(16,185,129,0.6); }
    .wifi-signal.stale .bar.on { background: var(--red); box-shadow: none; }

    /* SELETOR DE MODO DE OPERAÇÃO (LINHA DESTACADA) */
    .modo-bar { display: grid; grid-template-columns: repeat(3, 1fr); gap: 6px; margin-bottom: 12px; }
    .modo-btn { display: flex; flex-direction: column; align-items: center; justify-content: center; gap: 3px;
      padding: 9px 4px; border-radius: 12px; background: var(--card); border: 1px solid var(--border);
      color: var(--muted); cursor: pointer; transition: 0.15s; }
    .modo-btn .modo-ico { font-size: 1.15rem; line-height: 1; }
    .modo-btn .modo-txt { font-size: 0.62rem; font-weight: 700; text-align: center; }
    .modo-btn.active { background: linear-gradient(135deg, #0e7490, #06b6d4); color: #020617; border-color: var(--cyan); box-shadow: 0 0 14px var(--cyan-glow); }
    .modo-btn:active { transform: scale(0.97); }

    /* DICA ACIMA DO SELETOR DE MODO */
    .modo-hint { font-size: 0.66rem; color: var(--muted); text-transform: uppercase; font-weight: 700; letter-spacing: 0.04em; margin-bottom: 6px; }

    /* FAIXA DE STATUS DE OPERAÇÃO (visível em todos os modos) */
    .status-op-box {
      background: var(--card);
      border: 1px solid var(--border);
      border-radius: 10px;
      padding: 8px 12px;
      margin-bottom: 10px;
      transition: all 0.3s ease;
    }
    .status-op-box.ionizando {
      border-color: var(--green);
      box-shadow: 0 0 12px rgba(16,185,129,0.25);
    }
    .status-op-box.ionizando .status-op-icon {
      animation: statusPulse 1.5s ease-in-out infinite;
    }
    @keyframes statusPulse {
      0%, 100% { opacity: 0.8; transform: scale(1); }
      50% { opacity: 1; transform: scale(1.1); }
    }
    .status-op-content {
      display: flex;
      align-items: center;
      gap: 8px;
      flex-wrap: wrap;
    }
    .status-op-icon {
      font-size: 1.1rem;
      line-height: 1;
    }
    .status-op-text {
      flex: 1;
      min-width: 120px;
      font-size: 0.75rem;
      font-weight: 700;
      color: var(--text);
    }
    .status-op-detail {
      font-size: 0.65rem;
      color: var(--muted);
      font-family: monospace;
      white-space: nowrap;
    }
    .status-op-box.ionizando .status-op-text { color: var(--green); }
    .status-op-box.ionizando .status-op-detail { color: var(--green); }

    /* SELETOR DE HORA/MINUTO DAS JANELAS (substitui o input nativo type=time) */
    .win-time-lbl { font-size: 0.6rem; color: var(--muted); display: block; margin-bottom: 3px; }
    .win-time-sel { display: flex; align-items: center; gap: 4px; }
    .win-time-sel select { flex: 1; text-align: center; padding: 7px 4px; font-size: 0.82rem; font-weight: 700; }
    .win-colon { color: var(--cyan); font-weight: 800; }
    
    /* NAVEGAÇÃO DE ABAS */
    .nav-tabs { display: flex; gap: 4px; overflow-x: auto; margin-bottom: 12px; padding-bottom: 4px; border-bottom: 1px solid var(--border); }
    .nav-tab { padding: 8px 12px; font-size: 0.75rem; font-weight: 700; border-radius: 8px; background: var(--card); color: var(--muted); border: 1px solid var(--border); white-space: nowrap; cursor: pointer; }
    .nav-tab.active { background: var(--cyan); color: #020617; border-color: var(--cyan); box-shadow: 0 0 10px var(--cyan-glow); }
    
    .tab-content { display: none; }
    .tab-content.active { display: block; }
    
    /* BANNERS */
    .banner { padding: 10px; border-radius: 10px; font-size: 0.75rem; margin-bottom: 10px; display: none; line-height: 1.35; }
    .banner.alert { background: #451a03; border: 1px solid #b45309; color: #fde68a; }
    .banner.warn { background: #4c0519; border: 1px solid #be123c; color: #fecdd3; }
    .banner.info { background: #172554; border: 1px solid #1e40af; color: #bfdbfe; }
    .banner.choque { background: #3b0764; border: 1px solid #9333ea; color: #f3e8ff; display: none; }
    
    /* CARDS SUPERIORES */
    .grid { display: grid; grid-template-columns: repeat(3, 1fr); gap: 8px; margin-bottom: 10px; }
    .card { background: var(--card); border: 1px solid var(--border); border-radius: 12px; padding: 10px; }
    .card-label { font-size: 0.65rem; text-transform: uppercase; color: var(--muted); font-weight: 700; }
    .card-val { font-size: 1.1rem; font-weight: 800; font-family: monospace; margin-top: 2px; }
    .card-val span { font-size: 0.7rem; color: var(--cyan); margin-left: 2px; }
    
    /* SEÇÕES E ELEMENTOS */
    .section-box { background: var(--card); border: 1px solid var(--border); border-radius: 12px; padding: 12px; margin-bottom: 10px; font-size: 0.75rem; }
    .section-title { font-weight: 800; font-size: 0.75rem; text-transform: uppercase; color: var(--cyan); margin-bottom: 8px; display: flex; justify-content: space-between; align-items: center; }
    
    .row { display: flex; justify-content: space-between; align-items: center; margin-bottom: 8px; }
    .row:last-child { margin-bottom: 0; }
    
    button { font-family: inherit; border: none; cursor: pointer; border-radius: 8px; font-weight: 700; transition: 0.15s; }
    .btn-act { padding: 11px; font-size: 0.85rem; border-radius: 10px; width: 100%; }
    .btn-start { background: var(--green); color: #020617; }
    .btn-start.manual-on { background: linear-gradient(135deg, #06b6d4, #0ea5e9); color: #020617; box-shadow: 0 0 14px rgba(6,182,212,0.6); }
    .btn-stop { background: #1e293b; color: var(--text); border: 1px solid var(--border); }
    .btn-reset { background: var(--amber); color: #020617; }
    .btn-choque-start { background: linear-gradient(135deg, #a855f7, #7c3aed); color: #fff; box-shadow: 0 0 12px rgba(168,85,247,0.35); }
    .btn-choque-stop { background: #881337; border: 1px solid #f43f5e; color: #ffe4e6; }
    .btn-export { background: #1e1b4b; color: #c7d2fe; border: 1px solid #4338ca; padding: 8px 12px; font-size: 0.75rem; border-radius: 8px; display: inline-flex; align-items: center; gap: 6px; }
    
    /* SLIDERS E PROGRESSO */
    .slider-container { margin: 12px 0; }
    .slider-header { display: flex; justify-content: space-between; font-size: 0.75rem; font-weight: 700; margin-bottom: 6px; }
    input[type=range] { -webkit-appearance: none; width: 100%; height: 8px; border-radius: 5px; background: #1e293b; outline: none; }
    input[type=range]::-webkit-slider-thumb { -webkit-appearance: none; appearance: none; width: 22px; height: 22px; border-radius: 50%; background: var(--cyan); cursor: pointer; box-shadow: 0 0 10px var(--cyan-glow); }
    
    .ramp-bar-box { background: #0a0f1b; border: 1px solid var(--border); border-radius: 8px; padding: 8px; margin-top: 8px; }
    .ramp-progress { height: 8px; background: #1e293b; border-radius: 999px; overflow: hidden; margin-top: 4px; }
    .ramp-fill { height: 100%; background: linear-gradient(90deg, var(--cyan), var(--green)); width: 0%; transition: width 0.1s; }
    
    /* SWITCH */
    .switch { position: relative; width: 38px; height: 22px; display: inline-block; flex-shrink: 0; }
    .switch input { opacity: 0; width: 0; height: 0; }
    .slider { position: absolute; cursor: pointer; top: 0; left: 0; right: 0; bottom: 0; background: #334155; transition: .2s; border-radius: 22px; }
    .slider:before { position: absolute; content: ""; height: 16px; width: 16px; left: 3px; bottom: 3px; background: white; transition: .2s; border-radius: 50%; }
    input:checked + .slider { background: var(--cyan); }
    input:checked + .slider:before { transform: translateX(16px); }
    
    /* PILHAS DE FASE PPM */
    .ppm-tabs { display: grid; grid-template-columns: 1fr 1fr; gap: 6px; margin-bottom: 10px; }
    .ppm-tab { padding: 8px; text-align: center; border-radius: 8px; background: #0a0f1b; border: 1px solid var(--border); color: var(--muted); cursor: pointer; font-weight: 700; font-size: 0.72rem; }
    .ppm-tab.active { background: #0e2b3d; border-color: var(--cyan); color: var(--cyan); }
    
    /* CAMPOS NUMÉRICOS E DE HORAS */
    input[type="number"], input[type="text"], input[type="time"], select { 
      background: #0a0f1b; border: 1px solid var(--border); color: var(--text); border-radius: 6px; padding: 6px 8px; font-size: 0.75rem; width: 100%; font-family: monospace; 
    }
    
    /* JANELAS SEMANAIS */
    .day-tabs { display: flex; gap: 4px; overflow-x: auto; margin-bottom: 10px; padding-bottom: 4px; }
    .day-tab { padding: 6px 10px; font-size: 0.7rem; font-weight: 800; border-radius: 6px; background: #0a0f1b; color: var(--muted); border: 1px solid var(--border); white-space: nowrap; }
    .day-tab.active { background: var(--cyan); color: #020617; border-color: var(--cyan); }
    .win-item { background: #0a0f1b; border: 1px solid var(--border); border-radius: 8px; padding: 10px; margin-bottom: 8px; transition: border-color 0.2s; }
    .win-item.active-window { border-color: #0e7490; background: #0a1424; }
    .win-header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 8px; }
    .win-fields { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; align-items: center; margin-bottom: 8px; }
    .win-slider-box { background: #121927; border: 1px solid var(--border); border-radius: 6px; padding: 8px; }
    .win-slider-header { display: flex; justify-content: space-between; align-items: center; font-size: 0.7rem; font-weight: 700; margin-bottom: 4px; }
    
    /* AUDITORIA */
    .audit-table-box { overflow-x: auto; margin-top: 8px; }
    table { width: 100%; border-collapse: collapse; font-size: 0.65rem; font-family: monospace; }
    th { text-align: left; color: var(--muted); border-bottom: 1px solid var(--border); padding: 6px 4px; }
    td { padding: 6px 4px; border-bottom: 1px solid #1a2538; white-space: nowrap; }
    
    /* BOTÃO PERMANENTE DE TESTE */
    .btn-perm-lock { padding: 12px; border-radius: 10px; font-weight: 800; font-size: 0.85rem; width: 100%; margin-bottom: 10px; }
    .lock-active { background: #451a03; color: #fde68a; border: 2px solid #f59e0b; }
    .lock-unlocked { background: #064e3b; color: #a7f3d0; border: 2px solid #10b981; }

    /* ENHANCED MANUAL BUTTON - PRESS STATE ANIMATIONS */
    .btn-start.manual-on {
        background: linear-gradient(135deg, #06b6d4, #0ea5e9);
        color: #020617;
        box-shadow: 0 0 14px rgba(6,182,212,0.6);
        transition: all 0.3s cubic-bezier(0.4, 0, 0.2, 1);
        opacity: 1;
        transform: translateY(0);
        position: relative;
        overflow: hidden;
    }

    .btn-start.manual-on::before {
        content: '';
        position: absolute;
        top: 50%;
        left: 50%;
        width: 0;
        height: 0;
        border-radius: 50%;
        background: rgba(255, 255, 255, 0.5);
        transform: translate(-50%, -50%);
        transition: width 0.6s, height 0.6s;
    }

    .btn-start.manual-on:active::before {
        width: 300px;
        height: 300px;
        opacity: 0;
    }

    .btn-start.manual-on:active {
        transform: translateY(2px) scale(0.98);
        box-shadow: 0 0 8px rgba(6,182,212,0.4);
    }

    .btn-start.manual-on:hover {
        opacity: 0.9;
        transform: translateY(-2px);
        box-shadow: 0 0 20px rgba(6,182,212,0.8);
        background: linear-gradient(135deg, #0ea5e9, #06b6d4);
    }

    @keyframes buttonPressFadeIn {
        0% { opacity: 0.7; transform: scale(0.95) translateY(5px); box-shadow: 0 0 8px rgba(6,182,212,0.3); }
        50% { opacity: 1; transform: scale(1.02) translateY(-2px); box-shadow: 0 0 20px rgba(6,182,212,0.7); }
        100% { opacity: 1; transform: scale(1) translateY(0); box-shadow: 0 0 14px rgba(6,182,212,0.6); }
    }

    .btn-start.manual-on.press-effect {
        animation: buttonPressFadeIn 0.4s ease-out;
    }

    .btn-start.manual-on { -webkit-tap-highlight-color: transparent; }

    .btn-start.manual-on.touch-ripple { position: relative; overflow: hidden; }

    .touch-ripple::after {
        content: '';
        position: absolute;
        width: 5px;
        height: 5px;
        background: rgba(255, 255, 255, 0.6);
        border-radius: 50%;
        transform: scale(0);
        animation: rippleEffect 0.6s ease-out;
        pointer-events: none;
    }

    @keyframes rippleEffect {
        to { transform: scale(400); opacity: 0; }
    }

    /* TOASTS FLUTUANTES NÃO-BLOQUEANTES */
    #toast-box {
      position: fixed;
      top: 14px;
      left: 50%;
      transform: translateX(-50%);
      width: calc(100% - 24px);
      max-width: 420px;
      z-index: 99999;
      display: flex;
      flex-direction: column;
      gap: 6px;
      pointer-events: none;
    }
    .toast {
      padding: 10px 14px;
      border-radius: 8px;
      font-size: 0.75rem;
      font-weight: 700;
      display: flex;
      align-items: center;
      gap: 8px;
      box-shadow: 0 4px 16px rgba(0,0,0,0.6);
      opacity: 0;
      transform: translateY(-8px);
      transition: opacity 0.2s ease, transform 0.2s ease;
      pointer-events: auto;
    }
    .toast.show { opacity: 1; transform: translateY(0); }
    .toast-ok { background: #064e3b; border: 1px solid var(--green); color: #a7f3d0; }
    .toast-err { background: #450a0a; border: 1px solid var(--red); color: #fca5a5; }
    .toast-warn { background: #451a03; border: 1px solid var(--amber); color: #fde68a; }
    .toast-info { background: #083344; border: 1px solid var(--cyan); color: #cffafe; }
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
      background: var(--card); border: 1px solid var(--border); border-radius: 16px;
      width: 100%; max-width: 380px; max-height: 85vh; overflow: hidden;
      box-shadow: 0 20px 40px rgba(0,0,0,0.45);
      transform: translateY(20px) scale(0.96); opacity: 0;
      transition: transform 0.24s ease, opacity 0.22s ease;
    }
    #modal-backdrop.open #modal-box { transform: translateY(0) scale(1); opacity: 1; }
    #modal-header {
      padding: 14px 16px 10px; border-bottom: 1px solid var(--border);
      display: flex; align-items: center; gap: 10px;
    }
    #modal-title { margin: 0; font-size: 0.85rem; font-weight: 800; color: var(--text); flex: 1; }
    #modal-close {
      background: transparent; border: none; color: var(--muted); font-size: 1.15rem;
      cursor: pointer; padding: 4px; border-radius: 8px; line-height: 1;
    }
    #modal-close:hover { background: #1e293b; color: var(--text); }
    #modal-body { padding: 16px; font-size: 0.82rem; color: var(--text); line-height: 1.45; word-break: break-word; }
    #modal-input {
      width: 100%; margin-top: 10px; padding: 10px; border: 1px solid var(--border);
      border-radius: 10px; background: #0a0f1b; color: var(--text); font-size: 0.85rem; box-sizing: border-box; display: none;
    }
    #modal-input:focus { outline: 2px solid var(--cyan); }
    #modal-footer {
      display: flex; gap: 8px; padding: 10px 16px 16px; border-top: 1px solid var(--border);
    }
    #modal-btn-cancel, #modal-btn-ok {
      flex: 1; border: none; border-radius: 10px; padding: 11px; font-size: 0.82rem;
      font-weight: 800; cursor: pointer; transition: 0.15s; min-height: 44px;
    }
    #modal-btn-cancel { background: #1e293b; color: var(--text); border: 1px solid var(--border); }
    #modal-btn-cancel:active { background: #334155; }
    #modal-btn-ok { background: var(--cyan); color: #020617; box-shadow: 0 0 12px var(--cyan-glow); }
    #modal-btn-ok:active { background: #0891b2; }
  </style>
</head>
<body>
  <!-- CONTAINER DE TOASTS VISUAIS -->
  <div id="toast-box"></div>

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

  <!-- CABEÇALHO: TÍTULO + DIA/HORA + MODO · ESTADO DO SISTEMA · SINAL WI-FI -->
  <div class="top">
    <div>
      <div class="title">Ionizador <span>Smart V1</span></div>
      <div class="top-sub">
        <span id="top-dia-hora">--/-- --:--</span>
        <span class="top-dot">•</span>
        <span id="top-modo-nome">Acompanha a Bomba</span>
      </div>
    </div>
    <div class="badge-col">
      <span class="badge" id="st-badge">INICIANDO</span>
      <div class="wifi-signal" id="wifi-signal" title="Wi-Fi">
        <span class="bar b1"></span><span class="bar b2"></span><span class="bar b3"></span><span class="bar b4"></span>
      </div>
    </div>
  </div>

  <!-- SELETOR DE MODO DE OPERAÇÃO (MANUAL · AGENDADO · ACOMPANHA A BOMBA) -->
  <div class="modo-hint">Selecione o modo de funcionamento</div>
  <div class="modo-bar" id="modo-bar">
    <button class="modo-btn" id="modo-btn-acompanha" onclick="selecionarModo('ACOMPANHA_BOMBA')">
      <span class="modo-ico">🌀</span><span class="modo-txt">Acompanha a Bomba</span>
    </button>
    <button class="modo-btn" id="modo-btn-agendado" onclick="selecionarModo('AGENDADO')">
      <span class="modo-ico">📅</span><span class="modo-txt">Agendado</span>
    </button>
    <button class="modo-btn" id="modo-btn-manual" onclick="selecionarModo('MANUAL')">
      <span class="modo-ico">✋</span><span class="modo-txt">Manual</span>
    </button>
  </div>

  <!-- BOTÃO DE RESET DE FALHA — visível apenas quando há falha ativa -->
  <button id="btn-reset-falha" class="btn-act btn-reset" style="display:none; width:100%; margin-top:8px;" onclick="resetarFalhaUI()">⚠️ Resetar Falha e Reativar Sistema</button>

  <!-- FAIXA DE STATUS DE OPERAÇÃO (visível em todos os modos) -->
  <div class="status-op-box" id="status-op-box" style="display:none;">
    <div class="status-op-content">
      <span class="status-op-icon" id="status-op-icon">🌀</span>
      <span class="status-op-text" id="status-op-text">Aguardando...</span>
      <span class="status-op-detail" id="status-op-detail"></span>
    </div>
  </div>

  <!-- ALERTA DE DIVERGÊNCIA DE RESISTIVIDADE (>50%) -->
  <div class="banner warn" id="banner-resistividade">
    <strong>⚠️ ALERTA DE RESISTIVIDADE DIVERGENTE (>50%)</strong><br>
    Variação brusca na célula de ionização (<span id="warn-dev-pct">0</span>%). Inspecione incrustação nos eletrodos ou salinidade da piscina.
  </div>

  <!-- BANNERS DE STATUS -->
  <div class="banner alert" id="banner-falha">
    <strong id="banner-falha-cod">FALHA ATIVA</strong>: <span id="banner-falha-msg">Sistema bloqueado por segurança.</span>
  </div>
  <div class="banner choque" id="banner-choque">
    <strong>🧹 LIMPEZA DE ELETRODOS EM ANDAMENTO</strong> — Tempo restante: <span id="banner-choque-timer" style="font-family:monospace; font-weight:900;">--:--:--</span>.
  </div>

  <!-- CARDS RÁPIDOS SUPERIORES -->
  <div class="grid">
    <div class="card">
      <div class="card-label">Tensão (INA226)</div>
      <div class="card-val"><span id="val-tensao">--.-</span><span>V</span></div>
    </div>
    <div class="card">
      <div class="card-label">Corrente (INA226)</div>
      <div class="card-val"><span id="val-corrente">-.--</span><span>A</span></div>
    </div>
    <div class="card">
      <div class="card-label">Resistência R</div>
      <div class="card-val"><span id="val-res-top">--.-</span><span>Ω</span></div>
    </div>
  </div>

  <!-- ABAS MODULARES -->
  <div class="nav-tabs">
    <button class="nav-tab active" onclick="trocarAba('manual')">⚡ Manual</button>
    <button class="nav-tab" onclick="trocarAba('semanal')">📅 Semanal</button>
    <button class="nav-tab" onclick="trocarAba('configuracao')">⚙️ Configuração</button>
    <button class="nav-tab" onclick="trocarAba('auditoria')">📋 Auditoria</button>
  </div>

  <!-- 1. ABA MANUAL -->
  <div class="tab-content active" id="tab-manual">
    <!-- CONTROLE MANUAL CONVENCIONAL -->
    <div class="section-box">
      <div class="section-title">Controle Manual de Ionização</div>
      
      <!-- Aviso quando modo não é MANUAL -->
      <div id="manual-modo-aviso" style="display:none; padding:10px; background:#1e293b; border:1px solid var(--border); border-radius:8px; margin-bottom:10px; color:var(--amber); font-size:0.7rem; line-height:1.5;">
        <strong>⚠️ Modo incompatível:</strong> O controle manual só funciona no modo <strong>✋ Manual</strong>.<br>
        Modo atual: <span id="manual-modo-atual" style="color:var(--cyan);"></span>.<br>
        <button onclick="selecionarModo('MANUAL')" style="margin-top:8px; padding:6px 12px; background:var(--cyan); color:#020617; border:none; border-radius:6px; font-weight:700; font-size:0.7rem;">✋ Alternar para Modo Manual</button>
      </div>
      
      <div class="slider-container">
        <div class="slider-header">
          <span>Potência Manual (PWM)</span>
          <span style="color:var(--cyan); font-size:1rem; font-family:monospace;" id="pwm-slider-val">100%</span>
        </div>
        <input type="range" id="pwm-slider" min="0" max="100" value="100" 
          oninput="atualizarSliderPWM(this.value)" 
          onchange="mudarSliderPWM(this.value)">
      </div>

      <div class="ramp-bar-box">
        <div class="row">
          <span style="font-size:0.65rem; color:var(--muted);">Status da Rampa Suave (1% a cada 100ms):</span>
          <span style="font-size:0.7rem; font-family:monospace; color:var(--cyan);" id="ramp-txt">Estável</span>
        </div>
        <div class="ramp-progress">
          <div class="ramp-fill" id="ramp-fill"></div>
        </div>
      </div>

      <div style="display:grid; grid-template-columns:1fr 1fr; gap:8px; margin-top:12px;">
        <button id="btn-manual-ligar" class="btn-act btn-start" onclick="iniciarManual()">▶ Ligar Manual</button>
        <button id="btn-manual-parar" class="btn-act btn-stop" onclick="pararManual()">⏹ Parar</button>
      </div>

      
      <div style="margin-top:10px; padding-top:8px; border-top:1px solid #1a2436;" id="btn-reset-box">
        <button class="btn-act btn-reset" onclick="resetarFalha()">⚠️ Resetar Falha e Reativar Sistema</button>
      </div>
    </div>

    <!-- LIMPEZA DE ELETRODOS INTERTRAVADA (1-30 MIN, CORRENTE REGULADA 1:2:1) -->
    <div class="section-box" style="border: 1px solid #7e22ce; background: #130924;">
      <div class="section-title" style="color: #c084fc;">
        <span>🧹 Limpeza de Eletrodos</span>
        <span class="badge" id="choque-badge" style="background:#581c87; color:#f3e8ff; border:1px solid #9333ea;">DESATIVADO</span>
      </div>

      <div class="row" style="margin-bottom:10px;">
        <span style="color:#e9d5ff; font-weight:700;">Duração da Limpeza:</span>
        <div style="width: 140px;">
          <select id="sel-limpeza-min" style="background:#1c0d38; border:1px solid #9333ea; color:#f3e8ff; font-weight:700;">
            <option value="1">1 minuto</option>
            <option value="5">5 minutos</option>
            <option value="10" selected>10 minutos (Padrão)</option>
            <option value="15">15 minutos</option>
            <option value="20">20 minutos</option>
            <option value="30">30 minutos (Máx)</option>
          </select>
        </div>
      </div>

      <!-- TIMER REGRESSIVO VISÍVEL QUANDO ATIVO -->
      <div id="choque-timer-box" style="display:none; background:#2e1065; border:1px solid #a855f7; border-radius:8px; padding:10px; margin-bottom:10px; text-align:center;">
        <span style="font-size:0.65rem; color:#d8b4fe; text-transform:uppercase; font-weight:700; letter-spacing:0.05em;">Tempo Restante de Limpeza</span>
        <div id="choque-countdown" style="font-size:1.8rem; font-weight:900; font-family:monospace; color:#f3e8ff; margin:2px 0;">00:00:00</div>
        <span style="font-size:0.65rem; color:#e9d5ff;">Desligamento automático ao zerar</span>
      </div>

      <button class="btn-act btn-choque-start" id="btn-choque-toggle" onclick="toggleModoChoque()">
        🧹 Iniciar Limpeza
      </button>
    </div>

  </div>

  <!-- 2. ABA PROGRAMAÇÃO SEMANAL -->
  <div class="tab-content" id="tab-semanal">
    <!-- JANELAS PROGRAMADAS COM HORÁRIOS NÃO CONFLITANTES -->
    <div class="section-box">
      <div class="section-title">
        <span>Janelas Diárias de Programação (NTP)</span>
        <button onclick="copiarDiaTodaSemana(this)" style="background:#1e293b; color:var(--cyan); border:1px solid var(--border); padding:4px 8px; font-size:0.65rem; border-radius:6px;">Copiar para toda semana</button>
      </div>
      
      <div class="day-tabs">
        <button class="day-tab" onclick="trocarDiaSemana(0)">DOM</button>
        <button class="day-tab active" onclick="trocarDiaSemana(1)">SEG</button>
        <button class="day-tab" onclick="trocarDiaSemana(2)">TER</button>
        <button class="day-tab" onclick="trocarDiaSemana(3)">QUA</button>
        <button class="day-tab" onclick="trocarDiaSemana(4)">QUI</button>
        <button class="day-tab" onclick="trocarDiaSemana(5)">SEX</button>
        <button class="day-tab" onclick="trocarDiaSemana(6)">SAB</button>
      </div>

      <div id="janelas-container">
        <!-- Janelas Diárias pré-configuradas geradas via JS -->
      </div>

      <!-- Banner de Erro/Conflito (Reaproveitando .banner.warn) -->
      <div id="sem-alerta-conflito" class="banner warn" style="margin-top:10px;"></div>

      <!-- Botão de Salvar com indicação dinâmica de status e bloqueio anti-conflito -->
      <button id="btn-salvar-semanal" class="btn-act btn-stop" style="margin-top:10px; color:#a7f3d0; border:1px solid #059669;" onclick="salvarProgramacaoSemanal()" disabled>
        ✅ Programação Salva
      </button>
    </div>
  </div>

  <!-- 3. ABA CONFIGURAÇÃO & CALCULADORA PPM DE COBRE -->
  <div class="tab-content" id="tab-configuracao">
    <!-- REDE WI-FI DO CLIENTE (STA) -->
    <div class="section-box" style="border:1px solid #0e7490;">
      <div class="section-title">Rede Wi‑Fi do Cliente (STA)</div>
      <div class="row"><span>Status:</span><strong id="wifi-status" style="font-size:0.72rem;">—</strong></div>
      <div style="display:grid; grid-template-columns:1fr 1fr; gap:8px; margin:8px 0;">
        <button onclick="buscarRedesWifi()" style="background:#1e293b; color:var(--cyan); border:1px solid var(--border); padding:8px; border-radius:8px; font-weight:700;">🔍 Buscar redes</button>
        <button onclick="esquecerWifi()" style="background:#1e293b; color:var(--amber); border:1px solid var(--border); padding:8px; border-radius:8px; font-weight:700;">🗑️ Esquecer</button>
      </div>
      <div id="wifi-lista" style="margin-bottom:8px;"></div>
      <input type="text" id="wifi-ssid" placeholder="Nome da rede (SSID)" style="margin-bottom:6px;">
      <input type="text" id="wifi-senha" placeholder="Senha do Wi‑Fi" style="margin-bottom:8px;">
      <button onclick="conectarWifi()" style="background:#0e7490; color:#e0f2fe; border:1px solid #0e7490; padding:10px; border-radius:8px; width:100%; font-weight:800;">🔌 Conectar à rede</button>
      <p style="font-size:0.68rem; color:var(--muted); margin-top:8px; line-height:1.4;">Ao conectar na sua rede, o <strong>ponto de acesso do ionizador é desligado</strong> automaticamente (e religado se a rede cair).</p>
    </div>

    <!-- SENHA DO PONTO DE ACESSO (AP) -->
    <div class="section-box" style="border:1px solid #b45309;">
      <div class="section-title" style="color:#fbbf24;">Ponto de Acesso (AP) — Senha</div>
      <p style="font-size:0.7rem; color:#fcd34d; line-height:1.45; margin-bottom:8px;">
        ⚠️ <strong>Anote a senha do AP!</strong> Não há recuperação pela interface: se você esquecê‑la, será necessário um <strong>reset externo</strong> (apagar a NVS / regravar o firmware).
        O AP só fica ativo quando o ionizador <strong>não</strong> está conectado à sua rede. Padrão de fábrica: <code>12345678</code> — recomendamos trocar.
      </p>
      <input type="text" id="ap-senha" placeholder="Nova senha do AP (mín. 8, ou vazio = aberto)" style="margin-bottom:8px;">
      <button onclick="salvarSenhaAP()" style="background:#451a03; color:#fde68a; border:1px solid #b45309; padding:10px; border-radius:8px; width:100%; font-weight:800;">🔐 Salvar senha do AP</button>
    </div>

    <!-- PERIFÉRICOS COMUNS (Manual e Semanal) -->
    <div class="section-box" style="border:1px solid #0e7490;">
      <div class="section-title">Periféricos do Sistema (Manual e Semanal)</div>
      <p style="color:var(--muted); font-size:0.7rem; margin-bottom:10px;">
        Configuração única aplicada tanto ao controle Manual quanto à Programação Semanal.
      </p>
      <div class="row">
        <span>Monitorar Sensor Temperatura (GPIO 32):</span>
        <label class="switch">
          <input type="checkbox" id="chk-temp" checked onchange="salvarPerifericos()">
          <span class="slider"></span>
        </label>
      </div>
      <div class="row">
        <span>Acionar Bomba Auxiliar (GPIO 26):</span>
        <label class="switch">
          <input type="checkbox" id="chk-bomba" onchange="salvarPerifericos()">
          <span class="slider"></span>
        </label>
      </div>
    </div>

    <!-- VOLUME DA PISCINA -->
    <div class="section-box" style="border:1px solid #0e7490;">
      <div class="section-title">💧 Volume da Piscina</div>
      <p style="color:var(--muted); font-size:0.7rem; margin-bottom:10px; line-height:1.4;">
        Informe o volume total da piscina em litros (usado na dosagem de cobre e no cálculo de horas).
      </p>
      <div class="row">
        <span>Volume (litros):</span>
        <div style="width:150px;">
          <input type="text" id="inp-piscina-vol" inputmode="numeric" placeholder="Ex.: 40.000" oninput="formatarMilhar(this)" style="text-align:right;">
        </div>
      </div>
      <button onclick="salvarVolumePiscina()" style="background:#0e7490; color:#e0f2fe; border:1px solid #0e7490; padding:10px; border-radius:8px; width:100%; font-weight:800; margin-top:8px;">
        💾 Salvar Volume
      </button>
      <p id="vol-aviso" style="font-size:0.68rem; color:#fbbf24; margin-top:6px; display:none;">⚠️ Defina o volume da piscina para habilitar a dosagem.</p>
    </div>

    <!-- MEDIÇÕES DE COBRE (SIMPLES PARA USUÁRIO COMUM) -->
    <div class="section-box" style="border:1px solid #0e7490; background:#0b1926;">
      <div class="section-title" style="color:#67e8f9;">
        <span>💧 Medições de Cobre</span>
        <span class="badge" id="cu-status-badge">MONITORAMENTO</span>
      </div>
      <p style="color:var(--muted); font-size:0.7rem; margin-bottom:10px; line-height:1.4;">
        Registre medições do kit de teste (fita/fotômetro) para acompanhar o residual de cobre. O sistema estima o PPM atual baseado na carga aplicada e decaimento natural.
      </p>

      <!-- Status atual: PPM estimado + última medição -->
      <div style="display:grid; grid-template-columns:1fr 1fr; gap:8px; margin-bottom:10px;">
        <div style="background:#0a0f1b; border:1px solid var(--border); border-radius:8px; padding:10px;">
          <div style="font-size:0.62rem; color:#7dd3fc; text-transform:uppercase; font-weight:700;">PPM Estimado Atual</div>
          <div id="cu-ppm-estimado" style="font-size:1.4rem; font-weight:900; font-family:monospace; color:#38bdf8;">--.- ppm</div>
          <div id="cu-status-texto" style="font-size:0.62rem; color:var(--muted); margin-top:2px;">—</div>
        </div>
        <div style="background:#0a0f1b; border:1px solid var(--border); border-radius:8px; padding:10px;">
          <div style="font-size:0.62rem; color:#7dd3fc; text-transform:uppercase; font-weight:700;">Última Medição</div>
          <div id="cu-ultima-medicao" style="font-size:1.4rem; font-weight:900; font-family:monospace; color:#38bdf8;">— ppm</div>
          <div id="cu-dias-medicao" style="font-size:0.65rem; color:var(--muted); margin-top:2px;">Nenhuma medição registrada</div>
        </div>
      </div>

      <!-- Guia de medição (estático) -->
      <p style="color:#94a3b8; font-size:0.65rem; margin-bottom:10px; line-height:1.4;">
        <strong style="color:#bae6fd;">Guia de medição:</strong> fase inicial — teste a cada 2 a 3 dias até o residual ficar em 0,30–0,40 ppm; manutenção — a cada 7 a 15 dias (0,20–0,40 ppm).
      </p>

      <!-- Horas estimadas para atingir o alvo (modelo Faraday, 100% de corrente) -->
      <div style="background:#082f49; border:1px solid #0284c7; border-radius:8px; padding:10px; margin-bottom:10px;">
        <div style="display:flex; justify-content:space-between; align-items:center;">
          <span style="font-size:0.68rem; color:#bae6fd;">Horas p/ atingir o alvo (0,30 ppm)</span>
          <span id="cu-horas-alvo" style="font-size:1.3rem; font-weight:900; font-family:monospace; color:#38bdf8;">-- h</span>
        </div>
        <div style="font-size:0.6rem; color:#7dd3fc; margin-top:3px; line-height:1.35;">Estimativa pelo modelo de Faraday, assumindo 100% de corrente nominal. Faixa segura: 0,20–0,40 ppm.</div>
      </div>

      <!-- Input nova medição -->
      <div style="display:grid; grid-template-columns:1fr auto; gap:8px; margin-bottom:10px;">
        <input type="number" id="inp-cu-medicao" step="0.01" min="0" max="5" placeholder="PPM medido no kit de teste" style="text-align:center; font-size:1rem;">
        <button class="btn-act" onclick="registrarMedicaoCobre()" style="background:#10b981; color:#020617; font-weight:800; padding:10px 16px;">
          📥 Registrar
        </button>
      </div>

      <!-- Ações: histórico + exportar -->
      <div style="display:grid; grid-template-columns:1fr 1fr; gap:8px; margin-bottom:8px;">
        <button class="btn-act" onclick="toggleHistoricoCobre()" id="btn-cu-historico" style="background:#1e293b; color:var(--cyan); border:1px solid var(--border);">
          📋 Ver Histórico
        </button>
        <a href="/api/cobre/exportar.csv" download="historico_cobre.csv" class="btn-act" style="background:#1e1b4b; color:#c7d2fe; border:1px solid #4338ca; text-align:center; text-decoration:none; display:flex; align-items:center; justify-content:center; gap:6px;">
          ⬇️ Exportar CSV
        </a>
      </div>

      <!-- Histórico expansível -->
      <div id="cu-historico-box" style="display:none; margin-top:10px; padding-top:10px; border-top:1px solid #1a2436;">
        <div style="font-size:0.65rem; color:#94a3b8; line-height:1.5; max-height:200px; overflow-y:auto;" id="cu-historico-lista"></div>
      </div>
    </div>

    <!-- RESISTÊNCIA DA CÉLULA (visão simplificada para o usuário final) -->
    <div class="section-box">
      <div class="section-title">Célula de Ionização &amp; Qualidade da Água</div>
      <p style="color:var(--muted); font-size:0.7rem; margin-bottom:10px;">
        Acompanha a saúde dos eletrodos de cobre. Se o sistema detectar variação brusca, avise o suporte ou use o botão abaixo após limpar os eletrodos.
      </p>

      <div style="display:grid; grid-template-columns:1fr 1fr; gap:8px; margin-bottom:10px;">
        <div style="background:#0a0f1b; border:1px solid var(--border); border-radius:8px; padding:10px;">
          <div style="font-size:0.65rem; color:var(--muted);">Alpha — Direta</div>
          <div style="font-size:1.2rem; font-weight:900; font-family:monospace; color:var(--cyan);"><span id="alpha-direta">—</span></div>
        </div>
        <div style="background:#0a0f1b; border:1px solid var(--border); border-radius:8px; padding:10px;">
          <div style="font-size:0.65rem; color:var(--muted);">Alpha — Reversa</div>
          <div style="font-size:1.2rem; font-weight:900; font-family:monospace; color:var(--green);"><span id="alpha-reversa">—</span></div>
        </div>
      </div>

      <div class="row">
        <span>Status da Célula:</span>
        <span class="badge" id="diag-r-status">NORMAL</span>
      </div>
      <div class="row" style="margin-top:6px;">
        <span>Referência dos eletrodos:</span>
        <span id="diag-r-calib" style="font-family:monospace; font-size:0.7rem;">Aguardando calibração…</span>
      </div>

      <button id="btn-reset-eletrodos" style="background:#1e293b; color:var(--cyan); border:1px solid var(--border); width:100%; padding:10px; font-size:0.8rem; border-radius:8px; margin-top:10px;">
        🔁 Reiniciar referência dos eletrodos
      </button>
      <p class="det" style="margin-top:6px;">Use apenas após limpar ou trocar os eletrodos. Isso reinicia a linha de referência do sistema.</p>
    </div>

    <!-- HORÍMETRO -->
    <div class="section-box">
      <div class="section-title">Horímetro de Operação</div>
      <div class="row">
        <span>Horas Totais Ativas:</span>
        <strong id="diag-horas-ativas" style="font-family:monospace; color:var(--cyan);">0.0 h</strong>
      </div>
    </div>
  </div>

  <!-- 4. ABA AUDITORIA -->
  <div class="tab-content" id="tab-auditoria">
    <div class="section-box">
      <div class="section-title">
        <span>Histórico de Falhas (Últimas 50)</span>
        <a href="/api/auditoria/exportar.csv" download="historico_ionizador.csv" class="btn-export">
          📥 Exportar CSV
        </a>
      </div>
      <p style="color:var(--muted); font-size:0.7rem; margin-bottom:8px;">
        Registro circular gravado em SRAM estática com snapshot de todos os sensores no instante da proteção.
      </p>

      <div class="audit-table-box">
        <table>
          <thead>
            <tr>
              <th>Data/Hora</th>
              <th>Código</th>
              <th>Motivo</th>
              <th>V</th>
              <th>A</th>
              <th>°C</th>
              <th>Ω</th>
            </tr>
          </thead>
          <tbody id="audit-table-body">
            <tr><td colspan="7" style="text-align:center; color:var(--muted);">Nenhuma falha gravada.</td></tr>
          </tbody>
        </table>
      </div>
    </div>
  </div>

  <script>
    let diaAtivo = 1; // Segunda
    let modoChoqueAtivo = false;
    let manualAtivoUI = false; // estado do controle manual informado pelo ESP32
    let ionizandoUI = false;   // true quando ionizando em QUALQUER modo (atualizado pelo polling)
    let tempoRestanteChoqueSeg = 0;
    let intervaloChoqueLocal = null;
    // Rastreamento resiliente de conexão e heartbeat com o ESP32
    let ultimaAtualizacaoSucesso = Date.now();
    let atualizacaoEmAndamento = false;

    // Flag de controle de alterações pendentes na programação semanal
    let agendaModificada = false;

    // 6 Janelas Diárias pré-configuradas SEM conflito entre si (o usuário habilita
    // as que quiser — qualquer combinação é válida sem precisar ajustar horários)
    const JANELAS_PADRAO = [
      { hab: false, ini: "08:00", fim: "10:00", pwm: 100 },
      { hab: false, ini: "11:00", fim: "13:00", pwm: 100 },
      { hab: false, ini: "14:00", fim: "16:00", pwm: 100 },
      { hab: false, ini: "17:00", fim: "19:00", pwm: 100 },
      { hab: false, ini: "20:00", fim: "21:30", pwm: 100 },
      { hab: false, ini: "22:00", fim: "23:00", pwm: 100 }
    ];

    let agenda = Array.from({length: 7}, () => JSON.parse(JSON.stringify(JANELAS_PADRAO)));

    // =========================================================================
    // BLOCO 3C: FEEDBACK VISUAL NÃO-BLOQUEANTE (SISTEMA DE TOASTS LEVES)
    // =========================================================================
    function exibirToast(msg, tipo = 'info') {
      const box = document.getElementById('toast-box');
      if (!box) return;

      const t = document.createElement('div');
      const cls = {
        sucesso: 'toast-ok',
        erro: 'toast-err',
        aviso: 'toast-warn',
        info: 'toast-info'
      }[tipo] || 'toast-info';

      const icone = {
        sucesso: '✅',
        erro: '❌',
        aviso: '⚠️',
        info: 'ℹ️'
      }[tipo] || 'ℹ️';

      t.className = `toast ${cls}`;
      t.innerHTML = `<span>${icone}</span><span>${msg}</span>`;
      box.appendChild(t);

      requestAnimationFrame(() => t.classList.add('show'));

      setTimeout(() => {
        t.classList.remove('show');
        setTimeout(() => {
          if (t.parentNode) t.parentNode.removeChild(t);
        }, 220);
      }, 2200);
    }

    // =========================================================================
    // INDICADOR DE CONEXÃO (HEARTBEAT) + SINAL WI-FI (ÍCONE ESTILO CELULAR)
    // =========================================================================
    function atualizarIndicadorConexao() {
      const icon = document.getElementById('wifi-signal');
      if (!icon) return;
      const segPassados = Math.floor((Date.now() - ultimaAtualizacaoSucesso) / 1000);
      icon.classList.toggle('stale', segPassados >= 5);
    }

    // Atualiza as barras do ícone de Wi-Fi conforme o RSSI (limiares de mercado)
    function atualizarWifiIcon(rssiDbm, conectado) {
      const icon = document.getElementById('wifi-signal');
      if (!icon) return;
      let n = 0;
      if (conectado) {
        if (rssiDbm >= -50) n = 4;
        else if (rssiDbm >= -60) n = 3;
        else if (rssiDbm >= -70) n = 2;
        else if (rssiDbm >= -80) n = 1;
        else n = 0;
      }
      ['b1','b2','b3','b4'].forEach((c, i) => {
        const b = icon.querySelector('.' + c);
        if (b) b.classList.toggle('on', i < n);
      });
      icon.title = conectado ? ('Wi-Fi conectado \u00b7 ' + rssiDbm + ' dBm') : 'Sem Wi-Fi (AP ativo)';
    }

    // Relógio local do topo (dia da semana + hora)
    function atualizarDiaHora() {
      const el = document.getElementById('top-dia-hora');
      if (!el) return;
      const d = new Date();
      const dias = ['Dom','Seg','Ter','Qua','Qui','Sex','Sáb'];
      el.textContent = dias[d.getDay()] + ' ' +
        String(d.getHours()).padStart(2,'0') + ':' + String(d.getMinutes()).padStart(2,'0');
    }

    // =========================================================================
    // MODO DE OPERAÇÃO DO USUÁRIO (Acompanha a Bomba / Agendado / Manual)
    // =========================================================================
    const MODO_NOMES = { ACOMPANHA_BOMBA: 'Acompanha a Bomba', AGENDADO: 'Agendado', MANUAL: 'Manual' };
    const MODO_DESC = {
      ACOMPANHA_BOMBA: 'O ionizador segue a energização (junto com a bomba, por timer externo).',
      AGENDADO: 'Opera apenas nas janelas semanais programadas.',
      MANUAL: 'Liga somente por comando manual.'
    };
    const ESTADO_LABEL = {
      BOOT: 'INICIANDO', OFF: 'EM ESPERA', PRE_BOMBA: 'PREPARANDO',
      SONDAGEM: 'VERIFICANDO', ESTABILIZANDO: 'AJUSTANDO',
      RAMPA_SUBIDA: 'IONIZANDO', RUNNING: 'IONIZANDO', RAMPA_DESCIDA: 'DESLIGANDO',
      POS_BOMBA: 'FINALIZANDO', AGUARDA_TEMP: 'ESPERA TÉRMICA', FAULT: 'FALHA'
    };
    let modoUsuarioUI = 'ACOMPANHA_BOMBA';

    function atualizarModoUI(modo) {
      if (!modo || !MODO_NOMES[modo]) return;
      modoUsuarioUI = modo;
      const map = { ACOMPANHA_BOMBA: 'modo-btn-acompanha', AGENDADO: 'modo-btn-agendado', MANUAL: 'modo-btn-manual' };
      Object.keys(map).forEach(k => { const el = document.getElementById(map[k]); if (el) el.classList.remove('active'); });
      const ativo = document.getElementById(map[modo]);
      if (ativo) ativo.classList.add('active');
      const nomeEl = document.getElementById('top-modo-nome');
      if (nomeEl) nomeEl.textContent = MODO_NOMES[modo];
      
      // Atualiza aviso de modo incompatível na aba Manual
      const avisoEl = document.getElementById('manual-modo-aviso');
      const modoAtualEl = document.getElementById('manual-modo-atual');
      if (avisoEl && modoAtualEl) {
        if (modo === 'MANUAL') {
          avisoEl.style.display = 'none';
        } else {
          avisoEl.style.display = 'block';
          modoAtualEl.textContent = MODO_NOMES[modo];
        }
      }
    }

    // =========================================================================
    // FAIXA DE STATUS DE OPERAÇÃO - Mostra se está ionizando em QUALQUER modo
    // =========================================================================
    function atualizarStatusOperacao(d) {
      const box = document.getElementById('status-op-box');
      const iconEl = document.getElementById('status-op-icon');
      const textEl = document.getElementById('status-op-text');
      const detailEl = document.getElementById('status-op-detail');
      if (!box || !iconEl || !textEl || !detailEl) return;

      const estado = d.estado || 'OFF';
      const modo = modoUsuarioUI || 'ACOMPANHA_BOMBA';
      const pwmAtual = d.corrente_atual_pct !== undefined ? d.corrente_atual_pct : (d.pwm_atual || 0);
      const bombaLig = d.bomba_ligada !== undefined ? d.bomba_ligada : false;
      const modoAcompPct = d.modo_acompanha_pct !== undefined ? d.modo_acompanha_pct : 100;

      // Critério de ionização: PWM > 0 OU estado em rampa/running
      const ionizando = (pwmAtual > 0) || ['RAMPA_SUBIDA', 'RUNNING', 'ESTABILIZANDO', 'SONDAGEM', 'PRE_BOMBA'].includes(estado);

      // Sempre mostra a faixa
      box.style.display = 'block';
      box.classList.toggle('ionizando', ionizando);

      // Configuração por modo
      let icon = '🌀';
      let text = '';
      let detail = '';

      if (modo === 'MANUAL') {
        icon = '✋';
        if (ionizando) {
          text = 'Manual ativo · IONIZANDO';
          detail = pwmAtual + '%';
        } else {
          text = 'Manual · parado';
          detail = 'Aguardando comando';
        }
      } else if (modo === 'AGENDADO') {
        icon = '📅';
        // Se firmware expõe agenda_rodando, usa; senão calcula localmente
        const agendaRodando = d.agenda_rodando === true;
        const agendaDia = d.agenda_dia;
        const agendaJanela = d.agenda_janela;
        
        if (ionizando && agendaRodando && agendaDia !== undefined && agendaJanela !== undefined) {
          const dias = ['DOM','SEG','TER','QUA','QUI','SEX','SÁB'];
          const janela = agenda[agendaDia]?.[agendaJanela];
          text = 'Janela em curso · IONIZANDO';
          detail = (janela ? (dias[agendaDia] + ' ' + janela.ini + '–' + janela.fim) : 'Janela ' + (agendaJanela + 1)) + ' · ' + pwmAtual + '%';
        } else if (ionizando) {
          text = 'Agendado · IONIZANDO';
          detail = pwmAtual + '%';
        } else {
          text = 'Agendado · aguardando janela';
          detail = 'Próxima janela habilitada';
        }
      } else { // ACOMPANHA_BOMBA
        icon = '🌀';
        if (ionizando) {
          text = 'Acompanha Bomba · IONIZANDO';
          detail = 'Bomba LIGADA · alvo ' + modoAcompPct + '%';
        } else {
          text = 'Acompanha Bomba · aguardando';
          detail = bombaLig ? 'Bomba LIGADA (preparando...)' : 'Aguardando bomba...';
        }
      }

      iconEl.textContent = icon;
      textEl.textContent = text;
      detailEl.textContent = detail;
    }

    async function selecionarModo(modo) {
      if (modo === modoUsuarioUI) return;
      
      // PONTO 2: Se o modo manual estiver ativo (ionizando), pará-lo antes de trocar de modo
      if (manualAtivoUI) {
        if (!(await showConfirm('O modo Manual está ativo (ionizando).\n\nDeseja PARAR o modo manual e alterar para "' + (MODO_NOMES[modo] || modo) + '"?\n\n' + (MODO_DESC[modo] || '')))) {
          return;
        }
        // Para o modo manual antes de trocar
        await pararManual();
        // Pequeno delay para garantir que o comando foi processado
        await new Promise(r => setTimeout(r, 300));
      } else {
        if (!(await showConfirm('Alterar o modo de funcionamento para "' + (MODO_NOMES[modo] || modo) + '"?\n\n' + (MODO_DESC[modo] || '')))) return;
      }
      
      try {
        const res = await fetch('/api/modo', {
          method: 'POST', headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({ modo: modo })
        });
        const d = await res.json().catch(() => ({}));
        if (!res.ok) { exibirToast(d.mensagem || ('Falha ao mudar de modo (HTTP ' + res.status + ')'), 'erro'); return; }
        atualizarModoUI(d.modo || modo);
        
        // Auto-navegação para aba correspondente ao modo
        const abaPorModo = { MANUAL: 'manual', AGENDADO: 'semanal' };
        if (abaPorModo[modo]) {
          trocarAba(abaPorModo[modo]);
        }
        
        exibirToast('Modo alterado: ' + MODO_NOMES[modo], 'sucesso');
        setTimeout(atualizarDados, 400);
      } catch (e) {
        exibirToast('Sem comunicação com o ESP32.', 'erro');
      }
    }

    function formatarTempoHHMMSS(segundos) {
      const sTotal = Math.max(0, Math.floor(segundos));
      const h = String(Math.floor(sTotal / 3600)).padStart(2, '0');
      const m = String(Math.floor((sTotal % 3600) / 60)).padStart(2, '0');
      const s = String(sTotal % 60).padStart(2, '0');
      return `${h}:${m}:${s}`;
    }

    function trocarAba(nome) {
      document.querySelectorAll('.nav-tab').forEach(t => t.classList.remove('active'));
      document.querySelectorAll('.tab-content').forEach(c => c.classList.remove('active'));
      const btn = Array.from(document.querySelectorAll('.nav-tab')).find(b => {
        const t = b.textContent.toLowerCase();
        return t.includes(nome) || (nome === 'configuracao' && (t.includes('config') || t.includes('diagnóst')));
      });
      if (btn) btn.classList.add('active');
      const tela = document.getElementById('tab-' + nome) || 
                   (nome === 'diagnostico' ? document.getElementById('tab-configuracao') : null);
      if (tela) tela.classList.add('active');
    }

    function atualizarSliderPWM(v) {
      document.getElementById('pwm-slider-val').textContent = v + '%';
    }

    async function enviarPWM(v) {
      try {
        await fetch('/api/manual/pwm', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({pwm: parseInt(v)})
        });
      } catch (e) { console.error(e); }
    }

    // Slider só envia ao servidor quando o manual JÁ está em operação;
    // parado, o valor fica apenas "armado" — a saída liga pelo botão ▶ Ligar
    function mudarSliderPWM(v) {
      atualizarSliderPWM(v);
      if (manualAtivoUI) enviarPWM(v);
    }

    async function iniciarManual() {
      if (modoChoqueAtivo) {
        exibirToast("Modo Choque ativo: desligue-o para usar o controle Manual.", "aviso");
        return;
      }
      
      // Bloqueio: só permite iniciar manual se o modo selecionado for MANUAL
      if (modoUsuarioUI !== 'MANUAL') {
        if (!(await showConfirm('O modo atual é "' + MODO_NOMES[modoUsuarioUI] + '".\n\nPara usar o controle manual, o modo deve ser "✋ Manual".\n\nDeseja alternar para o modo Manual agora?'))) {
          return;
        }
        await selecionarModo('MANUAL');
        // Aguarda a troca de modo ser processada
        await new Promise(r => setTimeout(r, 500));
      }
      
      const pwm = parseInt(document.getElementById('pwm-slider').value);
      if (!(pwm > 0)) {
        exibirToast("Ajuste a potência (slider) antes de ligar.", "aviso");
        return;
      }
      try {
        const res = await fetch('/api/manual/pwm', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({pwm: pwm, acao: "iniciar"})
        });
        let dados = {};
        try { dados = await res.json(); } catch (e) {}
        if (!res.ok) {
          exibirToast(dados.mensagem || ("Falha ao ligar o manual (HTTP " + res.status + ")"), "erro");
          return;
        }
        manualAtivoUI = true;
        atualizarBloqueiosModo();
        exibirToast("Ionização manual ligada", "sucesso");
      } catch (e) {
        exibirToast("Sem comunicação com o ESP32 (a pré-visualização não controla o hardware).", "erro");
      }
    }

    async function pararManual() {
      try {
        await fetch('/api/manual/pwm', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({pwm: 0, acao: "parar"})
        });
        document.getElementById('pwm-slider').value = 0;
        document.getElementById('pwm-slider-val').textContent = '0%';
        manualAtivoUI = false;
        atualizarBloqueiosModo();
        exibirToast("Ionização manual desligada", "info");
      } catch (e) { console.error(e); }
    }

    // =========================================================================
    // BLOCO 1A: MODO CHOQUE INTERTRAVADO (1-6H, 100% PWM, CONTAGEM REGRESSIVA)
    // =========================================================================
    async function toggleModoChoque() {
      const novoEstado = !modoChoqueAtivo;
      if (novoEstado && manualAtivoUI) {
        exibirToast("Desligue o controle Manual antes de ativar o Modo Choque.", "aviso");
        return;
      }
      const minutos = parseInt(document.getElementById('sel-limpeza-min').value) || 10;
      
      const payload = novoEstado 
        ? { ativo: true, duracao_min: minutos, origem: "manual" }
        : { ativo: false };

      try {
        const res = await fetch('/api/choque', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify(payload)
        });
        const d = await res.json();
        const ativoResp = (typeof d.choque_ativo === 'boolean') ? d.choque_ativo : novoEstado;
        const restanteResp = (typeof d.tempo_restante_s === 'number') ? d.tempo_restante_s : (horas * 3600);
        atualizarUIModoChoque(ativoResp, restanteResp);
        exibirToast(ativoResp ? `Limpeza de eletrodos iniciada (${minutos} min, corrente regulada)` : "Limpeza cancelada", ativoResp ? "sucesso" : "info");
      } catch (e) {
        console.warn("[LIMPEZA] Comunicação offline, aplicando estado local:", e);
        atualizarUIModoChoque(novoEstado, minutos * 60);
        exibirToast(novoEstado ? `Limpeza local iniciada (${minutos} min)` : "Limpeza desativada", "aviso");
      }
    }

    function atualizarUIModoChoque(ativo, segundosRestantes) {
      modoChoqueAtivo = ativo;
      tempoRestanteChoqueSeg = segundosRestantes;
      
      const badge = document.getElementById('choque-badge');
      const timerBox = document.getElementById('choque-timer-box');
      const btn = document.getElementById('btn-choque-toggle');
      const banner = document.getElementById('banner-choque');
      const selMin = document.getElementById('sel-limpeza-min');

      if (ativo) {
        badge.textContent = "EM EXECUÇÃO";
        badge.style.background = "#7e22ce";
        timerBox.style.display = "block";
        banner.style.display = "block";
        if (selMin) selMin.disabled = true;
        btn.className = "btn-act btn-choque-stop";
        btn.textContent = "⏹ Cancelar Limpeza";

        const str = formatarTempoHHMMSS(tempoRestanteChoqueSeg);
        document.getElementById('choque-countdown').textContent = str;
        document.getElementById('banner-choque-timer').textContent = str;

        if (intervaloChoqueLocal) clearInterval(intervaloChoqueLocal);
        intervaloChoqueLocal = setInterval(() => {
          if (tempoRestanteChoqueSeg > 0) {
            tempoRestanteChoqueSeg--;
            const relStr = formatarTempoHHMMSS(tempoRestanteChoqueSeg);
            document.getElementById('choque-countdown').textContent = relStr;
            document.getElementById('banner-choque-timer').textContent = relStr;
          } else {
            console.log("[LIMPEZA] Tempo esgotado. Desativando a limpeza automaticamente.");
            clearInterval(intervaloChoqueLocal);
            intervaloChoqueLocal = null;
            atualizarUIModoChoque(false, 0);
            exibirToast("Tempo da Limpeza finalizado!", "info");
            fetch('/api/choque', {
              method: 'POST',
              headers: {'Content-Type': 'application/json'},
              body: JSON.stringify({ativo: false})
            }).catch(() => {});
          }
        }, 1000);
      } else {
        badge.textContent = "DESATIVADO";
        badge.style.background = "#581c87";
        timerBox.style.display = "none";
        banner.style.display = "none";
        if (selMin) selMin.disabled = false;
        btn.className = "btn-act btn-choque-start";
        btn.textContent = "🧹 Iniciar Limpeza";
        if (intervaloChoqueLocal) {
          clearInterval(intervaloChoqueLocal);
          intervaloChoqueLocal = null;
        }
      }
      atualizarBloqueiosModo();
    }

    // Bloqueios mútuos Manual x Modo Choque + aparência do botão de controle manual
    // Também desabilita controles manuais quando o modo NÃO é MANUAL
    function atualizarBloqueiosModo() {
      const btnLigar = document.getElementById('btn-manual-ligar');
      const btnParar = document.getElementById('btn-manual-parar');
      const btnChoque = document.getElementById('btn-choque-toggle');
      const slider = document.getElementById('pwm-slider');

      const modoNaoManual = modoUsuarioUI !== 'MANUAL';
      const desabilitarManual = modoChoqueAtivo || modoNaoManual;

      // Manual ativo -> inibe o Modo Choque
      if (btnChoque) {
        btnChoque.disabled = manualAtivoUI;
        btnChoque.style.opacity = manualAtivoUI ? '0.45' : '1';
        btnChoque.title = manualAtivoUI ? 'Indisponível com o controle Manual ativo' : '';
      }
      // Limpeza ativa OU modo não-Manual -> inibe o controle Manual
      if (slider) slider.disabled = desabilitarManual;
      if (btnLigar) {
        btnLigar.disabled = desabilitarManual;
        btnLigar.style.opacity = desabilitarManual ? '0.45' : '1';
        if (modoNaoManual) {
          btnLigar.title = 'Selecione o modo ✋ Manual para usar este controle';
        } else if (modoChoqueAtivo) {
          btnLigar.title = 'Indisponível durante Limpeza de Eletrodos';
        } else {
          btnLigar.title = '';
        }
        btnLigar.classList.toggle('manual-on', manualAtivoUI);
        btnLigar.textContent = manualAtivoUI ? '● MANUAL ATIVO' : '▶ Ligar Manual';
      }
      if (btnParar) {
        // Parar sempre disponível se manual ativo (segurança), exceto durante choque
        btnParar.disabled = !manualAtivoUI || modoChoqueAtivo;
        btnParar.style.opacity = modoChoqueAtivo ? '0.45' : '1';
      }
    }

    // =========================================================================
    // PERIFÉRICOS INDEPENDENTES (MANUAL & SEMANAL)
    // =========================================================================
    async function salvarPerifericos() {
      const tp = document.getElementById('chk-temp').checked;
      const bm = document.getElementById('chk-bomba').checked;
      try {
        await fetch('/api/perifericos', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({temp: tp, bomba: bm})
        });
        exibirToast("Periféricos atualizados (Manual e Semanal)", "sucesso");
      } catch (e) {
        exibirToast("Erro ao atualizar periféricos", "erro");
      }
    }

    // =========================================================================
    // REDE WI-FI DO CLIENTE (STA) E SENHA DO PONTO DE ACESSO
    // =========================================================================
    async function buscarRedesWifi() {
      const box = document.getElementById('wifi-lista');
      box.innerHTML = '<span style="font-size:0.7rem;color:var(--muted);">Buscando redes (pode levar alguns segundos)...</span>';
      try {
        const res = await fetch('/api/wifi/scan', { cache: 'no-store' });
        const redes = await res.json();
        if (!Array.isArray(redes) || redes.length === 0) {
          box.innerHTML = '<span style="font-size:0.7rem;color:var(--muted);">Nenhuma rede encontrada.</span>';
          return;
        }
        box.innerHTML = redes.map(r => {
          const nome = (r.ssid || '(sem nome)').replace(/</g, '&lt;');
          return `<div onclick="selecionarRede(this.dataset.s)" data-s="${(r.ssid || '').replace(/"/g, '&quot;')}" style="padding:6px 8px;margin-bottom:4px;background:#0a0f1b;border:1px solid var(--border);border-radius:6px;cursor:pointer;font-size:0.72rem;">${nome} <span style="color:var(--muted);">${r.rssi} dBm${r.enc ? ' 🔒' : ''}</span></div>`;
        }).join('');
      } catch (e) {
        box.innerHTML = '<span style="font-size:0.7rem;color:#fca5a5;">Falha ao buscar redes.</span>';
      }
    }
    function selecionarRede(ssid) {
      document.getElementById('wifi-ssid').value = ssid;
      document.getElementById('wifi-senha').focus();
    }
    async function conectarWifi() {
      const ssid = document.getElementById('wifi-ssid').value.trim();
      const senha = document.getElementById('wifi-senha').value;
      if (!ssid) { exibirToast('Informe o nome da rede (SSID).', 'aviso'); return; }
      try {
        const res = await fetch('/api/wifi/config', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({ssid: ssid, senha: senha})
        });
        const d = await res.json();
        exibirToast(d.mensagem || 'Conectando...', res.ok ? 'sucesso' : 'erro');
      } catch (e) { exibirToast('Falha ao conectar.', 'erro'); }
    }
    async function esquecerWifi() {
      try {
        await fetch('/api/wifi/config', { method:'POST', headers:{'Content-Type':'application/json'}, body: JSON.stringify({esquecer:true}) });
        exibirToast('Rede esquecida.', 'info');
      } catch (e) {}
    }
    async function salvarSenhaAP() {
      const senha = document.getElementById('ap-senha').value;
      try {
        const res = await fetch('/api/wifi/ap', { method:'POST', headers:{'Content-Type':'application/json'}, body: JSON.stringify({senha: senha}) });
        const d = await res.json();
        exibirToast(d.mensagem || 'Senha atualizada', res.ok ? 'sucesso' : 'erro');
      } catch (e) {}
    }

    // BLOCO 3A: DOSAGEM DE COBRE — a antiga calculadora foi removida; o card de
    // medições exibe diretamente as horas estimadas para atingir o alvo (0,30 ppm).

    // Formata o campo com separador de milhar (ex.: 40.000)
    function formatarMilhar(el) {
      const digitos = (el.value || '').replace(/\D/g, '');
      el.value = digitos ? parseInt(digitos, 10).toLocaleString('pt-BR') : '';
    }
    function lerMilhar(id) {
      const el = document.getElementById(id);
      if (!el) return 0;
      const digitos = (el.value || '').replace(/\D/g, '');
      return digitos ? parseInt(digitos, 10) : 0;
    }
    async function salvarVolumePiscina() {
      const vol = lerMilhar('inp-piscina-vol');
      if (!(vol >= 1000 && vol <= 1000000)) {
        exibirToast('Informe um volume válido (1.000 a 1.000.000 litros).', 'aviso');
        return;
      }
      try {
        const res = await fetch('/api/volume', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({volume_litros: vol})
        });
        if (res.ok) exibirToast(`Volume da piscina (${vol.toLocaleString('pt-BR')} L) salvo!`, 'sucesso');
        else exibirToast('Falha ao salvar o volume.', 'erro');
      } catch (e) {
        exibirToast('Falha ao salvar o volume.', 'erro');
      }
    }

    // =========================================================================
    // BLOCO 2: VALIDAÇÃO ANTI-SOBREPOSIÇÃO DE HORÁRIOS & GESTÃO DA AGENDA
    // =========================================================================
    function converterMinutos(hhmm) {
      if (!hhmm || typeof hhmm !== 'string' || !hhmm.includes(':')) return 0;
      const [h, m] = hhmm.split(':').map(Number);
      return (h || 0) * 60 + (m || 0);
    }

    function validarJanelasDia(janelas) {
      const erros = {};
      let msgGeral = null;

      // 1. Validar que o término de cada janela habilitada é estritamente posterior ao início
      for (let i = 0; i < janelas.length; i++) {
        if (!janelas[i].hab) continue;
        const iniMin = converterMinutos(janelas[i].ini);
        const fimMin = converterMinutos(janelas[i].fim);

        if (fimMin <= iniMin) {
          erros[i] = `Fim (${janelas[i].fim}) deve ser posterior ao início (${janelas[i].ini})`;
          if (!msgGeral) {
            msgGeral = `Janela ${i + 1} (${janelas[i].ini} às ${janelas[i].fim}): Horário de término deve ser posterior ao início.`;
          }
        }
      }

      // 2. Validar que não há sobreposição temporal entre janelas habilitadas do mesmo dia
      for (let i = 0; i < janelas.length; i++) {
        if (!janelas[i].hab) continue;
        const iniA = converterMinutos(janelas[i].ini);
        const fimA = converterMinutos(janelas[i].fim);
        if (fimA <= iniA) continue; // Inversão de horário já registrada

        for (let j = i + 1; j < janelas.length; j++) {
          if (!janelas[j].hab) continue;
          const iniB = converterMinutos(janelas[j].ini);
          const fimB = converterMinutos(janelas[j].fim);
          if (fimB <= iniB) continue;

          // Sobreposição temporal estrita: max(iniA, iniB) < min(fimA, fimB)
          if (Math.max(iniA, iniB) < Math.min(fimA, fimB)) {
            erros[i] = `Sobreposição com Janela ${j + 1} (${janelas[j].ini} - ${janelas[j].fim})`;
            erros[j] = `Sobreposição com Janela ${i + 1} (${janelas[i].ini} - ${janelas[i].fim})`;
            if (!msgGeral) {
              msgGeral = `Sobreposição detectada entre Janela ${i + 1} (${janelas[i].ini} - ${janelas[i].fim}) e Janela ${j + 1} (${janelas[j].ini} - ${janelas[j].fim})!`;
            }
          }
        }
      }

      return {
        temErro: Object.keys(erros).length > 0,
        mensagemGeral: msgGeral,
        errosPorJanela: erros
      };
    }

    function renderizarJanelas() {
      const cont = document.getElementById('janelas-container');
      cont.innerHTML = '';
      const dia = agenda[diaAtivo];

      dia.forEach((j, idx) => {
        const d = document.createElement('div');
        d.id = `win-card-${idx}`;
        d.className = `win-item ${j.hab ? 'active-window' : ''}`;
        d.innerHTML = `
          <div class="win-header">
            <strong>Janela ${idx + 1}</strong>
            <label class="switch">
              <input type="checkbox" ${j.hab ? 'checked' : ''} onchange="atualizarHabJanela(${idx}, this.checked)">
              <span class="slider"></span>
            </label>
          </div>
          <div class="win-fields">
            <div class="win-time">
              <span class="win-time-lbl">Início</span>
              <div class="win-time-sel">
                <select onchange="atualizarHoraJanela(${idx},'ini','h',this.value)">${opcoesHora(j.ini)}</select>
                <span class="win-colon">:</span>
                <select onchange="atualizarHoraJanela(${idx},'ini','m',this.value)">${opcoesMinuto(j.ini)}</select>
              </div>
            </div>
            <div class="win-time">
              <span class="win-time-lbl">Fim</span>
              <div class="win-time-sel">
                <select onchange="atualizarHoraJanela(${idx},'fim','h',this.value)">${opcoesHora(j.fim)}</select>
                <span class="win-colon">:</span>
                <select onchange="atualizarHoraJanela(${idx},'fim','m',this.value)">${opcoesMinuto(j.fim)}</select>
              </div>
            </div>
          </div>
          <div class="win-slider-box">
            <div class="win-slider-header">
              <span style="color:var(--muted);">Potência da Janela</span>
              <span style="color:var(--cyan); font-family:monospace; font-weight:800; font-size:0.85rem;" id="pwm-val-${idx}">${j.pwm}%</span>
            </div>
            <input type="range" min="0" max="100" value="${j.pwm}" 
              oninput="document.getElementById('pwm-val-${idx}').textContent = this.value + '%'; agenda[${diaAtivo}][${idx}].pwm = parseInt(this.value); agendaModificada = true; verificarEExibirAlertaConflito();">
          </div>
          <div id="win-err-${idx}" style="display:none; color:#fca5a5; font-size:0.65rem; font-weight:700; margin-top:6px; padding:4px 6px; background:#450a0a; border-radius:6px; border:1px solid #dc2626;"></div>
        `;
        cont.appendChild(d);
      });

      verificarEExibirAlertaConflito();
    }

    function atualizarHabJanela(idx, hab) {
      agenda[diaAtivo][idx].hab = hab;
      agendaModificada = true;
      const card = document.getElementById(`win-card-${idx}`);
      if (card) {
        card.classList.toggle('active-window', hab);
      }
      verificarEExibirAlertaConflito();
    }

    function atualizarHorarioJanela(idx, campo, valor) {
      agenda[diaAtivo][idx][campo] = valor;
      agendaModificada = true;
      verificarEExibirAlertaConflito();
    }

    // Constrói as opções de hora (00-23) e minuto (00-55, passo 5) para os selects das janelas
    function opcoesHora(hhmm) {
      const h = (hhmm || '00:00').split(':')[0];
      let s = '';
      for (let i = 0; i < 24; i++) { const v = String(i).padStart(2, '0'); s += `<option value="${v}"${v === h ? ' selected' : ''}>${v}h</option>`; }
      return s;
    }
    function opcoesMinuto(hhmm) {
      const m = (hhmm || '00:00').split(':')[1] || '00';
      let s = '';
      for (let i = 0; i < 60; i += 5) { const v = String(i).padStart(2, '0'); s += `<option value="${v}"${v === m ? ' selected' : ''}>${v}</option>`; }
      return s;
    }
    function atualizarHoraJanela(idx, campo, parte, valor) {
      const cur = (agenda[diaAtivo][idx][campo] || '00:00').split(':');
      const h = (parte === 'h') ? valor : cur[0];
      const m = (parte === 'm') ? valor : (cur[1] || '00');
      agenda[diaAtivo][idx][campo] = h + ':' + m;
      agendaModificada = true;
      verificarEExibirAlertaConflito();
    }

    function verificarEExibirAlertaConflito() {
      const alertaDiv = document.getElementById('sem-alerta-conflito');
      const btnSalvar = document.getElementById('btn-salvar-semanal');
      const resultado = validarJanelasDia(agenda[diaAtivo]);

      // Atualiza feedbacks visuais e mensagens de erro individuais nas janelas
      for (let i = 0; i < agenda[diaAtivo].length; i++) {
        const errDiv = document.getElementById(`win-err-${i}`);
        const card = document.getElementById(`win-card-${i}`);
        const erroJanela = resultado.errosPorJanela[i];
        if (errDiv && card) {
          if (erroJanela) {
            errDiv.style.display = 'block';
            errDiv.textContent = '⚠️ ' + erroJanela;
            card.style.borderColor = '#dc2626';
          } else {
            errDiv.style.display = 'none';
            errDiv.textContent = '';
            card.style.borderColor = agenda[diaAtivo][i].hab ? '#0e7490' : 'var(--border)';
          }
        }
      }

      if (resultado.temErro) {
        if (alertaDiv) {
          alertaDiv.style.display = 'block';
          alertaDiv.className = 'banner warn';
          alertaDiv.innerHTML = `<strong>⚠️ Conflito de Horário:</strong> ${resultado.mensagemGeral}`;
        }
        if (btnSalvar) {
          btnSalvar.disabled = true;
          btnSalvar.style.opacity = '0.5';
          btnSalvar.style.cursor = 'not-allowed';
          btnSalvar.textContent = '⚠️ Horários em Conflito (Ajuste para Salvar)';
          btnSalvar.className = 'btn-act btn-stop';
          btnSalvar.style.color = '#94a3b8';
          btnSalvar.style.borderColor = 'var(--border)';
        }
      } else {
        if (alertaDiv) {
          alertaDiv.style.display = 'none';
          alertaDiv.textContent = '';
        }
        if (btnSalvar) {
          if (agendaModificada) {
            btnSalvar.disabled = false;
            btnSalvar.style.opacity = '1';
            btnSalvar.style.cursor = 'pointer';
            btnSalvar.textContent = '💾 Salvar Programação Semanal';
            btnSalvar.className = 'btn-act btn-start';
            btnSalvar.style.color = '#020617';
            btnSalvar.style.borderColor = 'transparent';
          } else {
            btnSalvar.disabled = true;
            btnSalvar.style.opacity = '0.9';
            btnSalvar.style.cursor = 'default';
            btnSalvar.textContent = '✅ Programação Salva';
            btnSalvar.className = 'btn-act btn-stop';
            btnSalvar.style.color = '#a7f3d0';
            btnSalvar.style.borderColor = '#059669';
          }
        }
      }
    }

    function trocarDiaSemana(d) {
      diaAtivo = d;
      document.querySelectorAll('.day-tab').forEach((b, i) => b.classList.toggle('active', i === d));
      renderizarJanelas();
    }

    function copiarDiaTodaSemana(btn) {
      const res = validarJanelasDia(agenda[diaAtivo]);
      if (res.temErro) {
        exibirToast("Erro ao copiar: o dia atual possui horários em conflito!", "erro");
        if (btn) {
          const t0 = btn.textContent;
          btn.textContent = "⚠️ Conflito!";
          btn.style.background = "#450a0a";
          setTimeout(() => { btn.textContent = t0; btn.style.background = "#1e293b"; }, 1500);
        }
        return;
      }
      const modelo = JSON.parse(JSON.stringify(agenda[diaAtivo]));
      agenda = Array.from({length: 7}, () => JSON.parse(JSON.stringify(modelo)));
      agendaModificada = true;
      verificarEExibirAlertaConflito();
      exibirToast("Configuração do dia copiada para toda a semana!", "sucesso");
      if (btn) {
        const t0 = btn.textContent;
        btn.textContent = "✅ Copiado!";
        btn.style.background = "#064e3b";
        btn.style.color = "#a7f3d0";
        setTimeout(() => { btn.textContent = t0; btn.style.background = "#1e293b"; btn.style.color = "var(--cyan)"; }, 1500);
      }
    }

    async function salvarProgramacaoSemanal() {
      const NOMES_DIAS = ['DOMINGO', 'SEGUNDA', 'TERÇA', 'QUARTA', 'QUINTA', 'SEXTA', 'SÁBADO'];
      for (let d = 0; d < 7; d++) {
        const res = validarJanelasDia(agenda[d]);
        if (res.temErro) {
          trocarDiaSemana(d);
          exibirToast(`Corrija o conflito em ${NOMES_DIAS[d]} antes de salvar!`, "aviso");
          return;
        }
      }

      const btnSalvar = document.getElementById('btn-salvar-semanal');
      if (btnSalvar) {
        btnSalvar.disabled = true;
        btnSalvar.textContent = '⏳ Salvando na memória flash...';
      }

      try {
        const res = await fetch('/api/semanal', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({agenda})
        });
        if (!res.ok) throw new Error(`HTTP ${res.status}`);
        
        agendaModificada = false;
        verificarEExibirAlertaConflito();
        exibirToast("Programação semanal salva com sucesso na NVS!", "sucesso");
        console.log("[NVS] Programação semanal consistente salva com sucesso.");
      } catch (e) {
        console.error(e);
        exibirToast("Falha ao salvar programação: " + (e.message || e), "erro");
        if (btnSalvar) {
          btnSalvar.disabled = false;
          btnSalvar.textContent = '💾 Tentar Salvar Novamente';
          btnSalvar.className = 'btn-act btn-start';
        }
      }
    }

    async function resetarFalha() {
      try {
        await fetch('/api/reset', {method: 'POST'});
        exibirToast("Comando de reset de falha enviado!", "info");
      } catch (e) { console.error(e); }
    }

    async function resetarFalhaUI() {
      if (!(await showConfirm('Confirmar reset de falha e reativar o sistema?'))) return;
      try {
        await fetch('/api/reset', { method: 'POST' });
        await atualizarDados();
      } catch (e) {
        await showAlert('Falha ao enviar reset: ' + (e.message || e));
      }
    }

    async function resetarReferenciaEletrodos() {
      if (!(await showConfirm('Reiniciar a referência dos eletrodos?\n\nIsto apaga a linha de tendência de resistência e o sistema vai recalibrar automaticamente após nova ionização. Use apenas após limpar ou trocar os eletrodos.'))) return;
      try {
        const res = await fetch('/api/eng/reset_resistencia', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'}
        });
        if (!res.ok) throw new Error('HTTP ' + res.status);
        exibirToast("Referência dos eletrodos reiniciada!", "sucesso");
        await atualizarDados();
      } catch (e) { console.error(e); exibirToast("Falha ao reiniciar referência.", "erro"); }
    }

    // =========================================================================
    // BLOCO 1B: POLLING RESILIENTE COM CONTROLE DE TIMEOUT E ANTI-TRAVAMENTO
    // =========================================================================
    async function atualizarDados() {
      if (atualizacaoEmAndamento) return; // Evita empilhamento de requisições
      atualizacaoEmAndamento = true;

      try {
        const controller = new AbortController();
        const timeoutId = setTimeout(() => controller.abort(), 2800);

        const res = await fetch('/api/estado', {
          cache: 'no-store',
          signal: controller.signal
        });
        clearTimeout(timeoutId);

        if (!res.ok) {
          throw new Error(`HTTP ${res.status}`);
        }

        const d = await res.json();
        
        // Marca timestamp de sucesso para o indicador de conexão
        ultimaAtualizacaoSucesso = Date.now();
        atualizarIndicadorConexao();

        // Extração compatível tanto com payload flat do ESP32 quanto simulador
        const tensao = d.tensao_v !== undefined ? d.tensao_v : (d.sensores ? d.sensores.tensao_v : 0);
        const corrente = d.corrente_a !== undefined ? d.corrente_a : (d.sensores ? d.sensores.corrente_a : 0);
        const rVal = d.resistividade_ohm !== undefined ? d.resistividade_ohm : (d.sensores ? d.sensores.resistividade_ohm : 0);
        const rMedia = d.resistividade_media_ohm !== undefined ? d.resistividade_media_ohm : (d.sensores ? d.sensores.r_media_ohm : 0);
        const devPct = d.divergencia_pct !== undefined ? d.divergencia_pct : (d.sensores ? d.sensores.divergencia_pct : 0);
        const alarmeR = d.alarme_divergencia !== undefined ? d.alarme_divergencia : (d.sensores ? d.sensores.alarme_resistividade : false);
        const deltaPolPct = d.delta_polaridade_pct !== undefined ? d.delta_polaridade_pct : 0;
        const alarmePol = d.alarme_polaridade_divergente !== undefined ? d.alarme_polaridade_divergente : false;
        const resCalibrado = d.resistencia_calibrado !== undefined ? d.resistencia_calibrado : false;
        const msCalib = d.ms_ionizacao_calibracao !== undefined ? d.ms_ionizacao_calibracao : 0;
        const temFalha = (d.estado === 'FAULT') || (d.falha_codigo && d.falha_codigo.length > 0) || (d.falha && d.falha.ativa);
        const codFalha = d.falha_codigo || (d.falha ? d.falha.codigo : 'FAULT');
        const msgFalha = d.falha_msg || (d.falha ? d.falha.mensagem : 'Falha ativa');
        const potHab = d.potencia_habilitada !== undefined ? d.potencia_habilitada : (d.potencia ? d.potencia.habilitada : false);
        const tempAtiva = d.sensor_temp_hab !== undefined ? d.sensor_temp_hab : d.temp_ativa;
        const bombaLig = d.bomba_ligada !== undefined ? d.bomba_ligada : false;
        const polDireta = d.polaridade_direta !== undefined ? d.polaridade_direta : true;
        const pwmAtual = d.corrente_atual_pct !== undefined ? d.corrente_atual_pct : (d.pwm_atual || 0);
        const horasAtivas = d.horas_ativas || 0;

        // Atualização dos elementos
        document.getElementById('st-badge').textContent = ESTADO_LABEL[d.estado] || d.estado || 'EM ESPERA';
        if (d.modo) atualizarModoUI(d.modo);
        
        // ---- FAIXA DE STATUS DE OPERAÇÃO (todos os modos) ----
        atualizarStatusOperacao(d);
        
        // ---- IONIZANDO GLOBAL (para badge no topo) ----
        ionizandoUI = (pwmAtual > 0) ||
          ['RAMPA_SUBIDA', 'RUNNING', 'ESTABILIZANDO', 'SONDAGEM', 'PRE_BOMBA'].includes(d.estado || 'OFF');
        
        atualizarWifiIcon(d.rssi_dbm !== undefined ? Number(d.rssi_dbm) : 0,
                          d.wifi_conectado !== undefined ? !!d.wifi_conectado : false);
        atualizarDiaHora();
        document.getElementById('val-tensao').textContent = Number(tensao).toFixed(1);
        document.getElementById('val-corrente').textContent = Number(corrente).toFixed(2);
        
        // Status da célula para o usuário final (sem expor Ω bruto)
        const statusEl = document.getElementById('diag-r-status');
        const calibEl = document.getElementById('diag-r-calib');
        if (statusEl) {
          const temAlarme = alarmeR || alarmePol;
          if (temAlarme) {
            statusEl.className = 'badge';
            statusEl.style.background = '#4c0519';
            statusEl.textContent = 'VERIFICAR ELETRODOS';
          } else if (!resCalibrado) {
            statusEl.className = 'badge';
            statusEl.style.background = '#1e293b';
            statusEl.textContent = 'CALIBRANDO…';
          } else {
            statusEl.className = 'badge';
            statusEl.style.background = '#064e3b';
            statusEl.textContent = 'NORMAL';
          }
        }
        if (calibEl) {
          if (!resCalibrado) {
            const h = Math.floor(msCalib / 3600000);
            const m = Math.floor((msCalib % 3600000) / 60000);
            calibEl.textContent = h + 'h ' + m + 'min de ionização (calibrando…)';
          } else {
            calibEl.textContent = 'Referência estabilizada';
          }
        }

        // Falhas Ativas & Intertravamento Imediato do Modo Choque
        const bFalha = document.getElementById('banner-falha');
        const bReset = document.getElementById('btn-reset-box');
        const btnResetFalha = document.getElementById('btn-reset-falha');
        if (temFalha) {
          bFalha.style.display = 'block';
          bReset.style.display = 'block';
          if (btnResetFalha) btnResetFalha.style.display = 'block';
          document.getElementById('banner-falha-cod').textContent = codFalha;
          document.getElementById('banner-falha-msg').textContent = msgFalha;
          
          if (modoChoqueAtivo) {
            console.warn("[INTERTRAVAMENTO] Falha do sistema detectada! Modo Choque desativado.");
            atualizarUIModoChoque(false, 0);
          }
        } else {
          bFalha.style.display = 'none';
          bReset.style.display = 'none';
          if (btnResetFalha) btnResetFalha.style.display = 'none';
        }

        // Sincronização do status do Modo Choque retornado pelo ESP32 (/api/estado)
        const choqueAtivoSrv = (typeof d.modo_choque === 'boolean') ? d.modo_choque : (d.choque && d.choque.ativo);
        const choqueRestanteSrv = (typeof d.choque_restante_s === 'number') ? d.choque_restante_s : (d.choque ? d.choque.tempo_restante_s : 0);

        if (choqueAtivoSrv !== undefined) {
          if (choqueAtivoSrv) {
            tempoRestanteChoqueSeg = choqueRestanteSrv;
            if (!modoChoqueAtivo) {
              atualizarUIModoChoque(true, tempoRestanteChoqueSeg);
            }
          } else {
            if (modoChoqueAtivo) {
              atualizarUIModoChoque(false, 0);
            }
          }
        }

        // Rampa e PWM
        document.getElementById('ramp-fill').style.width = pwmAtual + '%';
        document.getElementById('ramp-txt').textContent = d.em_rampa ? `Rampa em curso: ${pwmAtual}%` : `Estável em ${pwmAtual}%`;

        // Horímetro
        document.getElementById('diag-horas-ativas').textContent = Number(horasAtivas).toFixed(1) + ' h';

        // Estado dos Switches (periféricos comuns)
        if (document.getElementById('chk-temp')) document.getElementById('chk-temp').checked = tempAtiva;
        const bombaHab = d.bomba_hab !== undefined ? d.bomba_hab : false;
        if (document.getElementById('chk-bomba')) document.getElementById('chk-bomba').checked = bombaHab;

        // Status da rede Wi-Fi (STA)
        const wst = document.getElementById('wifi-status');
        if (wst) wst.textContent = d.wifi_conectado ? ('Conectado: ' + (d.wifi_ssid || '') + ' (' + (d.wifi_ip || '') + ')') : 'Não conectado (AP ativo)';

        // Volume da piscina: só mostra o valor percebido se já foi definido pelo usuário
        const volEl = document.getElementById('inp-piscina-vol');
        if (volEl && !volEl.matches(':focus') && d.volume_definido) {
          volEl.value = Number(d.volume_litros || 0).toLocaleString('pt-BR');
        }
        const volAviso = document.getElementById('vol-aviso');
        if (volAviso) volAviso.style.display = d.volume_definido ? 'none' : 'block';

        // Exclusão mútua Manual x Choque (estado vindo do ESP32)
        manualAtivoUI = (d.manual_ativo !== undefined) ? d.manual_ativo : false;
        atualizarBloqueiosModo();
      } catch (erro) {
        console.warn("[HEARTBEAT] Falha no polling de estado:", erro.message || erro);
        atualizarIndicadorConexao();
      } finally {
        atualizacaoEmAndamento = false;
      }

      // Atualiza tabela de auditoria sem bloquear fluxo principal
      try {
        const resAud = await fetch('/api/auditoria/falhas', { cache: 'no-store' });
        if (resAud.ok) {
          const fa = await resAud.json();
          const tbody = document.getElementById('audit-table-body');
          if (fa && Array.isArray(fa) && fa.length > 0) {
            tbody.innerHTML = fa.map(f => `
              <tr>
                <td>${f.data || '--'}</td>
                <td style="color:var(--red); font-weight:700;">${f.codigo || 'FALHA'}</td>
                <td>${f.motivo || '--'}</td>
                <td>${Number(f.v || 0).toFixed(1)}V</td>
                <td>${Number(f.a || 0).toFixed(2)}A</td>
                <td>${Number(f.t || 0).toFixed(1)}°C</td>
                <td>${Number(f.r || 0).toFixed(1)}Ω</td>
              </tr>
            `).join('');
          }
        }
      } catch (e) {
        // Falha tolerada na auditoria
      }
    }

    // Hidrata a agenda salva no ESP32 (sobrevive a recarregamentos da página)
    async function carregarAgendaServidor() {
      try {
        const res = await fetch('/api/semanal', { cache: 'no-store' });
        if (!res.ok) return;
        const d = await res.json();
        if (d && Array.isArray(d.agenda) && d.agenda.length === 7) {
          agenda = d.agenda.map(dia => dia.map(j => ({
            hab: !!j.hab,
            ini: j.ini || "00:00",
            fim: j.fim || "00:00",
            pwm: (typeof j.pwm === 'number') ? j.pwm : 100
          })));
          agendaModificada = false;
          renderizarJanelas();
        }
      } catch (e) { /* mantém os padrões locais */ }
    }

    // Inicialização da interface
    // Calculadora de dosagem PPM removida: o card de medições exibe diretamente
    // as horas estimadas para atingir o alvo (0,30 ppm). Atualização em carregarStatusCobre().
    renderizarJanelas();
    carregarAgendaServidor();

    // Botão "Reiniciar referência dos eletrodos"
    const btnResetEletrodos = document.getElementById('btn-reset-eletrodos');
    if (btnResetEletrodos) {
      btnResetEletrodos.addEventListener('click', resetarReferenciaEletrodos);
    }

    // Timer de 1s para o badge de conexão com contador regressivo/progressivo
    setInterval(atualizarIndicadorConexao, 1000);
    setInterval(atualizarDiaHora, 10000);
    atualizarDiaHora();
    // Polling contínuo de dados
    setInterval(atualizarDados, 1000);
    atualizarDados();

    // ========================================================================
    // ENHANCED MANUAL BUTTON - PRESS STATE ANIMATIONS
    // ========================================================================
    function initManualButtonPressEffects() {
      const btnManualLigar = document.getElementById('btn-manual-ligar');
      if (!btnManualLigar) return;

      let pressTimeout;

      // Mouse/touch press states
      btnManualLigar.addEventListener('mousedown', function() {
        this.classList.add('press-effect');
        pressTimeout = setTimeout(() => {
          this.classList.add('touch-ripple');
        }, 150);
      });

      btnManualLigar.addEventListener('mouseup', function() {
        clearTimeout(pressTimeout);
        this.classList.remove('touch-ripple');
      });

      btnManualLigar.addEventListener('mouseleave', function() {
        clearTimeout(pressTimeout);
        this.classList.remove('press-effect', 'touch-ripple');
      });

      // Touch device press states
      btnManualLigar.addEventListener('touchstart', function(e) {
        this.classList.add('press-effect', 'touch-ripple');
      });

      btnManualLigar.addEventListener('touchend', function(e) {
        this.classList.remove('touch-ripple');
        setTimeout(() => {
          this.classList.remove('press-effect');
        }, 200);
      });

      // Enhanced button state management with visual feedback
      // NOTA: title é controlado por atualizarBloqueiosModo() (respeita modo/choque)
      function atualizarEstadoBotaoManual() {
        if (manualAtivoUI) {
          btnManualLigar.classList.add('manual-on', 'press-effect');
          btnManualLigar.textContent = '● MANUAL ATIVO';
        } else {
          btnManualLigar.classList.remove('manual-on', 'press-effect');
          btnManualLigar.textContent = '▶ Ligar Manual';
        }
      }

      // Update on manual state changes every 500ms
      setInterval(atualizarEstadoBotaoManual, 500);
      // Initial call
      atualizarEstadoBotaoManual();
    }

    // ========================================================================
    // STATUS INDICATORS - SYSTEM STATUS BADGES (mostra TODOS os modos)
    // ========================================================================
    function initStatusIndicators() {
      const topbar = document.querySelector('.top');
      if (!topbar) return;

      // Add status indicators container
      const statusContainer = document.createElement('div');
      statusContainer.className = 'system-status';
      statusContainer.style.cssText = 'display: flex; gap: 8px; align-items: center; margin-left: auto;';
      topbar.appendChild(statusContainer);

      // Add animation styles if not already present
      if (!document.getElementById('status-animations')) {
        const style = document.createElement('style');
        style.id = 'status-animations';
        style.textContent = `
          @keyframes faultPulse {
            0%, 100% { opacity: 0.8; transform: scale(1); }
            50% { opacity: 1; transform: scale(1.02); }
          }
          @keyframes modePulse {
            0%, 100% { opacity: 0.9; }
            50% { opacity: 1; }
          }
          .status-indicator {
            transition: all 0.2s ease;
            display: flex;
            align-items: center;
            gap: 4px;
            padding: 4px 8px;
            border-radius: 999px;
            font-size: 0.6rem;
            font-weight: 700;
            text-transform: uppercase;
            border: 1px solid;
            animation: modePulse 2s ease-in-out infinite;
          }
          .status-indicator:hover {
            transform: translateY(-1px);
            box-shadow: 0 4px 12px rgba(0,0,0,0.2);
          }
          .status-indicator.manual-active {
            background: var(--cyan-glow);
            color: var(--cyan);
            border-color: var(--cyan);
          }
          .status-indicator.agendado-active {
            background: #172554;
            color: #60a5fa;
            border-color: #1e40af;
          }
          .status-indicator.acompanha-active {
            background: #064e3b;
            color: #a7f3d0;
            border-color: #059669;
          }
          .status-indicator.fault {
            background: #450a0a;
            color: #fca5a5;
            border-color: #dc2626;
            animation: faultPulse 1s ease-in-out infinite;
          }
        `;
        document.head.appendChild(style);
      }

      function atualizarStatusIndicators() {
        const container = document.querySelector('.system-status');
        if (!container) return;

        const badges = [];

        // Indicador do MODO DE OPERAÇÃO ATUAL (sempre visível)
        const modoIcons = {
          'MANUAL': '✋',
          'AGENDADO': '📅',
          'ACOMPANHA_BOMBA': '🌀'
        };
        const modoLabels = {
          'MANUAL': 'MANUAL',
          'AGENDADO': 'AGENDADO',
          'ACOMPANHA_BOMBA': 'ACOMPANHA'
        };
        const modoClasses = {
          'MANUAL': 'manual-active',
          'AGENDADO': 'agendado-active',
          'ACOMPANHA_BOMBA': 'acompanha-active'
        };

        const modoAtual = modoUsuarioUI || 'ACOMPANHA_BOMBA';
        badges.push(`
          <div class="status-indicator ${modoClasses[modoAtual] || ''}">
            <span>${modoIcons[modoAtual] || '🌀'}</span>
            <span>${modoLabels[modoAtual] || 'ACOMPANHA'}</span>
          </div>
        `);

        // Indicador IONIZANDO - aparece em QUALQUER modo quando está ionizando
        // ionizandoUI é atualizado pelo polling em atualizarDados()
        if (typeof ionizandoUI === 'boolean' && ionizandoUI) {
          badges.push(`
            <div class="status-indicator manual-active" style="animation: none; background: var(--green); color: #020617; border-color: var(--green);">
              <span>●</span>
              <span>IONIZANDO</span>
            </div>
          `);
        }

        // Fault indicator
        const estadoAtual = document.getElementById('st-badge')?.textContent || '';
        if (estadoAtual === 'FALHA') {
          badges.push(`
            <div class="status-indicator fault">
              <span>⚠️</span>
              <span>FALHA</span>
            </div>
          `);
        }

        container.innerHTML = badges.join('');
      }

      // Update status indicators every 1 second (mais responsivo)
      setInterval(atualizarStatusIndicators, 1000);
      atualizarStatusIndicators();
    }

    // Initialize enhancements
    initManualButtonPressEffects();
    initStatusIndicators();

    // ========================================================================
    // MEDIÇÕES DE COBRE (INTERFACE SIMPLES PARA USUÁRIO COMUM)
    // ========================================================================
    let cuHistoricoVisivel = false;

    async function carregarStatusCobre() {
      try {
        const res = await fetch('/api/cobre/status', { cache: 'no-store' });
        if (!res.ok) return;
        const d = await res.json();

        const ppmEst = d.ppm_estimado !== undefined ? Number(d.ppm_estimado) : null;
        const elEst = document.getElementById('cu-ppm-estimado');
        const elStatus = document.getElementById('cu-status-texto');
        if (ppmEst !== null) {
          elEst.textContent = ppmEst.toFixed(2) + ' ppm';
          if (ppmEst < 0.20) {
            elStatus.textContent = '⚠️ Abaixo do ideal (0.20-0.40 ppm)';
            elStatus.style.color = '#f59e0b';
          } else if (ppmEst > 0.40) {
            elStatus.textContent = '⚠️ Acima do ideal (0.20-0.40 ppm)';
            elStatus.style.color = '#ef4444';
          } else {
            elStatus.textContent = '✅ Dentro da faixa ideal (0.20-0.40 ppm)';
            elStatus.style.color = '#10b981';
          }
        } else {
          elEst.textContent = '--.- ppm';
          elStatus.textContent = 'Volume da piscina não definido';
          elStatus.style.color = 'var(--muted)';
        }

        // Horas estimadas para atingir o alvo (0,30 ppm) — modelo Faraday a 100% de corrente
        const elHoras = document.getElementById('cu-horas-alvo');
        if (elHoras) {
          const vol = lerMilhar('inp-piscina-vol');
          if (ppmEst === null || !(vol > 0)) {
            elHoras.textContent = '-- h';
          } else if (ppmEst >= 0.30) {
            elHoras.textContent = '0,0 h';
          } else {
            const massa = ((0.30 - ppmEst) * vol) / 1000.0; // g de Cu (1 ppm = 1 mg/L)
            const horas = massa / 1.185;                    // Lei de Faraday a 1,0 A
            elHoras.textContent = horas.toFixed(1).replace('.', ',') + ' h';
          }
        }

        if (d.tem_medicao) {
          document.getElementById('cu-ultima-medicao').textContent = Number(d.ppm_ultima_medida).toFixed(2) + ' ppm';
          const dias = Number(d.dias_desde_medida || 0);
          if (dias < 1) {
            document.getElementById('cu-dias-medicao').textContent = 'Há menos de 1 dia';
          } else {
            document.getElementById('cu-dias-medicao').textContent = 'Há ' + dias.toFixed(1) + ' dias';
          }
        } else {
          document.getElementById('cu-ultima-medicao').textContent = '— ppm';
          document.getElementById('cu-dias-medicao').textContent = 'Nenhuma medição registrada';
        }

        const badge = document.getElementById('cu-status-badge');
        if (badge) {
          if (d.tem_medicao && ppmEst !== null && ppmEst >= 0.20 && ppmEst <= 0.40) {
            badge.textContent = 'OK';
            badge.style.background = '#064e3b';
            badge.style.color = '#6ee7b7';
            badge.style.borderColor = '#059669';
          } else if (!d.tem_medicao) {
            badge.textContent = 'SEM MEDIÇÃO';
            badge.style.background = '#451a03';
            badge.style.color = '#fde68a';
            badge.style.borderColor = '#d97706';
          } else {
            badge.textContent = 'ATENÇÃO';
            badge.style.background = '#451a03';
            badge.style.color = '#fde68a';
            badge.style.borderColor = '#d97706';
          }
        }
      } catch (e) {
        console.warn('[COBRE] Falha ao carregar status:', e);
      }
    }

    async function registrarMedicaoCobre() {
      const input = document.getElementById('inp-cu-medicao');
      const ppm = parseFloat(input.value);
      if (!(ppm >= 0 && ppm <= 5)) {
        exibirToast('Informe um valor válido (0 a 5 ppm).', 'aviso');
        return;
      }

      const btn = event?.target?.closest('button') || document.querySelector('button[onclick="registrarMedicaoCobre()"]');
      if (btn) {
        btn.disabled = true;
        btn.textContent = '⏳ Registrando...';
      }

      try {
        const res = await fetch('/api/cobre/registrar', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ ppm_medido: ppm })
        });
        if (!res.ok) throw new Error('HTTP ' + res.status);
        const d = await res.json();

        input.value = '';
        exibirToast('Medição registrada: ' + ppm.toFixed(2) + ' ppm. Modelo atualizado.', 'sucesso');
        await carregarStatusCobre();
      } catch (e) {
        console.error('[COBRE] Erro ao registrar:', e);
        exibirToast('Falha ao registrar medição.', 'erro');
      } finally {
        if (btn) {
          btn.disabled = false;
          btn.textContent = '📥 Registrar';
        }
      }
    }

    function toggleHistoricoCobre() {
      const box = document.getElementById('cu-historico-box');
      const btn = document.getElementById('btn-cu-historico');
      cuHistoricoVisivel = !cuHistoricoVisivel;
      box.style.display = cuHistoricoVisivel ? 'block' : 'none';
      if (cuHistoricoVisivel) {
        btn.textContent = '📋 Ocultar Histórico';
        carregarHistoricoCobre();
      } else {
        btn.textContent = '📋 Ver Histórico';
      }
    }

    async function carregarHistoricoCobre() {
      const lista = document.getElementById('cu-historico-lista');
      lista.textContent = 'Carregando...';
      try {
        const res = await fetch('/api/cobre/historico', { cache: 'no-store' });
        if (!res.ok) throw new Error('HTTP ' + res.status);
        const h = await res.json();
        if (!h || !h.length) {
          lista.textContent = 'Nenhuma medição registrada.';
          return;
        }
        lista.innerHTML = h.slice(-20).reverse().map(function(m) {
          const data = m.epoch > 0
            ? new Date(m.epoch * 1000).toLocaleString('pt-BR', { day: '2-digit', month: '2-digit', year: 'numeric', hour: '2-digit', minute: '2-digit' })
            : ('boot +' + Math.round(m.uptime_s || 0) + 's');
          const ppm = Number(m.ppm_medido || 0).toFixed(2);
          const est = Number(m.ppm_estimado || 0).toFixed(2);
          const massa = Number(m.massa_acum_g || 0).toFixed(2);
          return '<div style="margin-bottom:6px; padding:6px 8px; background:#0a0f1b; border-radius:6px; border:1px solid #1a2436;">'
            + '<div style="font-weight:700; color:#e2e8f0;">' + data + '</div>'
            + '<div style="font-size:0.6rem; color:#94a3b8; margin-top:2px;">'
            + 'Medido: <b>' + ppm + '</b> ppm | Modelo: ' + est + ' ppm | Cu acumulado: ' + massa + ' g'
            + '</div>'
            + '</div>';
        }).join('');
      } catch (e) {
        console.error('[COBRE] Erro ao carregar histórico:', e);
        lista.textContent = 'Falha ao carregar histórico.';
      }
    }

    carregarStatusCobre();
    setInterval(carregarStatusCobre, 30000);

    // =========================================================================
    // MODAL CUSTOMIZADO — substitui alert/confirm nativos (mobile-first, dark/light)
    // =========================================================================
    const $m = id => document.getElementById(id);
    let modalResolve = null;

    function modalShow({title = 'Atenção', message = '', type = 'alert', input = false, okText = 'OK', cancelText = 'Cancelar'}){
      return new Promise((resolve) => {
        modalResolve = resolve;
        const backdrop = $m('modal-backdrop');
        const box = $m('modal-box');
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

        // remover listeners antigos clonando os botões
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

static const char PAGE_INDEX_FIM[] PROGMEM = R"rawliteral(
</body>
</html>
)rawliteral";

#if FIRMWARE_ENGENHARIA
static const char PAGE_TESTE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
  <title>Engenharia - Ionizador Smart V1</title>
  <style>
    body { background: #090d16; color: #e2e8f0; font-family: sans-serif; padding: 12px; }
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
        // Não sobrescreve o valor do slider: comportamento idêntico à aba Manual.
        // O valor só é gravado no servidor quando o usuário clica em Iniciar.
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

static const char PAGE_INDEX_FIM[] PROGMEM = R"rawliteral(
</body>
</html>
)rawliteral";

#if FIRMWARE_ENGENHARIA
static const char PAGE_TESTE[] PROGMEM = R"rawliteral(
