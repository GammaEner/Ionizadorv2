#pragma once

#include <Arduino.h>

#if FIRMWARE_ENGENHARIA
static const char PAGE_INDEX_ENG_LINK[] PROGMEM = R"rawliteral(
<div style="text-align:center; margin-top:14px; padding:10px 0 2px; border-top:1px solid #1f2a3f;">
  <a href="/engenharia" style="font-size:0.72rem; color:#f59e0b; font-weight:800;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-tool"></use></svg> Página de Engenharia / Teste (bancada) →</a>
</div>
)rawliteral";
#endif

static const char PAGE_INDEX_FIM[] PROGMEM = R"rawliteral(
<div class="theme-footer">
  <button type="button" class="theme-toggle" onclick="alternarTema()" aria-label="Mudar tema"></button>
</div>
</body>
</html>
)rawliteral";
