#pragma once

#include <Arduino.h>

// ============================================================================
// IONIZADOR SMART V1 — PÁGINAS WEB EMBARCADAS EM PROGMEM
// Abas Modulares: Manual, Semanal, Diagnóstico/Resistividade, Auditoria, Testes
// Otimizado para Memória Flash ESP32 e Interface Responsiva no Celular
// ============================================================================

static const char PAGE_INDEX[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
  <title>Ionizador Smart V1</title>
  <style>
    :root {
      --bg: #090d16;
      --card: #121927;
      --border: #1f2a3f;
      --text: #e2e8f0;
      --muted: #94a3b8;
      --cyan: #06b6d4;
      --cyan-glow: #06b6d433;
      --green: #10b981;
      --amber: #f59e0b;
      --red: #ef4444;
      --purple: #a855f7;
    }
    * { box-sizing: border-box; margin: 0; padding: 0; -webkit-tap-highlight-color: transparent; }
    body { background: var(--bg); color: var(--text); font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; padding: 12px; }
    .top { display: flex; justify-content: space-between; align-items: center; padding-bottom: 12px; border-bottom: 1px solid var(--border); margin-bottom: 12px; }
    .title { font-size: 1.1rem; font-weight: 800; }
    .title span { color: var(--cyan); }
    .badge { font-size: 0.65rem; font-weight: 700; text-transform: uppercase; padding: 3px 8px; border-radius: 999px; background: #083344; color: #67e8f9; border: 1px solid #155e75; }
    
    /* ABAS DE NAVEGAÇÃO SUPERIORES */
    .nav-tabs { display: flex; gap: 4px; overflow-x: auto; margin-bottom: 12px; padding-bottom: 4px; border-bottom: 1px solid var(--border); }
    .nav-tab { padding: 8px 12px; font-size: 0.75rem; font-weight: 700; border-radius: 8px; background: var(--card); color: var(--muted); border: 1px solid var(--border); white-space: nowrap; cursor: pointer; }
    .nav-tab.active { background: var(--cyan); color: #020617; border-color: var(--cyan); box-shadow: 0 0 10px var(--cyan-glow); }
    
    .tab-content { display: none; }
    .tab-content.active { display: block; }
    
    .banner { padding: 10px; border-radius: 10px; font-size: 0.75rem; margin-bottom: 10px; display: none; line-height: 1.3; }
    .banner.alert { background: #451a03; border: 1px solid #b45309; color: #fde68a; }
    .banner.warn { background: #4c0519; border: 1px solid #be123c; color: #fecdd3; }
    .banner.info { background: #172554; border: 1px solid #1e40af; color: #bfdbfe; }
    
    .grid { display: grid; grid-template-columns: repeat(3, 1fr); gap: 8px; margin-bottom: 10px; }
    .card { background: var(--card); border: 1px solid var(--border); border-radius: 12px; padding: 10px; }
    .card-label { font-size: 0.65rem; text-transform: uppercase; color: var(--muted); font-weight: 700; }
    .card-val { font-size: 1.1rem; font-weight: 800; font-family: monospace; margin-top: 2px; }
    .card-val span { font-size: 0.7rem; color: var(--cyan); margin-left: 2px; }
    
    .section-box { background: var(--card); border: 1px solid var(--border); border-radius: 12px; padding: 12px; margin-bottom: 10px; font-size: 0.75rem; }
    .section-title { font-weight: 800; font-size: 0.75rem; text-transform: uppercase; color: var(--cyan); margin-bottom: 8px; display: flex; justify-content: space-between; align-items: center; }
    
    .row { display: flex; justify-content: space-between; align-items: center; margin-bottom: 8px; }
    .row:last-child { margin-bottom: 0; }
    
    button { font-family: inherit; border: none; cursor: pointer; border-radius: 8px; font-weight: 700; transition: 0.15s; }
    .btn-act { padding: 11px; font-size: 0.85rem; border-radius: 10px; width: 100%; }
    .btn-start { background: var(--green); color: #020617; }
    .btn-stop { background: #1e293b; color: var(--text); border: 1px solid var(--border); }
    .btn-reset { background: var(--amber); color: #020617; }
    .btn-export { background: #1e1b4b; color: #c7d2fe; border: 1px solid #4338ca; padding: 8px 12px; font-size: 0.75rem; border-radius: 8px; display: inline-flex; align-items: center; gap: 6px; }
    
    /* CURSOR PWM & RAMPA */
    .slider-container { margin: 12px 0; }
    .slider-header { display: flex; justify-content: space-between; font-size: 0.75rem; font-weight: 700; margin-bottom: 6px; }
    input[type=range] { -webkit-appearance: none; width: 100%; height: 8px; border-radius: 5px; background: #1e293b; outline: none; }
    input[type=range]::-webkit-slider-thumb { -webkit-appearance: none; appearance: none; width: 22px; height: 22px; border-radius: 50%; background: var(--cyan); cursor: pointer; box-shadow: 0 0 10px var(--cyan-glow); }
    
    .ramp-bar-box { background: #0a0f1b; border: 1px solid var(--border); border-radius: 8px; padding: 8px; margin-top: 8px; }
    .ramp-progress { height: 8px; background: #1e293b; border-radius: 999px; overflow: hidden; margin-top: 4px; }
    .ramp-fill { height: 100%; background: linear-gradient(90deg, var(--cyan), var(--green)); width: 0%; transition: width 0.1s; }
    
    /* SWITCH */
    .switch { position: relative; width: 38px; height: 22px; display: inline-block; }
    .switch input { opacity: 0; width: 0; height: 0; }
    .slider { position: absolute; cursor: pointer; top: 0; left: 0; right: 0; bottom: 0; background: #334155; transition: .2s; border-radius: 22px; }
    .slider:before { position: absolute; content: ""; height: 16px; width: 16px; left: 3px; bottom: 3px; background: white; transition: .2s; border-radius: 50%; }
    input:checked + .slider { background: var(--cyan); }
    input:checked + .slider:before { transform: translateX(16px); }
    
    /* TABELA DE AUDITORIA */
    .audit-table-box { overflow-x: auto; margin-top: 8px; }
    table { width: 100%; border-collapse: collapse; font-size: 0.65rem; font-family: monospace; }
    th { text-align: left; color: var(--muted); border-bottom: 1px solid var(--border); padding: 6px 4px; }
    td { padding: 6px 4px; border-bottom: 1px solid #1a2538; white-space: nowrap; }
    
    /* SEMANAL */
    .day-tabs { display: flex; gap: 4px; overflow-x: auto; margin-bottom: 10px; padding-bottom: 4px; }
    .day-tab { padding: 6px 10px; font-size: 0.7rem; font-weight: 800; border-radius: 6px; background: #0a0f1b; color: var(--muted); border: 1px solid var(--border); white-space: nowrap; }
    .day-tab.active { background: var(--cyan); color: #020617; border-color: var(--cyan); }
    .win-item { background: #0a0f1b; border: 1px solid var(--border); border-radius: 8px; padding: 10px; margin-bottom: 8px; }
    .win-header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 8px; }
    .win-fields { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; align-items: center; margin-bottom: 8px; }
    .win-slider-box { background: #121927; border: 1px solid var(--border); border-radius: 6px; padding: 8px; }
    .win-slider-header { display: flex; justify-content: space-between; align-items: center; font-size: 0.7rem; font-weight: 700; margin-bottom: 4px; }
    input[type="number"], input[type="text"], input[type="time"] { background: #0a0f1b; border: 1px solid var(--border); color: var(--text); border-radius: 6px; padding: 6px 8px; font-size: 0.75rem; width: 100%; font-family: monospace; }
    
    /* BOTÃO PERMANENTE DE TESTE */
    .btn-perm-lock { padding: 12px; border-radius: 10px; font-weight: 800; font-size: 0.85rem; width: 100%; margin-bottom: 10px; }
    .lock-active { background: #451a03; color: #fde68a; border: 2px solid #f59e0b; }
    .lock-unlocked { background: #064e3b; color: #a7f3d0; border: 2px solid #10b981; }
  </style>
</head>
<body>
  <div class="top">
    <div>
      <div class="title">Ionizador <span>Smart V1</span></div>
      <div style="font-size:0.65rem; color:var(--muted);" id="device-id">ESP32 &bull; DRV8871 + INA226</div>
    </div>
    <span class="badge" id="st-badge">INICIANDO</span>
  </div>

  <!-- ALERTA DE DIVERGÊNCIA DE RESISTIVIDADE (>50%) -->
  <div class="banner warn" id="banner-resistividade">
    <strong>⚠️ ALERTA DE RESISTIVIDADE DIVERGENTE (>50%)</strong><br>
    Variação brusca na célula de ionização (<span id="warn-dev-pct">0</span>%). Inspecione incrustação nos eletrodos ou salinidade da piscina.
  </div>

  <!-- BANNERS DE STATUS -->
  <div class="banner alert" id="banner-falha">
    <strong id="banner-falha-cod">FALHA ATIVA</strong>: <span id="banner-falha-msg">Sistema bloqueado por segurança.</span>
  </div>
  <div class="banner info" id="banner-fluxo" style="display:none;">
    <strong>ℹ️ INTERTRAVAMENTO HIDRÁULICO</strong>: Sem fluxo de água no fluxostato (GPIO 33). Ionização suspensa.
  </div>

  <!-- CARDS RÁPIDOS SUPERIORES -->
  <div class="grid">
    <div class="card">
      <div class="card-label">Tensão (INA226)</div>
      <div class="card-val"><span id="val-tensao">--.-</span><span>V</span></div>
    </div>
    <div class="card">
      <div class="card-label">Corrente (INA226)</div>
      <div class="card-val"><span id="val-corrente">-.--</span><span>A</span></div>
    </div>
    <div class="card">
      <div class="card-label">Resistência R</div>
      <div class="card-val"><span id="val-res-top">--.-</span><span>Ω</span></div>
    </div>
  </div>

  <!-- ABAS MODULARES -->
  <div class="nav-tabs">
    <button class="nav-tab active" onclick="trocarAba('manual')">⚡ Manual</button>
    <button class="nav-tab" onclick="trocarAba('semanal')">📅 Semanal</button>
    <button class="nav-tab" onclick="trocarAba('diagnostico')">🔬 Diagnóstico</button>
    <button class="nav-tab" onclick="trocarAba('auditoria')">📋 Auditoria</button>
    <button class="nav-tab" onclick="trocarAba('testes')">🛠️ Testes</button>
  </div>

  <!-- 1. ABA MANUAL -->
  <div class="tab-content active" id="tab-manual">
    <div class="section-box">
      <div class="section-title">Controle Manual de Ionização</div>
      
      <!-- CURSOR DESLIZANTE PWM COM RAMPA SUAVE -->
      <div class="slider-container">
        <div class="slider-header">
          <span>Potência Selecionada (PWM)</span>
          <span style="color:var(--cyan); font-size:1rem; font-family:monospace;" id="pwm-slider-val">100%</span>
        </div>
        <input type="range" id="pwm-slider" min="0" max="100" value="100" oninput="atualizarSliderPWM(this.value)" onchange="enviarPWM(this.value)">
      </div>

      <div class="ramp-bar-box">
        <div class="slider-header" style="font-size:0.65rem;">
          <span>Rampa de Saída Suave (DRV8871 ~8s):</span>
          <span id="ramp-txt" style="color:var(--green);">Estável em 0%</span>
        </div>
        <div class="ramp-progress">
          <div class="ramp-fill" id="ramp-fill"></div>
        </div>
      </div>

      <!-- BOTÕES DE PARTIDA / PARADA -->
      <div style="display:grid; grid-template-columns:1fr 1fr; gap:8px; margin-top:12px;">
        <button class="btn-act btn-start" onclick="iniciarManual()">▶ Iniciar Rampa</button>
        <button class="btn-act btn-stop" onclick="pararManual()">⏹ Parar Rampa</button>
        <button class="btn-act btn-reset" id="btn-reset-box" style="grid-column:span 2; display:none;" onclick="resetarFalha()">🔄 Resetar Falha</button>
      </div>
    </div>

    <!-- CONFIGURAÇÕES DE INTERTRAVAMENTO E HARDWARE -->
    <div class="section-box">
      <div class="section-title">Sensores Opcionais &amp; Periféricos</div>
      
      <div class="row">
        <div>
          <div style="font-weight:700;">Intertravamento de Fluxostato (GPIO 33)</div>
          <div style="color:var(--muted); font-size:0.65rem;">Ionizar somente quando houver fluxo real de água</div>
        </div>
        <label class="switch">
          <input type="checkbox" id="chk-fluxo" onchange="salvarConfigSensores()">
          <span class="slider"></span>
        </label>
      </div>

      <div class="row" style="margin-top:10px;">
        <div>
          <div style="font-weight:700;">Sensor de Temperatura (GPIO 32)</div>
          <div style="color:var(--muted); font-size:0.65rem;">Desativar aplica fallback neutro de 25.0 °C</div>
        </div>
        <label class="switch">
          <input type="checkbox" id="chk-temp" onchange="salvarConfigSensores()">
          <span class="slider"></span>
        </label>
      </div>

      <div class="row" style="margin-top:10px;">
        <div>
          <div style="font-weight:700;">Motobomba Auxiliar (GPIO 26)</div>
          <div style="color:var(--muted); font-size:0.65rem;">Ligar bomba junto com ionização (30s pré/pós)</div>
        </div>
        <label class="switch">
          <input type="checkbox" id="chk-bomba" onchange="toggleBomba(this.checked)">
          <span class="slider"></span>
        </label>
      </div>

      <div class="row" style="margin-top:10px;">
        <div>
          <div style="font-weight:700;">Polaridade DRV8871 (IN1 / IN2)</div>
          <div style="color:var(--muted); font-size:0.65rem;">Estado sólido sem relé mecânico</div>
        </div>
        <button onclick="inverterPolaridade()" style="background:#1e293b; color:var(--cyan); border:1px solid var(--border); padding:6px 10px; font-size:0.7rem; border-radius:6px;" id="btn-pol-txt">
          DIRETA (IN1)
        </button>
      </div>
    </div>
  </div>

  <!-- 2. ABA SEMANAL -->
  <div class="tab-content" id="tab-semanal">
    <div class="section-box">
      <div class="section-title">
        <span>Programação Semanal Exclusiva (NTP)</span>
        <button onclick="copiarDiaTodaSemana()" style="background:#1e293b; color:var(--cyan); border:1px solid var(--border); padding:4px 8px; font-size:0.65rem; border-radius:6px;">Copiar para toda semana</button>
      </div>
      
      <div class="day-tabs">
        <button class="day-tab active" onclick="trocarDiaSemana(0)">DOM</button>
        <button class="day-tab" onclick="trocarDiaSemana(1)">SEG</button>
        <button class="day-tab" onclick="trocarDiaSemana(2)">TER</button>
        <button class="day-tab" onclick="trocarDiaSemana(3)">QUA</button>
        <button class="day-tab" onclick="trocarDiaSemana(4)">QUI</button>
        <button class="day-tab" onclick="trocarDiaSemana(5)">SEX</button>
        <button class="day-tab" onclick="trocarDiaSemana(6)">SAB</button>
      </div>

      <div id="janelas-container">
        <!-- 6 Janelas Diárias geradas via JS -->
      </div>

      <button class="btn-act btn-start" style="margin-top:10px;" onclick="salvarProgramacaoSemanal()">💾 Salvar Programação Semanal</button>
    </div>
  </div>

  <!-- 3. ABA DIAGNÓSTICO & RESISTIVIDADE -->
  <div class="tab-content" id="tab-diagnostico">
    <div class="section-box">
      <div class="section-title">Resistividade da Célula &amp; Qualidade da Água</div>
      <p style="color:var(--muted); font-size:0.7rem; margin-bottom:10px;">
        Substitui estimativa estática de barra. Monitora a resistência elétrica aparente (R = V / I) entre os eletrodos de cobre e avisa caso haja incrustação ou falta de sais.
      </p>

      <div style="display:grid; grid-template-columns:1fr 1fr; gap:8px; margin-bottom:10px;">
        <div style="background:#0a0f1b; border:1px solid var(--border); border-radius:8px; padding:10px;">
          <div style="font-size:0.65rem; color:var(--muted);">R Instantânea</div>
          <div style="font-size:1.4rem; font-weight:900; font-family:monospace; color:var(--cyan);"><span id="diag-r-inst">--.-</span> Ω</div>
        </div>
        <div style="background:#0a0f1b; border:1px solid var(--border); border-radius:8px; padding:10px;">
          <div style="font-size:0.65rem; color:var(--muted);">R Média (Referência)</div>
          <div style="font-size:1.4rem; font-weight:900; font-family:monospace; color:var(--green);"><span id="diag-r-med">--.-</span> Ω</div>
        </div>
      </div>

      <div class="row">
        <span>Desvio da Linha de Base:</span>
        <strong id="diag-r-dev" style="font-family:monospace;">0.0%</strong>
      </div>
      <div class="row" style="margin-top:6px;">
        <span>Status da Célula:</span>
        <span class="badge" id="diag-r-status">NORMAL</span>
      </div>

      <button onclick="resetarRMedia()" style="background:#1e293b; color:var(--cyan); border:1px solid var(--border); width:100%; padding:8px; font-size:0.75rem; border-radius:8px; margin-top:10px;">
        🔄 Recalibrar Média de Referência
      </button>
    </div>

    <div class="section-box">
      <div class="section-title">Horímetro &amp; Dimensionamento</div>
      <div class="row">
        <span>Horas Ativas de Ionização:</span>
        <strong id="diag-horas-ativas" style="font-family:monospace; color:var(--cyan);">0.0 h</strong>
      </div>
      <div class="row" style="margin-top:10px;">
        <span>Volume da Piscina (Litros):</span>
        <div style="display:flex; gap:6px; width:130px;">
          <input type="number" id="inp-piscina-vol" value="40000" step="1000">
          <button onclick="salvarVolumePiscina()" style="background:var(--cyan); color:#020617; padding:6px 10px; font-weight:800; border-radius:6px;">OK</button>
        </div>
      </div>
    </div>
  </div>

  <!-- 4. ABA AUDITORIA -->
  <div class="tab-content" id="tab-auditoria">
    <div class="section-box">
      <div class="section-title">
        <span>Histórico de Falhas (Últimas 20)</span>
        <a href="/api/auditoria/exportar.csv" download="historico_ionizador.csv" class="btn-export">
          📥 Exportar CSV
        </a>
      </div>
      <p style="color:var(--muted); font-size:0.7rem; margin-bottom:8px;">
        Registro em anel com carimbo e snapshot dos sensores (V, I, T, R) no exato instante do disparo da proteção.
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

  <!-- 5. ABA TESTES -->
  <div class="tab-content" id="tab-testes">
    <div class="section-box">
      <div class="section-title">Bancada de Testes &amp; Modo Seguro</div>
      
      <!-- BOTÃO DE BLOQUEIO/DESBLOQUEIO PERMANENTEMENTE VISÍVEL -->
      <button class="btn-perm-lock lock-active" id="btn-perm-lock" onclick="alternarTravaPotencia()">
        🔒 ESTÁGIO DE POTÊNCIA: BLOQUEADO (DRY-RUN)
      </button>
      <p style="font-size:0.65rem; color:var(--muted); margin-bottom:12px;">
        O botão acima permanece sempre visível e interativo para comissionamento seguro em bancada.
      </p>

      <div class="section-title" style="margin-top:14px;">Injeção de Cenários Virtuais</div>
      <div style="display:grid; grid-template-columns:1fr 1fr; gap:6px;">
        <button onclick="injetarCenario('normal')" style="background:#1e293b; color:var(--green); border:1px solid var(--border); padding:8px; border-radius:8px;">Normal (12V, 0.5A, 25°C)</button>
        <button onclick="injetarCenario('subtensao')" style="background:#1e293b; color:var(--amber); border:1px solid var(--border); padding:8px; border-radius:8px;">Subtensão (9.0V)</button>
        <button onclick="injetarCenario('sobretensao')" style="background:#1e293b; color:var(--amber); border:1px solid var(--border); padding:8px; border-radius:8px;">Sobretensão (14.2V)</button>
        <button onclick="injetarCenario('sobrecorrente')" style="background:#1e293b; color:var(--red); border:1px solid var(--border); padding:8px; border-radius:8px;">Sobrecorrente (2.8A)</button>
        <button onclick="injetarCenario('sobretemperatura')" style="background:#1e293b; color:var(--red); border:1px solid var(--border); padding:8px; border-radius:8px;">Sobretemp (68°C)</button>
        <button onclick="injetarCenario('sem_fluxo')" style="background:#1e293b; color:var(--cyan); border:1px solid var(--border); padding:8px; border-radius:8px;">Simular Sem Fluxo</button>
      </div>
    </div>
  </div>

  <script>
    let diaAtivo = 1; // Segunda
    let agenda = Array.from({length: 7}, () => Array.from({length: 6}, (_, i) => ({
      hab: i === 0, ini: "08:00", fim: "12:00", pwm: 100
    })));

    function trocarAba(nome) {
      document.querySelectorAll('.nav-tab').forEach(t => t.classList.remove('active'));
      document.querySelectorAll('.tab-content').forEach(c => c.classList.remove('active'));
      const btn = Array.from(document.querySelectorAll('.nav-tab')).find(b => b.textContent.toLowerCase().includes(nome));
      if (btn) btn.classList.add('active');
      const tela = document.getElementById('tab-' + nome);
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

    async function iniciarManual() {
      try {
        const pwm = parseInt(document.getElementById('pwm-slider').value);
        await fetch('/api/manual/pwm', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({pwm: pwm, acao: "iniciar"})
        });
      } catch (e) { console.error(e); }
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
      } catch (e) { console.error(e); }
    }

    async function alternarTravaPotencia() {
      try {
        const res = await fetch('/api/teste/potencia_hab', {method: 'POST'});
        const dados = await res.json();
        atualizarBotaoTrava(dados.potencia_habilitada);
      } catch (e) { console.error(e); }
    }

    function atualizarBotaoTrava(hab) {
      const btn = document.getElementById('btn-perm-lock');
      if (hab) {
        btn.className = "btn-perm-lock lock-unlocked";
        btn.textContent = "⚡ ESTÁGIO DE POTÊNCIA: LIBERADO (CORRENTE ATIVA)";
      } else {
        btn.className = "btn-perm-lock lock-active";
        btn.textContent = "🔒 ESTÁGIO DE POTÊNCIA: BLOQUEADO (DRY-RUN)";
      }
    }

    async function toggleBomba(hab) {
      try {
        await fetch('/api/manual/bomba', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({hab})
        });
      } catch (e) { console.error(e); }
    }

    async function inverterPolaridade() {
      try {
        const res = await fetch('/api/manual/polaridade', {method: 'POST'});
        const dados = await res.json();
        document.getElementById('btn-pol-txt').textContent = dados.polaridade_direta ? "DIRETA (IN1)" : "REVERSA (IN2)";
      } catch (e) { console.error(e); }
    }

    async function salvarConfigSensores() {
      const fluxo = document.getElementById('chk-fluxo').checked;
      const temp = document.getElementById('chk-temp').checked;
      try {
        await fetch('/api/diagnostico/config', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({fluxostato_ativo: fluxo, temp_ativa: temp})
        });
      } catch (e) { console.error(e); }
    }

    async function resetarRMedia() {
      try {
        await fetch('/api/diagnostico/config', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({reset_rmedia: true})
        });
      } catch (e) { console.error(e); }
    }

    async function salvarVolumePiscina() {
      const vol = parseInt(document.getElementById('inp-piscina-vol').value);
      try {
        await fetch('/api/diagnostico/config', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({volume_litros: vol})
        });
      } catch (e) { console.error(e); }
    }

    async function injetarCenario(cenario) {
      try {
        await fetch('/api/teste/cenario', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({cenario})
        });
      } catch (e) { console.error(e); }
    }

    async function resetarFalha() {
      try {
        await fetch('/api/reset', {method: 'POST'});
      } catch (e) { console.error(e); }
    }

    function renderizarJanelas() {
      const cont = document.getElementById('janelas-container');
      cont.innerHTML = '';
      agenda[diaAtivo].forEach((j, idx) => {
        const d = document.createElement('div');
        d.className = 'win-item';
        d.innerHTML = `
          <div class="win-header">
            <strong>Janela ${idx + 1}</strong>
            <label class="switch">
              <input type="checkbox" ${j.hab ? 'checked' : ''} onchange="agenda[${diaAtivo}][${idx}].hab = this.checked">
              <span class="slider"></span>
            </label>
          </div>
          <div class="win-fields">
            <div><span style="font-size:0.6rem; color:var(--muted); display:block; margin-bottom:2px;">Início</span><input type="time" value="${j.ini}" onchange="agenda[${diaAtivo}][${idx}].ini = this.value"></div>
            <div><span style="font-size:0.6rem; color:var(--muted); display:block; margin-bottom:2px;">Fim</span><input type="time" value="${j.fim}" onchange="agenda[${diaAtivo}][${idx}].fim = this.value"></div>
          </div>
          <div class="win-slider-box">
            <div class="win-slider-header">
              <span style="color:var(--muted);">Potência PWM</span>
              <span style="color:var(--cyan); font-family:monospace; font-weight:800; font-size:0.85rem;" id="pwm-val-${idx}">${j.pwm}%</span>
            </div>
            <input type="range" min="0" max="100" value="${j.pwm}" 
              oninput="document.getElementById('pwm-val-${idx}').textContent = this.value + '%'" 
              onchange="agenda[${diaAtivo}][${idx}].pwm = parseInt(this.value)">
          </div>
        `;
        cont.appendChild(d);
      });
    }

    function trocarDiaSemana(d) {
      diaAtivo = d;
      document.querySelectorAll('.day-tab').forEach((b, i) => b.classList.toggle('active', i === d));
      renderizarJanelas();
    }

    function copiarDiaTodaSemana() {
      const modelo = JSON.parse(JSON.stringify(agenda[diaAtivo]));
      agenda = Array.from({length: 7}, () => JSON.parse(JSON.stringify(modelo)));
      alert("Configuração copiada para toda a semana!");
    }

    async function salvarProgramacaoSemanal() {
      try {
        await fetch('/api/semanal', {
          method: 'POST',
          headers: {'Content-Type': 'application/json'},
          body: JSON.stringify({agenda})
        });
        alert("Programação salva na memória!");
      } catch (e) { console.error(e); }
    }

    async function atualizarDados() {
      try {
        const res = await fetch('/api/estado');
        const d = await res.json();
        
        document.getElementById('st-badge').textContent = d.estado;
        document.getElementById('val-tensao').textContent = d.sensores.tensao_v.toFixed(1);
        document.getElementById('val-corrente').textContent = d.sensores.corrente_a.toFixed(2);
        
        const rVal = d.sensores.resistividade_ohm;
        document.getElementById('val-res-top').textContent = rVal > 0 ? rVal.toFixed(1) : '--.-';
        document.getElementById('diag-r-inst').textContent = rVal > 0 ? rVal.toFixed(1) : '--.-';
        document.getElementById('diag-r-med').textContent = d.sensores.r_media_ohm > 0 ? d.sensores.r_media_ohm.toFixed(1) : '--.-';
        document.getElementById('diag-r-dev').textContent = (d.sensores.divergencia_pct || 0).toFixed(1) + '%';
        
        // Alerta de Divergência > 50%
        const alertDiv = document.getElementById('banner-resistividade');
        if (d.sensores.alarme_resistividade) {
          alertDiv.style.display = 'block';
          document.getElementById('warn-dev-pct').textContent = (d.sensores.divergencia_pct || 0).toFixed(1);
          document.getElementById('diag-r-status').className = 'badge' ;
          document.getElementById('diag-r-status').style.background = '#4c0519';
          document.getElementById('diag-r-status').textContent = 'DIVERGENTE';
        } else {
          alertDiv.style.display = 'none';
          document.getElementById('diag-r-status').className = 'badge';
          document.getElementById('diag-r-status').style.background = '#064e3b';
          document.getElementById('diag-r-status').textContent = 'ESTÁVEL';
        }

        // Falhas
        const bFalha = document.getElementById('banner-falha');
        const bReset = document.getElementById('btn-reset-box');
        if (d.falha.ativa) {
          bFalha.style.display = 'block';
          bReset.style.display = 'block';
          document.getElementById('banner-falha-cod').textContent = d.falha.codigo;
          document.getElementById('banner-falha-msg').textContent = d.falha.mensagem;
        } else {
          bFalha.style.display = 'none';
          bReset.style.display = 'none';
        }

        // Fluxostato Banner
        const bFluxo = document.getElementById('banner-fluxo');
        if (d.fluxostato_ativo && !d.fluxo_detectado && d.estado === 'RUNNING') {
          bFluxo.style.display = 'block';
        } else {
          bFluxo.style.display = 'none';
        }

        // Rampa
        const rampPct = d.pwm_atual || 0;
        document.getElementById('ramp-fill').style.width = rampPct + '%';
        document.getElementById('ramp-txt').textContent = d.em_rampa ? `Rampa em curso: ${rampPct}%` : `Estável em ${rampPct}%`;

        // Horímetro
        document.getElementById('diag-horas-ativas').textContent = (d.horas_ativas || 0).toFixed(1) + ' h';

        // Botão Trava Potência
        atualizarBotaoTrava(d.potencia.habilitada);

        // Checkboxes estado
        document.getElementById('chk-fluxo').checked = d.fluxostato_ativo;
        document.getElementById('chk-temp').checked = d.temp_ativa;
        document.getElementById('chk-bomba').checked = d.bomba_ligada;
        document.getElementById('btn-pol-txt').textContent = d.polaridade_direta ? "DIRETA (IN1)" : "REVERSA (IN2)";
      } catch (e) {}

      // Atualiza tabela de auditoria a cada 5 segundos
      try {
        const resAud = await fetch('/api/auditoria/falhas');
        const fa = await resAud.json();
        const tbody = document.getElementById('audit-table-body');
        if (fa && fa.length > 0) {
          tbody.innerHTML = fa.map(f => `
            <tr>
              <td>${f.data}</td>
              <td style="color:var(--red); font-weight:700;">${f.codigo}</td>
              <td>${f.motivo}</td>
              <td>${f.v.toFixed(1)}V</td>
              <td>${f.a.toFixed(2)}A</td>
              <td>${f.t.toFixed(1)}°C</td>
              <td>${f.r.toFixed(1)}Ω</td>
            </tr>
          `).join('');
        }
      } catch (e) {}
    }

    renderizarJanelas();
    setInterval(atualizarDados, 1000);
    atualizarDados();
  </script>
</body>
</html>
)rawliteral";

// ----------------------------------------------------------------------------
// 2. PÁGINA EXCLUSIVA DE TESTES E COMISSIONAMENTO ("/teste")
// ----------------------------------------------------------------------------
static const char PAGE_TESTE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
  <title>Bancada de Testes - Ionizador Smart V1</title>
  <style>
    body { background: #090d16; color: #e2e8f0; font-family: sans-serif; padding: 12px; }
    .box { background: #121927; border: 1px solid #1f2a3f; border-radius: 12px; padding: 14px; margin-bottom: 12px; }
    .btn { background: #06b6d4; color: #020617; border: none; padding: 10px; border-radius: 8px; font-weight: 800; cursor: pointer; width: 100%; margin-top: 8px; }
    .btn-lock { padding: 12px; border-radius: 10px; font-weight: 800; width: 100%; margin-bottom: 12px; }
    .locked { background: #451a03; color: #fde68a; border: 2px solid #f59e0b; }
    .unlocked { background: #064e3b; color: #a7f3d0; border: 2px solid #10b981; }
    a { color: #06b6d4; text-decoration: none; font-size: 0.8rem; }
  </style>
</head>
<body>
  <div style="display:flex; justify-content:space-between; align-items:center; margin-bottom:12px;">
    <h2>Bancada de Comissionamento 🛠️</h2>
    <a href="/">← Voltar ao Painel</a>
  </div>

  <div class="box">
    <button class="btn-lock locked" id="teste-btn-lock" onclick="toggleLock()">
      🔒 ESTÁGIO DE POTÊNCIA: BLOQUEADO (DRY-RUN)
    </button>
    <p style="font-size:0.75rem; color:#94a3b8;">
      Esta opção permanece visível antes e depois do desbloqueio, permitindo ligar e desligar a corrente física dos eletrodos a qualquer momento.
    </p>
  </div>

  <script>
    async function toggleLock() {
      const res = await fetch('/api/teste/potencia_hab', {method:'POST'});
      const d = await res.json();
      const b = document.getElementById('teste-btn-lock');
      if (d.potencia_habilitada) {
        b.className = "btn-lock unlocked";
        b.textContent = "⚡ ESTÁGIO DE POTÊNCIA: LIBERADO";
      } else {
        b.className = "btn-lock locked";
        b.textContent = "🔒 ESTÁGIO DE POTÊNCIA: BLOQUEADO (DRY-RUN)";
      }
    }
  </script>
</body>
</html>
)rawliteral";
