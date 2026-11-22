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
    background-color: var(--bg);
    --bg: #071D36;
    --card: #0B2945;
    --card-raised: #12385B;
    --surface: #0A2440;
    --border: #24577D;
    --text: #F4F8FC;
    --muted: #A9BED2;
    --text-soft: #D5E6F2;
    --text-subtle: #BBD1E2;
    --surface-deep: #06182C;
    --surface-alt: #0A2440;
    --surface-muted: #103455;
    --table-border: #153C5D;
    --track: #426783;
    --accent: #087BC1;
    --accent-text: #8DC8E8;
    --accent-glow: rgba(0, 185, 232, 0.24);
    --accent-gradient: linear-gradient(135deg, #063B70, #087BC1);
    --cyan: #00B9E8;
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
    --bg: #EDF3F8;
    --card: #ffffff;
    --card-raised: #E2ECF4;
    --surface: #F7FAFC;
    --border: #B6C9D8;
    --text: #172B3D;
    --muted: #526B80;
    --text-soft: #29465E;
    --text-subtle: #526B80;
    --surface-deep: #F5F9FC;
    --surface-alt: #EDF3F8;
    --surface-muted: #E4EDF4;
    --table-border: #D5E1EA;
    --track: #A6BAC9;
    --accent: #087BC1;
    --accent-text: #075A91;
    --accent-glow: rgba(8, 123, 193, 0.18);
    --accent-gradient: linear-gradient(135deg, #063B70, #087BC1);
    --cyan: #087BC1;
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
    background: transparent;
    color: var(--text);
    font-family: Roboto, "Helvetica Neue", Arial, sans-serif;
    font-size: 1rem;
    line-height: 1.5;
    -webkit-font-smoothing: antialiased;
    text-rendering: optimizeLegibility;
    padding: 16px;
    margin: 0 auto;
    max-width: 1480px;
  }
  @media (max-width: 600px) {
    :root { font-size: 16px; }
    body { padding: 12px; }
  }
</style>
)rawliteral"
