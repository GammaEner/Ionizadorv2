#pragma once

#include <Arduino.h>

// ============================================================================
// JavaScript: Utilitários compartilhados (toasts, formatação de tempo/milhar)
// Compartilhado entre page_home.h e page_engineering.h
// ============================================================================

static const char JS_UTILS[] PROGMEM = R"rawliteral(
<script>
  // =========================================================================
  // FEEDBACK VISUAL NÃO-BLOQUEANTE (SISTEMA DE TOASTS LEVES)
  // =========================================================================
  function exibirToast(msg, tipo = 'info') {
    const box = document.getElementById('toast-box');
    if (!box) return;

    const t = document.createElement('div');
    const cls = {
      sucesso: 'toast-ok',
      erro: 'toast-err',
      aviso: 'toast-warn',
      info: 'toast-info'
    }[tipo] || 'toast-info';

    const icone = {
      sucesso: '✅',
      erro: '❌',
      aviso: '⚠️',
      info: 'ℹ️'
    }[tipo] || 'ℹ️';

    t.className = `toast ${cls}`;
    t.innerHTML = `<span>${icone}</span><span>${msg}</span>`;
    box.appendChild(t);

    requestAnimationFrame(() => t.classList.add('show'));

    setTimeout(() => {
      t.classList.remove('show');
      setTimeout(() => {
        if (t.parentNode) t.parentNode.removeChild(t);
      }, 220);
    }, 2200);
  }

  function formatarTempoHHMMSS(segundos) {
    const sTotal = Math.max(0, Math.floor(segundos));
    const h = String(Math.floor(sTotal / 3600)).padStart(2, '0');
    const m = String(Math.floor((sTotal % 3600) / 60)).padStart(2, '0');
    const s = String(sTotal % 60).padStart(2, '0');
    return `${h}:${m}:${s}`;
  }

  // Formata o campo com separador de milhar (ex.: 40.000)
  function formatarMilhar(el) {
    const digitos = (el.value || '').replace(/\D/g, '');
    el.value = digitos ? parseInt(digitos, 10).toLocaleString('pt-BR') : '';
  }
  function lerMilhar(id) {
    const el = document.getElementById(id);
    if (!el) return 0;
    const digitos = (el.value || '').replace(/\D/g, '');
    return digitos ? parseInt(digitos, 10) : 0;
  }
</script>
)rawliteral";
