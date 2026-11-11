import fs from 'node:fs';

const path = 'include/web/pages/page_home.h';
let content = fs.readFileSync(path, 'utf8');

// Encontrar o início da função calcEletrodoConfig
const funcStart = content.indexOf('async function calcEletrodoConfig() {');
if (funcStart < 0) {
  console.log('Não encontrou async function calcEletrodoConfig() {');
  process.exit(1);
}

// Encontrar o fim da função: procurar por 'carregarStatusCobre();' que vem após
const funcEnd = content.indexOf('carregarStatusCobre();', funcStart);
if (funcEnd < 0) {
  console.log('Não encontrou carregarStatusCobre();');
  process.exit(1);
}

const novoBloco = `async function calcEletrodoConfig() {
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
              '&h_bomba=' + num('calc-horas', 4.5) +
              '&ppm_alvo=' + num('calc-ppm', 0.3);
      if (estadoHome && typeof estadoHome.volume_litros === 'number' && estadoHome.volume_litros > 0) {
        q += '&volume_l=' + estadoHome.volume_litros;
      }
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

      const resultadoNOK = !r.j_ok || !r.demanda_ok;
      let cards = '';
      if (!resultadoNOK) {
        cards =
          '<div style="display:grid; grid-template-columns:1fr 1fr; gap:8px;">' +
          '<div style="background:var(--surface-deep); border:1px solid var(--border); border-radius:8px; padding:10px;">' +
          '<div style="font-size:0.62rem; color:var(--cyan); text-transform:uppercase; font-weight:700;">▶ Fase Inicial</div>' +
          '<div style="font-size:1.1rem; font-weight:900; font-family:monospace; color:var(--cyan); margin-top:4px;">PWM ' + r.pwm_recomendado_pct.toFixed(0) + '%</div>' +
          '<div style="font-size:0.7rem; color:var(--text-subtle); margin-top:2px;">Horas para atingir ' + r.ppm_alvo.toFixed(2) + ' ppm: <strong>' + r.horas_fase_inicial.toFixed(1) + ' h</strong> (acumuladas)</div>' +
          '<div style="font-size:0.68rem; margin-top:2px;">' + okInicial + '</div>' +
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
        cards +
        (!r.fonte_ok ? '<div style="background:var(--danger-bg); border:1px solid var(--danger-border); border-radius:8px; padding:8px; font-size:0.7rem; color:var(--danger-text); margin-top:8px;">⚠️ Aumente pares/bitola ou aumente tempo de bomba.</div>' : '') +
        (r.demanda_ok ? '' : '<div style="background:var(--warning-bg); border:1px solid var(--warning-border); border-radius:8px; padding:8px; font-size:0.7rem; color:var(--warning-text); margin-top:8px;">⚠️ A capacidade não cobre a demanda de manutenção nas horas de bomba indicadas. Seriam necessárias ' + r.horas_necessarias.toFixed(1) + ' h/dia.</div>') +
        '<p style="font-size:0.68rem; color:var(--muted); margin-top:8px;">Os valores acima são somente estimativa indicativa, não são uma garantia de desempenho real da célula. Confirme o PPM com o kit de teste.</p>';
    }

    carregarStatusCobre();`;

const novoConteudo = content.slice(0, funcStart) + novoBloco + content.slice(funcEnd);
fs.writeFileSync(path, novoConteudo, 'utf8');
console.log('Função calcEletrodoConfig reescrita com sucesso');


