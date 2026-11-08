#pragma once

#include <Arduino.h>

// ============================================================================
// JavaScript: Utilitários compartilhados (toasts, formatação de tempo/milhar)
// Compartilhado entre page_home.h e page_engineering.h
// ============================================================================

#define JS_UTILS R"rawliteral(
<script>
  // =========================================================================
  // FEEDBACK VISUAL NÃO-BLOQUEANTE (SISTEMA DE TOASTS LEVES)
  // =========================================================================
  function tablerIcon(nome, tamanho = 20) {
    return `<svg class="icon" width="${tamanho}" height="${tamanho}" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-${nome}"></use></svg>`;
  }

  function setTablerLabel(element, nome, texto, tamanho = 20) {
    element.innerHTML = `${tablerIcon(nome, tamanho)} <span></span>`;
    element.lastElementChild.textContent = texto;
  }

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
      sucesso: 'circle-check',
      erro: 'x',
      aviso: 'alert-triangle',
      info: 'info-circle'
    }[tipo] || 'info-circle';

    t.className = `toast ${cls}`;
    t.innerHTML = `<span>${tablerIcon(icone, 18)}</span><span>${msg}</span>`;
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
)rawliteral"
