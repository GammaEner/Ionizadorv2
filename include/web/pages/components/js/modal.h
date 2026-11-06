#pragma once

#include <Arduino.h>

// ============================================================================
// JavaScript: Modal customizado (substitui alert/confirm nativos)
// Compartilhado entre page_home.h e page_engineering.h
// ============================================================================

static const char JS_MODAL[] PROGMEM = R"rawliteral(
<script>
  const $m = id => document.getElementById(id);
  let modalResolve = null;

  function modalShow({title = 'Atenção', message = '', type = 'alert', input = false, okText = 'OK', cancelText = 'Cancelar'}){
    return new Promise((resolve) => {
      modalResolve = resolve;
      const backdrop = $m('modal-backdrop');
      const box = $m('modal-box');
      const titleEl = $m('modal-title');
      const bodyEl = $m('modal-message');
      const inputEl = $m('modal-input');
      const btnCancel = $m('modal-btn-cancel');
      const btnOk = $m('modal-btn-ok');
      const btnClose = $m('modal-close');

      titleEl.textContent = title;
      bodyEl.textContent = message;
      inputEl.style.display = input ? 'block' : 'none';
      inputEl.value = '';
      btnOk.textContent = okText;
      btnCancel.textContent = cancelText;

      btnCancel.style.display = type === 'confirm' ? 'block' : 'none';

      // remover listeners antigos clonando os botões
      const novoOk = btnOk.cloneNode(true);
      const novoCancel = btnCancel.cloneNode(true);
      const novoClose = btnClose.cloneNode(true);
      btnOk.parentNode.replaceChild(novoOk, btnOk);
      btnCancel.parentNode.replaceChild(novoCancel, btnCancel);
      btnClose.parentNode.replaceChild(novoClose, btnClose);

      const cleanup = () => {
        backdrop.classList.remove('open');
        document.removeEventListener('keydown', onKey);
        modalResolve = null;
      };

      const onKey = (e) => { if (e.key === 'Escape') { cleanup(); resolve(type === 'confirm' ? false : null); } };

      novoOk.onclick = (e) => { e.preventDefault(); const val = input ? inputEl.value : null; cleanup(); resolve(type === 'prompt' ? val : true); };
      novoCancel.onclick = (e) => { e.preventDefault(); cleanup(); resolve(false); };
      novoClose.onclick = (e) => { e.preventDefault(); cleanup(); resolve(type === 'confirm' ? false : null); };
      backdrop.onclick = (e) => { if (e.target === backdrop) { cleanup(); resolve(type === 'confirm' ? false : null); } };

      backdrop.classList.add('open');
      document.addEventListener('keydown', onKey);
      if (input) setTimeout(() => inputEl.focus(), 150);

      // Timeout automático de 60 segundos — fecha o modal sem fazer nada
      const timerId = setTimeout(() => {
        cleanup();
        resolve(type === 'confirm' ? false : null);
      }, 60000);

      // Se o usuário interagir antes, cancela o timer
      const _origResolve = resolve;
      resolve = (val) => {
        clearTimeout(timerId);
        _origResolve(val);
      };
    });
  }

  window.showAlert = (msg, title = 'Atenção') => modalShow({title, message: msg, type: 'alert'});
  window.showConfirm = (msg, title = 'Confirmação') => modalShow({title, message: msg, type: 'confirm'});
  window.showPrompt = (msg, title = 'Entrada', def = '') => modalShow({title, message: msg, type: 'prompt', input: true});
</script>
)rawliteral";
