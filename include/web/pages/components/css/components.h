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
  .badge { font-size: 0.65rem; font-weight: 700; text-transform: uppercase; padding: 3px 8px; border-radius: 999px; background: var(--success-bg); color: var(--success-text); border: 1px solid var(--success-border); white-space: nowrap; }
  .top-mode-badge {
    max-width: 46vw; white-space: normal; text-align: center;
    background: var(--accent-gradient); color: #fff; border-color: var(--accent);
  }

  /* CORES DINÂMICAS DO INDICADOR DE CONEXÃO */
  .conn-ok { background: var(--success-bg) !important; color: var(--success-text) !important; border: 1px solid var(--success-border) !important; }
  .conn-warn { background: var(--warning-bg) !important; color: var(--warning-text) !important; border: 1px solid var(--warning-border) !important; }
  .conn-err { background: var(--danger-bg) !important; color: var(--danger-text) !important; border: 1px solid var(--danger-border) !important; }

  /* TOPBAR: SUBTÍTULO (DIA/HORA + MODO) */
  .top-sub { display: flex; align-items: center; gap: 6px; font-size: 0.68rem; color: var(--muted); font-weight: 600; }
  .theme-toggle {
    display: inline-flex; align-items: center; justify-content: center; gap: 6px;
    min-height: 36px; padding: 6px 10px; border-radius: 9px;
    background: var(--surface-muted); color: var(--accent-text);
    border: 1px solid var(--border); font-size: 0.72rem; font-weight: 700;
    white-space: nowrap;
  }
  .theme-toggle:hover { background: var(--card-raised); }
  .page-header-actions { display: flex; align-items: center; gap: 12px; }
  .theme-footer { display: flex; justify-content: center; padding: 18px 0 8px; margin-top: 16px; border-top: 1px solid var(--border); }
  .theme-footer .theme-toggle { min-width: 104px; }

  /* ÍCONE DE SINAL WI-FI (ESTILO CELULAR, 4 BARRAS) */
  .wifi-signal { position: relative; display: block; width: 32px; height: 26px; padding: 0; transition: opacity 0.2s; }
  .wifi-signal .bar { position: absolute; left: 50%; bottom: 0; display: block; border: 2px solid var(--border); border-bottom: 0; border-radius: 50% 50% 0 0; background: transparent; transform: translateX(-50%); }
  .wifi-signal .bar.b1 { width: 5px; height: 5px; border: 0; border-radius: 50%; background: var(--border); }
  .wifi-signal .bar.b2 { width: 13px; height: 9px; }
  .wifi-signal .bar.b3 { width: 21px; height: 15px; }
  .wifi-signal .bar.b4 { width: 29px; height: 22px; }
  .wifi-signal .bar.on { border-color: var(--cyan); background: transparent; box-shadow: 0 0 4px var(--cyan-glow); }
  .wifi-signal .bar.b1.on { background: var(--cyan); }
  .wifi-signal.stale .bar.on { border-color: var(--red); background: transparent; box-shadow: none; }
  .wifi-signal.stale .bar.b1.on { background: var(--red); }

  /* SELETOR DE MODO DE OPERAÇÃO (LINHA DESTACADA) */
  .modo-bar { display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 6px; margin-bottom: 12px; }
  .modo-btn { display: flex; flex-direction: column; align-items: center; justify-content: center; gap: 3px;
    padding: 9px 4px; border-radius: 12px; background: var(--card); border: 1px solid var(--border);
    color: var(--muted); cursor: pointer; transition: 0.15s; }
  .modo-btn .modo-ico { line-height: 1; }
  .modo-btn .modo-ico .icon { width: 24px; height: 24px; }
  .modo-btn .modo-txt { font-size: 0.62rem; font-weight: 700; text-align: center; }
  .modo-btn.active { background: var(--accent-gradient); color: #fff; border-color: var(--accent); box-shadow: 0 0 14px var(--accent-glow); }
  .modo-btn:active { transform: scale(0.97); }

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
    border-color: var(--accent);
    box-shadow: 0 0 12px var(--accent-glow);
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
  .status-op-state {
    display: inline-flex;
    align-items: center;
    min-height: 24px;
    padding: 3px 8px;
    border-radius: 999px;
    background: var(--surface-muted);
    border: 1px solid var(--border);
    color: var(--text);
    font-size: 0.68rem;
    font-weight: 800;
    letter-spacing: 0.03em;
  }
  .status-op-box.ionizando .status-op-state {
    background: var(--accent-gradient);
    border-color: var(--accent);
    color: #fff;
  }
  .status-op-box.status-fault .status-op-state {
    background: var(--danger-bg);
    border-color: var(--danger-border);
    color: var(--danger-text);
  }
  .status-op-text {
    flex: 1;
    min-width: 120px;
    font-size: 0.75rem;
    font-weight: 700;
    color: var(--text);
  }
  .status-op-detail {
    flex: 1 1 100%;
    min-width: 0;
    font-size: 0.65rem;
    color: var(--muted);
    font-family: monospace;
    white-space: normal;
    overflow-wrap: anywhere;
  }
  .status-op-box.ionizando .status-op-text { color: var(--accent-text); }
  .status-op-box.ionizando .status-op-detail { color: var(--accent-text); }

  /* CAMPOS DE HORÁRIO DAS JANELAS SEMANAIS */
  .win-time-lbl { font-size: 0.88rem; color: var(--muted); display: block; margin-bottom: 4px; }
  .win-time-input {
    display: flex; align-items: center; justify-content: center; gap: 8px;
    width: 100%; min-height: 48px; padding: 8px 10px;
    background: var(--surface); border: 1px solid var(--border);
    border-radius: 10px; color: var(--text); font-family: monospace;
    font-size: 1.05rem; font-weight: 700;
  }
  .win-time-input span { color: var(--cyan); font-size: 1.2rem; }
  .time-picker-backdrop {
    position: fixed; inset: 0; z-index: 100002; display: none;
    align-items: center; justify-content: center; padding: 20px;
    background: var(--overlay);
  }
  .time-picker-backdrop.open { display: flex; }
  .time-picker-box {
    width: 100%; max-width: 360px; padding: 20px;
    background: var(--card); border: 1px solid var(--border);
    border-radius: 18px; box-shadow: 0 20px 50px var(--shadow);
  }
  .time-picker-box h3 { margin: 0 0 8px; color: var(--text); text-align: center; }
  .time-picker-preview {
    padding: 8px; color: var(--text); font-family: monospace;
    font-size: 2.4rem; font-weight: 700; text-align: center;
  }
  .time-picker-fields { display: grid; grid-template-columns: 1fr 1fr; gap: 12px; margin: 12px 0 20px; }
  .time-picker-fields label { color: var(--muted); font-size: 0.85rem; }
  .time-picker-fields label span { display: block; margin-bottom: 6px; }
  .time-picker-fields select {
    min-height: 52px; padding: 10px; color: var(--text); font-family: inherit;
    font-size: 1.05rem; font-weight: 600;
  }
  .time-picker-actions { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; }
  .time-picker-actions button { min-height: 50px; border-radius: 12px; font-size: 1rem; }
  .time-picker-cancel { background: var(--surface); border: 1px solid var(--border); color: var(--text); }
  .time-picker-ok { background: var(--accent-gradient); color: #fff; }

  /* NAVEGAÇÃO DE ABAS */
  .nav-tabs { position: sticky; top: 0; z-index: 30; display: flex; gap: 4px; overflow-x: auto; margin-bottom: 12px; padding: 8px 0; border-bottom: 1px solid var(--border); background: var(--bg); }
  .nav-tab { padding: 8px 12px; font-size: 0.75rem; font-weight: 700; border-radius: 8px; background: var(--card); color: var(--muted); border: 1px solid var(--border); white-space: nowrap; cursor: pointer; }
  .nav-tab.active { background: var(--accent-gradient); color: #fff; border-color: var(--accent); box-shadow: 0 0 10px var(--accent-glow); }

  .tab-content { display: none; }
  .tab-content.active { display: block; }
  #tab-configuracao.active { display: flex; flex-direction: column; }
  #tab-configuracao .config-card-hours { order: 1; }
  #tab-configuracao .config-card-volume { order: 2; }
  #tab-configuracao .config-card-peripherals { order: 3; }
  #tab-configuracao .config-card-wifi { order: 4; }
  #tab-configuracao .config-card-copper { order: 5; }
  #tab-configuracao .config-card-calculadora { order: 6; }
  #tab-configuracao .config-card-electrodes { order: 7; }
  #tab-configuracao .config-card-clock { order: 8; }
  #tab-configuracao .config-card-ap { order: 9; }

  /* BANNERS */
  .banner { padding: 10px; border-radius: 10px; font-size: 0.75rem; margin-bottom: 10px; display: none; line-height: 1.35; }
  .banner.alert { background: var(--warning-bg); border: 1px solid var(--warning-border); color: var(--warning-text); }
  .banner.warn { background: var(--danger-bg); border: 1px solid var(--danger-border); color: var(--danger-text); }
  .banner.info { background: var(--info-bg); border: 1px solid var(--info-border); color: var(--info-text); }
  .banner.choque { background: var(--purple-bg); border: 1px solid var(--purple); color: var(--purple-text); display: none; }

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
  .btn-start { background: var(--accent-gradient); color: #fff; }
  .btn-start.manual-on { background: var(--accent-gradient); color: #fff; box-shadow: 0 0 14px var(--accent-glow); }
  .btn-stop { background: var(--surface-muted); color: var(--text); border: 1px solid var(--border); }
  .btn-reset { background: var(--amber); color: #111827; }
  .btn-choque-start { background: linear-gradient(135deg, #a855f7, #7c3aed); color: #fff; box-shadow: 0 0 12px rgba(168,85,247,0.35); }
  .btn-choque-stop {
    background: var(--stop-gradient);
    border: 1px solid var(--stop-border);
    color: var(--stop-text);
    box-shadow: 0 3px 10px rgba(153, 85, 90, 0.18);
  }
  .btn-export { background: var(--surface); color: var(--accent-text); border: 1px solid var(--accent); padding: 8px 12px; font-size: 0.75rem; border-radius: 8px; display: inline-flex; align-items: center; gap: 6px; }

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
    background: var(--track);
  }
  input[type=range]::-moz-range-track {
    height: 8px;
    border: 0;
    border-radius: 999px;
    background: var(--track);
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

  .ramp-bar-box { background: var(--surface-deep); border: 1px solid var(--border); border-radius: 8px; padding: 8px; margin-top: 8px; }
  .ramp-progress { height: 8px; background: var(--surface-muted); border-radius: 999px; overflow: hidden; margin-top: 4px; }
  .ramp-fill { height: 100%; background: var(--accent-gradient); width: 0%; transition: width 0.1s; }

  /* SWITCH */
  .switch { position: relative; width: 38px; height: 22px; display: inline-block; flex-shrink: 0; }
  .switch input { opacity: 0; width: 0; height: 0; }
  .slider { position: absolute; cursor: pointer; top: 0; left: 0; right: 0; bottom: 0; background: var(--border); transition: .2s; border-radius: 22px; }
  .slider:before { position: absolute; content: ""; height: 16px; width: 16px; left: 3px; bottom: 3px; background: white; transition: .2s; border-radius: 50%; }
  input:checked + .slider { background: var(--cyan); }
  input:checked + .slider:before { transform: translateX(16px); }

  /* PILHAS DE FASE PPM */
  .ppm-tabs { display: grid; grid-template-columns: 1fr 1fr; gap: 6px; margin-bottom: 10px; }
  .ppm-tab { padding: 8px; text-align: center; border-radius: 8px; background: var(--surface-deep); border: 1px solid var(--border); color: var(--muted); cursor: pointer; font-weight: 700; font-size: 0.72rem; }
  .ppm-tab.active { background: var(--accent-gradient); border-color: var(--accent); color: #fff; }

  /* CAMPOS NUMÉRICOS E DE HORAS */
  input[type="number"], input[type="text"], input[type="time"], select {
    background: var(--surface-deep); border: 1px solid var(--border); color: var(--text); border-radius: 6px; padding: 6px 8px; font-size: 0.75rem; width: 100%; font-family: monospace;
  }

  /* JANELAS SEMANAIS */
  .day-tabs { display: flex; gap: 4px; overflow-x: auto; margin-bottom: 10px; padding-bottom: 4px; }
  .day-tab { padding: 6px 10px; font-size: 0.7rem; font-weight: 800; border-radius: 6px; background: var(--surface-deep); color: var(--muted); border: 1px solid var(--border); white-space: nowrap; }
  .day-tab.active { background: var(--accent-gradient); color: #fff; border-color: var(--accent); }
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
  .win-item { background: var(--surface-deep); border: 1px solid var(--border); border-radius: 8px; padding: 10px; margin-bottom: 8px; transition: border-color 0.2s; }
  .win-item.active-window { border-color: var(--accent); background: var(--info-bg); }
  .win-header { display: flex; justify-content: space-between; align-items: center; gap: 10px; }
  .win-summary { display: flex; flex: 1; min-width: 0; flex-direction: column; align-items: flex-start; gap: 4px; padding: 4px 0; background: transparent; color: var(--text); text-align: left; }
  .win-summary-title { font-size: 1rem; }
  .win-summary-meta { display: flex; align-items: center; gap: 8px; width: 100%; min-width: 0; font-size: 0.88rem; }
  .win-summary-time { color: var(--cyan); font-family: monospace; font-weight: 700; }
  .win-summary-state { color: var(--muted); }
  .win-summary-chevron {
    display: inline-flex; align-items: center; justify-content: center;
    width: 28px; height: 28px; margin-left: auto; flex: 0 0 28px;
    color: var(--cyan); background: var(--surface); border: 1px solid var(--border);
    border-radius: 9px; transition: transform 0.18s, background 0.18s;
  }
  .win-summary-chevron .icon { width: 18px; height: 18px; }
  .win-item.expanded .win-summary-chevron { transform: rotate(180deg); }
  .win-details { display: none; padding-top: 10px; }
  .win-item.expanded .win-details { display: block; }
  .win-fields { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; align-items: center; margin-bottom: 8px; }
  .win-slider-box { background: var(--surface-alt); border: 1px solid var(--border); border-radius: 6px; padding: 8px; }
  .win-slider-header { display: flex; justify-content: space-between; align-items: center; font-size: 0.88rem; font-weight: 700; margin-bottom: 4px; }
  .win-pump-switch {
    grid-column: 1 / -1; display: flex; align-items: center; gap: 10px;
    width: 100%; min-width: 0; padding: 8px 10px;
    background: var(--surface); border: 1px solid var(--border); border-radius: 10px;
  }
  .win-pump-label {
    flex: 1; min-width: 0; color: var(--text); font-size: 0.88rem; line-height: 1.35;
    overflow-wrap: anywhere;
  }
  .win-error { color: var(--danger-text); font-size: 0.8rem; font-weight: 600; margin-top: 8px; padding: 8px; background: var(--danger-bg); border-radius: 8px; border: 1px solid var(--danger-border); }

  /* AUDITORIA */
  .audit-table-box { overflow-x: auto; margin-top: 8px; }
  table { width: 100%; border-collapse: collapse; font-size: 0.65rem; font-family: monospace; }
  th { text-align: left; color: var(--muted); border-bottom: 1px solid var(--border); padding: 6px 4px; }
  td { padding: 6px 4px; border-bottom: 1px solid var(--table-border); white-space: nowrap; }

  /* BOTÃO PERMANENTE DE TESTE */
  .btn-perm-lock { padding: 12px; border-radius: 10px; font-weight: 800; font-size: 0.85rem; width: 100%; margin-bottom: 10px; }
  .lock-active { background: var(--warning-bg); color: var(--warning-text); border: 2px solid var(--warning-border); }
  .lock-unlocked { background: var(--success-bg); color: var(--success-text); border: 2px solid var(--success-border); }

  /* ENHANCED MANUAL BUTTON - PRESS STATE ANIMATIONS */
  .btn-start.manual-on {
      background: var(--green-gradient);
      color: var(--success-text);
      box-shadow: 0 0 14px var(--accent-glow);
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
      box-shadow: 0 0 8px var(--accent-glow);
  }

  .btn-start.manual-on:hover {
      opacity: 0.9;
      transform: translateY(-2px);
      box-shadow: 0 0 20px var(--accent-glow);
      background: var(--green-gradient);
  }

  @keyframes buttonPressFadeIn {
      0% { opacity: 0.7; transform: scale(0.95) translateY(5px); box-shadow: 0 0 8px var(--accent-glow); }
      50% { opacity: 1; transform: scale(1.02) translateY(-2px); box-shadow: 0 0 20px var(--accent-glow); }
      100% { opacity: 1; transform: scale(1) translateY(0); box-shadow: 0 0 14px var(--accent-glow); }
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
  .toast-ok { background: var(--success-bg); border: 1px solid var(--success-border); color: var(--success-text); }
  .toast-err { background: var(--danger-bg); border: 1px solid var(--danger-border); color: var(--danger-text); }
  .toast-warn { background: var(--warning-bg); border: 1px solid var(--warning-border); color: var(--warning-text); }
  .toast-info { background: var(--info-bg); border: 1px solid var(--info-border); color: var(--info-text); }

  /* Shared visual system */
  .zion-header { position: relative; isolation: isolate; padding: 12px 2px 12px; margin-bottom: 20px; border-bottom: 1px solid var(--border); }
  .zion-header-wave { position: absolute; z-index: 0; top: -12px; left: 50%; width: 100vw; height: 152px; transform: translateX(-50%); pointer-events: none; }
  .zion-header-wave-mobile { display: none; }
  :root[data-theme="light"] .zion-header-wave { opacity: 0.22; }
  .zion-header-main, .zion-header-meta { position: relative; z-index: 1; }
  .zion-header-main.top { min-height: 88px; padding: 0; margin: 0; border: 0; }
  .brand-lockup { display: flex; min-width: 0; align-items: center; gap: 0; }
  .brand-logo { display: block; width: 342px; max-width: none; height: auto; flex: 0 0 auto; margin-right: -86px; transform: translateX(-40px); }
  .brand-divider { width: 1px; height: 56px; margin: 0 42px 0 12px; background: var(--accent-text); }
  .brand-copy { min-width: 0; }
  .title { font-size: clamp(1.35rem, 2vw, 1.9rem); letter-spacing: -0.035em; }
  .brand-tagline { color: var(--accent-text); font-size: 1.05rem; line-height: 1.35; }
  .zion-header-meta { display: flex; align-items: center; gap: 18px; padding: 10px 4px 0; }
  .top-sub {
    font-size: 1.15rem;
    line-height: 1.4;
    font-weight: 700;
    color: var(--text);
    gap: 12px;
  }
  .badge { font-size: 0.82rem; padding: 7px 13px; }
  .badge-col { flex-direction: row; align-items: center; gap: 18px; }
  .top-mode-badge { display: inline-flex; align-items: center; }
  .top-mode-badge::before { content: ""; width: 9px; height: 9px; flex: 0 0 9px; margin-right: 8px; border-radius: 50%; background: var(--green); box-shadow: 0 0 8px rgba(16,185,129,0.55); }
  .header-settings { display: inline-flex; align-items: center; justify-content: center; width: 48px; height: 48px; flex: 0 0 48px; border: 1px solid var(--border); border-radius: 50%; background: rgba(11,41,69,0.72); color: var(--text-soft); cursor: pointer; }
  .header-settings:hover { background: var(--card-raised); color: var(--cyan); }
  .header-settings .icon { width: 23px; height: 23px; }
  .top-sub .icon { width: 27px; height: 27px; color: var(--accent-text); }
  .zion-header-meta .theme-toggle { min-height: 44px; padding: 8px 16px; border-radius: 999px; font-size: 1rem; }
  .header-help { display: inline-flex; width: 30px; height: 30px; flex: 0 0 30px; align-items: center; justify-content: center; border: 0; background: transparent; color: var(--muted); cursor: pointer; }
  .header-help:hover { color: var(--cyan); }
  .header-help .icon { width: 20px; height: 20px; }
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
  .modo-btn { color: var(--text-soft); }
  .modo-btn .modo-txt { font-size: 0.92rem; font-weight: 500; line-height: 1.25; }
  .modo-btn.active { background: var(--accent-gradient); color: #fff; border-color: #00B9E8; box-shadow: 0 0 14px var(--accent-glow); }
  .status-op-box, .banner, .section-box, .card, .win-item, .ramp-bar-box {
    border-radius: 16px;
  }
  .status-op-box { background: linear-gradient(110deg, var(--card), var(--surface)); padding: 14px 18px; margin: 8px 0 14px; border-color: var(--accent); }
  .status-op-icon { color: var(--cyan); }
  .status-op-state { min-height: 32px; padding: 5px 12px; font-size: 0.76rem; }
  .status-op-text { font-size: 1rem; }
  .status-op-detail { font-size: 0.78rem; }
  .banner { padding: 14px 16px; font-size: 0.86rem; line-height: 1.5; }
  .section-box {
    background: var(--card);
    border-color: var(--border);
    padding: 18px;
    margin-bottom: 14px;
    font-size: 0.9rem;
    box-shadow: 0 8px 24px rgba(0, 0, 0, 0.12);
  }
  .section-title {
    font-size: 1rem;
    font-weight: 700;
    letter-spacing: 0.025em;
    margin-bottom: 12px;
    color: var(--accent-text);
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
    min-height: 60px;
    padding: 12px 16px;
    border-radius: 18px;
    font-size: 1rem;
    font-weight: 700;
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
  .control-action.btn-aux {
    background: linear-gradient(135deg, #16466C, #245D84);
    color: #fff;
    border: 1px solid #4B83A7;
  }
  .control-action.btn-aux.bomba-on {
    background: var(--surface-muted);
    color: var(--text);
    border-color: var(--accent);
    box-shadow: 0 0 0 1px var(--accent-glow);
  }
  .control-action.btn-aux.bomba-on:hover {
    background: var(--card-raised);
  }
  .control-action.btn-start:disabled {
    background: var(--accent-gradient);
    color: #fff;
    opacity: 0.72;
  }
  .control-action.btn-stop { background: var(--surface-muted); color: var(--muted); border-color: var(--border); }
  .control-action.btn-stop:disabled { color: var(--muted); opacity: 0.72; }
  .control-action.btn-stop:not(:disabled) {
    background: var(--stop-gradient);
    color: var(--stop-text);
    border-color: var(--stop-border);
    box-shadow: 0 3px 10px rgba(153, 85, 90, 0.2);
  }
  .control-action.btn-stop:not(:disabled):hover {
    background: var(--stop-gradient-hover);
    box-shadow: 0 4px 12px rgba(153, 85, 90, 0.28);
  }
  .btn-start.manual-on { background: var(--accent-gradient); box-shadow: 0 4px 14px var(--accent-glow); }
  .btn-start.manual-on:hover { background: var(--accent-gradient); box-shadow: 0 5px 16px var(--accent-glow); }
  .control-action.btn-start.manual-on,
  .control-action.btn-start.manual-on:hover,
  .control-action.btn-start.manual-on:active {
    background: var(--stop-gradient);
    color: var(--stop-text);
    border: 1px solid var(--stop-border);
    box-shadow: 0 3px 10px rgba(153, 85, 90, 0.2);
    transform: none;
  }
  .control-action.btn-start.manual-on.press-effect { animation: none; }
  .slider-header { font-size: 0.88rem; }
  .ramp-bar-box { background: var(--surface); padding: 12px; }
  .ramp-progress { background: var(--surface-muted); height: 9px; }
  input[type=range]::-webkit-slider-runnable-track,
  input[type=range]::-moz-range-track { background: var(--track); }
  input[type="number"], input[type="text"], input[type="time"], select {
    background: var(--surface);
    border-color: var(--border);
    border-radius: 10px;
    font-family: inherit;
    font-size: 0.88rem;
    min-height: 42px;
  }
  .day-tab, .nav-tab, .ppm-tab { border-radius: 10px; }
  .nav-tabs { border-bottom-color: var(--accent); }
  .nav-tab { padding: 10px 14px; font-size: 0.88rem; }
  .nav-tab.active { background: var(--accent-gradient); color: #fff; border-color: #00B9E8; box-shadow: inset 0 -3px 0 #00B9E8, 0 0 14px var(--accent-glow); }
  .day-tab { font-size: 0.84rem; font-weight: 500; }
  .day-tab.active { background: var(--accent-gradient); color: #fff; border-color: var(--accent); }
  .ppm-tab { font-size: 0.84rem; font-weight: 500; }
  .card-label { font-size: 0.84rem; }
  .win-time-lbl { font-size: 0.84rem; }
  .win-slider-header { font-size: 0.84rem; }
  table { font-size: 0.82rem; }
  .win-item { background: var(--surface); padding: 12px; }
  .win-slider-box { background: var(--card); border-radius: 10px; }
  .ppm-tab.active { background: var(--accent-gradient); border-color: var(--accent); color: #fff; }
  @media (max-width: 900px) {
    .zion-header-main.top { flex-wrap: wrap; gap: 10px; }
    .badge-col { width: 100%; justify-content: flex-end; }
    .brand-logo { width: 220px; max-width: 32vw; margin-right: 0; transform: none; }
    .brand-divider { margin-right: 24px; }
  }
  @media (max-width: 600px) {
    .zion-header { padding: 8px 2px 12px; margin-bottom: 16px; }
    .zion-header-wave { top: -8px; height: 140px; }
    .zion-header-wave-desktop { display: none; }
    .zion-header-wave-mobile { display: block; }
    .zion-header-main.top { align-items: flex-start; flex-wrap: wrap; gap: 10px; }
    .brand-lockup { align-items: center; }
    .brand-logo { width: 150px; max-width: 38vw; margin-right: 0; transform: none; }
    .brand-divider { height: 42px; margin: 0 10px 0 6px; }
    .title { font-size: 1.12rem; }
    .brand-tagline { font-size: 0.72rem; }
    .badge-col { width: 100%; max-width: none; justify-content: flex-end; gap: 12px; }
    .header-settings { width: 38px; height: 38px; flex-basis: 38px; }
    .top-mode-badge { white-space: normal; }
    .zion-header-meta { gap: 12px; padding: 10px 2px 0; }
    .top-sub { font-size: 1rem; gap: 8px; }
    .top-sub .icon { width: 23px; height: 23px; }
    .zion-header-meta .theme-toggle { min-height: 38px; padding: 6px 11px; font-size: 0.82rem; }
    .header-help { width: 26px; height: 30px; flex-basis: 26px; }
    .modo-btn { min-height: 72px; }
    .section-box { padding: 15px; }
    .nav-tabs { display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 6px; overflow: visible; }
    .nav-tab { min-height: 44px; padding: 7px 5px; font-size: 0.76rem; }
    .manual-control-actions { grid-template-columns: 1fr !important; }
    .control-action { min-height: 54px; }
  }
  .status-op-text { font-weight: 500; }
  .status-op-detail { color: var(--text-subtle); }
  .section-title { font-weight: 600; }
  .section-box, .box { color: var(--text); }
  .section-box .row > span, .box .row > span {
    color: var(--text-soft);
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
    color: var(--text-subtle);
  }
  .section-box .det, .box .det {
    font-size: 0.84rem;
    font-weight: 400;
    color: var(--text-subtle);
  }
  .nav-tab, .day-tab, .ppm-tab { font-weight: 500; }
  .btn-act, button.act, .btn-mini { font-weight: 600; }
  .badge, .chip { font-weight: 600; }
  .win-time-lbl { color: var(--text-subtle); font-size: 0.88rem; }
  .win-slider-header { font-weight: 500; }
  .card-label { color: var(--text-subtle); font-weight: 500; }

  /* OVERLAY DE CARREGAMENTO INICIAL */
  .loading-overlay {
    position: fixed;
    inset: 0;
    z-index: 9999;
    background: var(--surface-deep);
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: center;
    gap: 12px;
    transition: opacity 0.4s ease;
  }
  .loading-overlay.fade-out {
    opacity: 0;
    pointer-events: none;
  }
  .loading-spinner {
    width: 40px;
    height: 40px;
    border: 3px solid var(--border);
    border-top-color: var(--accent);
    border-radius: 50%;
    animation: loading-spin 0.8s linear infinite;
  }
  @keyframes loading-spin {
    to { transform: rotate(360deg); }
  }
  .loading-msg {
    font-size: 0.9rem;
    color: var(--text-soft);
    letter-spacing: 0.4px;
  }
</style>
)rawliteral"
