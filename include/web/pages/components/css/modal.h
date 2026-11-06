#pragma once

#include <Arduino.h>

// ============================================================================
// CSS: Modal customizado (substitui alert/confirm nativos)
// Compartilhado entre page_home.h e page_engineering.h
// ============================================================================

static const char CSS_MODAL[] PROGMEM = R"rawliteral(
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
)rawliteral";
