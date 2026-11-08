#pragma once

#include <Arduino.h>

// Componentes CSS compartilhados
#include "components/css/vars.h"
#include "components/css/components.h"
#include "components/css/modal.h"

// Ícones inline do Tabler
#include "components/icons.h"

// Componentes JS compartilhados
#include "components/js/modal.h"
#include "components/js/utils.h"
#include "components/js/connection.h"

static const char PAGE_INDEX[] PROGMEM =
    CSS_VARS
    CSS_COMPONENTS
    CSS_MODAL
    R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
  <title>Ionizador Smart V1</title>
)rawliteral"
    JS_MODAL
    JS_UTILS
    JS_CONNECTION
    R"rawliteral(
</head>
<body>
  )rawliteral"
    TABLER_ICON_SPRITE
    R"rawliteral(
  <!-- CONTAINER DE TOASTS VISUAIS -->
  <div id="toast-box"></div>

  <!-- MODAL CUSTOMIZADO (HTML) — substitui alert/confirm nativos -->
  <div id="modal-backdrop" role="dialog" aria-modal="true" aria-labelledby="modal-title">
    <div id="modal-box">
      <div id="modal-header">
        <h3 id="modal-title">Atenção</h3>
        <button id="modal-close" aria-label="Fechar">×</button>
      </div>
      <div id="modal-body"><div id="modal-message"></div></div>
      <input type="text" id="modal-input" placeholder="">
      <div id="modal-footer">
        <button id="modal-btn-cancel">Cancelar</button>
        <button id="modal-btn-ok">OK</button>
      </div>
    </div>
  </div>

  <div id="time-picker-backdrop" class="time-picker-backdrop" role="dialog" aria-modal="true" aria-labelledby="time-picker-title" aria-hidden="true" onclick="if(event.target===this) fecharSeletorHorario(false)">
    <div class="time-picker-box">
      <h3 id="time-picker-title">Selecionar horário</h3>
      <div class="time-picker-preview" id="time-picker-preview" aria-live="polite">08:00</div>
      <div class="time-picker-fields">
        <label>
          <span>Hora</span>
          <select id="time-picker-hour" aria-label="Hora"></select>
        </label>
        <label>
          <span>Minuto</span>
          <select id="time-picker-minute" aria-label="Minuto"></select>
        </label>
      </div>
      <div class="time-picker-actions">
        <button type="button" class="time-picker-cancel" onclick="fecharSeletorHorario(false)">Cancelar</button>
        <button type="button" class="time-picker-ok" onclick="fecharSeletorHorario(true)">OK</button>
      </div>
    </div>
  </div>

  <!-- CABEÇALHO: TÍTULO + DIA/HORA + MODO · ESTADO DO SISTEMA · SINAL WI-FI -->
  <div class="top">
    <div>
      <div class="title">Ionizador <span>Smart V1</span></div>
      <div class="top-sub">
        <span id="top-dia-hora">--/-- --:--</span>
        <span class="top-dot">•</span>
        <span id="top-modo-nome">Acompanha a Bomba</span>
      </div>
    </div>
    <div class="badge-col">
      <span class="badge" id="st-badge">INICIANDO</span>
      <div class="wifi-signal" id="wifi-signal" title="Wi-Fi">
        <span class="bar b1"></span><span class="bar b2"></span><span class="bar b3"></span><span class="bar b4"></span>
      </div>
    </div>
  </div>

  <!-- SELETOR DE MODO DE OPERAÇÃO (MANUAL · AGENDADO · ACOMPANHA A BOMBA) -->
  <div class="modo-hint">Selecione o modo de funcionamento</div>
  <div class="modo-bar" id="modo-bar">
    <button class="modo-btn active" id="modo-btn-acompanha" onclick="selecionarModo('ACOMPANHA_BOMBA')">
      <span class="modo-ico"><svg class="icon" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-plug-connected"></use></svg></span><span class="modo-txt">Acompanha a Bomba</span>
    </button>
    <button class="modo-btn" id="modo-btn-agendado" onclick="selecionarModo('AGENDADO')">
      <span class="modo-ico"><svg class="icon" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-calendar-time"></use></svg></span><span class="modo-txt">Agendado</span>
    </button>
    <button class="modo-btn" id="modo-btn-manual" onclick="selecionarModo('MANUAL')">
      <span class="modo-ico"><svg class="icon" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-hand-stop"></use></svg></span><span class="modo-txt">Manual</span>
    </button>
  </div>

  <!-- BOTÃO DE RESET DE FALHA — visível apenas quando há falha ativa -->
  <button id="btn-reset-falha" class="btn-act btn-reset" style="display:none; width:100%; margin-top:8px;" onclick="resetarFalhaUI()"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-alert-triangle"></use></svg> Resetar Falha e Reativar Sistema</button>

  <!-- FAIXA DE STATUS DE OPERAÇÃO (visível em todos os modos) -->
  <div class="status-op-box" id="status-op-box" style="display:none;">
    <div class="status-op-content">
      <span class="status-op-icon" id="status-op-icon"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-plug-connected"></use></svg></span>
      <span class="status-op-text" id="status-op-text">Aguardando...</span>
      <span class="status-op-detail" id="status-op-detail"></span>
    </div>
  </div>

  <!-- ALERTA DE SAÚDE DO ELETRODO -->
  <div class="banner warn" id="banner-resistividade" style="display:none;">
    <strong><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-alert-triangle"></use></svg> Possível incrustação nos eletrodos</strong> — considere fazer a Limpeza de Eletrodos.
  </div>

  <!-- BANNERS DE STATUS -->
  <div class="banner alert" id="banner-falha">
    <strong id="banner-falha-cod">FALHA ATIVA</strong>: <span id="banner-falha-msg">Sistema bloqueado por segurança.</span>
  </div>
  <div class="banner choque" id="banner-choque">
    <strong><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-wash"></use></svg> LIMPEZA DE ELETRODOS EM ANDAMENTO</strong> — Tempo restante: <span id="banner-choque-timer" style="font-family:monospace; font-weight:900;">--:--:--</span>.
  </div>

  <!-- ABAS MODULARES -->
  <div class="nav-tabs">
    <button class="nav-tab active" onclick="trocarAba('manual')"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-bolt"></use></svg> Manual</button>
    <button class="nav-tab" onclick="trocarAba('semanal')"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-calendar-time"></use></svg> Semanal</button>
    <button class="nav-tab" onclick="trocarAba('configuracao')"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-settings"></use></svg> Configuração</button>
    <button class="nav-tab" onclick="trocarAba('auditoria')"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-list"></use></svg> Auditoria</button>
  </div>

  <!-- 1. ABA MANUAL -->
  <div class="tab-content active" id="tab-manual">
    <!-- CONTROLE MANUAL CONVENCIONAL -->
    <div class="section-box">
      <div class="section-title">Controle Manual de Ionização</div>
      
      <!-- Aviso quando modo não é MANUAL -->
      <div id="manual-modo-aviso" style="display:none; padding:10px; background:#1e293b; border:1px solid var(--border); border-radius:8px; margin-bottom:10px; color:var(--amber); font-size:0.7rem; line-height:1.5;">
        <strong><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-alert-triangle"></use></svg> Modo incompatível:</strong> O controle manual só funciona no modo <strong><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-hand-stop"></use></svg> Manual</strong>.<br>
        Modo atual: <span id="manual-modo-atual" style="color:var(--cyan);"></span>.<br>
        <button onclick="selecionarModo('MANUAL')" style="margin-top:8px; padding:6px 12px; background:var(--cyan); color:#020617; border:none; border-radius:6px; font-weight:700; font-size:0.7rem;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-hand-stop"></use></svg> Alternar para Modo Manual</button>
      </div>
      
      <div class="slider-container">
        <div class="slider-header">
          <span>Nível de potência</span>
          <span style="color:var(--cyan); font-size:1rem; font-family:monospace;" id="pwm-slider-val">100%</span>
        </div>
        <input type="range" id="pwm-slider" min="0" max="100" value="100" 
          oninput="atualizarSliderPWM(this.value)" 
          onchange="mudarSliderPWM(this.value)">
      </div>

      <div class="ramp-bar-box">
        <div class="row">
          <span style="font-size:0.78rem; color:var(--muted);">Status da Rampa Suave</span>
          <span style="font-size:0.7rem; font-family:monospace; color:var(--cyan);" id="ramp-txt">Estável</span>
        </div>
        <div class="ramp-progress">
          <div class="ramp-fill" id="ramp-fill"></div>
        </div>
      </div>

      <div class="manual-control-actions" style="display:grid; grid-template-columns:1fr 1fr; gap:8px; margin-top:12px;">
        <button id="btn-manual-ligar" class="btn-act btn-start control-action" onclick="iniciarManual()"><span class="control-icon" aria-hidden="true"><svg class="icon" width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-player-play"></use></svg></span><span>Iniciar</span></button>
        <button id="btn-manual-parar" class="btn-act btn-stop control-action" onclick="pararManual()"><span class="control-icon" aria-hidden="true"><svg class="icon" width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-player-stop"></use></svg></span><span>Parar</span></button>
      </div>

    </div>

    <!-- LIMPEZA DE ELETRODOS INTERTRAVADA (1-30 MIN, CORRENTE REGULADA 1:2:1) -->
    <div class="section-box" style="border: 1px solid #7e22ce; background: #130924;">
      <div class="section-title" style="color: #c084fc;">
        <span><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-wash"></use></svg> Limpeza de Eletrodos</span>
        <span class="badge" id="choque-badge" style="background:#581c87; color:#f3e8ff; border:1px solid #9333ea;">DESATIVADO</span>
      </div>

      <div class="row" style="margin-bottom:10px;">
        <span style="color:#e9d5ff; font-weight:700;">Duração da Limpeza:</span>
        <div style="width: 140px;">
          <select id="sel-limpeza-min" style="background:#1c0d38; border:1px solid #9333ea; color:#f3e8ff; font-weight:700;">
            <option value="1">1 minuto</option>
            <option value="5">5 minutos</option>
            <option value="10" selected>10 minutos (Padrão)</option>
            <option value="15">15 minutos</option>
            <option value="20">20 minutos</option>
            <option value="30">30 minutos (Máx)</option>
          </select>
        </div>
      </div>

      <!-- TIMER REGRESSIVO VISÍVEL QUANDO ATIVO -->
      <div id="choque-timer-box" style="display:none; background:#2e1065; border:1px solid #a855f7; border-radius:8px; padding:10px; margin-bottom:10px; text-align:center;">
        <span style="font-size:0.65rem; color:#d8b4fe; text-transform:uppercase; font-weight:700; letter-spacing:0.05em;">Tempo Restante de Limpeza</span>
        <div id="choque-countdown" style="font-size:1.8rem; font-weight:900; font-family:monospace; color:#f3e8ff; margin:2px 0;">00:00:00</div>
        <span style="font-size:0.65rem; color:#e9d5ff;">Desligamento automático ao zerar</span>
      </div>

      <button class="btn-act btn-choque-start" id="btn-choque-toggle" onclick="toggleModoChoque()">
        <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-wash"></use></svg> Iniciar Limpeza
      </button>
    </div>

  </div>

  <!-- 2. ABA PROGRAMAÇÃO SEMANAL -->
  <div class="tab-content" id="tab-semanal">
    <!-- JANELAS PROGRAMADAS COM HORÁRIOS NÃO CONFLITANTES -->
    <div class="section-box">
      <div class="section-title">
        <span>Janelas Diárias de Programação</span>
      </div>

      <div class="weekly-action-bar">
        <button id="btn-salvar-semanal" class="btn-act btn-stop" onclick="salvarProgramacaoSemanal()" disabled>
          <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-circle-check"></use></svg> Salva
        </button>
        <button id="btn-copiar-semanal" class="btn-act weekly-copy-button" onclick="copiarDiaTodaSemana(this)" title="Copiar o dia selecionado para toda a semana">
          Copiar semana
        </button>
      </div>
      <div id="sem-alerta-conflito" class="banner warn" style="margin-bottom:10px;"></div>
      
      <div class="day-tabs">
        <button class="day-tab" onclick="trocarDiaSemana(0)">DOM</button>
        <button class="day-tab active" onclick="trocarDiaSemana(1)">SEG</button>
        <button class="day-tab" onclick="trocarDiaSemana(2)">TER</button>
        <button class="day-tab" onclick="trocarDiaSemana(3)">QUA</button>
        <button class="day-tab" onclick="trocarDiaSemana(4)">QUI</button>
        <button class="day-tab" onclick="trocarDiaSemana(5)">SEX</button>
        <button class="day-tab" onclick="trocarDiaSemana(6)">SAB</button>
      </div>

      <div id="janelas-container">
        <!-- Janelas Diárias pré-configuradas geradas via JS -->
      </div>
    </div>
  </div>

  <!-- 3. ABA CONFIGURAÇÃO & CALCULADORA PPM DE COBRE -->
  <div class="tab-content" id="tab-configuracao">
    <!-- RELÓGIO DO ESP32 -->
    <div class="section-box clock-info" style="border:1px solid #0e7490;">
      <div class="section-title">Relógio do ESP32</div>
      <div class="row"><span>Horário do controlador:</span><strong id="hora-esp32-atual">Consultando...</strong></div>
      <div class="row"><span>Origem:</span><strong id="hora-esp32-origem">—</strong></div>
      <div class="row"><span>Último ajuste:</span><strong id="hora-esp32-sync">—</strong></div>
      <button id="btn-sincronizar-horario" onclick="sincronizarHorarioDispositivo()" style="background:#0e7490; color:#e0f2fe; border:1px solid #0e7490; padding:10px; border-radius:8px; width:100%; font-weight:800; margin:6px 0 10px;">
        <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-clock"></use></svg> Sincronizar com este dispositivo
      </button>
      <p style="font-size:0.66rem; color:#fbbf24; margin-top:8px; line-height:1.4;">
        <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-alert-triangle"></use></svg> A sincronização pode iniciar ou interromper uma janela da programação semanal. O relógio restaurado após desligamento pode estar atrasado; confira e sincronize quando necessário. A sincronização automática pela internet é usada quando disponível.
      </p>
    </div>

    <!-- REDE WI-FI DO CLIENTE (STA) -->
    <div class="section-box" style="border:1px solid #0e7490;">
      <div class="section-title">Rede Wi‑Fi do Cliente (STA)</div>
      <div class="row"><span>Status:</span><strong id="wifi-status" style="font-size:0.72rem;">—</strong></div>
      <div style="display:grid; grid-template-columns:1fr 1fr; gap:8px; margin:8px 0;">
        <button onclick="buscarRedesWifi()" style="background:#1e293b; color:var(--cyan); border:1px solid var(--border); padding:8px; border-radius:8px; font-weight:700;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-search"></use></svg> Buscar redes</button>
        <button onclick="esquecerWifi()" style="background:#1e293b; color:var(--amber); border:1px solid var(--border); padding:8px; border-radius:8px; font-weight:700;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-trash"></use></svg> Esquecer</button>
      </div>
      <div id="wifi-lista" style="margin-bottom:8px;"></div>
      <input type="text" id="wifi-ssid" placeholder="Nome da rede (SSID)" style="margin-bottom:6px;">
      <input type="text" id="wifi-senha" placeholder="Senha do Wi‑Fi" style="margin-bottom:8px;">
      <button onclick="conectarWifi()" style="background:#0e7490; color:#e0f2fe; border:1px solid #0e7490; padding:10px; border-radius:8px; width:100%; font-weight:800;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-plug"></use></svg> Conectar à rede</button>
      <p style="font-size:0.68rem; color:var(--muted); margin-top:8px; line-height:1.4;">Ao conectar na sua rede, o <strong>ponto de acesso do ionizador é desligado</strong> automaticamente (e religado se a rede cair).</p>
    </div>

    <!-- SENHA DO PONTO DE ACESSO (AP) -->
    <div class="section-box" style="border:1px solid #b45309;">
      <div class="section-title" style="color:#fbbf24;">Ponto de Acesso (AP) — Senha</div>
      <p style="font-size:0.7rem; color:#fcd34d; line-height:1.45; margin-bottom:8px;">
        <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-alert-triangle"></use></svg> <strong>Anote a senha do AP!</strong> Não há recuperação pela interface: se você esquecê‑la, será necessário um <strong>reset externo</strong> (apagar a NVS / regravar o firmware).
        O AP só fica ativo quando o ionizador <strong>não</strong> está conectado à sua rede. Padrão de fábrica: <code>12345678</code> — recomendamos trocar.
      </p>
      <input type="text" id="ap-senha" placeholder="Nova senha do AP (mín. 8, ou vazio = aberto)" style="margin-bottom:8px;">
      <button onclick="salvarSenhaAP()" style="background:#451a03; color:#fde68a; border:1px solid #b45309; padding:10px; border-radius:8px; width:100%; font-weight:800;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-lock"></use></svg> Salvar senha do AP</button>
    </div>

    <!-- PERIFÉRICOS COMUNS (Manual e Semanal) -->
    <div class="section-box" style="border:1px solid #0e7490;">
      <div class="section-title">Periféricos do Sistema (Manual e Semanal)</div>
      <p style="color:var(--muted); font-size:0.7rem; margin-bottom:10px;">
        Configuração única aplicada tanto ao controle Manual quanto à Programação Semanal.
      </p>
      <div class="row">
        <span>Monitorar Sensor Temperatura (GPIO 32):</span>
        <label class="switch">
          <input type="checkbox" id="chk-temp" checked onchange="salvarPerifericos()">
          <span class="slider"></span>
        </label>
      </div>
      <div class="row">
        <span>Acionar Bomba Auxiliar (GPIO 26):</span>
        <label class="switch">
          <input type="checkbox" id="chk-bomba" onchange="salvarPerifericos()">
          <span class="slider"></span>
        </label>
      </div>
    </div>

    <!-- VOLUME DA PISCINA -->
    <div class="section-box" style="border:1px solid #0e7490;">
      <div class="section-title"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-droplet"></use></svg> Volume da Piscina</div>
      <p style="color:var(--muted); font-size:0.7rem; margin-bottom:10px; line-height:1.4;">
        Informe o volume total da piscina em litros (usado na dosagem de cobre e no cálculo de horas).
      </p>
      <div class="row">
        <span>Volume (litros):</span>
        <div style="width:150px;">
          <input type="text" id="inp-piscina-vol" inputmode="numeric" placeholder="Ex.: 40.000" oninput="formatarMilhar(this)" style="text-align:right;">
        </div>
      </div>
      <button onclick="salvarVolumePiscina()" style="background:#0e7490; color:#e0f2fe; border:1px solid #0e7490; padding:10px; border-radius:8px; width:100%; font-weight:800; margin-top:8px;">
        <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-device-floppy"></use></svg> Salvar Volume
      </button>
      <p id="vol-aviso" style="font-size:0.68rem; color:#fbbf24; margin-top:6px; display:none;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-alert-triangle"></use></svg> Defina o volume da piscina para habilitar a dosagem.</p>
    </div>

    <!-- MEDIÇÕES DE COBRE (SIMPLES PARA USUÁRIO COMUM) -->
    <div class="section-box" style="border:1px solid #0e7490; background:#0b1926;">
      <div class="section-title" style="color:#67e8f9;">
        <span><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-droplet"></use></svg> Medições de Cobre</span>
        <span class="badge" id="cu-status-badge">MONITORAMENTO</span>
      </div>
      <p style="color:var(--muted); font-size:0.7rem; margin-bottom:10px; line-height:1.4;">
        Registre medições do kit de teste (fita/fotômetro) para acompanhar o residual de cobre. O sistema estima o PPM atual baseado na carga aplicada e decaimento natural.
      </p>

      <!-- Status atual: PPM estimado + última medição -->
      <div style="display:grid; grid-template-columns:1fr 1fr; gap:8px; margin-bottom:10px;">
        <div style="background:#0a0f1b; border:1px solid var(--border); border-radius:8px; padding:10px;">
          <div style="font-size:0.62rem; color:#7dd3fc; text-transform:uppercase; font-weight:700;">PPM Estimado Atual</div>
          <div id="cu-ppm-estimado" style="font-size:1.4rem; font-weight:900; font-family:monospace; color:#38bdf8;">--.- ppm</div>
          <div id="cu-status-texto" style="font-size:0.62rem; color:var(--muted); margin-top:2px;">—</div>
        </div>
        <div style="background:#0a0f1b; border:1px solid var(--border); border-radius:8px; padding:10px;">
          <div style="font-size:0.62rem; color:#7dd3fc; text-transform:uppercase; font-weight:700;">Última Medição</div>
          <div id="cu-ultima-medicao" style="font-size:1.4rem; font-weight:900; font-family:monospace; color:#38bdf8;">— ppm</div>
          <div id="cu-dias-medicao" style="font-size:0.65rem; color:var(--muted); margin-top:2px;">Nenhuma medição registrada</div>
        </div>
      </div>

      <!-- Guia de medição (estático) -->
      <p style="color:var(--muted); font-size:0.65rem; margin-bottom:10px; line-height:1.4;">
        <strong style="color:#bae6fd;">Guia de medição:</strong> fase inicial — teste a cada 2 a 3 dias até o residual ficar em 0,30–0,40 ppm; manutenção — a cada 7 a 15 dias (0,20–0,40 ppm).
      </p>

      <!-- Horas estimadas para atingir o alvo (modelo Faraday, 100% de corrente) -->
      <div style="background:#082f49; border:1px solid #0284c7; border-radius:8px; padding:10px; margin-bottom:10px;">
        <div style="display:flex; justify-content:space-between; align-items:center;">
          <span style="font-size:0.68rem; color:#bae6fd;">Horas p/ atingir o alvo (0,30 ppm)</span>
          <span id="cu-horas-alvo" style="font-size:1.3rem; font-weight:900; font-family:monospace; color:#38bdf8;">-- h</span>
        </div>
        <div style="font-size:0.6rem; color:#7dd3fc; margin-top:3px; line-height:1.35;">Estimativa pelo modelo de Faraday, assumindo 100% de corrente nominal. Faixa segura: 0,20–0,40 ppm.</div>
      </div>

      <!-- Input nova medição -->
      <div style="display:grid; grid-template-columns:1fr auto; gap:8px; margin-bottom:10px;">
        <input type="number" id="inp-cu-medicao" step="0.01" min="0" max="5" placeholder="PPM medido no kit de teste" style="text-align:center; font-size:1rem;">
        <button class="btn-act" onclick="registrarMedicaoCobre()" style="background:#10b981; color:#020617; font-weight:800; padding:10px 16px;">
          <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-download"></use></svg> Registrar
        </button>
      </div>

      <!-- Ações: histórico + exportar -->
      <div style="display:grid; grid-template-columns:1fr 1fr; gap:8px; margin-bottom:8px;">
        <button class="btn-act" onclick="toggleHistoricoCobre()" id="btn-cu-historico" style="background:#1e293b; color:var(--cyan); border:1px solid var(--border);">
          <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-list"></use></svg> Ver Histórico
        </button>
        <a href="/api/cobre/exportar.csv" download="historico_cobre.csv" class="btn-act" style="background:#1e1b4b; color:#c7d2fe; border:1px solid #4338ca; text-align:center; text-decoration:none; display:flex; align-items:center; justify-content:center; gap:6px;">
          <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-download"></use></svg> Exportar CSV
        </a>
      </div>

      <!-- Histórico expansível -->
      <div id="cu-historico-box" style="display:none; margin-top:10px; padding-top:10px; border-top:1px solid #1a2436;">
        <div style="font-size:0.65rem; color:var(--muted); line-height:1.5; max-height:200px; overflow-y:auto;" id="cu-historico-lista"></div>
      </div>
    </div>

    <!-- RESISTÊNCIA DA CÉLULA (visão simplificada para o usuário final) -->
    <div class="section-box">
      <div class="section-title">Célula de Ionização &amp; Qualidade da Água</div>
      <p style="color:var(--muted); font-size:0.7rem; margin-bottom:10px;">
        Acompanha a saúde dos eletrodos de cobre. Se o sistema detectar variação brusca, avise o suporte ou use o botão abaixo após limpar os eletrodos.
      </p>

      <div class="row">
        <span>Status do Eletrodo:</span>
        <span class="badge" id="diag-r-status">NORMAL</span>
      </div>
      <p id="diag-r-ajuda" style="font-size:0.68rem; color:var(--muted); margin-top:6px; line-height:1.4;">
        Se o alerta persistir, limpe os eletrodos ou use a Limpeza de Eletrodos na aba Manual.
      </p>

      <button id="btn-reset-eletrodos" style="background:#1e293b; color:var(--cyan); border:1px solid var(--border); width:100%; padding:10px; font-size:0.8rem; border-radius:8px; margin-top:10px;">
        <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-rotate"></use></svg> Reiniciar referência dos eletrodos
      </button>
      <p class="det" style="margin-top:6px;">Use apenas após limpar ou trocar os eletrodos. Isso reinicia a linha de referência do sistema.</p>
    </div>

    <!-- HORÍMETRO -->
    <div class="section-box">
      <div class="section-title">Horímetro de Operação</div>
      <div class="row">
        <span>Horas Totais Ativas:</span>
        <strong id="diag-horas-ativas" style="font-family:monospace; color:var(--cyan);">0.0 h</strong>
      </div>
    </div>
  </div>

  <!-- 4. ABA AUDITORIA -->
  <div class="tab-content" id="tab-auditoria">
    <div class="section-box">
      <div class="section-title">
        <span>Histórico de Falhas (Últimas 50)</span>
        <a href="/api/auditoria/exportar.csv" download="historico_ionizador.csv" class="btn-export">
          <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-download"></use></svg> Exportar CSV
        </a>
      </div>
      <p style="color:var(--muted); font-size:0.7rem; margin-bottom:8px;">
        Registro circular gravado em SRAM estática com snapshot de todos os sensores no instante da proteção.
      </p>

      <div class="audit-table-box">
        <table>
          <thead>
            <tr>
              <th>Data/Hora</th>
              <th>Código</th>
              <th>Motivo</th>
              <th>V</th>
              <th>A</th>
              <th>°C</th>
              <th>Ω</th>
            </tr>
          </thead>
          <tbody id="audit-table-body">
            <tr><td colspan="7" style="text-align:center; color:var(--muted);">Nenhuma falha gravada.</td></tr>
          </tbody>
        </table>
      </div>
    </div>
  </div>

  <script>
    let diaAtivo = 1; // Segunda
    let modoChoqueAtivo = false;
    let manualAtivoUI = false; // estado do controle manual informado pelo ESP32
    let ionizandoUI = false;   // true quando ionizando em QUALQUER modo (atualizado pelo polling)
    let tempoRestanteChoqueSeg = 0;
    let intervaloChoqueLocal = null;

    // Flag de controle de alterações pendentes na programação semanal
    let agendaModificada = false;
    let horarioEmEdicao = null;

    // 6 Janelas Diárias pré-configuradas SEM conflito entre si (o usuário habilita
    // as que quiser — qualquer combinação é válida sem precisar ajustar horários)
    const JANELAS_PADRAO = [
      { hab: false, ini: "08:00", fim: "10:00", pwm: 100 },
      { hab: false, ini: "11:00", fim: "13:00", pwm: 100 },
      { hab: false, ini: "14:00", fim: "16:00", pwm: 100 },
      { hab: false, ini: "17:00", fim: "19:00", pwm: 100 },
      { hab: false, ini: "20:00", fim: "21:30", pwm: 100 },
      { hab: false, ini: "22:00", fim: "23:00", pwm: 100 }
    ];

    let agenda = Array.from({length: 7}, () => JSON.parse(JSON.stringify(JANELAS_PADRAO)));

    // =========================================================================
    // MODO DE OPERAÇÃO DO USUÁRIO (Acompanha a Bomba / Agendado / Manual)

    // =========================================================================
    // MODO DE OPERAÇÃO DO USUÁRIO (Acompanha a Bomba / Agendado / Manual)
    // =========================================================================
    const MODO_NOMES = { ACOMPANHA_BOMBA: 'Acompanha a Bomba', AGENDADO: 'Agendado', MANUAL: 'Manual' };
    const MODO_DESC = {
      ACOMPANHA_BOMBA: 'O ionizador segue a energização (junto com a bomba, por timer externo).',
      AGENDADO: 'Opera apenas nas janelas semanais programadas.',
      MANUAL: 'Liga somente por comando manual.'
    };
    const ESTADO_LABEL = {
      BOOT: 'INICIANDO', OFF: 'EM ESPERA', PRE_BOMBA: 'PREPARANDO',
      SONDAGEM: 'VERIFICANDO', ESTABILIZANDO: 'AJUSTANDO',
      RAMPA_SUBIDA: 'IONIZANDO', RUNNING: 'IONIZANDO', RAMPA_DESCIDA: 'DESLIGANDO',
      POS_BOMBA: 'FINALIZANDO', AGUARDA_TEMP: 'ESPERA TÉRMICA', FAULT: 'FALHA'
    };
    let modoUsuarioUI = 'ACOMPANHA_BOMBA';

    function atualizarModoUI(modo) {
      if (!modo || !MODO_NOMES[modo]) return;
      modoUsuarioUI = modo;
      const map = { ACOMPANHA_BOMBA: 'modo-btn-acompanha', AGENDADO: 'modo-btn-agendado', MANUAL: 'modo-btn-manual' };
      Object.keys(map).forEach(k => { const el = document.getElementById(map[k]); if (el) el.classList.remove('active'); });
      const ativo = document.getElementById(map[modo]);
      if (ativo) ativo.classList.add('active');
      const nomeEl = document.getElementById('top-modo-nome');
      if (nomeEl) nomeEl.textContent = MODO_NOMES[modo];
      
      // Atualiza aviso de modo incompatível na aba Manual
      const avisoEl = document.getElementById('manual-modo-aviso');
      const modoAtualEl = document.getElementById('manual-modo-atual');
      if (avisoEl && modoAtualEl) {
        if (modo === 'MANUAL') {
          avisoEl.style.display = 'none';
        } else {
          avisoEl.style.display = 'block';
          modoAtualEl.textContent = MODO_NOMES[modo];
        }
      }
    }

    // =========================================================================
    // FAIXA DE STATUS DE OPERAÇÃO - Mostra se está ionizando em QUALQUER modo
    // =========================================================================
    function atualizarStatusOperacao(d) {
      const box = document.getElementById('status-op-box');
      const iconEl = document.getElementById('status-op-icon');
      const textEl = document.getElementById('status-op-text');
      const detailEl = document.getElementById('status-op-detail');
      if (!box || !iconEl || !textEl || !detailEl) return;

      const estado = d.estado || 'OFF';
      const modo = modoUsuarioUI || 'ACOMPANHA_BOMBA';
      const pwmAtual = d.corrente_atual_pct !== undefined ? d.corrente_atual_pct : (d.pwm_atual || 0);
      const bombaLig = d.bomba_ligada !== undefined ? d.bomba_ligada : false;
      const modoAcompPct = d.modo_acompanha_pct !== undefined ? d.modo_acompanha_pct : 100;

      // Critério de ionização: PWM > 0 OU estado em rampa/running
      const ionizando = (pwmAtual > 0) || ['RAMPA_SUBIDA', 'RUNNING', 'ESTABILIZANDO', 'SONDAGEM', 'PRE_BOMBA'].includes(estado);

      // Sempre mostra a faixa
      box.style.display = 'block';
      box.classList.toggle('ionizando', ionizando);

      // Configuração por modo
      let icon = 'plug-connected';
      let text = '';
      let detail = '';

      if (modo === 'MANUAL') {
        icon = 'hand-stop';
        if (ionizando) {
          text = 'Manual ativo · IONIZANDO';
          detail = pwmAtual + '%';
        } else {
          text = 'Manual · parado';
          detail = 'Aguardando comando';
        }
      } else if (modo === 'AGENDADO') {
        icon = 'calendar-time';
        // Se firmware expõe agenda_rodando, usa; senão calcula localmente
        const agendaRodando = d.agenda_rodando === true;
        const agendaDia = d.agenda_dia;
        const agendaJanela = d.agenda_janela;
        
        if (ionizando && agendaRodando && agendaDia !== undefined && agendaJanela !== undefined) {
          const dias = ['DOM','SEG','TER','QUA','QUI','SEX','SÁB'];
          const janela = agenda[agendaDia]?.[agendaJanela];
          text = 'Janela em curso · IONIZANDO';
          detail = (janela ? (dias[agendaDia] + ' ' + janela.ini + '–' + janela.fim) : 'Janela ' + (agendaJanela + 1)) + ' · ' + pwmAtual + '%';
        } else if (ionizando) {
          text = 'Agendado · IONIZANDO';
          detail = pwmAtual + '%';
        } else {
          text = 'Agendado · aguardando janela';
          detail = 'Próxima janela habilitada';
        }
      } else { // ACOMPANHA_BOMBA
        icon = 'plug-connected';
        if (ionizando) {
          text = 'Acompanha Bomba · IONIZANDO';
          detail = 'Bomba LIGADA · alvo ' + modoAcompPct + '%';
        } else {
          text = 'Acompanha Bomba · aguardando';
          detail = bombaLig ? 'Bomba LIGADA (preparando...)' : 'Aguardando bomba...';
        }
      }

      iconEl.innerHTML = tablerIcon(icon, 20);
      textEl.textContent = text;
      detailEl.textContent = detail;
    }

    async function selecionarModo(modo) {
      if (modo === modoUsuarioUI) return;
      
      // A confirmação é obrigatória ao entrar ou sair de Acompanha a Bomba.
      if (modo === 'ACOMPANHA_BOMBA') {
        let mensagem = 'Ao ativar "Acompanha a Bomba", a ionização pode iniciar automaticamente quando a bomba externa/timer energizar.\n\nDeseja continuar?\n\n' + MODO_DESC.ACOMPANHA_BOMBA;
        if (manualAtivoUI) {
          mensagem = 'O modo Manual está ativo (ionizando) e será parado.\n\nAo ativar "Acompanha a Bomba", a ionização pode iniciar automaticamente quando a bomba externa/timer energizar.\n\nDeseja continuar?';
        } else if (ionizandoUI) {
          mensagem = 'O sistema está ionizando agora. A troca pode interromper a ionização em curso.\n\nAo ativar "Acompanha a Bomba", a ionização pode iniciar automaticamente quando a bomba externa/timer energizar.\n\nDeseja continuar?';
        }
        if (!(await showConfirm(mensagem))) return;
        if (manualAtivoUI) {
          await pararManual();
          await new Promise(r => setTimeout(r, 300));
        }
      } else if (modoUsuarioUI === 'ACOMPANHA_BOMBA') {
        let mensagem = 'Deseja sair de "Acompanha a Bomba" e alterar para "' + (MODO_NOMES[modo] || modo) + '"?';
        if (ionizandoUI) {
          mensagem = 'O sistema está ionizando no modo "Acompanha a Bomba". Sair deste modo pode interromper a ionização.\n\nDeseja alterar para "' + (MODO_NOMES[modo] || modo) + '"?';
        }
        if (!(await showConfirm(mensagem))) return;
      } else if (manualAtivoUI) {
        // Ao sair do modo Manual ativo, confirme e pare antes de trocar.
        if (!(await showConfirm('O modo Manual está ativo (ionizando).\n\nDeseja PARAR o modo manual e alterar para "' + (MODO_NOMES[modo] || modo) + '"?\n\n' + (MODO_DESC[modo] || '')))) {
          return;
        }
        await pararManual();
        await new Promise(r => setTimeout(r, 300));
      } else if (ionizandoUI) {
        if (!(await showConfirm('O sistema está ionizando agora. Trocar para "' + (MODO_NOMES[modo] || modo) + '" pode interromper a ionização em curso. Deseja continuar?'))) {
          return;
        }
      }
      
      try {
        const res = await fetch('/api/modo', {
          method: 'POST', headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({ modo: modo })
        });
        const d = await res.json().catch(() => ({}));
        if (!res.ok) { exibirToast(d.mensagem || ('Falha ao mudar de modo (HTTP ' + res.status + ')'), 'erro'); return; }
        atualizarModoUI(d.modo || modo);
        
        // Auto-navegação para aba correspondente ao modo
        const abaPorModo = { MANUAL: 'manual', AGENDADO: 'semanal' };
        if (abaPorModo[modo]) {
          trocarAba(abaPorModo[modo]);
        }
        
        exibirToast('Modo alterado: ' + MODO_NOMES[modo], 'sucesso');
        setTimeout(atualizarDados, 400);
      } catch (e) {
        exibirToast('Sem comunicação com o ESP32.', 'erro');
      }
    }

    function formatarTempoHHMMSS(segundos) {
      const sTotal = Math.max(0, Math.floor(segundos));
      const h = String(Math.floor(sTotal / 3600)).padStart(2, '0');
      const m = String(Math.floor((sTotal % 3600) / 60)).padStart(2, '0');
      const s = String(sTotal % 60).padStart(2, '0');
      return `${h}:${m}:${s}`;
    }

    function trocarAba(nome) {
      document.querySelectorAll('.nav-tab').forEach(t => t.classList.remove('active'));
      document.querySelectorAll('.tab-content').forEach(c => c.classList.remove('active'));
      const btn = Array.from(document.querySelectorAll('.nav-tab')).find(b => {
        const t = b.textContent.toLowerCase();
        return t.includes(nome) || (nome === 'configuracao' && (t.includes('config') || t.includes('diagnóst')));
      });
      if (btn) btn.classList.add('active');
      const tela = document.getElementById('tab-' + nome) || 
                   (nome === 'diagnostico' ? document.getElementById('tab-configuracao') : null);
      if (tela) tela.classList.add('active');
    }

    function atualizarSliderPWM(v) {
      document.getElementById('pwm-slider-val').textContent = v + '%';
    }

    async function enviarPWM(v) {
      try {
        await fetch('/api/manual/pwm', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({pwm: parseInt(v)})
        });
      } catch (e) { console.error(e); }
    }

    // Slider só envia ao servidor quando o manual JÁ está em operação;
    // parado, o valor fica apenas "armado" — a saída liga pelo botão Ligar
    function mudarSliderPWM(v) {
      atualizarSliderPWM(v);
      if (manualAtivoUI) enviarPWM(v);
    }

    async function iniciarManual() {
      if (modoChoqueAtivo) {
        exibirToast("Modo Choque ativo: desligue-o para usar o controle Manual.", "aviso");
        return;
      }
      
      // Bloqueio: só permite iniciar manual se o modo selecionado for MANUAL
      if (modoUsuarioUI !== 'MANUAL') {
        if (!(await showConfirm('O modo atual é "' + MODO_NOMES[modoUsuarioUI] + '".\n\nPara usar o controle manual, o modo deve ser "<svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-hand-stop"></use></svg> Manual".\n\nDeseja alternar para o modo Manual agora?'))) {
          return;
        }
        await selecionarModo('MANUAL');
        // Aguarda a troca de modo ser processada
        await new Promise(r => setTimeout(r, 500));
      }
      
      const pwm = parseInt(document.getElementById('pwm-slider').value);
      if (!(pwm > 0)) {
        exibirToast("Ajuste a potência (slider) antes de ligar.", "aviso");
        return;
      }
      try {
        const res = await fetch('/api/manual/pwm', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({pwm: pwm, acao: "iniciar"})
        });
        let dados = {};
        try { dados = await res.json(); } catch (e) {}
        if (!res.ok) {
          exibirToast(dados.mensagem || ("Falha ao ligar o manual (HTTP " + res.status + ")"), "erro");
          return;
        }
        manualAtivoUI = true;
        atualizarBloqueiosModo();
        exibirToast("Ionização manual ligada", "sucesso");
      } catch (e) {
        exibirToast("Sem comunicação com o ESP32 (a pré-visualização não controla o hardware).", "erro");
      }
    }

    async function pararManual() {
      try {
        await fetch('/api/manual/pwm', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({pwm: 0, acao: "parar"})
        });
        document.getElementById('pwm-slider').value = 0;
        document.getElementById('pwm-slider-val').textContent = '0%';
        manualAtivoUI = false;
        atualizarBloqueiosModo();
        exibirToast("Ionização manual desligada", "info");
      } catch (e) { console.error(e); }
    }

    // =========================================================================
    // BLOCO 1A: MODO CHOQUE INTERTRAVADO (1-6H, 100% PWM, CONTAGEM REGRESSIVA)
    // =========================================================================
    async function toggleModoChoque() {
      const novoEstado = !modoChoqueAtivo;
      if (novoEstado && manualAtivoUI) {
        exibirToast("Desligue o controle Manual antes de ativar o Modo Choque.", "aviso");
        return;
      }
      const minutos = parseInt(document.getElementById('sel-limpeza-min').value) || 10;
      
      const payload = novoEstado 
        ? { ativo: true, duracao_min: minutos, origem: "manual" }
        : { ativo: false };

      try {
        const res = await fetch('/api/choque', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify(payload)
        });
        const d = await res.json();
        const ativoResp = (typeof d.choque_ativo === 'boolean') ? d.choque_ativo : novoEstado;
        const restanteResp = (typeof d.tempo_restante_s === 'number') ? d.tempo_restante_s : (horas * 3600);
        atualizarUIModoChoque(ativoResp, restanteResp);
        exibirToast(ativoResp ? `Limpeza de eletrodos iniciada (${minutos} min, corrente regulada)` : "Limpeza cancelada", ativoResp ? "sucesso" : "info");
      } catch (e) {
        console.warn("[LIMPEZA] Comunicação offline, aplicando estado local:", e);
        atualizarUIModoChoque(novoEstado, minutos * 60);
        exibirToast(novoEstado ? `Limpeza local iniciada (${minutos} min)` : "Limpeza desativada", "aviso");
      }
    }

    function atualizarUIModoChoque(ativo, segundosRestantes) {
      modoChoqueAtivo = ativo;
      tempoRestanteChoqueSeg = segundosRestantes;
      
      const badge = document.getElementById('choque-badge');
      const timerBox = document.getElementById('choque-timer-box');
      const btn = document.getElementById('btn-choque-toggle');
      const banner = document.getElementById('banner-choque');
      const selMin = document.getElementById('sel-limpeza-min');

      if (ativo) {
        badge.textContent = "EM EXECUÇÃO";
        badge.style.background = "#7e22ce";
        timerBox.style.display = "block";
        banner.style.display = "block";
        if (selMin) selMin.disabled = true;
        btn.className = "btn-act btn-choque-stop";
        btn.innerHTML = `${tablerIcon('player-stop')} Cancelar Limpeza`;

        const str = formatarTempoHHMMSS(tempoRestanteChoqueSeg);
        document.getElementById('choque-countdown').textContent = str;
        document.getElementById('banner-choque-timer').textContent = str;

        if (intervaloChoqueLocal) clearInterval(intervaloChoqueLocal);
        intervaloChoqueLocal = setInterval(() => {
          if (tempoRestanteChoqueSeg > 0) {
            tempoRestanteChoqueSeg--;
            const relStr = formatarTempoHHMMSS(tempoRestanteChoqueSeg);
            document.getElementById('choque-countdown').textContent = relStr;
            document.getElementById('banner-choque-timer').textContent = relStr;
          } else {
            console.log("[LIMPEZA] Tempo esgotado. Desativando a limpeza automaticamente.");
            clearInterval(intervaloChoqueLocal);
            intervaloChoqueLocal = null;
            atualizarUIModoChoque(false, 0);
            exibirToast("Tempo da Limpeza finalizado!", "info");
            fetch('/api/choque', {
              method: 'POST',
              headers: {'Content-Type': 'application/json'},
              body: JSON.stringify({ativo: false})
            }).catch(() => {});
          }
        }, 1000);
      } else {
        badge.textContent = "DESATIVADO";
        badge.style.background = "#581c87";
        timerBox.style.display = "none";
        banner.style.display = "none";
        if (selMin) selMin.disabled = false;
        btn.className = "btn-act btn-choque-start";
        btn.innerHTML = `${tablerIcon('wash')} Iniciar Limpeza`;
        if (intervaloChoqueLocal) {
          clearInterval(intervaloChoqueLocal);
          intervaloChoqueLocal = null;
        }
      }
      atualizarBloqueiosModo();
    }

    // Bloqueios mútuos Manual x Modo Choque + aparência do botão de controle manual
    // Também desabilita controles manuais quando o modo NÃO é MANUAL
    function atualizarBloqueiosModo() {
      const btnLigar = document.getElementById('btn-manual-ligar');
      const btnParar = document.getElementById('btn-manual-parar');
      const btnChoque = document.getElementById('btn-choque-toggle');
      const slider = document.getElementById('pwm-slider');

      const modoNaoManual = modoUsuarioUI !== 'MANUAL';
      const desabilitarManual = modoChoqueAtivo || modoNaoManual;

      // Manual ativo -> inibe o Modo Choque
      if (btnChoque) {
        btnChoque.disabled = manualAtivoUI;
        btnChoque.style.opacity = manualAtivoUI ? '0.45' : '1';
        btnChoque.title = manualAtivoUI ? 'Indisponível com o controle Manual ativo' : '';
      }
      // Limpeza ativa OU modo não-Manual -> inibe o controle Manual
      if (slider) slider.disabled = desabilitarManual;
      if (btnLigar) {
        btnLigar.disabled = desabilitarManual;
        btnLigar.style.opacity = desabilitarManual ? '0.45' : '1';
        if (modoNaoManual) {
          btnLigar.title = 'Selecione o modo Manual para usar este controle';
        } else if (modoChoqueAtivo) {
          btnLigar.title = 'Indisponível durante Limpeza de Eletrodos';
        } else {
          btnLigar.title = '';
        }
        btnLigar.classList.toggle('manual-on', manualAtivoUI);
        btnLigar.innerHTML = manualAtivoUI
          ? '<span class="control-icon" aria-hidden="true">●</span><span>Ativo</span>'
          : '<span class="control-icon" aria-hidden="true"><svg class="icon" width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-player-play"></use></svg></span><span>Iniciar</span>';
      }
      if (btnParar) {
        // Parar sempre disponível se manual ativo (segurança), exceto durante choque
        btnParar.disabled = !manualAtivoUI || modoChoqueAtivo;
        btnParar.style.opacity = modoChoqueAtivo ? '0.45' : '1';
      }
    }

    // =========================================================================
    // PERIFÉRICOS INDEPENDENTES (MANUAL & SEMANAL)
    // =========================================================================
    async function salvarPerifericos() {
      const tp = document.getElementById('chk-temp').checked;
      const bm = document.getElementById('chk-bomba').checked;
      try {
        await fetch('/api/perifericos', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({temp: tp, bomba: bm})
        });
        exibirToast("Periféricos atualizados (Manual e Semanal)", "sucesso");
      } catch (e) {
        exibirToast("Erro ao atualizar periféricos", "erro");
      }
    }

    // =========================================================================
    // REDE WI-FI DO CLIENTE (STA) E SENHA DO PONTO DE ACESSO
    // =========================================================================
    async function buscarRedesWifi() {
      const box = document.getElementById('wifi-lista');
      box.innerHTML = '<span style="font-size:0.7rem;color:var(--muted);">Buscando redes (pode levar alguns segundos)...</span>';
      try {
        const res = await fetch('/api/wifi/scan', { cache: 'no-store' });
        const redes = await res.json();
        if (!Array.isArray(redes) || redes.length === 0) {
          box.innerHTML = '<span style="font-size:0.7rem;color:var(--muted);">Nenhuma rede encontrada.</span>';
          return;
        }
        box.innerHTML = redes.map(r => {
          const nome = (r.ssid || '(sem nome)').replace(/</g, '&lt;');
          return `<div onclick="selecionarRede(this.dataset.s)" data-s="${(r.ssid || '').replace(/"/g, '&quot;')}" style="padding:6px 8px;margin-bottom:4px;background:#0a0f1b;border:1px solid var(--border);border-radius:6px;cursor:pointer;font-size:0.72rem;">${nome} <span style="color:var(--muted);">${r.rssi} dBm${r.enc ? ' <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-lock"></use></svg>' : ''}</span></div>`;
        }).join('');
      } catch (e) {
        box.innerHTML = '<span style="font-size:0.7rem;color:#fca5a5;">Falha ao buscar redes.</span>';
      }
    }
    function selecionarRede(ssid) {
      document.getElementById('wifi-ssid').value = ssid;
      document.getElementById('wifi-senha').focus();
    }
    async function conectarWifi() {
      const ssid = document.getElementById('wifi-ssid').value.trim();
      const senha = document.getElementById('wifi-senha').value;
      if (!ssid) { exibirToast('Informe o nome da rede (SSID).', 'aviso'); return; }
      try {
        const res = await fetch('/api/wifi/config', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({ssid: ssid, senha: senha})
        });
        const d = await res.json();
        exibirToast(d.mensagem || 'Conectando...', res.ok ? 'sucesso' : 'erro');
      } catch (e) { exibirToast('Falha ao conectar.', 'erro'); }
    }
    async function esquecerWifi() {
      try {
        await fetch('/api/wifi/config', { method:'POST', headers:{'Content-Type':'application/json'}, body: JSON.stringify({esquecer:true}) });
        exibirToast('Rede esquecida.', 'info');
      } catch (e) {}
    }

    function formatarHorarioEsp32(epoch) {
      return new Intl.DateTimeFormat('pt-BR', {
        timeZone: 'America/Sao_Paulo',
        dateStyle: 'short',
        timeStyle: 'medium'
      }).format(new Date(epoch * 1000));
    }

    async function carregarEstadoHorario() {
      const atual = document.getElementById('hora-esp32-atual');
      const origem = document.getElementById('hora-esp32-origem');
      const ultimoSync = document.getElementById('hora-esp32-sync');
      const btnSincronizar = document.getElementById('btn-sincronizar-horario');
      if (!atual || !origem || !ultimoSync) return;
      try {
        const res = await fetch('/api/tempo', { cache: 'no-store' });
        if (!res.ok) throw new Error('HTTP ' + res.status);
        const d = await res.json();
        const nomesOrigem = {
          ntp: 'Sincronizado por NTP',
          dispositivo: 'Sincronizado com este dispositivo',
          restaurada: 'Restaurado da memória (pode estar desatualizado)',
          nao_sincronizada: 'Ainda não sincronizado',
          desconhecida: 'Origem desconhecida'
        };
        atual.textContent = d.valido ? formatarHorarioEsp32(d.epoch) : 'Horário inválido';
        origem.textContent = nomesOrigem[d.origem] || 'Origem desconhecida';
        if (btnSincronizar) btnSincronizar.style.display = d.origem === 'ntp' ? 'none' : '';
        ultimoSync.textContent = d.ultima_sincronizacao_epoch
          ? formatarHorarioEsp32(d.ultima_sincronizacao_epoch)
          : 'Sem sincronização registrada';
      } catch (e) {
        atual.textContent = 'Falha ao consultar';
        origem.textContent = '—';
        ultimoSync.textContent = '—';
        console.error('[HORARIO] Erro ao consultar relógio do ESP32:', e);
      }
    }

    async function aplicarHorario(epoch) {
      const res = await fetch('/api/tempo/ajustar', {
        method: 'POST',
        headers: {'Content-Type': 'application/json'},
        body: JSON.stringify({ epoch: epoch })
      });
      const d = await res.json();
      if (!res.ok) throw new Error(d.mensagem || ('HTTP ' + res.status));
      await carregarEstadoHorario();
      exibirToast(
        d.persistido
          ? 'Relógio ajustado. A programação semanal será reavaliada.'
          : 'Relógio ajustado, mas não foi possível salvar na memória. Verifique a programação.',
        d.persistido ? 'sucesso' : 'aviso'
      );
    }

    async function sincronizarHorarioDispositivo() {
      if (!(await showConfirm(
        'O relógio do ESP32 será ajustado pelo horário deste dispositivo. Isso pode iniciar ou interromper uma janela da programação semanal. Deseja continuar?',
        'Sincronizar relógio'
      ))) return;
      try {
        await aplicarHorario(Math.floor(Date.now() / 1000));
      } catch (e) {
        console.error('[HORARIO] Erro ao sincronizar com dispositivo:', e);
        exibirToast('Não foi possível sincronizar o relógio: ' + e.message, 'erro');
      }
    }

    async function salvarSenhaAP() {
      const senha = document.getElementById('ap-senha').value;
      try {
        const res = await fetch('/api/wifi/ap', { method:'POST', headers:{'Content-Type':'application/json'}, body: JSON.stringify({senha: senha}) });
        const d = await res.json();
        exibirToast(d.mensagem || 'Senha atualizada', res.ok ? 'sucesso' : 'erro');
      } catch (e) {}
    }

    // BLOCO 3A: DOSAGEM DE COBRE — a antiga calculadora foi removida; o card de
    // medições exibe diretamente as horas estimadas para atingir o alvo (0,30 ppm).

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
    async function salvarVolumePiscina() {
      const vol = lerMilhar('inp-piscina-vol');
      if (!(vol >= 1000 && vol <= 1000000)) {
        exibirToast('Informe um volume válido (1.000 a 1.000.000 litros).', 'aviso');
        return;
      }
      try {
        const res = await fetch('/api/volume', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({volume_litros: vol})
        });
        if (res.ok) exibirToast(`Volume da piscina (${vol.toLocaleString('pt-BR')} L) salvo!`, 'sucesso');
        else exibirToast('Falha ao salvar o volume.', 'erro');
      } catch (e) {
        exibirToast('Falha ao salvar o volume.', 'erro');
      }
    }

    // =========================================================================
    // BLOCO 2: VALIDAÇÃO ANTI-SOBREPOSIÇÃO DE HORÁRIOS & GESTÃO DA AGENDA
    // =========================================================================
    function converterMinutos(hhmm) {
      if (!hhmm || typeof hhmm !== 'string' || !hhmm.includes(':')) return 0;
      const [h, m] = hhmm.split(':').map(Number);
      return (h || 0) * 60 + (m || 0);
    }

    function validarJanelasDia(janelas) {
      const erros = {};
      let msgGeral = null;
      const intervaloMinimoMin = 10;

      // 1. Validar que o término de cada janela habilitada é estritamente posterior ao início
      for (let i = 0; i < janelas.length; i++) {
        if (!janelas[i].hab) continue;
        const iniMin = converterMinutos(janelas[i].ini);
        const fimMin = converterMinutos(janelas[i].fim);

        if (fimMin <= iniMin) {
          erros[i] = `Fim (${janelas[i].fim}) deve ser posterior ao início (${janelas[i].ini})`;
          if (!msgGeral) {
            msgGeral = `Janela ${i + 1} (${janelas[i].ini} às ${janelas[i].fim}): Horário de término deve ser posterior ao início.`;
          }
        }
      }

      // 2. Validar que não há sobreposição temporal entre janelas habilitadas do mesmo dia
      for (let i = 0; i < janelas.length; i++) {
        if (!janelas[i].hab) continue;
        const iniA = converterMinutos(janelas[i].ini);
        const fimA = converterMinutos(janelas[i].fim);
        if (fimA <= iniA) continue; // Inversão de horário já registrada

        for (let j = i + 1; j < janelas.length; j++) {
          if (!janelas[j].hab) continue;
          const iniB = converterMinutos(janelas[j].ini);
          const fimB = converterMinutos(janelas[j].fim);
          if (fimB <= iniB) continue;

          // Janelas sobrepostas ou separadas por menos de 10 minutos podem
          // manter a saída ligada continuamente na transição entre elas.
          const sobreposicao = Math.max(iniA, iniB) < Math.min(fimA, fimB);
          const intervaloCurtoAB = fimA <= iniB && iniB - fimA < intervaloMinimoMin;
          const intervaloCurtoBA = fimB <= iniA && iniA - fimB < intervaloMinimoMin;
          if (sobreposicao) {
            erros[i] = `Sobreposição com Janela ${j + 1} (${janelas[j].ini} - ${janelas[j].fim})`;
            erros[j] = `Sobreposição com Janela ${i + 1} (${janelas[i].ini} - ${janelas[i].fim})`;
            if (!msgGeral) {
              msgGeral = `Sobreposição detectada entre Janela ${i + 1} (${janelas[i].ini} - ${janelas[i].fim}) e Janela ${j + 1} (${janelas[j].ini} - ${janelas[j].fim})!`;
            }
          } else if (intervaloCurtoAB || intervaloCurtoBA) {
            const termina = intervaloCurtoAB ? i : j;
            const inicia = intervaloCurtoAB ? j : i;
            const intervalo = intervaloCurtoAB ? iniB - fimA : iniA - fimB;
            const mensagem = `Janela ${termina + 1} termina às ${janelas[termina].fim} e Janela ${inicia + 1} começa às ${janelas[inicia].ini}: intervalo de ${intervalo} min. Mantenha pelo menos 10 minutos entre janelas para evitar operação contínua.`;
            erros[i] = `Intervalo de ${intervalo} min com Janela ${j + 1}; mantenha pelo menos 10 min.`;
            erros[j] = `Intervalo de ${intervalo} min com Janela ${i + 1}; mantenha pelo menos 10 min.`;
            if (!msgGeral) msgGeral = mensagem;
          }
        }
      }

      return {
        temErro: Object.keys(erros).length > 0,
        mensagemGeral: msgGeral,
        errosPorJanela: erros
      };
    }

    function renderizarJanelas() {
      const cont = document.getElementById('janelas-container');
      cont.innerHTML = '';
      const dia = agenda[diaAtivo];
      const primeiraAtiva = dia.findIndex(j => j.hab);

      dia.forEach((j, idx) => {
        const d = document.createElement('div');
        d.id = `win-card-${idx}`;
        const expandida = j.hab && idx === primeiraAtiva;
        d.className = `win-item${j.hab ? ' active-window' : ''}${expandida ? ' expanded' : ''}`;
        d.innerHTML = `
          <div class="win-header">
            <button type="button" class="win-summary" onclick="alternarDetalhesJanela(${idx})" aria-expanded="${expandida}" aria-controls="win-details-${idx}">
              <span class="win-summary-title">Janela ${idx + 1}</span>
              <span class="win-summary-meta">
                <span class="win-summary-time" id="win-summary-time-${idx}">${j.ini}–${j.fim}</span>
                <span class="win-summary-state" id="win-summary-state-${idx}">${j.hab ? 'Ativa' : 'Desativada'}</span>
                <span class="win-summary-chevron" aria-hidden="true">⌄</span>
              </span>
            </button>
            <label class="switch" aria-label="Ativar janela ${idx + 1}">
              <input type="checkbox" ${j.hab ? 'checked' : ''} onchange="atualizarHabJanela(${idx}, this.checked)">
              <span class="slider"></span>
            </label>
          </div>
          <div class="win-details" id="win-details-${idx}">
            <div class="win-fields">
              <div class="win-time">
                <span class="win-time-lbl">Início</span>
                <button type="button" class="win-time-input" id="win-time-${idx}-ini" aria-label="Início da janela ${idx + 1}: ${j.ini}" onclick="abrirSeletorHorario(${idx},'ini')"><span aria-hidden="true">◷</span> ${j.ini}</button>
              </div>
              <div class="win-time">
                <span class="win-time-lbl">Fim</span>
                <button type="button" class="win-time-input" id="win-time-${idx}-fim" aria-label="Fim da janela ${idx + 1}: ${j.fim}" onclick="abrirSeletorHorario(${idx},'fim')"><span aria-hidden="true">◷</span> ${j.fim}</button>
              </div>
            </div>
            <div class="win-slider-box">
              <div class="win-slider-header">
                <span style="color:var(--muted);">Potência da Janela</span>
                <span style="color:var(--cyan); font-family:monospace; font-weight:800; font-size:0.85rem;" id="pwm-val-${idx}">${j.pwm}%</span>
              </div>
              <input type="range" min="0" max="100" value="${j.pwm}"
                oninput="document.getElementById('pwm-val-${idx}').textContent = this.value + '%'; agenda[${diaAtivo}][${idx}].pwm = parseInt(this.value); agendaModificada = true; verificarEExibirAlertaConflito();">
            </div>
            <div id="win-err-${idx}" class="win-error" style="display:none;"></div>
          </div>
        `;
        cont.appendChild(d);
      });

      verificarEExibirAlertaConflito();
    }

    function atualizarPreviaSeletorHorario() {
      const hora = document.getElementById('time-picker-hour').value;
      const minuto = document.getElementById('time-picker-minute').value;
      document.getElementById('time-picker-preview').textContent = `${hora}:${minuto}`;
    }

    function abrirSeletorHorario(idx, campo) {
      horarioEmEdicao = { idx, campo };
      const atual = agenda[diaAtivo][idx][campo] || '00:00';
      const [horaAtual, minutoAtual] = atual.split(':');
      const seletorHora = document.getElementById('time-picker-hour');
      const seletorMinuto = document.getElementById('time-picker-minute');
      if (!seletorHora.options.length) {
        for (let hora = 0; hora < 24; hora++) {
          const valor = String(hora).padStart(2, '0');
          seletorHora.add(new Option(`${valor} h`, valor));
        }
        for (let minuto = 0; minuto < 60; minuto += 5) {
          const valor = String(minuto).padStart(2, '0');
          seletorMinuto.add(new Option(`${valor} min`, valor));
        }
        seletorHora.addEventListener('change', atualizarPreviaSeletorHorario);
        seletorMinuto.addEventListener('change', atualizarPreviaSeletorHorario);
      }
      seletorHora.value = horaAtual;
      seletorMinuto.value = minutoAtual;
      atualizarPreviaSeletorHorario();
      const backdrop = document.getElementById('time-picker-backdrop');
      backdrop.classList.add('open');
      backdrop.setAttribute('aria-hidden', 'false');
      document.addEventListener('keydown', tratarTeclaSeletorHorario);
    }

    function tratarTeclaSeletorHorario(evento) {
      if (evento.key === 'Escape') fecharSeletorHorario(false);
    }

    function fecharSeletorHorario(confirmar) {
      const backdrop = document.getElementById('time-picker-backdrop');
      backdrop.classList.remove('open');
      backdrop.setAttribute('aria-hidden', 'true');
      document.removeEventListener('keydown', tratarTeclaSeletorHorario);
      if (!confirmar || !horarioEmEdicao) {
        horarioEmEdicao = null;
        return;
      }
      const valor = `${document.getElementById('time-picker-hour').value}:${document.getElementById('time-picker-minute').value}`;
      const { idx, campo } = horarioEmEdicao;
      horarioEmEdicao = null;
      atualizarHorarioJanela(idx, campo, valor);
    }

    function alternarDetalhesJanela(idx) {
      const card = document.getElementById(`win-card-${idx}`);
      const botao = card && card.querySelector('.win-summary');
      if (!card || !botao) return;
      const expandida = card.classList.toggle('expanded');
      botao.setAttribute('aria-expanded', String(expandida));
    }

    function atualizarHabJanela(idx, hab) {
      agenda[diaAtivo][idx].hab = hab;
      agendaModificada = true;
      const card = document.getElementById(`win-card-${idx}`);
      if (card) {
        card.classList.toggle('active-window', hab);
        const estado = document.getElementById(`win-summary-state-${idx}`);
        if (estado) estado.textContent = hab ? 'Ativa' : 'Desativada';
        if (hab && !card.classList.contains('expanded')) alternarDetalhesJanela(idx);
      }
      verificarEExibirAlertaConflito();
    }

    function atualizarHorarioJanela(idx, campo, valor) {
      if (!/^(?:[01]\d|2[0-3]):[0-5][05]$/.test(valor)) {
        exibirToast('Escolha um horário válido em intervalos de 5 minutos.', 'aviso');
        return;
      }
      agenda[diaAtivo][idx][campo] = valor;
      agendaModificada = true;
      const campoHorario = document.getElementById(`win-time-${idx}-${campo}`);
      if (campoHorario) {
        campoHorario.innerHTML = `<span aria-hidden="true">◷</span> ${valor}`;
        campoHorario.setAttribute('aria-label', `${campo === 'ini' ? 'Início' : 'Fim'} da janela ${idx + 1}: ${valor}`);
      }
      const resumo = document.getElementById(`win-summary-time-${idx}`);
      if (resumo) resumo.textContent = `${agenda[diaAtivo][idx].ini}–${agenda[diaAtivo][idx].fim}`;
      verificarEExibirAlertaConflito();
    }

    function verificarEExibirAlertaConflito() {
      const alertaDiv = document.getElementById('sem-alerta-conflito');
      const btnSalvar = document.getElementById('btn-salvar-semanal');
      const resultado = validarJanelasDia(agenda[diaAtivo]);

      // Atualiza feedbacks visuais e mensagens de erro individuais nas janelas
      for (let i = 0; i < agenda[diaAtivo].length; i++) {
        const errDiv = document.getElementById(`win-err-${i}`);
        const card = document.getElementById(`win-card-${i}`);
        const erroJanela = resultado.errosPorJanela[i];
        if (errDiv && card) {
          if (erroJanela) {
            errDiv.style.display = 'block';
            setTablerLabel(errDiv, 'alert-triangle', erroJanela);
            card.style.borderColor = '#dc2626';
            if (!card.classList.contains('expanded')) alternarDetalhesJanela(i);
          } else {
            errDiv.style.display = 'none';
            errDiv.textContent = '';
            card.style.borderColor = agenda[diaAtivo][i].hab ? '#0e7490' : 'var(--border)';
          }
        }
      }

      if (resultado.temErro) {
        if (alertaDiv) {
          alertaDiv.style.display = 'block';
          alertaDiv.className = 'banner warn';
          alertaDiv.innerHTML = `<strong>${tablerIcon('alert-triangle')} Conflito de Horário:</strong> ${resultado.mensagemGeral}`;
        }
        if (btnSalvar) {
          btnSalvar.disabled = true;
          btnSalvar.style.opacity = '0.5';
          btnSalvar.style.cursor = 'not-allowed';
          setTablerLabel(btnSalvar, 'alert-triangle', 'Corrija conflitos');
          btnSalvar.className = 'btn-act btn-stop';
          btnSalvar.style.color = 'var(--muted)';
          btnSalvar.style.borderColor = 'var(--border)';
        }
      } else {
        if (alertaDiv) {
          alertaDiv.style.display = 'none';
          alertaDiv.textContent = '';
        }
        if (btnSalvar) {
          if (agendaModificada) {
            btnSalvar.disabled = false;
            btnSalvar.style.opacity = '1';
            btnSalvar.style.cursor = 'pointer';
            setTablerLabel(btnSalvar, 'device-floppy', 'Salvar semana');
            btnSalvar.className = 'btn-act btn-start';
            btnSalvar.style.color = '#020617';
            btnSalvar.style.borderColor = 'transparent';
          } else {
            btnSalvar.disabled = true;
            btnSalvar.style.opacity = '0.9';
            btnSalvar.style.cursor = 'default';
            setTablerLabel(btnSalvar, 'circle-check', 'Salva');
            btnSalvar.className = 'btn-act btn-stop';
            btnSalvar.style.color = '#a7f3d0';
            btnSalvar.style.borderColor = '#059669';
          }
        }
      }
    }

    function trocarDiaSemana(d) {
      diaAtivo = d;
      document.querySelectorAll('.day-tab').forEach((b, i) => b.classList.toggle('active', i === d));
      renderizarJanelas();
    }

    function copiarDiaTodaSemana(btn) {
      const res = validarJanelasDia(agenda[diaAtivo]);
      if (res.temErro) {
        exibirToast("Erro ao copiar: o dia atual possui horários em conflito!", "erro");
        if (btn) {
          const t0 = btn.textContent;
          setTablerLabel(btn, 'alert-triangle', 'Conflito');
          btn.style.background = "#450a0a";
          setTimeout(() => { btn.textContent = t0; btn.style.background = ""; }, 1500);
        }
        return;
      }
      const modelo = JSON.parse(JSON.stringify(agenda[diaAtivo]));
      agenda = Array.from({length: 7}, () => JSON.parse(JSON.stringify(modelo)));
      agendaModificada = true;
      verificarEExibirAlertaConflito();
      exibirToast("Configuração do dia copiada para toda a semana!", "sucesso");
      if (btn) {
        const t0 = btn.textContent;
        setTablerLabel(btn, 'circle-check', 'Copiado');
        btn.style.background = "#064e3b";
        btn.style.color = "#a7f3d0";
        setTimeout(() => { btn.textContent = t0; btn.style.background = ""; btn.style.color = ""; }, 1500);
      }
    }

    async function salvarProgramacaoSemanal() {
      const NOMES_DIAS = ['DOMINGO', 'SEGUNDA', 'TERÇA', 'QUARTA', 'QUINTA', 'SEXTA', 'SÁBADO'];
      for (let d = 0; d < 7; d++) {
        const res = validarJanelasDia(agenda[d]);
        if (res.temErro) {
          trocarDiaSemana(d);
          exibirToast(`Corrija o conflito em ${NOMES_DIAS[d]} antes de salvar!`, "aviso");
          return;
        }
      }

      const btnSalvar = document.getElementById('btn-salvar-semanal');
      if (btnSalvar) {
        btnSalvar.disabled = true;
        setTablerLabel(btnSalvar, 'hourglass', 'Salvando na memória flash...');
      }

      try {
        const res = await fetch('/api/semanal', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({agenda})
        });
        if (!res.ok) throw new Error(`HTTP ${res.status}`);
        
        agendaModificada = false;
        verificarEExibirAlertaConflito();
        exibirToast("Programação semanal salva com sucesso na NVS!", "sucesso");
        console.log("[NVS] Programação semanal consistente salva com sucesso.");
      } catch (e) {
        console.error(e);
        exibirToast("Falha ao salvar programação: " + (e.message || e), "erro");
        if (btnSalvar) {
          btnSalvar.disabled = false;
          setTablerLabel(btnSalvar, 'rotate', 'Tentar novamente');
          btnSalvar.className = 'btn-act btn-start';
        }
      }
    }

    async function resetarFalhaUI() {
      if (!(await showConfirm('Confirmar reset de falha e reativar o sistema?'))) return;
      try {
        await fetch('/api/reset', { method: 'POST' });
        await atualizarDados();
      } catch (e) {
        await showAlert('Falha ao enviar reset: ' + (e.message || e));
      }
    }

    async function resetarReferenciaEletrodos() {
      if (!(await showConfirm('Reiniciar a referência dos eletrodos?\n\nIsto apaga a linha de tendência de resistência e o sistema vai recalibrar automaticamente após nova ionização. Use apenas após limpar ou trocar os eletrodos.'))) return;
      try {
        const res = await fetch('/api/eng/reset_resistencia', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'}
        });
        if (!res.ok) throw new Error('HTTP ' + res.status);
        exibirToast("Referência dos eletrodos reiniciada!", "sucesso");
        await atualizarDados();
      } catch (e) { console.error(e); exibirToast("Falha ao reiniciar referência.", "erro"); }
    }

    // =========================================================================
    // BLOCO 1B: POLLING RESILIENTE COM CONTROLE DE TIMEOUT E ANTI-TRAVAMENTO
    // =========================================================================
    async function atualizarDados() {
      if (atualizacaoEmAndamento) return; // Evita empilhamento de requisições
      atualizacaoEmAndamento = true;

      try {
        const controller = new AbortController();
        const timeoutId = setTimeout(() => controller.abort(), 2800);

        const res = await fetch('/api/estado', {
          cache: 'no-store',
          signal: controller.signal
        });
        clearTimeout(timeoutId);

        if (!res.ok) {
          throw new Error(`HTTP ${res.status}`);
        }

        const d = await res.json();
        
        // Marca timestamp de sucesso para o indicador de conexão
        ultimaAtualizacaoSucesso = Date.now();
        atualizarIndicadorConexao();

        // Extração compatível tanto com payload flat do ESP32 quanto simulador
        const rVal = d.resistividade_ohm !== undefined ? d.resistividade_ohm : (d.sensores ? d.sensores.resistividade_ohm : 0);
        const rMedia = d.resistividade_media_ohm !== undefined ? d.resistividade_media_ohm : (d.sensores ? d.sensores.r_media_ohm : 0);
        const devPct = d.divergencia_pct !== undefined ? d.divergencia_pct : (d.sensores ? d.sensores.divergencia_pct : 0);
        const alarmeR = d.alarme_divergencia !== undefined ? d.alarme_divergencia : (d.sensores ? d.sensores.alarme_resistividade : false);
        const deltaPolPct = d.delta_polaridade_pct !== undefined ? d.delta_polaridade_pct : 0;
        const alarmePol = d.alarme_polaridade_divergente !== undefined ? d.alarme_polaridade_divergente : false;
        const resCalibrado = d.resistencia_calibrado !== undefined ? d.resistencia_calibrado : false;
        const msCalib = d.ms_ionizacao_calibracao !== undefined ? d.ms_ionizacao_calibracao : 0;
        const temFalha = (d.estado === 'FAULT') || (d.falha_codigo && d.falha_codigo.length > 0) || (d.falha && d.falha.ativa);
        const codFalha = d.falha_codigo || (d.falha ? d.falha.codigo : 'FAULT');
        const msgFalha = d.falha_msg || (d.falha ? d.falha.mensagem : 'Falha ativa');
        const potHab = d.potencia_habilitada !== undefined ? d.potencia_habilitada : (d.potencia ? d.potencia.habilitada : false);
        const tempAtiva = d.sensor_temp_hab !== undefined ? d.sensor_temp_hab : d.temp_ativa;
        const bombaLig = d.bomba_ligada !== undefined ? d.bomba_ligada : false;
        const polDireta = d.polaridade_direta !== undefined ? d.polaridade_direta : true;
        const pwmAtual = d.corrente_atual_pct !== undefined ? d.corrente_atual_pct : (d.pwm_atual || 0);
        const horasAtivas = d.horas_ativas || 0;

        // Atualização dos elementos
        document.getElementById('st-badge').textContent = ESTADO_LABEL[d.estado] || d.estado || 'EM ESPERA';
        if (d.modo) atualizarModoUI(d.modo);
        
        // ---- FAIXA DE STATUS DE OPERAÇÃO (todos os modos) ----
        atualizarStatusOperacao(d);
        
        // ---- IONIZANDO GLOBAL (para badge no topo) ----
        ionizandoUI = (pwmAtual > 0) ||
          ['RAMPA_SUBIDA', 'RUNNING', 'ESTABILIZANDO', 'SONDAGEM', 'PRE_BOMBA'].includes(d.estado || 'OFF');
        
        atualizarWifiIcon(d.rssi_dbm !== undefined ? Number(d.rssi_dbm) : 0,
                          d.wifi_conectado !== undefined ? !!d.wifi_conectado : false);
        atualizarDiaHora();
        
        // Status da célula para o usuário final (sem expor Ω bruto)
        const statusEl = document.getElementById('diag-r-status');
        if (statusEl) {
          statusEl.className = 'badge';
          if (alarmeR || alarmePol) {
            statusEl.style.background = '#4c0519';
            setTablerLabel(statusEl, 'alert-triangle', 'Eletrodo precisa de atenção');
          } else if (!resCalibrado) {
            statusEl.style.background = '#1e293b';
            setTablerLabel(statusEl, 'hourglass', 'Avaliando eletrodo…');
          } else {
            statusEl.style.background = '#064e3b';
            setTablerLabel(statusEl, 'circle-check', 'Eletrodo saudável');
          }
        }

        // Falhas Ativas & Intertravamento Imediato do Modo Choque
        const bFalha = document.getElementById('banner-falha');
        const btnResetFalha = document.getElementById('btn-reset-falha');
        if (temFalha) {
          bFalha.style.display = 'block';
          if (btnResetFalha) btnResetFalha.style.display = 'block';
          document.getElementById('banner-falha-cod').textContent = codFalha;
          document.getElementById('banner-falha-msg').textContent = msgFalha;
          
          if (modoChoqueAtivo) {
            console.warn("[INTERTRAVAMENTO] Falha do sistema detectada! Modo Choque desativado.");
            atualizarUIModoChoque(false, 0);
          }
        } else {
          bFalha.style.display = 'none';
          if (btnResetFalha) btnResetFalha.style.display = 'none';
        }

        // Banner de saúde do eletrodo — mostra quando há alarme de resistência ou polaridade
        const bannerRes = document.getElementById('banner-resistividade');
        if (bannerRes) {
          bannerRes.style.display = (alarmeR || alarmePol) ? 'block' : 'none';
        }

        // Sincronização do status do Modo Choque retornado pelo ESP32 (/api/estado)
        const choqueAtivoSrv = (typeof d.modo_choque === 'boolean') ? d.modo_choque : (d.choque && d.choque.ativo);
        const choqueRestanteSrv = (typeof d.choque_restante_s === 'number') ? d.choque_restante_s : (d.choque ? d.choque.tempo_restante_s : 0);

        if (choqueAtivoSrv !== undefined) {
          if (choqueAtivoSrv) {
            tempoRestanteChoqueSeg = choqueRestanteSrv;
            if (!modoChoqueAtivo) {
              atualizarUIModoChoque(true, tempoRestanteChoqueSeg);
            }
          } else {
            if (modoChoqueAtivo) {
              atualizarUIModoChoque(false, 0);
            }
          }
        }

        // Rampa e PWM
        document.getElementById('ramp-fill').style.width = pwmAtual + '%';
        document.getElementById('ramp-txt').textContent = d.em_rampa ? `Rampa em curso: ${pwmAtual}%` : `Estável em ${pwmAtual}%`;

        // Horímetro
        document.getElementById('diag-horas-ativas').textContent = Number(horasAtivas).toFixed(1) + ' h';

        // Estado dos Switches (periféricos comuns)
        if (document.getElementById('chk-temp')) document.getElementById('chk-temp').checked = tempAtiva;
        const bombaHab = d.bomba_hab !== undefined ? d.bomba_hab : false;
        if (document.getElementById('chk-bomba')) document.getElementById('chk-bomba').checked = bombaHab;

        // Status da rede Wi-Fi (STA)
        const wst = document.getElementById('wifi-status');
        if (wst) wst.textContent = d.wifi_conectado ? ('Conectado: ' + (d.wifi_ssid || '') + ' (' + (d.wifi_ip || '') + ')') : 'Não conectado (AP ativo)';

        // Volume da piscina: só mostra o valor percebido se já foi definido pelo usuário
        const volEl = document.getElementById('inp-piscina-vol');
        if (volEl && !volEl.matches(':focus') && d.volume_definido) {
          volEl.value = Number(d.volume_litros || 0).toLocaleString('pt-BR');
        }
        const volAviso = document.getElementById('vol-aviso');
        if (volAviso) volAviso.style.display = d.volume_definido ? 'none' : 'block';

        // Exclusão mútua Manual x Choque (estado vindo do ESP32)
        manualAtivoUI = (d.manual_ativo !== undefined) ? d.manual_ativo : false;
        atualizarBloqueiosModo();
      } catch (erro) {
        console.warn("[HEARTBEAT] Falha no polling de estado:", erro.message || erro);
        atualizarIndicadorConexao();
      } finally {
        atualizacaoEmAndamento = false;
      }

      // Atualiza tabela de auditoria sem bloquear fluxo principal
      try {
        const resAud = await fetch('/api/auditoria/falhas', { cache: 'no-store' });
        if (resAud.ok) {
          const fa = await resAud.json();
          const tbody = document.getElementById('audit-table-body');
          if (fa && Array.isArray(fa) && fa.length > 0) {
            tbody.innerHTML = fa.map(f => `
              <tr>
                <td>${f.data || '--'}</td>
                <td style="color:var(--red); font-weight:700;">${f.codigo || 'FALHA'}</td>
                <td>${f.motivo || '--'}</td>
                <td>${Number(f.v || 0).toFixed(1)}V</td>
                <td>${Number(f.a || 0).toFixed(2)}A</td>
                <td>${Number(f.t || 0).toFixed(1)}°C</td>
                <td>${Number(f.r || 0).toFixed(1)}Ω</td>
              </tr>
            `).join('');
          }
        }
      } catch (e) {
        // Falha tolerada na auditoria
      }
    }

    // Hidrata a agenda salva no ESP32 (sobrevive a recarregamentos da página)
    async function carregarAgendaServidor() {
      try {
        const res = await fetch('/api/semanal', { cache: 'no-store' });
        if (!res.ok) return;
        const d = await res.json();
        if (d && Array.isArray(d.agenda) && d.agenda.length === 7) {
          agenda = d.agenda.map(dia => dia.map(j => ({
            hab: !!j.hab,
            ini: j.ini || "00:00",
            fim: j.fim || "00:00",
            pwm: (typeof j.pwm === 'number') ? j.pwm : 100
          })));
          agendaModificada = false;
          renderizarJanelas();
        }
      } catch (e) { /* mantém os padrões locais */ }
    }

    // Inicialização da interface
    // Calculadora de dosagem PPM removida: o card de medições exibe diretamente
    // as horas estimadas para atingir o alvo (0,30 ppm). Atualização em carregarStatusCobre().
    renderizarJanelas();
    carregarAgendaServidor();
    atualizarModoUI(modoUsuarioUI);
    setTimeout(carregarEstadoHorario, 0);
    setInterval(carregarEstadoHorario, 30000);

    // Botão "Reiniciar referência dos eletrodos"
    const btnResetEletrodos = document.getElementById('btn-reset-eletrodos');
    if (btnResetEletrodos) {
      btnResetEletrodos.addEventListener('click', resetarReferenciaEletrodos);
    }

    // Timer de 1s para o badge de conexão com contador regressivo/progressivo
    setInterval(atualizarIndicadorConexao, 1000);
    setInterval(atualizarDiaHora, 10000);
    atualizarDiaHora();
    // Polling contínuo de dados
    setInterval(atualizarDados, 1000);
    atualizarDados();

    // ========================================================================
    // ENHANCED MANUAL BUTTON - PRESS STATE ANIMATIONS
    // ========================================================================
    function initManualButtonPressEffects() {
      const btnManualLigar = document.getElementById('btn-manual-ligar');
      if (!btnManualLigar) return;

      let pressTimeout;

      // Mouse/touch press states
      btnManualLigar.addEventListener('mousedown', function() {
        this.classList.add('press-effect');
        pressTimeout = setTimeout(() => {
          this.classList.add('touch-ripple');
        }, 150);
      });

      btnManualLigar.addEventListener('mouseup', function() {
        clearTimeout(pressTimeout);
        this.classList.remove('touch-ripple');
      });

      btnManualLigar.addEventListener('mouseleave', function() {
        clearTimeout(pressTimeout);
        this.classList.remove('press-effect', 'touch-ripple');
      });

      // Touch device press states
      btnManualLigar.addEventListener('touchstart', function(e) {
        this.classList.add('press-effect', 'touch-ripple');
      });

      btnManualLigar.addEventListener('touchend', function(e) {
        this.classList.remove('touch-ripple');
        setTimeout(() => {
          this.classList.remove('press-effect');
        }, 200);
      });

      // Enhanced button state management with visual feedback
      // NOTA: title é controlado por atualizarBloqueiosModo() (respeita modo/choque)
      function atualizarEstadoBotaoManual() {
        if (manualAtivoUI) {
          btnManualLigar.classList.add('manual-on', 'press-effect');
          btnManualLigar.innerHTML = '<span class="control-icon" aria-hidden="true">●</span><span>Ativo</span>';
        } else {
          btnManualLigar.classList.remove('manual-on', 'press-effect');
          btnManualLigar.innerHTML = '<span class="control-icon" aria-hidden="true"><svg class="icon" width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-player-play"></use></svg></span><span>Iniciar</span>';
        }
      }

      // Update on manual state changes every 500ms
      setInterval(atualizarEstadoBotaoManual, 500);
      // Initial call
      atualizarEstadoBotaoManual();
    }

    // ========================================================================
    // STATUS INDICATORS - SYSTEM STATUS BADGES (mostra TODOS os modos)
    // ========================================================================
    function initStatusIndicators() {
      const topbar = document.querySelector('.top');
      if (!topbar) return;

      // Add status indicators container
      const statusContainer = document.createElement('div');
      statusContainer.className = 'system-status';
      statusContainer.style.cssText = 'display: flex; gap: 8px; align-items: center; margin-left: auto;';
      topbar.appendChild(statusContainer);

      // Add animation styles if not already present
      if (!document.getElementById('status-animations')) {
        const style = document.createElement('style');
        style.id = 'status-animations';
        style.textContent = `
          @keyframes faultPulse {
            0%, 100% { opacity: 0.8; transform: scale(1); }
            50% { opacity: 1; transform: scale(1.02); }
          }
          @keyframes modePulse {
            0%, 100% { opacity: 0.9; }
            50% { opacity: 1; }
          }
          .status-indicator {
            transition: all 0.2s ease;
            display: flex;
            align-items: center;
            gap: 4px;
            padding: 4px 8px;
            border-radius: 999px;
            font-size: 0.6rem;
            font-weight: 700;
            text-transform: uppercase;
            border: 1px solid;
            animation: modePulse 2s ease-in-out infinite;
          }
          .status-indicator:hover {
            transform: translateY(-1px);
            box-shadow: 0 4px 12px rgba(0,0,0,0.2);
          }
          .status-indicator.manual-active {
            background: var(--cyan-glow);
            color: var(--cyan);
            border-color: var(--cyan);
          }
          .status-indicator.agendado-active {
            background: #172554;
            color: #60a5fa;
            border-color: #1e40af;
          }
          .status-indicator.acompanha-active {
            background: #064e3b;
            color: #a7f3d0;
            border-color: #059669;
          }
          .status-indicator.fault {
            background: #450a0a;
            color: #fca5a5;
            border-color: #dc2626;
            animation: faultPulse 1s ease-in-out infinite;
          }
        `;
        document.head.appendChild(style);
      }

      function atualizarStatusIndicators() {
        const container = document.querySelector('.system-status');
        if (!container) return;

        const badges = [];

        // Indicador do MODO DE OPERAÇÃO ATUAL (sempre visível)
        const modoIcons = {
          'MANUAL': 'hand-stop',
          'AGENDADO': 'calendar-time',
          'ACOMPANHA_BOMBA': 'plug-connected'
        };
        const modoLabels = {
          'MANUAL': 'MANUAL',
          'AGENDADO': 'AGENDADO',
          'ACOMPANHA_BOMBA': 'ACOMPANHA'
        };
        const modoClasses = {
          'MANUAL': 'manual-active',
          'AGENDADO': 'agendado-active',
          'ACOMPANHA_BOMBA': 'acompanha-active'
        };

        const modoAtual = modoUsuarioUI || 'ACOMPANHA_BOMBA';
        badges.push(`
          <div class="status-indicator ${modoClasses[modoAtual] || ''}">
            <span>${tablerIcon(modoIcons[modoAtual] || 'plug-connected', 18)}</span>
            <span>${modoLabels[modoAtual] || 'ACOMPANHA'}</span>
          </div>
        `);

        // Fault indicator
        const estadoAtual = document.getElementById('st-badge')?.textContent || '';
        if (estadoAtual === 'FALHA') {
          badges.push(`
            <div class="status-indicator fault">
              <span>${tablerIcon('alert-triangle', 18)}</span>
              <span>FALHA</span>
            </div>
          `);
        }

        container.innerHTML = badges.join('');
      }

      // Update status indicators every 1 second (mais responsivo)
      setInterval(atualizarStatusIndicators, 1000);
      atualizarStatusIndicators();
    }

    // Initialize enhancements
    initManualButtonPressEffects();
    initStatusIndicators();

    // ========================================================================
    // MEDIÇÕES DE COBRE (INTERFACE SIMPLES PARA USUÁRIO COMUM)
    // ========================================================================
    let cuHistoricoVisivel = false;

    async function carregarStatusCobre() {
      try {
        const res = await fetch('/api/cobre/status', { cache: 'no-store' });
        if (!res.ok) return;
        const d = await res.json();

        const ppmEst = d.ppm_estimado !== undefined ? Number(d.ppm_estimado) : null;
        const elEst = document.getElementById('cu-ppm-estimado');
        const elStatus = document.getElementById('cu-status-texto');
        if (ppmEst !== null) {
          elEst.textContent = ppmEst.toFixed(2) + ' ppm';
          if (ppmEst < 0.20) {
            setTablerLabel(elStatus, 'alert-triangle', 'Abaixo do ideal (0.20-0.40 ppm)');
            elStatus.style.color = '#f59e0b';
          } else if (ppmEst > 0.40) {
            setTablerLabel(elStatus, 'alert-triangle', 'Acima do ideal (0.20-0.40 ppm)');
            elStatus.style.color = '#ef4444';
          } else {
            setTablerLabel(elStatus, 'circle-check', 'Dentro da faixa ideal (0.20-0.40 ppm)');
            elStatus.style.color = '#10b981';
          }
        } else {
          elEst.textContent = '--.- ppm';
          elStatus.textContent = 'Volume da piscina não definido';
          elStatus.style.color = 'var(--muted)';
        }

        // Horas estimadas para atingir o alvo (0,30 ppm) — modelo Faraday a 100% de corrente
        const elHoras = document.getElementById('cu-horas-alvo');
        if (elHoras) {
          const vol = lerMilhar('inp-piscina-vol');
          if (ppmEst === null || !(vol > 0)) {
            elHoras.textContent = '-- h';
          } else if (ppmEst >= 0.30) {
            elHoras.textContent = '0,0 h';
          } else {
            const massa = ((0.30 - ppmEst) * vol) / 1000.0; // g de Cu (1 ppm = 1 mg/L)
            const horas = massa / 1.185;                    // Lei de Faraday a 1,0 A
            elHoras.textContent = horas.toFixed(1).replace('.', ',') + ' h';
          }
        }

        if (d.tem_medicao) {
          document.getElementById('cu-ultima-medicao').textContent = Number(d.ppm_ultima_medida).toFixed(2) + ' ppm';
          const dias = Number(d.dias_desde_medida || 0);
          if (dias < 1) {
            document.getElementById('cu-dias-medicao').textContent = 'Há menos de 1 dia';
          } else {
            document.getElementById('cu-dias-medicao').textContent = 'Há ' + dias.toFixed(1) + ' dias';
          }
        } else {
          document.getElementById('cu-ultima-medicao').textContent = '— ppm';
          document.getElementById('cu-dias-medicao').textContent = 'Nenhuma medição registrada';
        }

        const badge = document.getElementById('cu-status-badge');
        if (badge) {
          if (d.tem_medicao && ppmEst !== null && ppmEst >= 0.20 && ppmEst <= 0.40) {
            badge.textContent = 'OK';
            badge.style.background = '#064e3b';
            badge.style.color = '#6ee7b7';
            badge.style.borderColor = '#059669';
          } else if (!d.tem_medicao) {
            badge.textContent = 'SEM MEDIÇÃO';
            badge.style.background = '#451a03';
            badge.style.color = '#fde68a';
            badge.style.borderColor = '#d97706';
          } else {
            badge.textContent = 'ATENÇÃO';
            badge.style.background = '#451a03';
            badge.style.color = '#fde68a';
            badge.style.borderColor = '#d97706';
          }
        }
      } catch (e) {
        console.warn('[COBRE] Falha ao carregar status:', e);
      }
    }

    async function registrarMedicaoCobre() {
      const input = document.getElementById('inp-cu-medicao');
      const ppm = parseFloat(input.value);
      if (!(ppm >= 0 && ppm <= 5)) {
        exibirToast('Informe um valor válido (0 a 5 ppm).', 'aviso');
        return;
      }

      const btn = event?.target?.closest('button') || document.querySelector('button[onclick="registrarMedicaoCobre()"]');
      if (btn) {
        btn.disabled = true;
        setTablerLabel(btn, 'hourglass', 'Registrando...');
      }

      try {
        const res = await fetch('/api/cobre/registrar', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ ppm_medido: ppm })
        });
        if (!res.ok) throw new Error('HTTP ' + res.status);
        const d = await res.json();

        input.value = '';
        exibirToast('Medição registrada: ' + ppm.toFixed(2) + ' ppm. Modelo atualizado.', 'sucesso');
        await carregarStatusCobre();
      } catch (e) {
        console.error('[COBRE] Erro ao registrar:', e);
        exibirToast('Falha ao registrar medição.', 'erro');
      } finally {
        if (btn) {
          btn.disabled = false;
          setTablerLabel(btn, 'download', 'Registrar');
        }
      }
    }

    function toggleHistoricoCobre() {
      const box = document.getElementById('cu-historico-box');
      const btn = document.getElementById('btn-cu-historico');
      cuHistoricoVisivel = !cuHistoricoVisivel;
      box.style.display = cuHistoricoVisivel ? 'block' : 'none';
      if (cuHistoricoVisivel) {
        setTablerLabel(btn, 'list', 'Ocultar Histórico');
        carregarHistoricoCobre();
      } else {
        setTablerLabel(btn, 'list', 'Ver Histórico');
      }
    }

    async function carregarHistoricoCobre() {
      const lista = document.getElementById('cu-historico-lista');
      lista.textContent = 'Carregando...';
      try {
        const res = await fetch('/api/cobre/historico', { cache: 'no-store' });
        if (!res.ok) throw new Error('HTTP ' + res.status);
        const h = await res.json();
        if (!h || !h.length) {
          lista.textContent = 'Nenhuma medição registrada.';
          return;
        }
        lista.innerHTML = h.slice(-20).reverse().map(function(m) {
          const data = m.epoch > 0
            ? new Date(m.epoch * 1000).toLocaleString('pt-BR', { day: '2-digit', month: '2-digit', year: 'numeric', hour: '2-digit', minute: '2-digit' })
            : ('boot +' + Math.round(m.uptime_s || 0) + 's');
          const ppm = Number(m.ppm_medido || 0).toFixed(2);
          const est = Number(m.ppm_estimado || 0).toFixed(2);
          const massa = Number(m.massa_acum_g || 0).toFixed(2);
          return '<div style="margin-bottom:6px; padding:6px 8px; background:#0a0f1b; border-radius:6px; border:1px solid #1a2436;">'
            + '<div style="font-weight:700; color:var(--text);">' + data + '</div>'
            + '<div style="font-size:0.6rem; color:var(--muted); margin-top:2px;">'
            + 'Medido: <b>' + ppm + '</b> ppm | Modelo: ' + est + ' ppm | Cu acumulado: ' + massa + ' g'
            + '</div>'
            + '</div>';
        }).join('');
      } catch (e) {
        console.error('[COBRE] Erro ao carregar histórico:', e);
        lista.textContent = 'Falha ao carregar histórico.';
      }
    }

    carregarStatusCobre();
    setInterval(carregarStatusCobre, 30000);

  </script>
)rawliteral";
