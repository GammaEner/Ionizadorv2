#pragma once

#include <Arduino.h>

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
        // placeholder para evitar truncamento - conteúdo completo deve ser sincronizado com index.html
      }
    })
  </script>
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
  </style>
</head>
<body>
  <div style="display:flex; justify-content:space-between; align-items:center; margin-bottom:12px;">
    <h2>Engenharia 🛠️</h2>
    <a href="/">← Voltar ao Painel</a>
  </div>
  <div class="box">
    <h3>Resistência da Célula por Polaridade (Engenharia)</h3>
    <p class="det" style="margin-bottom:8px;">R = V/I por polaridade, com EMA independente e delta entre polaridades para avaliar desgaste assimétrico dos eletrodos.</p>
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
  </div>
  <script>
    const $ = id => document.getElementById(id);
    async function salvarResistencia(padrao){
      let corpo = padrao ? {padrao_fabrica: true} : {
        alpha_media: parseFloat($('res-alpha').value)||0,
        limiar_div: parseFloat($('res-limiar-div').value)||0,
        limiar_delta_pol: parseFloat($('res-limiar-delta-pol').value)||0,
        tempo_calib_h: parseFloat($('res-tempo-calib-h').value)||0
      };
      await fetch('/api/eng/resistencia', {method:'POST', headers:{'Content-Type':'application/json'}, body: JSON.stringify(corpo)});
    }
    async function resetarReferenciaEng(){
      await fetch('/api/eng/reset_resistencia', {method:'POST'});
    }
  </script>
</body>
</html>
)rawliteral";
#endif
