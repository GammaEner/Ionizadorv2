#pragma once

#include <Arduino.h>

// ============================================================================
// CSS: Variáveis globais (:root) e reset base
// Compartilhado entre page_home.h e page_engineering.h
// ============================================================================

#define CSS_VARS R"rawliteral(
<style>
  :root {
    color-scheme: var(--color-scheme);
    font-size: 17px;
    --color-scheme: dark;
    --bg: #0f172a;
    --card: #1e293b;
    --card-raised: #263449;
    --surface: #111c2f;
    --border: #334155;
    --text: #f8fafc;
    --muted: #b0bfd3;
    --text-soft: #d5deeb;
    --text-subtle: #c1ccdc;
    --surface-deep: #0a0f1b;
    --surface-alt: #121927;
    --surface-muted: #1e293b;
    --table-border: #1a2538;
    --track: #52647e;
    --accent: #557c99;
    --accent-text: #9ab5c8;
    --accent-glow: rgba(85, 124, 153, 0.28);
    --accent-gradient: linear-gradient(135deg, #557c99, #7d9db1);
    --cyan: var(--accent-text);
    --cyan-glow: var(--accent-glow);
    --green: #10b981;
    --green-gradient: var(--accent-gradient);
    --success-bg: #064e3b;
    --success-text: #a7f3d0;
    --success-border: #059669;
    --warning-bg: #451a03;
    --warning-text: #fde68a;
    --warning-border: #d97706;
    --danger-bg: #450a0a;
    --danger-text: #fca5a5;
    --danger-border: #dc2626;
    --info-bg: #172554;
    --info-text: #bfdbfe;
    --info-border: #1e40af;
    --stop-gradient: linear-gradient(135deg, #80474c, #99555a);
    --stop-gradient-hover: linear-gradient(135deg, #8c4d52, #a66368);
    --stop-text: #fff1f2;
    --stop-border: #99555a;
    --olive: #999455;
    --purple-bg: #3b0764;
    --purple-surface: #130924;
    --purple-soft: #2e1065;
    --purple-text: #f3e8ff;
    --purple-muted: #d8b4fe;
    --overlay: rgba(2, 6, 23, 0.78);
    --shadow: rgba(0, 0, 0, 0.5);
    --amber: #f59e0b;
    --red: #ef4444;
    --purple: #a855f7;
  }
  :root[data-theme="light"] {
    color-scheme: light;
    --color-scheme: light;
    --bg: #edf2f6;
    --card: #ffffff;
    --card-raised: #e4ebf1;
    --surface: #f6f8fa;
    --border: #c4d0da;
    --text: #1f2937;
    --muted: #526578;
    --text-soft: #334155;
    --text-subtle: #526578;
    --surface-deep: #f5f8fa;
    --surface-alt: #edf2f6;
    --surface-muted: #e7edf2;
    --table-border: #dce4ea;
    --track: #aab9c5;
    --accent: #557c99;
    --accent-text: #436782;
    --accent-glow: rgba(85, 124, 153, 0.2);
    --accent-gradient: linear-gradient(135deg, #557c99, #7899ae);
    --cyan: var(--accent-text);
    --cyan-glow: var(--accent-glow);
    --success-bg: #e7f5ef;
    --success-text: #176345;
    --success-border: #65a98b;
    --warning-bg: #fff5dc;
    --warning-text: #805500;
    --warning-border: #c58a26;
    --danger-bg: #fbeaec;
    --danger-text: #873f46;
    --danger-border: #bd7278;
    --info-bg: #e8f0f6;
    --info-text: #3d617b;
    --info-border: #7899ae;
    --stop-gradient: linear-gradient(135deg, #85484d, #99555a);
    --stop-gradient-hover: linear-gradient(135deg, #95545a, #a66368);
    --stop-text: #fff7f7;
    --stop-border: #99555a;
    --purple-bg: #f1eafb;
    --purple-surface: #f7f2fc;
    --purple-soft: #e9ddf7;
    --purple-text: #563b76;
    --purple-muted: #715398;
    --overlay: rgba(15, 23, 42, 0.38);
    --shadow: rgba(31, 41, 55, 0.16);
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
