#pragma once

#include <Arduino.h>

// ============================================================================
// JavaScript: Conexão e heartbeat (indicador Wi-Fi, sinal, relógio)
// Compartilhado entre page_home.h e page_engineering.h
// ============================================================================

static const char JS_CONNECTION[] PROGMEM = R"rawliteral(
<script>
  // Rastreamento resiliente de conexão e heartbeat com o ESP32
  let ultimaAtualizacaoSucesso = Date.now();
  let atualizacaoEmAndamento = false;

  // =========================================================================
  // INDICADOR DE CONEXÃO (HEARTBEAT) + SINAL WI-FI (ÍCONE ESTILO CELULAR)
  // =========================================================================
  function atualizarIndicadorConexao() {
    const icon = document.getElementById('wifi-signal');
    if (!icon) return;
    const segPassados = Math.floor((Date.now() - ultimaAtualizacaoSucesso) / 1000);
    icon.classList.toggle('stale', segPassados >= 5);
  }

  // Atualiza as barras do ícone de Wi-Fi conforme o RSSI (limiares de mercado)
  function atualizarWifiIcon(rssiDbm, conectado) {
    const icon = document.getElementById('wifi-signal');
    if (!icon) return;
    let n = 0;
    if (conectado) {
      if (rssiDbm >= -50) n = 4;
      else if (rssiDbm >= -60) n = 3;
      else if (rssiDbm >= -70) n = 2;
      else if (rssiDbm >= -80) n = 1;
      else n = 0;
    }
    ['b1','b2','b3','b4'].forEach((c, i) => {
      const b = icon.querySelector('.' + c);
      if (b) b.classList.toggle('on', i < n);
    });
    icon.title = conectado ? ('Wi-Fi conectado \u00b7 ' + rssiDbm + ' dBm') : 'Sem Wi-Fi (AP ativo)';
  }

  // Relógio local do topo (dia da semana + hora)
  function atualizarDiaHora() {
    const el = document.getElementById('top-dia-hora');
    if (!el) return;
    const d = new Date();
    const dias = ['Dom','Seg','Ter','Qua','Qui','Sex','Sáb'];
    el.textContent = dias[d.getDay()] + ' ' +
      String(d.getHours()).padStart(2,'0') + ':' + String(d.getMinutes()).padStart(2,'0');
  }
</script>
)rawliteral";
