#pragma once

#include <Arduino.h>

#define JS_THEME R"rawliteral(
<script>
  (function() {
    const themeKey = 'ionizador-theme';
    let theme = 'dark';
    try {
      const savedTheme = localStorage.getItem(themeKey);
      if (savedTheme === 'light' || savedTheme === 'dark') theme = savedTheme;
    } catch (error) {
      console.warn('[TEMA] Não foi possível ler a preferência salva:', error);
    }

    function atualizarBotoesTema() {
      const claro = document.documentElement.dataset.theme === 'light';
      document.querySelectorAll('.theme-toggle').forEach(button => {
        button.innerHTML = claro
          ? '<span aria-hidden="true">☾</span> Escuro'
          : '<span aria-hidden="true">☀</span> Claro';
        button.setAttribute('aria-label', claro ? 'Ativar tema escuro' : 'Ativar tema claro');
        button.setAttribute('aria-pressed', String(claro));
      });
    }

    function aplicarTema(novoTema) {
      const temaValido = novoTema === 'light' ? 'light' : 'dark';
      document.documentElement.dataset.theme = temaValido;
      try {
        localStorage.setItem(themeKey, temaValido);
      } catch (error) {
        console.warn('[TEMA] Não foi possível salvar a preferência:', error);
      }
      atualizarBotoesTema();
    }

    document.documentElement.dataset.theme = theme;
    window.alternarTema = function() {
      aplicarTema(document.documentElement.dataset.theme === 'light' ? 'dark' : 'light');
    };

    if (document.readyState === 'loading') {
      document.addEventListener('DOMContentLoaded', atualizarBotoesTema);
    } else {
      atualizarBotoesTema();
    }
  })();
</script>
)rawliteral"
