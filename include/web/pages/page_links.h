#pragma once

#include <Arduino.h>

#if FIRMWARE_ENGENHARIA
static const char PAGE_INDEX_ENG_LINK[] PROGMEM = R"rawliteral(
<div style="text-align:center; margin-top:14px; padding:10px 0 2px; border-top:1px solid #1f2a3f;">
  <a href="/engenharia" style="font-size:0.72rem; color:#f59e0b; font-weight:800;">🛠️ Página de Engenharia / Teste (bancada) →</a>
</div>
)rawliteral";
#endif

static const char PAGE_INDEX_FIM[] PROGMEM = R"rawliteral(
</body>
</html>
)rawliteral";
