#pragma once

#include <Arduino.h>

// ============================================================================
// CSS: Variáveis globais (:root) e reset base
// Compartilhado entre page_home.h e page_engineering.h
// ============================================================================

static const char CSS_VARS[] PROGMEM = R"rawliteral(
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
</style>
)rawliteral";
