#pragma once

#include <Arduino.h>

// ============================================================================
// CSS: Componentes compartilhados (botões, switches, sliders, cards, banners,
// toasts, tabelas, abas, modo, status, rampa, janelas semanais, botão manual aprimorado)
// Compartilhado entre page_home.h e page_engineering.h
// ============================================================================

static const char CSS_COMPONENTS[] PROGMEM = R"rawliteral(
<style>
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
)rawliteral";
