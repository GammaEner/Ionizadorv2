#pragma once

#include <Arduino.h>

// ============================================================================
// CSS: Variáveis globais (:root) e reset base
// Compartilhado entre page_home.h e page_engineering.h
// ============================================================================

#define CSS_VARS R"rawliteral(
<style>
  :root {
    color-scheme: dark;
    font-size: 17px;
    --bg: #0f172a;
    --card: #1e293b;
    --card-raised: #263449;
    --surface: #111c2f;
    --border: #334155;
    --text: #f8fafc;
    --muted: #b0bfd3;
    --cyan: #14b8a6;
    --cyan-glow: #14b8a633;
    --green: #10b981;
    --amber: #f59e0b;
    --red: #ef4444;
    --purple: #a855f7;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; -webkit-tap-highlight-color: transparent; }
  body {
    background: var(--bg);
    color: var(--text);
    font-family: Roboto, "Helvetica Neue", Arial, sans-serif;
    font-size: 1rem;
    line-height: 1.5;
    -webkit-font-smoothing: antialiased;
    text-rendering: optimizeLegibility;
    padding: 16px;
    margin: 0 auto;
    max-width: 1180px;
  }
  @media (max-width: 600px) {
    :root { font-size: 16px; }
    body { padding: 12px; }
  }
</style>
)rawliteral"
