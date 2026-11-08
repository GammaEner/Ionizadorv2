#pragma once

#include <Arduino.h>

// ============================================================================
// CSS: Componentes compartilhados (botões, switches, sliders, cards, banners,
// toasts, tabelas, abas, modo, status, rampa, janelas semanais, botão manual aprimorado)
// Compartilhado entre page_home.h e page_engineering.h
// ============================================================================

#define CSS_COMPONENTS R"rawliteral(
<style>
  .icon { display: inline-block; vertical-align: middle; flex-shrink: 0; }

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
  .modo-btn .modo-ico { line-height: 1; }
  .modo-btn .modo-ico .icon { width: 24px; height: 24px; }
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

  /* CAMPOS DE HORÁRIO DAS JANELAS SEMANAIS */
  .win-time-lbl { font-size: 0.6rem; color: var(--muted); display: block; margin-bottom: 3px; }
  .win-time-input {
    display: flex; align-items: center; justify-content: center; gap: 8px;
    width: 100%; min-height: 48px; padding: 8px 10px;
    background: var(--surface); border: 1px solid var(--border);
    border-radius: 10px; color: #f8fafc; font-family: monospace;
    font-size: 1.05rem; font-weight: 700;
  }
  .win-time-input span { color: var(--cyan); font-size: 1.2rem; }
  .time-picker-backdrop {
    position: fixed; inset: 0; z-index: 100002; display: none;
    align-items: center; justify-content: center; padding: 20px;
    background: rgba(2, 6, 23, 0.78);
  }
  .time-picker-backdrop.open { display: flex; }
  .time-picker-box {
    width: 100%; max-width: 360px; padding: 20px;
    background: var(--card); border: 1px solid var(--border);
    border-radius: 18px; box-shadow: 0 20px 50px rgba(0, 0, 0, 0.5);
  }
  .time-picker-box h3 { margin: 0 0 8px; color: var(--text); text-align: center; }
  .time-picker-preview {
    padding: 8px; color: #f8fafc; font-family: monospace;
    font-size: 2.4rem; font-weight: 700; text-align: center;
  }
  .time-picker-fields { display: grid; grid-template-columns: 1fr 1fr; gap: 12px; margin: 12px 0 20px; }
  .time-picker-fields label { color: var(--muted); font-size: 0.85rem; }
  .time-picker-fields label span { display: block; margin-bottom: 6px; }
  .time-picker-fields select {
    min-height: 52px; padding: 10px; color: #f8fafc; font-family: inherit;
    font-size: 1.05rem; font-weight: 600; color-scheme: dark;
  }
  .time-picker-actions { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; }
  .time-picker-actions button { min-height: 50px; border-radius: 12px; font-size: 1rem; }
  .time-picker-cancel { background: var(--surface); border: 1px solid var(--border); color: var(--text); }
  .time-picker-ok { background: var(--cyan); color: #06201f; }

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
  input[type=range] {
    -webkit-appearance: none;
    appearance: none;
    width: 100%;
    height: 24px;
    padding: 0;
    border: 0;
    border-radius: 0;
    background: transparent;
    cursor: pointer;
    outline: none;
  }
  input[type=range]::-webkit-slider-runnable-track {
    height: 8px;
    border: 0;
    border-radius: 999px;
    background: #52647e;
  }
  input[type=range]::-moz-range-track {
    height: 8px;
    border: 0;
    border-radius: 999px;
    background: #52647e;
  }
  input[type=range]::-webkit-slider-thumb {
    -webkit-appearance: none;
    appearance: none;
    width: 22px;
    height: 22px;
    margin-top: -7px;
    border: 0;
    border-radius: 50%;
    background: var(--cyan);
    cursor: pointer;
    box-shadow: 0 0 0 4px var(--cyan-glow);
  }
  input[type=range]::-moz-range-thumb {
    width: 22px;
    height: 22px;
    border: 0;
    border-radius: 50%;
    background: var(--cyan);
    cursor: pointer;
    box-shadow: 0 0 0 4px var(--cyan-glow);
  }
  input[type=range]:disabled { cursor: not-allowed; opacity: 0.55; }
  input[type=range]:focus-visible { outline: 2px solid var(--cyan); outline-offset: 3px; }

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
  .weekly-action-bar {
    position: sticky; top: 0; z-index: 20; display: grid;
    grid-template-columns: minmax(0, 1fr) minmax(0, 1fr);
    gap: 8px; padding: 8px 0; margin-bottom: 8px; background: var(--card);
  }
  .weekly-action-bar button {
    min-width: 0; min-height: 50px; margin: 0; padding: 8px 6px;
    font-size: 0.88rem; line-height: 1.2; white-space: normal;
  }
  .weekly-action-bar #btn-salvar-semanal { font-size: 0.9rem; }
  .weekly-copy-button { background: var(--surface); color: var(--cyan); border: 1px solid var(--border); }
  .win-item { background: #0a0f1b; border: 1px solid var(--border); border-radius: 8px; padding: 10px; margin-bottom: 8px; transition: border-color 0.2s; }
  .win-item.active-window { border-color: #0e7490; background: #0a1424; }
  .win-header { display: flex; justify-content: space-between; align-items: center; gap: 10px; }
  .win-summary { display: flex; flex: 1; min-width: 0; flex-direction: column; align-items: flex-start; gap: 4px; padding: 4px 0; background: transparent; color: var(--text); text-align: left; }
  .win-summary-title { font-size: 0.9rem; }
  .win-summary-meta { display: flex; align-items: center; gap: 8px; width: 100%; min-width: 0; font-size: 0.8rem; }
  .win-summary-time { color: var(--cyan); font-family: monospace; font-weight: 700; }
  .win-summary-state { color: var(--muted); }
  .win-summary-chevron { margin-left: auto; color: var(--muted); transition: transform 0.15s; }
  .win-item.expanded .win-summary-chevron { transform: rotate(180deg); }
  .win-details { display: none; padding-top: 10px; }
  .win-item.expanded .win-details { display: block; }
  .win-fields { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; align-items: center; margin-bottom: 8px; }
  .win-slider-box { background: #121927; border: 1px solid var(--border); border-radius: 6px; padding: 8px; }
  .win-slider-header { display: flex; justify-content: space-between; align-items: center; font-size: 0.7rem; font-weight: 700; margin-bottom: 4px; }
  .win-error { color: #fecaca; font-size: 0.8rem; font-weight: 600; margin-top: 8px; padding: 8px; background: #450a0a; border-radius: 8px; border: 1px solid #dc2626; }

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

  /* Shared visual system */
  .top {
    padding: 4px 2px 16px;
    margin-bottom: 16px;
    border-color: var(--border);
  }
  .title { font-size: 1.35rem; letter-spacing: -0.035em; }
  .top-sub {
    font-size: 0.94rem;
    line-height: 1.4;
    font-weight: 400;
    color: #d5deeb;
    gap: 8px;
  }
  .top-sub #top-modo-nome { color: #5eead4; }
  .top-dot { color: #94a3b8; }
  .badge { font-size: 0.72rem; padding: 5px 10px; }
  .modo-bar { gap: 10px; margin-bottom: 16px; }
  .modo-btn {
    min-height: 76px;
    gap: 7px;
    padding: 12px 8px;
    border-radius: 16px;
    background: var(--card);
    border-color: var(--border);
  }
  .modo-btn .modo-ico { font-size: 1.3rem; }
  .modo-btn { color: #d5deeb; }
  .modo-btn .modo-txt { font-size: 0.92rem; font-weight: 500; line-height: 1.25; }
  .modo-btn.active { background: #0e625f; color: #f0fdfa; border-color: var(--cyan); box-shadow: none; }
  .modo-hint { font-size: 0.88rem; letter-spacing: 0; margin-bottom: 8px; }
  .status-op-box, .banner, .section-box, .card, .win-item, .ramp-bar-box {
    border-radius: 16px;
  }
  .status-op-box { background: var(--card); padding: 12px 16px; margin-bottom: 14px; }
  .status-op-text { font-size: 0.9rem; }
  .status-op-detail { font-size: 0.78rem; }
  .banner { padding: 14px 16px; font-size: 0.86rem; line-height: 1.5; }
  .section-box {
    background: var(--card);
    border-color: var(--border);
    padding: 18px;
    margin-bottom: 14px;
    font-size: 0.9rem;
  }
  .section-title {
    font-size: 1rem;
    font-weight: 500;
    letter-spacing: 0.025em;
    margin-bottom: 12px;
  }
  .clock-info .row > span {
    color: var(--text);
    font-size: 0.9rem;
    font-weight: 600;
  }
  .clock-info .row > strong {
    color: #fff;
    font-size: 0.9rem;
    font-weight: 700;
    line-height: 1.35;
    text-align: right;
    overflow-wrap: anywhere;
  }
  .section-box p { font-size: 0.82rem !important; line-height: 1.55; }
  .row { gap: 12px; }
  button { font-size: 0.88rem; }
  button:focus-visible, input:focus-visible, select:focus-visible {
    outline: 2px solid var(--cyan);
    outline-offset: 2px;
  }
  button:disabled { cursor: not-allowed; }
  .btn-act { min-height: 48px; border-radius: 12px; }
  .control-action {
    display: inline-flex;
    align-items: center;
    justify-content: center;
    gap: 10px;
    min-height: 56px;
    padding: 12px 16px;
    border-radius: 18px;
    font-size: 1.05rem;
    font-weight: 600;
    line-height: 1.2;
  }
  .control-action .control-icon {
    display: inline-flex;
    align-items: center;
    justify-content: center;
    min-width: 1.1em;
    line-height: 1;
  }
  .control-action:disabled { opacity: 1; }
  .control-action.btn-start:disabled {
    background: #008f68;
    color: #e6fffa;
    opacity: 0.72;
  }
  .control-action.btn-stop { background: #223047; color: #b0bfd3; border-color: #223047; }
  .control-action.btn-stop:disabled { color: #7f8da2; opacity: 0.72; }
  .control-action.btn-stop:not(:disabled) {
    background: #b91c1c;
    color: #fff1f2;
    border-color: #ef4444;
    box-shadow: 0 4px 14px rgba(239, 68, 68, 0.4);
  }
  .control-action.btn-stop:not(:disabled):hover {
    background: #dc2626;
    box-shadow: 0 5px 16px rgba(239, 68, 68, 0.48);
  }
  .btn-start.manual-on { background: var(--cyan); box-shadow: 0 4px 14px #14b8a633; }
  .btn-start.manual-on:hover { background: #0d9488; box-shadow: 0 5px 16px #14b8a644; }
  .control-action.btn-start.manual-on,
  .control-action.btn-start.manual-on:hover,
  .control-action.btn-start.manual-on:active {
    background: #344357;
    color: #cbd5e1;
    border-color: #475569;
    box-shadow: none;
    transform: none;
  }
  .control-action.btn-start.manual-on.press-effect { animation: none; }
  .slider-header { font-size: 0.88rem; }
  .ramp-bar-box { background: var(--surface); padding: 12px; }
  .ramp-progress { background: #293a52; height: 9px; }
  input[type=range]::-webkit-slider-runnable-track,
  input[type=range]::-moz-range-track { background: #52647e; }
  input[type="number"], input[type="text"], input[type="time"], select {
    background: var(--surface);
    border-color: var(--border);
    border-radius: 10px;
    font-family: inherit;
    font-size: 0.88rem;
    min-height: 42px;
  }
  .day-tab, .nav-tab, .ppm-tab { border-radius: 10px; }
  .nav-tab { padding: 10px 14px; font-size: 0.88rem; }
  .nav-tab.active { background: #0e625f; color: #e6fffb; border-color: var(--cyan); box-shadow: none; }
  .day-tab { font-size: 0.84rem; font-weight: 500; }
  .day-tab.active { background: #0e625f; color: #e6fffb; border-color: var(--cyan); }
  .ppm-tab { font-size: 0.84rem; font-weight: 500; }
  .card-label { font-size: 0.84rem; }
  .win-time-lbl { font-size: 0.84rem; }
  .win-slider-header { font-size: 0.84rem; }
  table { font-size: 0.82rem; }
  .win-item { background: var(--surface); padding: 12px; }
  .win-slider-box { background: var(--card); border-radius: 10px; }
  .ppm-tab.active { background: #0e625f; border-color: var(--cyan); color: #e6fffb; }
  @media (max-width: 600px) {
    .top { align-items: flex-start; }
    .modo-btn { min-height: 72px; }
    .section-box { padding: 15px; }
  }
  .modo-hint {
    font-weight: 400;
    color: #d5deeb;
    text-transform: none;
  }
  .status-op-text { font-weight: 500; }
  .status-op-detail { color: #c1ccdc; }
  .section-title { font-weight: 600; }
  .section-box, .box { color: #e4eaf2; }
  .section-box .row > span, .box .row > span {
    color: #d5deeb;
    font-size: 0.9rem !important;
    font-weight: 400;
  }
  .section-box .row > strong, .box .row > strong {
    font-size: 0.9rem !important;
    font-weight: 500;
  }
  .section-box p, .box p {
    font-size: 0.88rem !important;
    font-weight: 400;
    line-height: 1.55;
    color: #c1ccdc;
  }
  .section-box .det, .box .det {
    font-size: 0.84rem;
    font-weight: 400;
    color: #c1ccdc;
  }
  .nav-tab, .day-tab, .ppm-tab { font-weight: 500; }
  .btn-act, button.act, .btn-mini { font-weight: 600; }
  .badge, .chip { font-weight: 600; }
  .win-time-lbl { color: #c1ccdc; font-size: 0.78rem; }
  .win-slider-header { font-weight: 500; }
  .card-label { color: #c1ccdc; font-weight: 500; }
</style>
)rawliteral"
