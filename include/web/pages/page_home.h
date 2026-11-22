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

  <!-- CABEÇALHO: TÍTULO + DIA/HORA · MODO DE OPERAÇÃO · SINAL WI-FI -->
  <div class="top">
    <div>
      <img src="/assets/zion-logo.jpg" alt="ZION" style="display:block; width:140px; max-width:42vw; height:auto; border-radius:6px; margin-bottom:6px;">
      <div class="title">Ionizador <span>Smart V1</span></div>
      <div class="top-sub">
        <span id="top-dia-hora">--/-- --:--</span>
      </div>
      <button type="button" class="theme-toggle" style="margin-top:6px; min-height:30px; padding:4px 8px;" onclick="mostrarAjudaAtalho()">Adicionar à tela inicial</button>
    </div>
    <div class="badge-col">
      <span class="badge top-mode-badge" id="top-modo-nome">ACOMPANHA A BOMBA</span>
      <div class="wifi-signal" id="wifi-signal" title="Wi-Fi">
        <span class="bar b1"></span><span class="bar b2"></span><span class="bar b3"></span><span class="bar b4"></span>
      </div>
    </div>
  </div>

  <!-- SELETOR DE MODO DE OPERAÇÃO (ACOMPANHA A BOMBA · AGENDADO) -->
  <div class="modo-bar" id="modo-bar">
    <button class="modo-btn active" id="modo-btn-acompanha" onclick="selecionarModo('ACOMPANHA_BOMBA')">
      <span class="modo-ico"><svg class="icon" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-plug-connected"></use></svg></span><span class="modo-txt">Acompanha a Bomba</span>
    </button>
    <button class="modo-btn" id="modo-btn-agendado" onclick="selecionarModo('AGENDADO')">
      <span class="modo-ico"><svg class="icon" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false"><use href="#tabler-calendar-time"></use></svg></span><span class="modo-txt">Agendado</span>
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
