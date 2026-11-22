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
#include "components/js/theme.h"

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
  <link rel="icon" type="image/png" href="/assets/zion-icon.png">
  <link rel="apple-touch-icon" sizes="180x180" href="/assets/zion-icon.png">
)rawliteral"
    JS_MODAL
    JS_UTILS
    JS_CONNECTION
    JS_THEME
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

  <!-- OVERLAY DE CARREGAMENTO INICIAL (SÓ SOME APÓS O 1º FET DE ESTADO BEM-SUCEDIDO) -->
  <div id="loading-overlay" class="loading-overlay">
    <div class="loading-spinner"></div>
    <div class="loading-msg">Conectando ao Ionizador…</div>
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

  <!-- CABEÇALHO ZION: IDENTIDADE/CONTROLES + DATA/TEMA -->
  <div class="zion-header">
    <svg class="zion-header-wave zion-header-wave-desktop" viewBox="0 0 1920 180" preserveAspectRatio="none" aria-hidden="true" focusable="false">
      <defs>
        <linearGradient id="zion-wave-base" x1="0" x2="1"><stop stop-color="#06182C"/><stop offset="0.58" stop-color="#0B2945"/><stop offset="1" stop-color="#06182C"/></linearGradient>
        <linearGradient id="zion-wave-main" x1="0" x2="1"><stop stop-color="#063B70"/><stop offset="0.55" stop-color="#075A91"/><stop offset="1" stop-color="#063B70"/></linearGradient>
        <linearGradient id="zion-wave-shadow" x1="0" x2="1"><stop stop-color="#071D36"/><stop offset="1" stop-color="#0B2945"/></linearGradient>
      </defs>
      <path fill="url(#zion-wave-base)" d="M0 0h1920v180H0z"/>
      <path fill="url(#zion-wave-main)" d="M760 142c90-22 170-67 280-86 112-19 213-8 310 22 110 34 190 81 320 75 86-4 166-25 250-59V0c-210 15-370-20-570 0-220 22-350 2-490 56-35 16-70 48-100 86z"/>
      <path fill="url(#zion-wave-shadow)" d="M760 180c60-8 105-26 150-38 188-50 279-61 435-59 183 2 274 109 432 105 50-1 97-12 143-27v19H760z"/>
      <path fill="none" stroke="#00B9E8" stroke-width="2" d="M760 142c90-22 170-67 280-86 112-19 213-8 310 22 110 34 190 81 320 75 86-4 166-25 250-59"/>
      <path fill="none" stroke="#087BC1" stroke-width="1.5" d="M1030 56c140-54 270-34 490-56 200-20 360 15 570 0"/>
    </svg>
    <svg class="zion-header-wave zion-header-wave-mobile" viewBox="0 0 600 150" preserveAspectRatio="none" aria-hidden="true" focusable="false">
      <defs>
        <linearGradient id="zion-wave-mobile-base" x1="0" x2="1"><stop stop-color="#06182C"/><stop offset="0.6" stop-color="#0B2945"/><stop offset="1" stop-color="#06182C"/></linearGradient>
        <linearGradient id="zion-wave-mobile-main" x1="0" x2="1"><stop stop-color="#063B70"/><stop offset="0.55" stop-color="#075A91"/><stop offset="1" stop-color="#063B70"/></linearGradient>
      </defs>
      <path fill="url(#zion-wave-mobile-base)" d="M0 0h600v150H0z"/>
      <path fill="url(#zion-wave-mobile-main)" d="M225 140c52-12 91-50 150-62 66-13 116 5 156 27 28 15 48 20 69 11V0H370c-83 9-120 53-145 140z"/>
      <path fill="#071D36" d="M225 140c68 2 104-36 173-41 75-5 122 50 202 43v8H225z"/>
      <path fill="none" stroke="#00B9E8" stroke-width="2" d="M225 140c52-12 91-50 150-62 66-13 116 5 156 27 28 15 48 20 69 11"/>
    </svg>
    <div class="top zion-header-main">
      <div class="brand-lockup">
        <img src="data:image/png;base64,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" alt="ZION" class="brand-logo">
        <span class="brand-divider" aria-hidden="true"></span>
        <div class="brand-copy">
          <div class="title">Ionizador <span>Smart V1</span></div>
          <div class="brand-tagline">Tratamento inteligente de água</div>
        </div>
      </div>
      <div class="badge-col">
        <span class="badge top-mode-badge" id="top-modo-nome">ACOMPANHA A BOMBA</span>
        <div class="wifi-signal" id="wifi-signal" title="Wi-Fi">
          <span class="bar b1"></span><span class="bar b2"></span><span class="bar b3"></span><span class="bar b4"></span>
        </div>
        <button type="button" class="header-settings" aria-label="Abrir configurações" title="Configurações" onclick="trocarAba('configuracao')"><svg class="icon" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-settings"></use></svg></button>
      </div>
    </div>
    <div class="zion-header-meta">
      <div class="top-sub">
        <svg class="icon" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-calendar"></use></svg>
        <span id="top-dia-hora">--/-- --:--</span>
      </div>
      <button type="button" class="theme-toggle" onclick="alternarTema()" aria-label="Alternar tema"></button>
      <button type="button" class="header-help" onclick="mostrarAjudaAtalho()" aria-label="Ajuda para adicionar à tela inicial" title="Adicionar à tela inicial"><svg class="icon" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-info-circle"></use></svg></button>
    </div>
  </div>

  <!-- SELETOR DE MODO DE OPERAÇÃO (ACOMPANHA A BOMBA · AGENDADO) -->
  <div class="modo-bar" id="modo-bar">
    <button class="modo-btn active" id="modo-btn-acompanha" onclick="selecionarModo('ACOMPANHA_BOMBA')">
      <span class="modo-ico"><svg class="icon" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-plug-connected"></use></svg></span><span class="modo-txt">Acompanha a Bomba</span>
    </button>
    <button class="modo-btn" id="modo-btn-agendado" onclick="selecionarModo('AGENDADO')">
      <span class="modo-ico"><svg class="icon" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-calendar"></use></svg></span><span class="modo-txt">Agendado</span>
    </button>
  </div>

  <!-- BOTÃO DE RESET DE FALHA — visível apenas quando há falha ativa -->
  <button id="btn-reset-falha" class="btn-act btn-reset" style="display:none; width:100%; margin-top:8px; margin-bottom:8px;" onclick="resetarFalhaUI()"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-alert-triangle"></use></svg> Resetar Falha e Reativar Sistema</button>

  <!-- FAIXA DE STATUS DE OPERAÇÃO (visível em todos os modos) -->
  <div class="status-op-box" id="status-op-box" style="display:none;">
    <div class="status-op-content">
      <span class="status-op-icon" id="status-op-icon"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-plug-connected"></use></svg></span>
      <span class="status-op-state" id="status-op-state">PARADO</span>
      <span class="status-op-text" id="status-op-text">Aguardando...</span>
      <span class="status-op-detail" id="status-op-detail"></span>
    </div>
  </div>

  <!-- ALERTA DE SAÚDE DO ELETRODO -->
  <div class="banner warn" id="banner-resistividade" style="display:none;">
    <strong><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-alert-triangle"></use></svg> Possível incrustação nos eletrodos</strong> — considere fazer a Limpeza de Eletrodos.
  </div>

  <!-- BANNERS DE STATUS -->
  <div class="banner alert" id="banner-falha" style="display:none">
    <strong id="banner-falha-cod">FALHA ATIVA</strong>: <span id="banner-falha-msg">Sistema bloqueado por segurança.</span>
  </div>
  <div class="banner choque" id="banner-choque" style="display:none">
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
      
      <!-- Aviso quando modo não permite iniciar ionização manual -->
      <div id="manual-modo-aviso" style="display:none; padding:10px; background:var(--surface-muted); border:1px solid var(--border); border-radius:8px; margin-bottom:10px; color:var(--amber); font-size:0.7rem; line-height:1.5;">
        <strong><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-alert-triangle"></use></svg> Função Manual indisponível:</strong> a Função Manual (ionizador) e a Limpeza de Eletrodos são intertravadas quando há uma <strong>Limpeza em andamento</strong> ou falha ativa.<br>
        Status: <span id="manual-modo-atual" style="color:var(--cyan);"></span>.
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

      <div class="manual-control-actions" style="display:grid; grid-template-columns:repeat(2, minmax(0, 1fr)); gap:8px; margin-top:12px;">
        <button id="btn-manual-ligar" class="btn-act btn-start control-action" onclick="toggleManual()"><span class="control-icon" aria-hidden="true"><svg class="icon" width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-player-play"></use></svg></span><span>Iniciar Ionização</span></button>
        <button id="btn-bomba-ligar" class="btn-act btn-aux control-action" onclick="toggleBombaSeparada()"><span class="control-icon" aria-hidden="true"><svg class="icon" width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-plug"></use></svg></span><span id="btn-bomba-ligar-txt">Ligar Bomba</span></button>
      </div>

    </div>

    <!-- LIMPEZA DE ELETRODOS INTERTRAVADA (1-30 MIN, CORRENTE REGULADA 1:2:1) -->
    <div class="section-box" style="border: 1px solid var(--purple); background: var(--purple-surface);">
      <div class="section-title" style="color: var(--purple);">
        <span><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-wash"></use></svg> Limpeza de Eletrodos</span>
        <span class="badge" id="choque-badge" style="background:var(--purple-bg); color:var(--purple-text); border:1px solid var(--purple);">DESATIVADO</span>
      </div>

      <div class="row" style="margin-bottom:10px;">
        <span style="color:var(--purple-text); font-weight:700;">Duração da Limpeza:</span>
        <div style="width: 140px;">
          <select id="sel-limpeza-min" style="background:var(--surface-deep); border:1px solid var(--purple); color:var(--text); font-weight:700;">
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
      <div id="choque-timer-box" style="display:none; background:var(--purple-soft); border:1px solid var(--purple); border-radius:8px; padding:10px; margin-bottom:10px; text-align:center;">
        <span style="font-size:0.65rem; color:var(--purple-muted); text-transform:uppercase; font-weight:700; letter-spacing:0.05em;">Tempo Restante de Limpeza</span>
        <div id="choque-countdown" style="font-size:1.8rem; font-weight:900; font-family:monospace; color:var(--purple-text); margin:2px 0;">00:00:00</div>
        <span style="font-size:0.65rem; color:var(--purple-text);">Desligamento automático ao zerar</span>
      </div>

      <button class="btn-act btn-choque-start" id="btn-choque-toggle" onclick="toggleModoChoque()">
        <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-wash"></use></svg> Iniciar Limpeza
      </button>
    </div>

  </div>

  <!-- 2. ABA PROGRAMAÇÃO SEMANAL -->
  <div class="tab-content" id="tab-semanal">
    <!-- JANELAS PROGRAMADAS: horários definidos pelo usuário -->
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
        <!-- Seis janelas vazias geradas via JS -->
      </div>
    </div>
  </div>

  <!-- 3. ABA CONFIGURAÇÃO & CALCULADORA PPM DE COBRE -->
  <div class="tab-content" id="tab-configuracao">
    <!-- 1. HORÍMETRO DE OPERAÇÃO -->
    <!-- HORÍMETRO -->
    <div class="section-box config-card config-card-hours" style="border:1px solid var(--accent); order:1;">
      <div class="section-title">Horímetro de Operação</div>
      <div class="row">
        <span>Horas Totais Ativas:</span>
        <strong id="diag-horas-ativas" style="font-family:monospace; color:var(--cyan);">0.0 h</strong>
      </div>
    </div>

    <!-- 2. VOLUME DA PISCINA -->
    <div class="section-box config-card config-card-volume" style="border:1px solid var(--accent); order:2;">
      <div class="section-title" style="justify-content:flex-start;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-droplet"></use></svg> Volume da Piscina</div>
      <p style="color:var(--muted); font-size:0.7rem; margin-bottom:10px; line-height:1.4;">Volume usado nos cálculos de cobre.</p>
      <div class="row">
        <span>Volume (litros):</span>
        <div style="width:150px;">
          <input type="text" id="inp-piscina-vol" inputmode="numeric" placeholder="Ex.: 40.000" oninput="formatarMilhar(this); atualizarBtnVolumePiscina()" style="text-align:right;">
        </div>
      </div>
      <button id="btn-salvar-vol-piscina" onclick="salvarVolumePiscina()" style="background:var(--accent-gradient); color:#fff; border:1px solid var(--accent); padding:10px; border-radius:8px; width:100%; font-weight:800; margin-top:8px;">
        <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-device-floppy"></use></svg> Salvar Volume
      </button>
      <p id="vol-aviso" style="font-size:0.68rem; color:var(--warning-text); margin-top:6px; display:none;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-alert-triangle"></use></svg> Defina o volume da piscina para habilitar a dosagem.</p>
    </div>

    <!-- 3. PERIFÉRICOS -->
    <div class="section-box config-card config-card-peripherals" style="border:1px solid var(--accent); order:3;">
      <div class="section-title">PERIFÉRICOS</div>
      <div class="row">
        <span>Monitorar temperatura:</span>
        <label class="switch">
          <input type="checkbox" id="chk-temp" checked onchange="salvarPerifericos()">
          <span class="slider"></span>
        </label>
      </div>
      <div class="row">
        <span>Acionar bomba auxiliar:</span>
        <label class="switch">
          <input type="checkbox" id="chk-bomba" onchange="salvarPerifericos()">
          <span class="slider"></span>
        </label>
      </div>
    </div>

    <!-- 4. REDE WI-FI DO CLIENTE (STA) -->
    <div class="section-box config-card config-card-wifi" style="border:1px solid var(--accent); order:4;">
      <div class="section-title">REDE WIFI</div>
      <div class="row"><span>Status:</span><strong id="wifi-status" style="font-size:0.72rem;">—</strong></div>
      <div style="display:grid; grid-template-columns:1fr 1fr; gap:8px; margin:8px 0;">
        <button onclick="buscarRedesWifi()" style="background:var(--surface-muted); color:var(--accent-text); border:1px solid var(--border); padding:8px; border-radius:8px; font-weight:700;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-search"></use></svg> Buscar redes</button>
        <button onclick="esquecerWifi()" style="background:var(--surface-muted); color:var(--warning-text); border:1px solid var(--border); padding:8px; border-radius:8px; font-weight:700;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-trash"></use></svg> Esquecer</button>
      </div>
      <div id="wifi-lista" style="margin-bottom:8px;"></div>
      <input type="text" id="wifi-ssid" placeholder="Nome da rede (SSID)" style="margin-bottom:6px;">
      <input type="text" id="wifi-senha" placeholder="Senha do Wi‑Fi" style="margin-bottom:8px;">
      <button onclick="conectarWifi()" style="background:var(--accent-gradient); color:#fff; border:1px solid var(--accent); padding:10px; border-radius:8px; width:100%; font-weight:800;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-plug"></use></svg> Conectar à rede</button>
      <p style="font-size:0.68rem; color:var(--muted); margin-top:8px; line-height:1.4;">Ao conectar na sua rede, o <strong>ponto de acesso do ionizador é desligado</strong> automaticamente (e religado se a rede cair).</p>
    </div>

    <!-- 5. MEDIÇÕES DE COBRE (SIMPLES PARA USUÁRIO COMUM) -->
    <div class="section-box config-card config-card-copper" style="border:1px solid var(--accent); background:var(--surface-alt); order:5;">
      <div class="section-title" style="color:var(--accent-text);">
        <span><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-droplet"></use></svg> Medições de Cobre</span>
        <span class="badge" id="cu-status-badge">MONITORAMENTO</span>
      </div>
      <p style="color:var(--muted); font-size:0.7rem; margin-bottom:10px; line-height:1.4;">Registre o resultado do kit para acompanhar o cobre da água.</p>

      <details style="margin:0 0 8px; color:var(--muted); font-size:0.68rem;">
        <summary>Contexto opcional da água</summary>
        <div style="display:grid; grid-template-columns:1fr 1fr; gap:6px; margin-top:7px;">
          <input type="number" id="cu-ctx-ph" min="0" max="14" step="0.1" placeholder="pH">
          <input type="number" id="cu-ctx-alk" min="0" max="2000" step="1" placeholder="Alcalinidade mg/L">
          <input type="number" id="cu-ctx-cl" min="0" max="20" step="0.1" placeholder="Cloro livre mg/L">
          <input type="number" id="cu-ctx-temp" min="0" max="60" step="0.1" placeholder="Água °C">
          <input type="number" id="cu-ctx-hard" min="0" max="2000" step="10" placeholder="Dureza cálcica mg/L">
        </div>
      </details>

      <div style="display:grid; grid-template-columns:1fr auto; gap:8px; margin-bottom:12px; padding:10px; border:1px solid var(--success-border); border-radius:10px; background:var(--success-bg);">
        <input type="number" id="inp-cu-medicao" step="0.01" min="0" max="5" placeholder="PPM medido no kit" style="text-align:center; font-size:1rem;">
        <button class="btn-act" onclick="registrarMedicaoCobre()" style="background:var(--success-border); color:#fff; font-weight:800; padding:10px 16px;">
          <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-download"></use></svg> Registrar
        </button>
      </div>

      <!-- Status atual: PPM estimado + última medição -->
      <div style="display:grid; grid-template-columns:1fr 1fr; gap:8px; margin-bottom:10px;">
        <div style="background:var(--surface-deep); border:1px solid var(--border); border-radius:8px; padding:10px;">
          <div style="font-size:0.62rem; color:var(--success-text); text-transform:uppercase; font-weight:700;">PPM Estimado Atual</div>
          <div id="cu-ppm-estimado" style="font-size:1.4rem; font-weight:900; font-family:monospace; color:var(--success-text);">--.- ppm</div>
          <div id="cu-status-texto" style="font-size:0.62rem; color:var(--muted); margin-top:2px;">—</div>
        </div>
        <div style="background:var(--surface-deep); border:1px solid var(--border); border-radius:8px; padding:10px;">
          <div style="font-size:0.62rem; color:var(--success-text); text-transform:uppercase; font-weight:700;">Última Medição</div>
          <div id="cu-ultima-medicao" style="font-size:1.4rem; font-weight:900; font-family:monospace; color:var(--success-text);">— ppm</div>
          <div id="cu-dias-medicao" style="font-size:0.65rem; color:var(--muted); margin-top:2px;">Nenhuma medição registrada</div>
        </div>
      </div>

      <!-- Guia de medição (estático) -->
      <p style="color:var(--muted); font-size:0.65rem; margin-bottom:10px; line-height:1.4;">Faixa recomendada: 0,20–0,40 ppm.</p>

      <!-- Ações: histórico + exportar -->
      <div style="display:grid; grid-template-columns:1fr 1fr; gap:8px; margin-bottom:8px;">
        <button class="btn-act" onclick="toggleHistoricoCobre()" id="btn-cu-historico" style="background:var(--surface-muted); color:var(--accent-text); border:1px solid var(--border);">
          <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-list"></use></svg> Ver Histórico
        </button>
        <a href="/api/cobre/exportar.csv" download="historico_cobre.csv" class="btn-act" style="background:var(--surface); color:var(--success-text); border:1px solid var(--success-border); text-align:center; text-decoration:none; display:flex; align-items:center; justify-content:center; gap:6px;">
          <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-download"></use></svg> Exportar CSV
        </a>
      </div>

      <!-- Histórico expansível -->
      <div id="cu-historico-box" style="display:none; margin-top:10px; padding-top:10px; border-top:1px solid var(--table-border);">
        <div style="font-size:0.65rem; color:var(--muted); line-height:1.5; max-height:200px; overflow-y:auto;" id="cu-historico-lista"></div>
      </div>
    </div>

    <!-- CALCULADORA DE ELETRODOS movida para depois do Horímetro -->

    <!-- 6. CALCULADORA DE ELETRODOS (estimativa indicativa) -->
    <div class="section-box config-card config-card-calculadora" style="border:1px solid var(--accent); order:6; margin-bottom:14px;">
      <div class="section-title">Calculadora de Eletrodos</div>
      <p style="color:var(--muted); font-size:0.7rem; margin-bottom:10px; line-height:1.4;">Estima o PWM e as horas para atingir o PPM alvo. Valide sempre com o kit de teste.</p>

      <div class="row">
        <span>Bitola da barra:</span>
        <select id="calc-diam" style="width:170px; background:var(--surface); border:1px solid var(--border); color:var(--text); border-radius:10px; padding:8px 10px; font-size:0.88rem;">
          <option value="9.5">3/8" (9,5 mm)</option>
          <option value="12.7">1/2" (12,7 mm)</option>
          <option value="15.875" selected>5/8" (15,9 mm)</option>
          <option value="19.1">3/4" (19,1 mm)</option>
        </select>
      </div>
      <div class="row">
        <span>Comprimento imerso (mm):</span>
        <div style="width:110px;"><input type="number" id="calc-comp" min="50" max="600" step="10" value="150" style="background:var(--surface); border:1px solid var(--border); color:var(--text); border-radius:10px; padding:8px 10px; font-size:0.88rem;"></div>
      </div>
      <div class="row">
        <span>Pares de eletrodos (2 barras/par):</span>
        <div style="width:110px;"><input type="number" id="calc-pares" min="1" max="8" step="1" value="1" style="background:var(--surface); border:1px solid var(--border); color:var(--text); border-radius:10px; padding:8px 10px; font-size:0.88rem;"></div>
      </div>
      <div class="row">
        <span>Volume para simulação (L, vazio = configurado):</span>
        <div style="width:140px;"><input type="number" id="calc-volume-sim" min="1000" max="1000000" step="1000" placeholder="volume configurado" style="background:var(--surface); border:1px solid var(--border); color:var(--text); border-radius:10px; padding:8px 10px; font-size:0.88rem;"></div>
      </div>
      <div class="row">
        <span>Área imersa efetivamente ativa (%):</span>
        <div style="width:110px;"><input type="number" id="calc-area-efetiva" min="1" max="100" step="5" value="100" style="background:var(--surface); border:1px solid var(--border); color:var(--text); border-radius:10px; padding:8px 10px; font-size:0.88rem;"></div>
      </div>

      <div class="row">
        <span>Horas de bomba/dia:</span>
        <div style="width:110px;"><input type="number" id="calc-horas" min="1" max="24" step="0.5" value="4.5" style="background:var(--surface); border:1px solid var(--border); color:var(--text); border-radius:10px; padding:8px 10px; font-size:0.88rem;"></div>
      </div>
      <div class="row">
        <span>PPM alvo:</span>
        <div style="width:110px;"><input type="number" id="calc-ppm" min="0.2" max="0.4" step="0.05" value="0.3" style="background:var(--surface); border:1px solid var(--border); color:var(--text); border-radius:10px; padding:8px 10px; font-size:0.88rem;"></div>
      </div>
      <div class="row">
        <span>Condutividade água (mS/cm):</span>
        <div style="width:110px;"><input type="number" id="calc-kappa" min="0.2" max="20" step="0.1" value="2.0" style="background:var(--surface); border:1px solid var(--border); color:var(--text); border-radius:10px; padding:8px 10px; font-size:0.88rem;"></div>
      </div>
      <div style="display:flex; gap:12px; margin-top:6px;">
        <button class="act" onclick="calcEletrodoConfig()" style="background:var(--surface); color:var(--text); border:1px solid var(--border); padding:10px; border-radius:8px; font-weight:800; flex:1; margin:0;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-settings"></use></svg> Calcular</button>
        <button class="act" onclick="salvarEletrodoConfig()" style="background:var(--surface); color:var(--cyan); border:1px solid var(--cyan); padding:10px; border-radius:8px; font-weight:800; flex:1; margin:0;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-device-floppy"></use></svg> Salvar eletrodo</button>
      </div>
      <div id="calc-salvo-aviso" style="display:none; margin-top:8px; background:var(--success-bg); border:1px solid var(--success-border); border-radius:8px; padding:8px; font-size:0.75rem; color:var(--success-text);"></div>
      <div id="calc-resultado" style="margin-top:8px; font-size:0.8rem; line-height:1.5; display:none;"></div>
      <p style="font-size:0.7rem; color:var(--muted); margin-top:8px;">Os valores acima são somente estimativa indicativa, não são uma garantia de desempenho real da célula. Confirme o PPM com o kit de teste.</p>
    </div>

    <!-- 7. ESTADO DOS ELETRODOS -->
    <!-- RESISTÊNCIA DA CÉLULA (visão simplificada para o usuário final) -->
    <div class="section-box config-card config-card-electrodes" style="border:1px solid var(--accent); order:7;">
      <div class="section-title">Estado dos Eletrodos</div>
      <p style="color:var(--muted); font-size:0.7rem; margin-bottom:10px;">Acompanhe o estado dos eletrodos de cobre.</p>

      <div class="row">
        <span>Status do Eletrodo:</span>
        <span class="badge" id="diag-r-status">NORMAL</span>
      </div>
      <p id="diag-r-ajuda" style="font-size:0.68rem; color:var(--muted); margin-top:6px; line-height:1.4;">
        Se o alerta persistir, limpe os eletrodos ou use a Limpeza de Eletrodos na aba Manual.
      </p>

      <button id="btn-reset-eletrodos" style="background:var(--surface-muted); color:var(--accent-text); border:1px solid var(--border); width:100%; padding:10px; font-size:0.8rem; border-radius:8px; margin-top:10px;">
        <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-rotate"></use></svg> Reiniciar referência dos eletrodos
      </button>
      <p class="det" style="margin-top:6px;">Use apenas após limpar ou trocar os eletrodos. Isso reinicia a linha de referência do sistema.</p>
    </div>

    <!-- 8. RELÓGIO -->
    <!-- RELÓGIO DO ESP32 -->
    <div class="section-box config-card config-card-clock" style="border:1px solid var(--accent); order:8;">
      <div class="section-title">Relógio</div>
      <div class="row"><span>Horário atual:</span><strong id="hora-esp32-atual">Consultando...</strong></div>
      <div class="row"><span>Status:</span><strong id="hora-esp32-status">Consultando...</strong></div>
      <button id="btn-sincronizar-horario" onclick="sincronizarHorarioDispositivo()" style="background:var(--accent-gradient); color:#fff; border:1px solid var(--accent); padding:10px; border-radius:8px; width:100%; font-weight:800; margin:6px 0 10px;">
        <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-clock"></use></svg> Sincronizar com este dispositivo
      </button>
    </div>

    <!-- 9. PONTO DE ACESSO -->
    <!-- SENHA DO PONTO DE ACESSO (AP) -->
    <div class="section-box config-card config-card-ap" style="border:1px solid var(--warning-border); order:9;">
      <div class="section-title" style="color:var(--warning-text);">PONTO DE ACESSO</div>
      <div class="row"><span>Senha atual:</span><strong id="ap-senha-atual">Consultando...</strong></div>
      <p id="ap-status" style="font-size:0.7rem; color:var(--muted); line-height:1.45; margin-bottom:8px;">O AP fica inativo enquanto estiver conectado à REDE WIFI.</p>
      <input type="text" id="ap-senha" placeholder="Nova senha (mín. 8 caracteres)" style="margin-bottom:8px;">
      <button onclick="salvarSenhaAP()" style="background:var(--warning-bg); color:var(--warning-text); border:1px solid var(--warning-border); padding:10px; border-radius:8px; width:100%; font-weight:800;"><svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-lock"></use></svg> Salvar senha do AP</button>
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
    let manualAtivoUI = false; // estado da Função Manual de Ionização informado pelo ESP32
    let acaoManualEmAndamento = false;
    let bombaLigadaUI = false;
    let ionizandoUI = false;   // true quando ionizando em QUALQUER modo (atualizado pelo polling)
    let tempoRestanteChoqueSeg = 0;
    let intervaloChoqueLocal = null;

    // Flag de controle de alterações pendentes na programação semanal
    let agendaModificada = false;
    let horarioEmEdicao = null;

    // Seis janelas começam vazias e desativadas para exigir configuração explícita.
    const JANELAS_PADRAO = Array.from({length: 6}, () => ({
      hab: false, ini: "00:00", fim: "00:00", pwm: 100
    }));

    let agenda = Array.from({length: 7}, () => JSON.parse(JSON.stringify(JANELAS_PADRAO)));

    // =========================================================================
    // MODO DE OPERAÇÃO DO USUÁRIO (Acompanha a Bomba / Agendado / Manual)

    // =========================================================================
    // MODO DE OPERAÇÃO DO USUÁRIO (Acompanha a Bomba / Agendado / Manual)
    // =========================================================================
    const MODO_NOMES = { ACOMPANHA_BOMBA: 'Acompanha a Bomba', AGENDADO: 'Agendado' };
    const MODO_DESC = {
      ACOMPANHA_BOMBA: 'O ionizador segue a energização (junto com a bomba, por timer externo).',
      AGENDADO: 'Opera apenas nas janelas semanais programadas.'
    };
    let modoUsuarioUI = 'ACOMPANHA_BOMBA';
    let modoPendenteUI = '';

    function atualizarModoUI(modo) {
      if (!modo || !MODO_NOMES[modo]) return;
      modoUsuarioUI = modo;
      const map = { ACOMPANHA_BOMBA: 'modo-btn-acompanha', AGENDADO: 'modo-btn-agendado' };
      Object.keys(map).forEach(k => { const el = document.getElementById(map[k]); if (el) el.classList.remove('active'); });
      const ativo = document.getElementById(map[modo]);
      if (ativo) ativo.classList.add('active');
      const nomeEl = document.getElementById('top-modo-nome');
      if (nomeEl) nomeEl.textContent = MODO_NOMES[modo];
      // Atualiza aviso de modo incompatível na aba Manual
      const avisoEl = document.getElementById('manual-modo-aviso');
      const modoAtualEl = document.getElementById('manual-modo-atual');
      if (avisoEl && modoAtualEl) {
        avisoEl.style.display = 'none';
      }
    }

    function atualizarTransicaoModoUI(destino) {
      modoPendenteUI = MODO_NOMES[destino] ? destino : '';
      ['modo-btn-acompanha', 'modo-btn-agendado'].forEach(id => {
        const el = document.getElementById(id);
        if (el) el.disabled = !!modoPendenteUI;
      });
    }

    // =========================================================================
    // FAIXA DE STATUS DE OPERAÇÃO - Mostra se está ionizando em QUALQUER modo
    // =========================================================================
    function atualizarStatusOperacao(d) {
      const box = document.getElementById('status-op-box');
      const iconEl = document.getElementById('status-op-icon');
      const stateEl = document.getElementById('status-op-state');
      const textEl = document.getElementById('status-op-text');
      const detailEl = document.getElementById('status-op-detail');
      if (!box || !iconEl || !stateEl || !textEl || !detailEl) return;

      const estado = d.estado || 'OFF';
      const modo = modoUsuarioUI || 'ACOMPANHA_BOMBA';
      const pwmAtual = d.corrente_atual_pct !== undefined ? d.corrente_atual_pct : (d.pwm_atual || 0);
      const potenciaAplicada = d.potencia_aplicada === true;
      const bombaLig = d.bomba_ligada !== undefined ? d.bomba_ligada : false;
      const xl4015Ligado = d.xl4015_rele_ligado === true;
      const detalheXL4015 = 'Relé XL4015 ' + (xl4015Ligado ? 'ligado' : 'desligado');
      const bombaExternaLig = d.bomba_externa_ligada === true;
      const modoAcompPct = d.modo_acompanha_pct !== undefined ? d.modo_acompanha_pct : 100;
      const detalheBomba = 'Saída da bomba auxiliar ' + (bombaLig ? 'ligada' : 'desligada');

      const ionizando = potenciaAplicada && pwmAtual > 0 &&
        ['RUNNING', 'RAMPA_SUBIDA', 'RAMPA_DESCIDA'].includes(estado);
      const detalhePotencia = pwmAtual > 0 && !potenciaAplicada
        ? 'Potência não aplicada; ionização bloqueada'
        : '';
      const statusSistema = estado === 'FAULT' ? 'FALHA'
        : ionizando ? 'IONIZANDO'
        : estado === 'RAMPA_SUBIDA' || estado === 'SONDAGEM' || estado === 'ESTABILIZANDO' ? 'PREPARANDO'
        : estado === 'RAMPA_DESCIDA' ? 'PARANDO'
        : estado === 'PRE_BOMBA' ? 'AGUARDANDO PRÉ-FLUXO'
        : estado === 'POS_BOMBA' ? 'PURGA'
        : estado === 'AGUARDA_TEMP' ? 'ESPERA TÉRMICA'
        : estado === 'BOOT' ? 'INICIALIZANDO'
        : 'PARADO';

      // Sempre mostra a faixa
      box.style.display = 'block';
      box.classList.toggle('ionizando', ionizando);
      box.classList.toggle('status-fault', estado === 'FAULT');
      stateEl.textContent = statusSistema;

      // Configuração por modo — prioridade: Função Manual ativa sobrepõe o modo principal
      let icon = 'plug-connected';
      let text = '';
      let detail = '';

      if (d.transicao_modo === true && MODO_NOMES[d.modo_pendente]) {
        icon = 'arrows-left-right';
        text = 'Trocando para ' + MODO_NOMES[d.modo_pendente];
        detail = 'Encerrando o modo atual com rampa e pós-purga · ' + detalheXL4015;
        box.style.display = 'block';
        box.classList.toggle('ionizando', false);
        box.classList.toggle('status-fault', estado === 'FAULT');
        stateEl.textContent = 'TROCANDO MODO';
        iconEl.innerHTML = tablerIcon(icon, 20);
        textEl.textContent = text;
        detailEl.textContent = detail;
        return;
      }

      if (manualAtivoUI) {
        icon = 'player-play';
        text = 'Manual Ativado';
        detail = 'Ionização em funcionamento · ' + pwmAtual + '%';
      } else if (modo === 'AGENDADO') {
        icon = 'calendar-time';
        const agendaRodando = d.agenda_rodando === true;
        const agendaDia = d.agenda_dia;
        const agendaJanela = d.agenda_janela;
        
        if (agendaRodando && estado !== 'FAULT') {
          const dias = ['DOM','SEG','TER','QUA','QUI','SEX','SÁB'];
          const janela = agenda[agendaDia]?.[agendaJanela];
          text = janela && !janela.bomba_sem_ion ? 'Janela ativa · ionização programada' : 'Janela ativa';
          detail = (janela && dias[agendaDia] ? (dias[agendaDia] + ' ' + janela.ini + '–' + janela.fim) : 'Janela em curso') +
            (pwmAtual > 0 ? ' · ' + pwmAtual + '%' : '') + ' · ' + detalheBomba;
        } else {
          text = ionizando ? 'Sem janela ativa · finalizando operação' : 'Aguardando próxima janela';
          detail = (agenda.some(dia => dia.some(janela => janela.hab))
            ? 'Próxima janela habilitada'
            : 'Sem horários configurados na aba Semanal') + ' · ' + detalheBomba;
        }
      } else { // ACOMPANHA_BOMBA
        icon = 'plug-connected';
        if (ionizando) {
          text = 'Bomba externa detectada';
          detail = detalheBomba + ' · alvo ' + modoAcompPct + '%';
        } else {
          text = bombaExternaLig ? 'Bomba detectada · preparando ionização' : 'Aguardando sinal da bomba externa';
          detail = detalheBomba;
        }
      }

      if (detalhePotencia) detail += (detail ? ' · ' : '') + detalhePotencia;
      detail += (detail ? ' · ' : '') + detalheXL4015;
      iconEl.innerHTML = tablerIcon(icon, 20);
      textEl.textContent = text;
      detailEl.textContent = detail;
    }

    async function selecionarModo(modo) {
      if (modoPendenteUI || modo === modoUsuarioUI) return;
      
      // A confirmação é obrigatória ao entrar ou sair de Acompanha a Bomba.
      if (modo === 'ACOMPANHA_BOMBA') {
        let mensagem = 'Ao ativar "Acompanha a Bomba", a Função Manual de Ionização e o controle separado de Bomba serão desligados.\n\nDeseja continuar?\n\n' + MODO_DESC.ACOMPANHA_BOMBA;
        if (!(await showConfirm(mensagem))) return;
      } else if (modoUsuarioUI === 'ACOMPANHA_BOMBA') {
        let mensagem = 'Deseja sair de "Acompanha a Bomba" e alterar para "' + (MODO_NOMES[modo] || modo) + '"?';
        if (ionizandoUI) {
          mensagem = 'O sistema está ionizando no modo "Acompanha a Bomba". Sair deste modo pode interromper a ionização.\n\nDeseja alterar para "' + (MODO_NOMES[modo] || modo) + '"?';
        }
        if (!(await showConfirm(mensagem))) return;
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
        atualizarModoUI(d.modo || modoUsuarioUI);
        atualizarTransicaoModoUI(d.modo_pendente || '');
        
        // Auto-navegação para aba correspondente ao modo
        const abaPorModo = { AGENDADO: 'semanal' };
        if (abaPorModo[modo]) {
          trocarAba(abaPorModo[modo]);
        }
        
        exibirToast(d.transicao_modo
          ? 'Transição solicitada. O modo novo inicia após rampa e pós-purga.'
          : 'Modo alterado: ' + MODO_NOMES[modo], 'sucesso');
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
        exibirToast("Desligue a Limpeza de Eletrodos antes de ativar a Função Manual de Ionização.", "aviso");
        return;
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

    async function toggleManual() {
      if (acaoManualEmAndamento) return;
      acaoManualEmAndamento = true;
      atualizarBloqueiosModo();
      try {
        if (manualAtivoUI) await pararManual();
        else await iniciarManual();
      } finally {
        acaoManualEmAndamento = false;
        atualizarBloqueiosModo();
      }
    }

    async function pararManual() {
      try {
        const res = await fetch('/api/manual/pwm', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({pwm: 0, acao: "parar"})
        });
        let dados = {};
        try { dados = await res.json(); } catch (e) {}
        if (!res.ok) {
          exibirToast(dados.mensagem || ("Falha ao parar o manual (HTTP " + res.status + ")"), "erro");
          return;
        }
        document.getElementById('pwm-slider').value = 0;
        document.getElementById('pwm-slider-val').textContent = '0%';
        manualAtivoUI = false;
        atualizarBloqueiosModo();
        exibirToast("Ionização manual desligada", "info");
      } catch (e) {
        exibirToast("Sem comunicação com o ESP32.", "erro");
      }
    }

    // =========================================================================
    // CONTROLE SEPARADO DE BOMBA (LIGA/DESLIGA independente do Ionizador)
    // =========================================================================
    async function toggleBombaSeparada() {
      const ligar = !bombaLigadaUI;
      try {
        const res = await fetch('/api/manual/bomba', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({ligar: ligar ? 1 : 0})
        });
        const d = await res.json();
        if (!res.ok) {
          exibirToast(d.mensagem || "Falha ao controlar bomba", "erro");
          return;
        }
        bombaLigadaUI = d.bomba_ligada === true;
        atualizarBloqueiosModo();
        exibirToast(bombaLigadaUI ? "Bomba ligada" : "Bomba desligada", "sucesso");
      } catch (e) {
        exibirToast("Sem comunicação com o ESP32.", "erro");
      }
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
        badge.style.background = "var(--purple)";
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
        badge.style.background = "var(--purple-bg)";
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
    // A Função Manual de Ionização pode ser ativada em qualquer modo (Acompanha ou Agendado)
    function atualizarBloqueiosModo() {
      const btnLigar = document.getElementById('btn-manual-ligar');
      const btnChoque = document.getElementById('btn-choque-toggle');
      const slider = document.getElementById('pwm-slider');
      const btnBomba = document.getElementById('btn-bomba-ligar');
      const btnBombaTxt = document.getElementById('btn-bomba-ligar-txt');

      // Limpeza ativa -> inibe o controle Manual de Ionização
      const desabilitarManual = modoChoqueAtivo;

      if (btnChoque) {
        btnChoque.disabled = manualAtivoUI;
        btnChoque.style.opacity = manualAtivoUI ? '0.45' : '1';
        btnChoque.title = manualAtivoUI ? 'Indisponível com Função Manual ativa' : '';
      }
      if (slider) slider.disabled = desabilitarManual;
      if (btnLigar) {
        btnLigar.disabled = desabilitarManual || acaoManualEmAndamento;
        btnLigar.style.opacity = btnLigar.disabled ? '0.45' : '1';
        btnLigar.title = desabilitarManual ? 'Indisponível durante Limpeza de Eletrodos' : '';
        btnLigar.classList.toggle('manual-on', manualAtivoUI);
        btnLigar.innerHTML = manualAtivoUI
          ? '<span class="control-icon" aria-hidden="true"><svg class="icon" width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-player-stop"></use></svg></span><span>Parar Ionização</span>'
          : '<span class="control-icon" aria-hidden="true"><svg class="icon" width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-player-play"></use></svg></span><span>Iniciar Ionização</span>';
      }

      // Botão separado Bomba (independente do ionizador)
      if (btnBomba && btnBombaTxt) {
        btnBombaTxt.textContent = bombaLigadaUI ? 'Desligar Bomba' : 'Ligar Bomba';
        btnBomba.classList.toggle('bomba-on', bombaLigadaUI);
      }
    }

    // =========================================================================
    // PERIFÉRICOS INDEPENDENTES (MANUAL & SEMANAL)
    // =========================================================================
    async function salvarPerifericos() {
      const tp = document.getElementById('chk-temp').checked;
      const bm = document.getElementById('chk-bomba').checked;
      try {
        const res = await fetch('/api/perifericos', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({temp: tp, bomba: bm})
        });
        if (!res.ok) throw new Error('HTTP ' + res.status);
        exibirToast("Periféricos atualizados (Manual e Semanal)", "sucesso");
      } catch (e) {
        exibirToast("Erro ao atualizar periféricos: " + (e.message || e), "erro");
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
          return `<div onclick="selecionarRede(this.dataset.s)" data-s="${(r.ssid || '').replace(/"/g, '&quot;')}" style="padding:6px 8px;margin-bottom:4px;background:var(--surface-deep);border:1px solid var(--border);border-radius:6px;cursor:pointer;font-size:0.72rem;">${nome} <span style="color:var(--muted);">${r.rssi} dBm${r.enc ? ' <svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-lock"></use></svg>' : ''}</span></div>`;
        }).join('');
      } catch (e) {
        box.innerHTML = '<span style="font-size:0.7rem;color:var(--danger-text);">Falha ao buscar redes.</span>';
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
      const status = document.getElementById('hora-esp32-status');
      const btnSincronizar = document.getElementById('btn-sincronizar-horario');
      if (!status) return;
      try {
        const res = await fetch('/api/tempo', { cache: 'no-store' });
        if (!res.ok) throw new Error('HTTP ' + res.status);
        const d = await res.json();
        const sincronizadoNtp = d.origem === 'ntp' && d.valido;
        if (atual) atual.textContent = d.valido ? formatarHorarioEsp32(d.epoch) : 'Horário inválido';
        status.textContent = sincronizadoNtp
          ? 'Sincronizado por NTP'
          : (d.valido ? 'Sem NTP — sincronize com este dispositivo' : 'Horário não sincronizado');
        if (btnSincronizar) btnSincronizar.style.display = sincronizadoNtp ? 'none' : '';
      } catch (e) {
        if (atual) atual.textContent = 'Falha ao consultar';
        status.textContent = 'Não foi possível consultar';
        if (btnSincronizar) btnSincronizar.style.display = '';
        console.error('[HORARIO] Erro ao consultar relógio do ESP32:', e);
      }
    }

    async function carregarSenhaAP() {
      const senha = document.getElementById('ap-senha-atual');
      if (!senha) return;
      try {
        const res = await fetch('/api/wifi/ap', { cache: 'no-store' });
        if (!res.ok) throw new Error('HTTP ' + res.status);
        const atual = await res.text();
        senha.textContent = atual || 'Sem senha (rede aberta)';
      } catch (e) {
        senha.textContent = 'Não foi possível consultar';
        console.error('[WIFI] Erro ao consultar senha do AP:', e);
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
        const d = await res.json().catch(() => ({}));
        if (!res.ok) throw new Error(d.mensagem || ('HTTP ' + res.status));
        document.getElementById('ap-senha').value = '';
        await carregarSenhaAP();
        exibirToast(d.mensagem || 'Senha atualizada', 'sucesso');
      } catch (e) {
        exibirToast('Falha ao atualizar a senha do AP: ' + (e.message || e), 'erro');
      }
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
    let volumeSalvoPiscina = null;
    function atualizarBtnVolumePiscina(){
      const btn = document.getElementById('btn-salvar-vol-piscina');
      const inp = document.getElementById('inp-piscina-vol');
      if (!btn || !inp) return;
      const v = lerMilhar('inp-piscina-vol');
      const igual = volumeSalvoPiscina != null && v === volumeSalvoPiscina;
      btn.disabled = igual;
      if (igual) {
        btn.innerHTML = '<svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-device-floppy"></use></svg> Volume salvo';
        btn.style.opacity = '0.6';
      } else {
        btn.innerHTML = '<svg class="icon" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-device-floppy"></use></svg> Salvar Volume';
        btn.style.opacity = '1';
      }
    }
    async function salvarVolumePiscina() {
      const vol = lerMilhar('inp-piscina-vol');
      if (!(vol >= 5000 && vol <= 400000)) {
        exibirToast('Informe um volume válido (5.000 a 400.000 litros).', 'aviso');
        return;
      }
      try {
        const res = await fetch('/api/volume', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({volume_litros: vol})
        });
        volumeSalvoPiscina = vol;
        if (res.ok) exibirToast(`Volume da piscina (${vol.toLocaleString('pt-BR')} L) salvo!`, 'sucesso');
        else exibirToast('Falha ao salvar o volume.', 'erro');
        atualizarBtnVolumePiscina();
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
                <span class="win-summary-chevron" aria-hidden="true"><svg class="icon" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round"><path d="m6 9 6 6 6-6"></path></svg></span>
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
            <div class="win-fields" style="margin-top:8px;">
              <label class="win-pump-switch">
                <span class="switch">
                  <input type="checkbox" ${j.bomba_sem_ion ? 'checked' : ''} onchange="agenda[${diaAtivo}][${idx}].bomba_sem_ion = this.checked; agendaModificada = true;">
                  <span class="slider"></span>
                </span>
                <span class="win-pump-label">Somente bomba (sem ionização)</span>
              </label>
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
      if (hab) {
        const tentativa = agenda[diaAtivo].map((janela, i) =>
          i === idx ? {...janela, hab: true} : janela
        );
        const validacao = validarJanelasDia(tentativa);
        if (validacao.temErro) {
          const card = document.getElementById(`win-card-${idx}`);
          const toggle = card && card.querySelector('.win-header input[type="checkbox"]');
          if (toggle) toggle.checked = false;
          if (card && !card.classList.contains('expanded')) alternarDetalhesJanela(idx);
          exibirToast(validacao.mensagemGeral || 'Configure horários válidos antes de ativar a janela.', 'aviso');
          return;
        }
      }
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
            card.style.borderColor = 'var(--danger-border)';
            if (!card.classList.contains('expanded')) alternarDetalhesJanela(i);
          } else {
            errDiv.style.display = 'none';
            errDiv.textContent = '';
            card.style.borderColor = agenda[diaAtivo][i].hab ? 'var(--accent)' : 'var(--border)';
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
            btnSalvar.style.color = '#fff';
            btnSalvar.style.borderColor = 'transparent';
          } else {
            btnSalvar.disabled = true;
            btnSalvar.style.opacity = '0.9';
            btnSalvar.style.cursor = 'default';
            setTablerLabel(btnSalvar, 'circle-check', 'Salva');
            btnSalvar.className = 'btn-act btn-stop';
            btnSalvar.style.color = 'var(--success-text)';
            btnSalvar.style.borderColor = 'var(--success-border)';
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
          btn.style.background = "var(--danger-bg)";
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
        btn.style.background = "var(--success-bg)";
        btn.style.color = "var(--success-text)";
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
        // Força atualização imediata do estado para refletir se uma janela
        // já está ativa agora (ionização iniciada pelo ESP32).
        await atualizarDados();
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
        const res = await fetch('/api/reset', { method: 'POST' });
        const d = await res.json().catch(() => ({}));
        if (!res.ok) throw new Error(d.mensagem || ('HTTP ' + res.status));
        await atualizarDados();
        exibirToast('Falha resetada. Sistema em espera.', 'sucesso');
      } catch (e) {
        await showAlert('Não foi possível resetar a falha: ' + (e.message || e));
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
    let primeiraCarga = true;
    // Contador de falhas consecutivas do /api/estado. Se exceder o limite, o
    // overlay de carregamento é forçado a sumir para nunca travar a UI, mesmo
    // com o ESP32 em FAULT ou com JSON truncado.
    let falhasEstadoConsecutivas = 0;
    const FALHAS_ESTADO_LIMITE = 12; // ~12 s de polling a 1 s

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
        falhasEstadoConsecutivas = 0;

        // Na primeira carga bem-sucedida, esconde o overlay de carregamento
        if (primeiraCarga) {
          primeiraCarga = false;
          const overlay = document.getElementById('loading-overlay');
          if (overlay) {
            overlay.classList.add('fade-out');
            setTimeout(() => {
              overlay.style.display = 'none';
            }, 400);
          }
        }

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
        bombaLigadaUI = bombaLig;
        const polDireta = d.polaridade_direta !== undefined ? d.polaridade_direta : true;
        const pwmAtual = d.corrente_atual_pct !== undefined ? d.corrente_atual_pct : (d.pwm_atual || 0);
        const horasAtivas = d.horas_ativas || 0;

        // Atualização dos elementos
        if (d.modo) atualizarModoUI(d.modo);
        atualizarTransicaoModoUI(d.modo_pendente || '');
        
        // ---- FAIXA DE STATUS DE OPERAÇÃO (todos os modos) ----
        atualizarStatusOperacao(d);
        
        // ---- IONIZANDO GLOBAL (para badge no topo) ----
        ionizandoUI = d.potencia_aplicada === true && pwmAtual > 0 &&
          ['RAMPA_SUBIDA', 'RUNNING', 'RAMPA_DESCIDA'].includes(d.estado || 'OFF');
        
        atualizarWifiIcon(d.rssi_dbm !== undefined ? Number(d.rssi_dbm) : 0,
                          d.wifi_conectado !== undefined ? !!d.wifi_conectado : false);
        atualizarDiaHora();

        // ---- AVISO PASSIVO: potência bloqueada (somente Engenharia libera) ----
        const elDetalhe = document.getElementById('status-op-detail');
        const msgBloqueio = ' · Potência bloqueada pelo firmware — libere na página de Engenharia';
        const msgLiberada = ' · Potência liberada pelo firmware';
        if (potHab === false) {
          if (elDetalhe && !elDetalhe.textContent.includes(msgBloqueio)) elDetalhe.textContent += msgBloqueio;
          if (elDetalhe) elDetalhe.textContent = elDetalhe.textContent.replace(msgLiberada, '');
        } else if (elDetalhe) {
          elDetalhe.textContent = elDetalhe.textContent.replace(msgBloqueio, '');
          if (!elDetalhe.textContent.includes(msgLiberada)) elDetalhe.textContent += msgLiberada;
        }

        // Status da célula para o usuário final (sem expor Ω bruto)
        const statusEl = document.getElementById('diag-r-status');
        if (statusEl) {
          statusEl.className = 'badge';
          if (alarmeR || alarmePol) {
            statusEl.style.background = 'var(--danger-bg)';
            setTablerLabel(statusEl, 'alert-triangle', 'Eletrodo precisa de atenção');
          } else if (!resCalibrado) {
            statusEl.style.background = 'var(--surface-muted)';
            setTablerLabel(statusEl, 'hourglass', 'Avaliando eletrodo…');
          } else {
            statusEl.style.background = 'var(--success-bg)';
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
        const apStatus = document.getElementById('ap-status');
        if (apStatus) {
          apStatus.textContent = d.ap_ativo
            ? 'Ponto de acesso ativo.'
            : (d.wifi_conectado
              ? 'Ponto de acesso inativo enquanto conectado à REDE WIFI.'
              : 'Ponto de acesso aguardando a conexão Wi-Fi.');
        }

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
        falhasEstadoConsecutivas++;
        if (falhasEstadoConsecutivas >= FALHAS_ESTADO_LIMITE) {
          primeiraCarga = false;
          const overlay = document.getElementById('loading-overlay');
          if (overlay) {
            overlay.classList.add('fade-out');
            setTimeout(() => { overlay.style.display = 'none'; }, 400);
          }
        }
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
            bomba_sem_ion: !!j.bomba_sem_ion,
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
    const configCards = document.querySelectorAll('#tab-configuracao .config-card');
    Array.from(configCards)
      .sort((a, b) => Number(getComputedStyle(a).order) - Number(getComputedStyle(b).order))
      .forEach(card => card.parentNode.appendChild(card));
    renderizarJanelas();
    carregarAgendaServidor();
    atualizarModoUI(modoUsuarioUI);
    setTimeout(carregarEstadoHorario, 0);
    setInterval(carregarEstadoHorario, 30000);
    carregarSenhaAP();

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

    }

    // Initialize enhancements
    initManualButtonPressEffects();

    // ========================================================================
    // MEDIÇÕES DE COBRE (INTERFACE SIMPLES PARA USUÁRIO COMUM)
    // ========================================================================
    let cuHistoricoVisivel = false;

    async function registrarMedicaoCobre() {
      const num = id => {
        const el = document.getElementById(id), v = el ? parseFloat(el.value) : NaN;
        return Number.isFinite(v) ? v : undefined;
      };
      const ppm = num('inp-cu-medicao');
      if (!(ppm >= 0 && ppm <= 5)) { await showAlert('Informe um PPM entre 0 e 5.'); return; }
      const payload = {ppm_medido: ppm};
      [['cu-ctx-ph','ph'],['cu-ctx-alk','alcalinidade_mg_l'],['cu-ctx-cl','cloro_livre_mg_l'],
       ['cu-ctx-temp','temperatura_agua_c'],['cu-ctx-hard','dureza_calcio_mg_l']].forEach(([id,key]) => {
        const v = num(id); if (v !== undefined) payload[key] = v;
      });
      const res = await fetch('/api/cobre/registrar', {
        method:'POST', headers:{'Content-Type':'application/json'}, body:JSON.stringify(payload)
      });
      if (!res.ok) { await showAlert('Não foi possível registrar a medição.'); return; }
      document.getElementById('inp-cu-medicao').value = '';
      ['cu-ctx-ph','cu-ctx-alk','cu-ctx-cl','cu-ctx-temp','cu-ctx-hard'].forEach(id => document.getElementById(id).value = '');
      await carregarStatusCobre();
      await showAlert('Medição de cobre registrada com o contexto informado.');
    }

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
            elStatus.style.color = 'var(--warning-text)';
          } else if (ppmEst > 0.40) {
            setTablerLabel(elStatus, 'alert-triangle', 'Acima do ideal (0.20-0.40 ppm)');
            elStatus.style.color = 'var(--danger-text)';
          } else {
            setTablerLabel(elStatus, 'circle-check', 'Dentro da faixa ideal (0.20-0.40 ppm)');
            elStatus.style.color = 'var(--success-text)';
          }
        } else {
          elEst.textContent = '--.- ppm';
          elStatus.textContent = 'Volume da piscina não definido';
          elStatus.style.color = 'var(--muted)';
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
            badge.style.background = 'var(--success-bg)';
            badge.style.color = 'var(--success-text)';
            badge.style.borderColor = 'var(--success-border)';
          } else if (!d.tem_medicao) {
            badge.textContent = 'SEM MEDIÇÃO';
            badge.style.background = 'var(--warning-bg)';
            badge.style.color = 'var(--warning-text)';
            badge.style.borderColor = 'var(--warning-border)';
          } else {
            badge.textContent = 'ATENÇÃO';
            badge.style.background = 'var(--warning-bg)';
            badge.style.color = 'var(--warning-text)';
            badge.style.borderColor = 'var(--warning-border)';
          }
        }
      } catch (e) {
        console.warn('[COBRE] Falha ao carregar status:', e);
      }
    }

    // ===== Calculadora de Eletrodos (aba Configuração) =====
    // Usa a mesma lógica da página de Engenharia (/api/eng/eletrodo/calc)
    let calcRec = null;
    // Último estado recebido do heartbeat (para usar volume salvo na calculadora)
    let estadoHome = null;
    async function calcEletrodoConfig() {
      const el = document.getElementById('calc-resultado');
      el.style.display = 'block';
      const num = (id, fb) => { const v = parseFloat(document.getElementById(id).value); return isNaN(v) ? fb : v; };
      // Garante que temos o volume mais atual do servidor
      try {
        const resp = await fetch('/api/estado', {cache:'no-store'});
        if (resp.ok) {
          estadoHome = await resp.json();
        }
      } catch(e) {}
      let q = 'diam_mm=' + num('calc-diam', 12.7) +
              '&comp_mm=' + num('calc-comp', 150) +
              '&pares=' + (parseInt(document.getElementById('calc-pares').value) || 1) +
              '&area_efetiva_pct=' + num('calc-area-efetiva', 100) +
              '&h_bomba=' + num('calc-horas', 4.5) +
              '&ppm_alvo=' + num('calc-ppm', 0.3);
      const volumeSim = num('calc-volume-sim', 0);
      const volumeCalc = volumeSim > 0 ? volumeSim : (estadoHome && estadoHome.volume_litros > 0 ? estadoHome.volume_litros : 0);
      if (volumeCalc > 0) q += '&volume_l=' + volumeCalc;
      q += '&kappa_ms=' + num('calc-kappa', 2.0);
      let r = null;
      try {
        const resp = await fetch('/api/eng/eletrodo/calc?' + q, {cache:'no-store'});
        r = await resp.json();
        if (resp.status !== 200 && !('ok' in r)) {
          el.innerHTML = '<div style="background:var(--danger-bg); border:1px solid var(--danger-border); border-radius:8px; padding:8px; color:var(--danger-text); font-size:0.75rem;">⚠️ Servidor respondeu HTTP ' + resp.status + ' — build do firmware desatualizado?</div>';
          return;
        }
      } catch(e) {
        el.innerHTML = '<div style="background:var(--danger-bg); border:1px solid var(--danger-border); border-radius:8px; padding:8px; color:var(--danger-text); font-size:0.75rem;">⚠️ Falha na requisição: ' + e.message + '</div>';
        return;
      }
      if (!r || !r.ok) {
        const eco = r && r.eco ? ' — recebido: ' + JSON.stringify(r.eco) : '';
        el.innerHTML = '<div style="background:var(--danger-bg); border:1px solid var(--danger-border); border-radius:8px; padding:8px; color:var(--danger-text); font-size:0.75rem;">⚠️ ' + ((r && r.motivo) || 'Parâmetros inválidos') + eco + '</div>';
        return;
      }
      calcRec = r;
      const okInicial = r.pwm_recomendado_pct > 0 ? '✅ OK' : '⚠️ NOK';
      const okManutencao = r.pwm_demanda_pct > 0 ? '✅ OK' : '⚠️ NOK';

      const inicialJOk = r.j_recomendado_ma_cm2 <= r.j_limite_ma_cm2;
      const resultadoNOK = !r.j_ok || !inicialJOk || !r.demanda_ok || !r.fonte_ok || !r.fonte_inicial_ok;
      let cards = '';
      if (!resultadoNOK) {
        cards =
          '<div style="display:grid; grid-template-columns:1fr 1fr; gap:8px;">' +
          '<div style="background:var(--surface-deep); border:1px solid var(--border); border-radius:8px; padding:10px;">' +
          '<div style="font-size:0.62rem; color:var(--cyan); text-transform:uppercase; font-weight:700;">▶ Fase Inicial</div>' +
          '<div style="font-size:1.1rem; font-weight:900; font-family:monospace; color:var(--cyan); margin-top:4px;">PWM ' + r.pwm_recomendado_pct.toFixed(0) + '%</div>' +
          '<div style="font-size:0.7rem; color:var(--text-subtle); margin-top:2px;">Horas para atingir ' + r.ppm_alvo.toFixed(2) + ' ppm: <strong>' + r.horas_fase_inicial.toFixed(1) + ' h</strong> (acumuladas)</div>' +
          '<div style="font-size:0.68rem; margin-top:2px;">' + okInicial + (inicialJOk ? ' · J OK' : ' · J acima do limite') + '</div>' +
          '</div>' +
          '<div style="background:var(--surface-deep); border:1px solid var(--border); border-radius:8px; padding:10px;">' +
          '<div style="font-size:0.62rem; color:var(--success-text); text-transform:uppercase; font-weight:700;">▶ Manutenção</div>' +
          '<div style="font-size:1.1rem; font-weight:900; font-family:monospace; color:var(--success-text); margin-top:4px;">PWM ' + r.pwm_demanda_pct.toFixed(0) + '%</div>' +
          '<div style="font-size:0.7rem; color:var(--text-subtle); margin-top:2px;">Horas de bomba/dia: <strong>' + r.h_bomba.toFixed(1) + ' h</strong></div>' +
          '<div style="font-size:0.68rem; margin-top:2px;">' + okManutencao + '</div>' +
          '</div>' +
          '</div>';
      }
      el.innerHTML =
        '<div style="font-size:0.7rem; color:var(--text-subtle);">Volume calculado: ' + Math.round(r.volume_litros).toLocaleString('pt-BR') + ' L · área efetiva: ' + r.area_anodo_cm2.toFixed(1) + ' cm² (' + r.area_efetiva_pct.toFixed(0) + '% da superfície imersa)</div>' +
        cards +
        (!r.fonte_inicial_ok ? '<div style="background:var(--danger-bg); border:1px solid var(--danger-border); border-radius:8px; padding:8px; font-size:0.7rem; color:var(--danger-text); margin-top:8px;">⚠️ A fonte não atinge a corrente/densidade alvo da fase inicial nesta configuração.</div>' : '') +
        (!r.fonte_ok ? '<div style="background:var(--danger-bg); border:1px solid var(--danger-border); border-radius:8px; padding:8px; font-size:0.7rem; color:var(--danger-text); margin-top:8px;">⚠️ Aumente pares/bitola ou aumente tempo de bomba.</div>' : '') +
        (r.demanda_ok ? '' : '<div style="background:var(--warning-bg); border:1px solid var(--warning-border); border-radius:8px; padding:8px; font-size:0.7rem; color:var(--warning-text); margin-top:8px;">⚠️ A capacidade não cobre a demanda de manutenção nas horas de bomba indicadas. Seriam necessárias ' + r.horas_necessarias.toFixed(1) + ' h/dia.</div>') +
'';
    }

    async function salvarEletrodoConfig(){
      const b = { diam_mm: parseFloat($('#calc-diam').value), comp_mm: parseFloat($('#calc-comp').value), pares: parseInt($('#calc-pares').value) };
      const r = await jpost('/api/eng/eletrodo', b);
      const aviso = $('calc-salvo-aviso');
      if (r && r.status === 'ok') {
        aviso.style.display = 'block';
        aviso.textContent = 'Eletrodo salvo (NVS).';
        setTimeout(() => { aviso.style.display = 'none'; }, 3000);
      } else {
        aviso.style.display = 'block';
        aviso.textContent = 'Erro ao salvar eletrodo.';
      }
      await showAlert(r && r.status === 'ok' ? 'Eletrodo salvo (NVS).' : 'Erro ao salvar');
    }

    function mostrarAjudaAtalho(){
      showAlert('Salve esta página como um ícone para abrir o painel rapidamente.\n\nAndroid: no menu do navegador (⋮), escolha “Adicionar à tela inicial” e confirme “Criar atalho”, se aparecer.\n\niPhone: no Safari, toque em Compartilhar e escolha “Adicionar à Tela de Início”.\n\nO celular precisa estar conectado ao Wi-Fi do Ionizador para acessar o painel. Como a conexão é local e usa HTTP, o navegador ainda pode indicar que ela não é segura; salvar o atalho não remove esse aviso.', 'Adicionar à tela inicial');
    }

    carregarStatusCobre();carregarStatusCobre();
    setInterval(carregarStatusCobre, 30000);

  </script>
)rawliteral";
