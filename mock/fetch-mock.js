// ============================================================================
// MOCK DE PRÉ-VISUALIZAÇÃO — font único do mock fetch (NÃO COMPILAR no firmware)
// Injetado por scripts/regen-previews.mjs antes do script principal dos
// previews index.html e engenharia.html. NUNCA copiar este bloco para include/web_pages.h.
// ============================================================================

// ===================== MOCK DE PRÉ-VISUALIZAÇÃO (NÃO COMPILAR) =====================
// Simula a API REST do firmware para testar a interface offline.
// REMOVER este bloco ao copiar o HTML de volta para o web_pages.h!

// ===================== MOCK DE PRÉ-VISUALIZAÇÃO (NÃO COMPILAR) =====================
// Simula a API REST do firmware para testar a interface offline.
// REMOVER este bloco ao copiar o HTML de volta para o web_pages.h!

// ===================== MOCK DE PRÉ-VISUALIZAÇÃO (NÃO COMPILAR) =====================
// Simula a API REST do firmware (v4) para testar a interface offline.
// REMOVER este bloco ao copiar o HTML de volta para o web_pages.h!

(function(){
  if (window.__IONIZADOR_MOCK__) return;
  window.__IONIZADOR_MOCK__ = true;

  var DEF = {
    estado: 'OFF', target: 0, atual: 0, manual: false, pwmManual: 100, inicioPreBomba: 0,
    potencia: false, bomba: false, polDireta: true, deadTime: false,
    choque: false, choqueInicio: 0, choqueDurMin: 10, limOrigemRepouso: false,
    temp: 25.0, tempHab: true, bombaHab: true, modo: 'ACOMPANHA_BOMBA',
    apSenha: '12345678',
    resist: 24.0, resistMed: 24.0, div: 0, alarmeDiv: false,
    falha: null, volume: 40000, corrente: 0, correnteEst: 0,
    uptime: 754, heap: 182340,
    wifi: { con: true, ssid: 'MinhaRede_5G', ip: '192.168.0.42', rssi: -52, ap: false },
    strobe: false,
    i2c: { mfg: '0x5449', mfgOk: true, valida: true, amostras: 126, falhas: 2, consec: 0, idade: 84 },
    tempos: { pre: 30, pos: 30, probe: 3000, estab: 2000, dead: 500, rup: 1, rdn: 1, rms: 50 },
    inv: { intervalo: 3600, cargaAlvoMah: 1000, cargaAtual: 230, tempoIon: 840 },
    pid: { kp: 40, ki: 10, kd: 0, inom: 1.2, integ: 0, malhaAberta: false },
    lim: { inom: 1.5, durMin: 10, purgaMin: 5, purgaModo: 1, sesAtiva: false, fase: 0, t0: 0, totalMs: 0 },
    cu: { ef: 0.9, dec: 5, massa: 0, carga: 0, medPpm: -1, medEp: 0, medUp: 0, hist: [] },
    eletrodo: { diam: 12.7, comp: 150, pares: 2 },
    prot: { imax: 1.5, vmin: 10.5, vmax: 13.8, tmax: 60, trst: 50, frz: 30, bfb: 10,
            trate: 0.8, tabs: 50, tbase: 3, timin: 0.3, jalvo: 8, jmax: 10 },
    ntcBeta: 3950,
    alphas: { dir: 0.05, rev: 0.05 },
    sim: { tensao: null, corrente: null, temp: null },
    hist: [ { t: '+640s', codigo: 'E_UNDERVOLTAGE', msg: 'Subtensao de barramento (<10.5V)', v: 9.2, a: 0.84, t: 31.2, r: 11.0, modo: 'Manual' } ],
    agenda: []
  };
  for (var d = 0; d < 7; d++) { var dia = []; for (var j = 0; j < 6; j++) dia.push({hab:false, ini:'00:00', fim:'00:00', pwm:100}); DEF.agenda.push(dia); }
  var D = JSON.parse(JSON.stringify(DEF));
  var horaMockEpoch = Math.floor(Date.now() / 1000);
  var horaMockTick = Date.now();
  var horaMockOrigem = 'ntp';
  var horaMockUltimaSincronizacao = horaMockEpoch;

  function horarioJson() {
    return {
      valido: true,
      epoch: horaMockEpoch + Math.floor((Date.now() - horaMockTick) / 1000),
      ultima_sincronizacao_epoch: horaMockUltimaSincronizacao,
      origem: horaMockOrigem
    };
  }

  function rnd(a,b){ return a + Math.random()*(b-a); }
  function r1(v){ return Math.round(v*10)/10; }
  function r2(v){ return Math.round(v*100)/100; }
  function r3(v){ return Math.round(v*1000)/1000; }
  function r4(v){ return Math.round(v*10000)/10000; }

  // ===== Calculadora de eletrodos (replica a matemática do firmware) =====
  function qget(q, k, d){
    var m = q.match(new RegExp('[?&]' + k + '=([^&]*)'));
    return m ? decodeURIComponent(m[1]) : d;
  }
  function eletrodoCalc(fullUrl){
    var q = fullUrl.indexOf('?') >= 0 ? fullUrl.slice(fullUrl.indexOf('?')) : '';
    var diam = parseFloat(qget(q, 'diam_mm', D.eletrodo.diam));
    var comp = parseFloat(qget(q, 'comp_mm', D.eletrodo.comp));
    var pares = parseInt(qget(q, 'pares', D.eletrodo.pares));
    var volL = parseFloat(qget(q, 'volume_l', D.volume));
    var hDia = parseFloat(qget(q, 'h_bomba', 4.5));
    var ppmAl = parseFloat(qget(q, 'ppm_alvo', 0.3));
    var decay = parseFloat(qget(q, 'decay_pct', D.cu.dec));
    var gapMm = parseFloat(qget(q, 'gap_mm', 20));
    var fonteV = parseFloat(qget(q, 'fonte_v', 24));
    var kappaMs = parseFloat(qget(q, 'kappa_ms', 2.0));
    var areaPct = parseFloat(qget(q, 'area_efetiva_pct', 100));
    var correnteProjeto = parseFloat(qget(q, 'corrente_projeto_a', -1));
    var ppmAtual = D.cu.medPpm >= 0 ? D.cu.medPpm : 0;
    if (isNaN(diam) || diam <= 2) diam = D.eletrodo.diam;
    if (isNaN(comp) || comp < 50) comp = D.eletrodo.comp;
    if (isNaN(pares) || pares < 1) pares = D.eletrodo.pares;
    if (isNaN(volL) || volL <= 0) volL = D.volume;
    if (isNaN(hDia) || hDia <= 0) hDia = 4.5;
    if (isNaN(ppmAl) || ppmAl <= 0) ppmAl = 0.3;
    if (isNaN(decay) || decay <= 0) decay = D.cu.dec;
    if (isNaN(gapMm) || gapMm <= 0) gapMm = 20;
    if (isNaN(fonteV) || fonteV <= 0) fonteV = 24;
    if (isNaN(kappaMs) || kappaMs <= 0) kappaMs = 2.0;
    if (isNaN(areaPct) || areaPct <= 0 || areaPct > 100) areaPct = 100;
    if (pares > 8) pares = 8;
    if (diam > 60 || comp > 600) {
      return { ok: false, motivo: 'bitola fora de 2-60 mm ou comprimento fora de 50-600 mm',
        eco: { diam_mm: diam, comp_mm: comp, pares: pares, volume_l: volL, h_bomba: hDia, ppm_alvo: ppmAl, decay_pct: decay } };
    }
    var dCm = diam/10, lCm = comp/10;
    var areaBarra = Math.PI*dCm*lCm + 2*Math.PI*(dCm/2)*(dCm/2);
    var massaBarra = Math.PI*(dCm/2)*(dCm/2)*lCm*8.96;
    var areaAnodo = areaBarra*pares*areaPct/100;
    var massaUtil = 2*pares*massaBarra*0.50;
    var inom = (D.pid && D.pid.inom) ? D.pid.inom : 1.2;
    var simCorrente = correnteProjeto > 0;
    var iMaxCtrl = simCorrente ? Math.min(3, correnteProjeto) : Math.min(3, inom, (D.prot && D.prot.imax) ? D.prot.imax : 1.8);
    var iRec = Math.min(iMaxCtrl, Math.max(0.3, 8*areaAnodo/1000));
    var jRec = iRec*1000/areaAnodo;
    var jAtual = inom*1000/areaAnodo;
    var pwmRec = iRec > 0 ? Math.max(1, iRec/inom*100) : 0;
    var kappa = kappaMs/1000; // mS/cm -> S/cm
    var areaFrontal = dCm * lCm;
    var rCelulaNovo = (gapMm/10) / (areaFrontal * kappa) / pares;
    var rCelula = rCelulaNovo * 1.5;
    var iTarget = iRec;
    var iMaxFonteNovo = Math.max(0, (0.9*fonteV - 1.5) / rCelulaNovo);
    var iMaxFonteVelho = Math.max(0, (0.9*fonteV - 1.5) / rCelula);
    var iInicial = Math.min(iRec, iMaxFonteNovo);
    var fonteInicialOk = iTarget <= iMaxFonteNovo + 0.001;
    iRec = iInicial;
    jRec = iRec*1000/areaAnodo;
    pwmRec = iRec > 0 ? Math.max(1, iRec/inom*100) : 0;
    var massaInicial = Math.max(0, ppmAl-ppmAtual)*(volL/1000);
    var taxaInicialGh = iRec*1.185*D.cu.ef;
    var horasFaseInicial = taxaInicialGh > 0.01 ? massaInicial/taxaInicialGh : 0;
    var demanda = decay/100*ppmAl*(volL/1000);
    var iDem = demanda > 0 ? demanda/(hDia*1.185*D.cu.ef) : 0;
    var jDem = iDem*1000/areaAnodo;
    var iMaxEntregavel = Math.min(iMaxCtrl, iMaxFonteVelho);
    var iDemReal = Math.min(iDem, iMaxEntregavel);
    var pwmDem = iDemReal > 0 ? Math.max(0, iDemReal/inom*100) : 0;
    var capDia = Math.min(iRec, iMaxEntregavel)*hDia*1.185*D.cu.ef;
    var capMaxDia = iMaxEntregavel*hDia*1.185*D.cu.ef;
    var capHora = Math.min(iRec, iMaxEntregavel)*1.185*D.cu.ef;
    var horasNec = capHora > 0 ? demanda/capHora : 0;
    var consumo = (demanda > 0 && demanda <= capMaxDia) ? demanda : capMaxDia;
    var vidaDias = consumo > 0.01 ? massaUtil/consumo : 0;

    // --- elétrico (PCB 2.0): R, tensão, duty e viabilidade na fonte 24 V ---
    var iManut = iDem > 0.001 ? iDem : iRec;
    var vNec = 1.5 + iManut * rCelula; // E0=1,5V + I×R
    var dutyPrev = (vNec / fonteV) * 100;
    var fonteOk = dutyPrev <= 90;
    var vNecNovo = 1.5 + iManut * rCelulaNovo;
    var dutyNovo = (vNecNovo / fonteV) * 100;
    var fonteNovoOk = dutyNovo <= 90;

    return { ok: true, diam_mm: r2(diam), comp_mm: Math.round(comp), pares: pares,
      area_efetiva_pct: areaPct, limite_corrente_simulado: simCorrente,
      pwm_inicial_pct: Math.round(pwmRec), fonte_inicial_ok: fonteInicialOk,
      duty_inicial_pct: r2((1.5+iInicial*rCelulaNovo)/fonteV*100),
      corrente_maxima_a: r2(iMaxEntregavel), corrente_manutencao_max_a: r2(iMaxEntregavel),
      capacidade_maxima_g_dia: r2(capMaxDia), diferenca_g_dia: r2(Math.max(0,demanda-capMaxDia)),
      demanda_deficit_g_dia: r2(Math.max(0,demanda-capMaxDia)),
      duty_manutencao_pct: Math.round(dutyPrev), manutencao_fonte_ok: fonteOk,
      area_barra_cm2: r1(areaBarra), massa_barra_g: Math.round(massaBarra),
      area_anodo_cm2: r1(areaAnodo), massa_util_g: Math.round(massaUtil),
      corrente_recomendada_a: r2(iRec), pwm_recomendado_pct: Math.round(pwmRec),
      corrente_demanda_a: r2(iDem), pwm_demanda_pct: Math.round(pwmDem), j_demanda_ma_cm2: r1(jDem),
      j_recomendado_ma_cm2: r1(jRec), j_atual_ma_cm2: r1(jAtual), j_ok: jDem <= 10,
      ppm_atual: r3(ppmAtual), horas_fase_inicial: r2(horasFaseInicial),
      capacidade_g_dia: r2(capDia), demanda_g_dia: r2(demanda),
      demanda_ok: iDem <= iMaxEntregavel+0.001 && jDem <= 10 && (iDem >= 0.05 || iDem <= 0.001),
      horas_necessarias: r1(horasNec),
      vida_dias: Math.round(vidaDias), vida_meses: r1(vidaDias/30.44),
      volume_litros: volL, h_bomba: hDia, ppm_alvo: ppmAl, decay_pct: decay,
      gap_mm: Math.round(gapMm), fonte_v: Math.round(fonteV), kappa_ms: r1(kappaMs),
      resistencia_estimada_ohm: r1(rCelula), tensao_prevista_v: r2(vNec),
      duty_previsto_pct: Math.round(dutyPrev), fonte_ok: fonteOk,
      resistencia_nova_ohm: r1(rCelulaNovo), tensao_nova_v: r2(vNecNovo),
      duty_novo_pct: Math.round(dutyNovo), fonte_nova_ok: fonteNovoOk };
  }
  function resp(obj, delay, status){
    delay = (delay == null) ? 140 : delay;
    return new Promise(function(res){ setTimeout(function(){
      res(new Response(JSON.stringify(obj), { status: status || 200, headers: { 'Content-Type': 'application/json' } }));
    }, delay); });
  }
  function respTxt(txt, delay){
    return new Promise(function(res){ setTimeout(function(){
      res(new Response(txt, { status: 200, headers: { 'Content-Type': 'text/csv; charset=utf-8' } }));
    }, delay || 140); });
  }
  function registrarFalha(codigo, msg){
    D.estado = 'FAULT';
    D.falha = { codigo: codigo, msg: msg };
    D.atual = 0; D.target = 0; D.manual = false; D.bomba = false; D.lim.sesAtiva = false;
    D.hist.unshift({ t: '+' + D.uptime + 's', codigo: codigo, msg: msg, v: r1(D.tensao), a: r2(D.corrente), t: r1(D.temp), r: r1(D.resist), modo: 'Manual' });
    if (D.hist.length > 50) D.hist.pop();
    console.log('[MOCK FALHA]', codigo, msg);
  }

  function estadoJson(){
    var restChoque = 0;
    if (D.choque) { var el = (Date.now() - D.choqueInicio)/1000; var tot = D.choqueDurMin*60; restChoque = (tot > el) ? Math.round(tot-el) : 0; }
    return {
      estado: D.estado,
      tensao_v: r2(D.tensao), corrente_a: r3(D.corrente), temperatura_c: r1(D.temp),
      corrente_target_pct: D.target, corrente_atual_pct: D.atual,
      resistividade_ohm: r1(D.resist), resistividade_media_ohm: r1(D.resistMed),
      divergencia_pct: r1(D.div), alarme_divergencia: D.alarmeDiv,
      falha_codigo: D.falha ? D.falha.codigo : '', falha_msg: D.falha ? D.falha.msg : '',
      potencia_habilitada: D.potencia,
      horas_ativas: 12.42, volume_litros: D.volume,
      sensor_temp_hab: D.tempHab,
      bomba_ligada: D.bomba, polaridade_direta: D.polDireta,
      rede_historico_sta: true, watchdog_suspenso: false,
      i2c_falhas: D.i2c.consec,
      modo_choque: D.choque, choque_restante_s: restChoque,
      bomba_hab: D.bombaHab, manual_ativo: D.manual,
      wifi_conectado: D.wifi.con, wifi_ssid: D.wifi.ssid, wifi_ip: D.wifi.ip,
      rssi_dbm: D.wifi.con ? D.wifi.rssi : 0, ap_ativo: D.wifi.ap, modo: D.modo,
      volume_definido: true
    };
  }
  function diagJson(){
    return {
      tensao_v: r3(D.tensao), corrente_a: r4(D.corrente), leitura_valida: D.i2c.valida,
      mfg_id: D.i2c.mfg, mfg_ok: D.i2c.mfgOk,
      i2c: { janela_ms: 10000, amostras: D.i2c.amostras, falhas: D.i2c.falhas,
        taxa_falha_pct: D.i2c.amostras ? Math.round(D.i2c.falhas*100/D.i2c.amostras) : 0,
        falhas_consecutivas: D.i2c.consec, idade_ultima_leitura_ms: D.i2c.idade },
      controle: { pid_ativo: !D.pid.malhaAberta, pwm_alvo_pct: D.target, pwm_atual_pct: D.atual,
        corrente_estimada_a: r3(D.correnteEst), corrente_real_a: r3(D.corrente) },
      sistema: { versao: '1.1.0 (SIMULACAO)', uptime_s: D.uptime, heap_livre: Math.round(D.heap),
        rssi_dbm: D.wifi.con ? D.wifi.rssi : 0, wifi_conectado: D.wifi.con, ap_ativo: D.wifi.ap,
        ip: D.wifi.ip, strobe_ativo: D.strobe }
    };
  }
  function temposJson(){
    var alt = (D.tempos.pre!==30||D.tempos.pos!==30||D.tempos.probe!==3000||D.tempos.estab!==2000||D.tempos.dead!==500||D.tempos.rup!==1||D.tempos.rdn!==1||D.tempos.rms!==50);
    return { pre_fluxo_s: D.tempos.pre, pos_purga_s: D.tempos.pos, sondagem_ms: D.tempos.probe,
      estabilizacao_ms: D.tempos.estab, dead_time_ms: D.tempos.dead,
      rampa_subida_pct: D.tempos.rup, rampa_descida_pct: D.tempos.rdn, rampa_passo_ms: D.tempos.rms,
      padrao_fabrica: { pre_fluxo_s:30, pos_purga_s:30, sondagem_ms:3000, estabilizacao_ms:2000, dead_time_ms:500, rampa_subida_pct:1, rampa_descida_pct:1, rampa_passo_ms:50 },
      alterado_do_padrao: alt };
  }
  function limJson(){
    var rest = 0;
    if (D.lim.sesAtiva) { var el = Date.now() - D.lim.t0; rest = Math.max(0, Math.round((D.lim.totalMs - el)/1000)); }
    return { inom_a: D.lim.inom, duracao_min: D.lim.durMin, purga_janela_min: D.lim.purgaMin, purga_modo: D.lim.purgaModo,
      sessao_ativa: D.lim.sesAtiva, fase: D.lim.fase, polaridade_ok: true, restante_s: rest,
      modo_unico: D.choque, purg_pendente: false };
  }
  function cobreJson(){
    var tem = D.cu.medPpm >= 0;
    var ppm = tem ? D.cu.medPpm : 0;
    return { ppm_estimado: r3(ppm), ppm_ultima_medida: r2(Math.max(0, D.cu.medPpm)), tem_medicao: tem,
      dias_desde_medida: 0, massa_acum_g: r2(D.cu.massa), carga_desde_medida_ah: r3(D.cu.carga),
      eficiencia: D.cu.ef, decaimento_pct: D.cu.dec, historico_total: D.cu.hist.length, volume_litros: D.volume };
  }
  function relatorioJson(){
    return { tipo: 'relatorio_comissionamento', versao_firmware: '1.1.0 (SIMULACAO)',
      uptime_s: D.uptime, heap_livre: Math.round(D.heap), rssi_dbm: D.wifi.con ? D.wifi.rssi : 0, ip: D.wifi.ip,
      sensores: { tensao_v: r3(D.tensao), corrente_a: r4(D.corrente), temperatura_c: r1(D.temp),
        resistividade_ohm: r1(D.resist), resistividade_media_ohm: r1(D.resistMed), leitura_valida: D.i2c.valida,
        bomba_ligada: D.bomba, polaridade_direta: D.polDireta, potencia_habilitada: D.potencia, corrente_atual_pct: D.atual },
      i2c: { mfg_id: D.i2c.mfg, mfg_ok: D.i2c.mfgOk, amostras_janela: D.i2c.amostras, falhas_janela: D.i2c.falhas,
        taxa_falha_pct: D.i2c.amostras ? Math.round(D.i2c.falhas*100/D.i2c.amostras) : 0, falhas_consecutivas: D.i2c.consec },
      tempos_bancada: { pre_fluxo_s: D.tempos.pre, pos_purga_s: D.tempos.pos, sondagem_ms: D.tempos.probe,
        estabilizacao_ms: D.tempos.estab, dead_time_ms: D.tempos.dead, rampa_subida_pct: D.tempos.rup,
        rampa_descida_pct: D.tempos.rdn, rampa_passo_ms: D.tempos.rms, inversao_intervalo_s: D.inv.intervalo, carga_alvo_mah: D.inv.cargaAlvoMah },
      pid: { ativo: !D.pid.malhaAberta, setpoint_a: r2(D.target/100*D.pid.inom), inom_a: D.pid.inom, kp: D.pid.kp, ki: D.pid.ki, kd: D.pid.kd },
      limpeza: { inom_a: D.lim.inom, duracao_min: D.lim.durMin, purga_janela_min: D.lim.purgaMin, purga_modo: D.lim.purgaModo },
      historico_falhas: D.hist.map(function(f, i){ return { id: i+1, data: f.t, codigo: f.codigo, motivo: f.msg, v: f.v, a: f.a, t: f.t }; })
    };
  }

  // ---- Tick 50 ms: rampa/PID (setpoint da limpeza quando sessão ativa) ----
  setInterval(function(){
    if (D.estado === 'PRE_BOMBA' && Date.now() - D.inicioPreBomba >= D.tempos.pre * 1000) {
      D.estado = 'RAMPA_SUBIDA';
    }
    var pidPode = !D.pid.malhaAberta && D.potencia && D.target > 0 && !D.falha &&
                  (D.estado === 'RUNNING' || D.estado === 'RAMPA_SUBIDA');
    if (pidPode) {
      var desej = (D.atual/100) * 1.18;
      D.corrente += (desej - D.corrente) * 0.08;
      var sp = D.lim.sesAtiva ? D.lim.inom : (D.target/100) * D.pid.inom;
      var e = sp - D.corrente;
      D.pid.integ += e * 0.05;
      var lim = 100 / Math.max(0.01, D.pid.ki);
      D.pid.integ = Math.max(-lim, Math.min(lim, D.pid.integ));
      var u = D.pid.kp * e + D.pid.ki * D.pid.integ;
      D.atual = Math.max(0, Math.min(100, Math.round(u)));
      if (D.estado === 'RAMPA_SUBIDA') D.estado = 'RUNNING';
    } else if (D.estado === 'PRE_BOMBA') {
      D.atual = 0;
      D.corrente = 0;
    } else {
      if (D.estado !== 'FAULT') {
        var alvo = D.target;
        if (D.atual < alvo) D.atual = Math.min(alvo, D.atual + D.tempos.rup);
        else if (D.atual > alvo) D.atual = Math.max(0, D.atual - D.tempos.rdn);
      }
      if (!D.potencia || D.estado === 'FAULT' || D.atual === 0) D.corrente = 0;
      else D.corrente = (D.atual/100) * 1.18 * rnd(0.98, 1.02);
    }
    D.correnteEst = (!D.potencia || D.estado === 'FAULT' || D.atual === 0 || D.resistMed <= 0.5)
                    ? 0 : (D.atual/100) * (D.tensao / D.resistMed);
  }, 50);

  // ---- Tick 1 s: sessão de limpeza 1:2:1 + física lenta ----
  setInterval(function(){
    D.uptime++;
    if (D.lim.sesAtiva) {
      var el = Date.now() - D.lim.t0;
      var f = 1;
      if (el >= D.lim.totalMs * 0.75) f = 3;
      else if (el >= D.lim.totalMs * 0.25) f = 2;
      if (f !== D.lim.fase) {
        D.lim.fase = f;
        D.polDireta = (f === 2) ? !D.lim.pol0 : D.lim.pol0;
        console.log('[MOCK LIMPEZA] Fase ' + f + '/3 (1:2:1)');
      }
      if (el >= D.lim.totalMs) {
        D.lim.sesAtiva = false; D.lim.fase = 0;
        D.polDireta = D.lim.pol0;
        console.log('[MOCK LIMPEZA] Sessão concluída, polaridade original restaurada.');
        if (D.choque && D.limOrigemRepouso) { D.choque = false; D.target = 0; D.manual = false; D.estado = 'RAMPA_DESCIDA'; }
      }
    }
    D.heap = Math.max(120000, Math.min(230000, D.heap + Math.round(rnd(-300, 450))));
    if (D.wifi.con) D.wifi.rssi = Math.max(-75, Math.min(-40, D.wifi.rssi + Math.round(rnd(-2,2))));
    D.i2c.amostras++; if (Math.random() < 0.015) D.i2c.falhas++;
    D.i2c.idade = Math.round(rnd(30, 150));

    D.tensao = 12.6 - D.corrente * 0.35 + rnd(-0.05, 0.05);
    if (D.sim.tensao != null) D.tensao = D.sim.tensao;
    if (D.sim.corrente != null) D.corrente = D.sim.corrente;
    if (D.sim.temp != null) D.temp = D.sim.temp; else D.temp = 25 + rnd(-0.4, 0.4);

    if (D.corrente >= 0.1 && D.tensao > 3) {
      D.resist = D.tensao / D.corrente;
      D.resistMed = D.resistMed * 0.95 + D.resist * 0.05;
      D.div = Math.abs(D.resist - D.resistMed) / D.resistMed * 100;
      D.alarmeDiv = D.div > 50;
    } else { D.resist = 0; D.div = 0; }

    if (D.estado === 'RUNNING' && D.corrente > 0.1 && !D.deadTime) {
      D.inv.cargaAtual += D.corrente / 3600 * 1000;
      D.inv.tempoIon++;
      if (D.inv.cargaAtual >= D.inv.cargaAlvoMah || D.inv.tempoIon >= D.inv.intervalo) {
        D.deadTime = true;
        setTimeout(function(){ D.polDireta = !D.polDireta; D.inv.cargaAtual = 0; D.inv.tempoIon = 0; D.deadTime = false; }, D.tempos.dead);
      }
    }
  }, 1000);

  window.fetch = function(url, opts){
    opts = opts || {};
    var u = String(url).split('?')[0];
    var fullUrl = String(url);
    var post = (opts.method || 'GET').toUpperCase() === 'POST';
    var body = {};
    try { body = JSON.parse(opts.body || '{}'); } catch(e){}
    console.log('[MOCK]', opts.method || 'GET', u, post ? body : '');

    if (!post) {
      if (u === '/api/estado') return resp(estadoJson());
      if (u === '/api/tempo') return resp(horarioJson());
      if (u === '/api/wifi/ap') return new Promise(function(resolve){ setTimeout(function(){
        resolve(new Response(D.apSenha, { status: 200, headers: { 'Content-Type': 'text/plain; charset=utf-8' } }));
      }, 140); });
      if (u === '/api/eng/diagnostico') return resp(diagJson());
      if (u === '/api/eng/tempos') return resp(temposJson());
      if (u === '/api/eng/inversao') return resp({ intervalo_s: D.inv.intervalo, carga_alvo_mah: D.inv.cargaAlvoMah,
        carga_atual_mah: Math.round(D.inv.cargaAtual), tempo_ion_s: D.inv.tempoIon, polaridade_direta: D.polDireta });
      if (u === '/api/eng/pid') return resp({ ativo: !D.pid.malhaAberta, malha_aberta_teste: D.pid.malhaAberta,
        setpoint_a: r2(D.lim.sesAtiva ? D.lim.inom : (D.target/100*D.pid.inom)), inom_a: D.pid.inom,
        kp: D.pid.kp, ki: D.pid.ki, kd: D.pid.kd, pwm_alvo_pct: D.target, pwm_atual_pct: D.atual,
        corrente_real_a: r3(D.corrente), corrente_estimada_a: r3(D.correnteEst) });
      if (u === '/api/eng/limpeza') return resp(limJson());
      if (u === '/api/eng/cobre') return resp(cobreJson());
      if (u === '/api/eng/eletrodo') return resp({ diam_mm: D.eletrodo.diam, comp_mm: D.eletrodo.comp,
        pares: D.eletrodo.pares, decay_pct: D.cu.dec, decay_auto_medicacoes: 0 });
      if (u === '/api/eng/eletrodo/calc') return resp(eletrodoCalc(fullUrl));
      if (u === '/api/eng/protecoes') return resp({ corrente_max_a: D.prot.imax, tensao_min_v: D.prot.vmin, tensao_max_v: D.prot.vmax,
        temp_max_c: D.prot.tmax, temp_autoreset_c: D.prot.trst, sensor_freeze_s: D.prot.frz, bomba_feedback_s: D.prot.bfb,
        term_rate_c_min: D.prot.trate, term_abs_c: D.prot.tabs, term_margem_c: D.prot.tbase, term_imin_a: D.prot.timin,
        eletrodo_j_alvo: D.prot.jalvo, eletrodo_j_max: D.prot.jmax });
      if (u === '/api/eng/sensores') return resp({ ntc_beta_k: D.ntcBeta, temp_controlador_c: D.temp, temp_terminal_c: D.temp,
        temp_terminal_invalido: false });
      if (u === '/api/eng/resistencia') return resp({ alpha_media: D.alphas.dir, alpha_direta: D.alphas.dir, alpha_reversa: D.alphas.rev,
        limiar_div_pct: 50, limiar_delta_pol_pct: 50, tempo_calib_h: 1 });
      if (u === '/api/eng/cobre/historico') return resp(D.cu.hist.map(function(m, i){ return {
        id: i+1, epoch: m.ep, uptime_s: m.up, ppm_medido: m.pm, ppm_estimado: m.pe, massa_acum_g: m.ma, corrente_a: m.ca }; }));
      if (u === '/api/eng/cobre/exportar.csv') {
        var txt = 'ID;Data_Hora;Uptime_s;PPM_Medido;PPM_Estimado;Massa_Acumulada_g;Corrente_A\r\n';
        D.cu.hist.forEach(function(m, i){
          var dt = m.ep > 0 ? new Date(m.ep*1000).toISOString().replace('T',' ').slice(0,19) : ('boot+' + m.up + 's');
          txt += (i+1) + ';' + dt + ';' + m.up + ';' + m.pm.toFixed(2) + ';' + m.pe.toFixed(2) + ';' + m.ma.toFixed(2) + ';' + m.ca.toFixed(2) + '\r\n';
        });
        return respTxt(txt, 250);
      }
      if (u === '/api/eng/relatorio') return resp(relatorioJson(), 400);
      if (u === '/api/wifi/scan') return resp([
        { ssid: 'MinhaRede_5G', rssi: -52, enc: 3 }, { ssid: 'Vizinho_2G', rssi: -71, enc: 3 },
        { ssid: 'NET_CLARO_8812', rssi: -64, enc: 4 }, { ssid: 'IoT_Lab', rssi: -80, enc: 2 }]);
      if (u === '/api/auditoria/falhas') return resp(D.hist.map(function(f, i){
        return { id: i+1, data: f.t, codigo: f.codigo, motivo: f.msg, v: f.v, a: f.a, t: f.t, r: f.r, modo: f.modo }; }));
      if (u === '/api/semanal') return resp({ agenda: D.agenda });
    if (u === '/api/cobre/status') return resp(cobreJson());
    if (u === '/api/cobre/historico') return resp(D.cu.hist.map(function(m, i){ return {
      id: i+1, epoch: m.ep, uptime_s: m.up, ppm_medido: m.pm, ppm_estimado: m.pe, massa_acum_g: m.ma, corrente_a: m.ca }; }));

    if (u === '/api/cobre/status') return resp(cobreJson());
    if (u === '/api/cobre/historico') return resp(D.cu.hist.map(function(m, i){ return {
      id: i+1, epoch: m.ep, uptime_s: m.up, ppm_medido: m.pm, ppm_estimado: m.pe, massa_acum_g: m.ma, corrente_a: m.ca }; }));

      return resp({ status: 'ok', mock: true });
    }

    if (u === '/api/teste/potencia_hab') {
      D.potencia = !!body.habilitada;
      if (!D.potencia) { D.atual = 0; D.corrente = 0; }
      return resp({ potencia_habilitada: D.potencia });
    }
    if (u === '/api/modo') {
      if (body.modo === 'ACOMPANHA_BOMBA' || body.modo === 'AGENDADO') D.modo = body.modo;
      return resp({ modo: D.modo });
    }
    if (u === '/api/tempo/ajustar') {
      horaMockEpoch = Number(body.epoch);
      horaMockTick = Date.now();
      horaMockUltimaSincronizacao = horaMockEpoch;
      horaMockOrigem = 'dispositivo';
      return resp({ status: 'ok', epoch: horaMockEpoch, persistido: true });
    }
    if (u === '/api/manual/pwm') {
      if (D.estado === 'FAULT') return resp({ status: 'erro', mensagem: 'Falha ativa: use /api/reset' }, 140, 409);
      if (D.choque) return resp({ status: 'erro', mensagem: 'Limpeza de eletrodos em andamento: aguarde o término para usar o manual' }, 140, 409);
      var p = Math.max(0, Math.min(100, parseInt(body.pwm) || 0));
      D.pwmManual = p; D.target = p;
      if (p > 0) {
        D.manual = true;
        if (D.bombaHab && !D.bomba) {
          D.bomba = true;
          D.inicioPreBomba = Date.now();
          D.estado = 'PRE_BOMBA';
        } else if (D.estado === 'OFF' || D.estado === 'PRE_BOMBA') {
          D.estado = 'RAMPA_SUBIDA';
        }
      }
      else { D.manual = false; D.estado = 'RAMPA_DESCIDA'; }
      return resp({ pwm_alvo: D.target, pwm_manual: D.pwmManual, manual_ativo: D.manual });
    }
    if (u === '/api/manual/bomba') {
      D.bomba = !!body.ligar;
      return resp({ status: 'ok', bomba_ligada: D.bomba });
    }
    if (u === '/api/manual/polaridade') {
      setTimeout(function(){ D.polDireta = !D.polDireta; }, D.tempos.dead);
      return resp({ inversao_iniciada: true, polaridade_direta: !D.polDireta });
    }
    if (u === '/api/eng/inversao') {
      if (body.intervalo_s >= 0) D.inv.intervalo = Math.max(60, Math.min(86400, parseInt(body.intervalo_s) || 3600));
      if (body.carga_alvo_mah >= 0) D.inv.cargaAlvoMah = Math.max(10, Math.min(100000, parseInt(body.carga_alvo_mah) || 1000));
      return resp({ status: 'ok', intervalo_s: D.inv.intervalo, carga_alvo_mah: D.inv.cargaAlvoMah });
    }
    if (u === '/api/i2c/reset') {
      D.i2c.consec = 0; D.i2c.falhas = Math.max(0, D.i2c.falhas - 2); D.i2c.valida = true;
      return resp({ status: 'ok', mensagem: 'Barramento I2C reinicializado via firmware com 9 pulsos em SCL' });
    }
    if (u === '/api/teste/cenario') {
      var c = body.cenario;
      if (c === 'normal') { D.sim = { tensao: null, corrente: null, temp: null }; D.resistMed = 24; D.resist = 24; D.div = 0; D.alarmeDiv = false; }
      else if (c === 'subtensao') { D.sim.tensao = 9.2; registrarFalha('E_UNDERVOLTAGE', 'Subtensao de barramento (<10.5V)'); }
      else if (c === 'sobretensao') { D.sim.tensao = 14.5; registrarFalha('E_OVERVOLTAGE', 'Sobretensao de barramento (>13.8V)'); }
      else if (c === 'sobrecorrente') { D.sim.corrente = 2.85; registrarFalha('E_OVERCURRENT', 'Sobrecorrente no circuito (>1.5A)'); }
      else if (c === 'sobretemperatura') { D.sim.temp = 68; if (D.tempHab) registrarFalha('E_OVERTEMP', 'Sobretemperatura no controlador (>60C)'); }
      else if (c === 'calcificacao') { D.resist = 42; D.div = 75; D.alarmeDiv = true; }
      return resp({ status: 'ok', cenario: c });
    }
    if (u === '/api/eng/bomba') {
      if (D.estado !== 'OFF') return resp({ status: 'erro', mensagem: 'Sequencia automatica em curso' }, 140, 409);
      D.bomba = !!body.ligar;
      return resp({ status: 'ok', bomba_ligada: D.bomba });
    }
    if (u === '/api/eng/leds') { D.strobe = (body.ativo !== false); return resp({ status: 'ok', strobe_ativo: D.strobe }); }
    if (u === '/api/eng/tempos') {
      if (body.padrao_fabrica === true) { D.tempos = { pre:30, pos:30, probe:3000, estab:2000, dead:500, rup:1, rdn:1, rms:50 }; }
      else {
        if (body.pre_fluxo_s >= 0) D.tempos.pre = Math.max(0, Math.min(600, parseInt(body.pre_fluxo_s)||0));
        if (body.pos_purga_s >= 0) D.tempos.pos = Math.max(0, Math.min(600, parseInt(body.pos_purga_s)||0));
        if (body.sondagem_ms >= 0) D.tempos.probe = Math.max(200, Math.min(30000, parseInt(body.sondagem_ms)||3000));
        if (body.estabilizacao_ms >= 0) D.tempos.estab = Math.max(200, Math.min(30000, parseInt(body.estabilizacao_ms)||2000));
        if (body.dead_time_ms >= 0) D.tempos.dead = Math.max(50, Math.min(5000, parseInt(body.dead_time_ms)||500));
        if (body.rampa_subida_pct >= 1) D.tempos.rup = Math.max(1, Math.min(25, parseInt(body.rampa_subida_pct)||1));
        if (body.rampa_descida_pct >= 1) D.tempos.rdn = Math.max(1, Math.min(25, parseInt(body.rampa_descida_pct)||1));
        if (body.rampa_passo_ms >= 0) D.tempos.rms = Math.max(10, Math.min(1000, parseInt(body.rampa_passo_ms)||50));
      }
      return resp({ status: 'ok', pre_fluxo_s: D.tempos.pre, pos_purga_s: D.tempos.pos, sondagem_ms: D.tempos.probe,
        estabilizacao_ms: D.tempos.estab, dead_time_ms: D.tempos.dead,
        rampa_subida_pct: D.tempos.rup, rampa_descida_pct: D.tempos.rdn, rampa_passo_ms: D.tempos.rms });
    }
    if (u === '/api/eng/pid') {
      if (body.padrao_fabrica === true) { D.pid = { kp:40, ki:10, kd:0, inom:1.2, integ:0, malhaAberta:false }; }
      else {
        if (body.kp >= 0) D.pid.kp = Math.max(0, Math.min(200, parseFloat(body.kp)||0));
        if (body.ki >= 0) D.pid.ki = Math.max(0, Math.min(100, parseFloat(body.ki)||0));
        if (body.kd >= 0) D.pid.kd = Math.max(0, Math.min(100, parseFloat(body.kd)||0));
        if (body.inom_a >= 0) D.pid.inom = Math.max(0.1, Math.min(1.5, parseFloat(body.inom_a)||1.2));
        if (body.setpoint_a >= 0) D.target = Math.max(0, Math.min(100, Math.round((parseFloat(body.setpoint_a)||0)/D.pid.inom*100)));
      }
      var aberta = body.malha_aberta_teste;
      if (aberta == null) aberta = (body.ativo === false) ? true : (body.ativo === true ? false : null);
      if (aberta === true) { D.pid.malhaAberta = true; D.pid.integ = 0; }
      else if (aberta === false) { D.pid.malhaAberta = false; D.pid.integ = 0; }
      return resp({ status: 'ok', ativo: !D.pid.malhaAberta, malha_aberta_teste: D.pid.malhaAberta,
        setpoint_a: r2(D.target/100*D.pid.inom), inom_a: D.pid.inom, kp: D.pid.kp, ki: D.pid.ki, kd: D.pid.kd });
    }
    if (u === '/api/eng/limpeza') {
      if (body.padrao_fabrica === true) { D.lim = { inom:1.5, durMin:10, purgaMin:5, purgaModo:1, sesAtiva:false, fase:0, t0:0, totalMs:0 }; }
      else {
        if (body.inom_a >= 0) D.lim.inom = Math.max(0.8, Math.min(1.5, parseFloat(body.inom_a)||1.5));
        if (body.duracao_min >= 1) D.lim.durMin = Math.max(1, Math.min(30, parseInt(body.duracao_min)||10));
        if (body.purga_janela_min >= 0) D.lim.purgaMin = Math.max(0, Math.min(15, parseInt(body.purga_janela_min)||5));
        if (body.purga_modo >= 0) D.lim.purgaModo = Math.max(0, Math.min(2, parseInt(body.purga_modo)||1));
      }
      if (body.iniciar === true && !D.lim.sesAtiva && !D.choque && D.estado !== 'FAULT') {
        D.choque = true; D.choqueDurMin = D.lim.durMin; D.choqueInicio = Date.now();
        D.limOrigemRepouso = (D.estado === 'OFF' || D.estado === 'BOOT');
        if (D.limOrigemRepouso) { D.target = 100; D.estado = 'RAMPA_SUBIDA'; }
        D.lim.sesAtiva = true; D.lim.fase = 1; D.lim.t0 = Date.now(); D.lim.pol0 = D.polDireta;
        D.lim.totalMs = D.lim.durMin * 60000;
        console.log('[MOCK LIMPEZA] Sessão 1:2:1 iniciada (' + D.lim.durMin + ' min a ' + D.lim.inom + ' A)');
      }
      if (body.cancelar === true) {
        D.choque = false; D.lim.sesAtiva = false; D.lim.fase = 0;
        D.target = 0; if (D.estado !== 'FAULT') D.estado = 'RAMPA_DESCIDA';
      }
      return resp({ status: 'ok', inom_a: D.lim.inom, duracao_min: D.lim.durMin,
        purga_janela_min: D.lim.purgaMin, purga_modo: D.lim.purgaModo });
    }
    if (u === '/api/eng/cobre') {
      if (body.padrao_fabrica === true) { D.cu.ef = 0.9; D.cu.dec = 10; }
      else {
        if (body.eficiencia >= 0) D.cu.ef = Math.max(0.8, Math.min(1, parseFloat(body.eficiencia)||0.9));
        if (body.decaimento_pct >= 0) D.cu.dec = Math.max(0, Math.min(50, parseFloat(body.decaimento_pct)||10));
      }
      if (body.ppm_medido >= 0) {
        var ppm = Math.min(5, parseFloat(body.ppm_medido)||0);
        D.cu.hist.push({ ep: Math.floor(Date.now()/1000), up: D.uptime, pm: ppm, pe: r2(D.cu.medPpm >= 0 ? D.cu.medPpm : 0), ma: r2(D.cu.massa), ca: r2(D.corrente) });
        D.cu.medPpm = ppm; D.cu.carga = 0;
      }
      return resp({ status: 'ok', eficiencia: D.cu.ef, decaimento_pct: D.cu.dec, ppm_estimado: D.cu.medPpm >= 0 ? D.cu.medPpm : 0 });
    }
    if (u === '/api/eng/eletrodo') {
      if (body.diam_mm > 2 && body.diam_mm <= 60) D.eletrodo.diam = body.diam_mm;
      if (body.comp_mm >= 50 && body.comp_mm <= 600) D.eletrodo.comp = body.comp_mm;
      if (body.pares >= 1 && body.pares <= 8) D.eletrodo.pares = body.pares;
      return resp({ status: 'ok', diam_mm: D.eletrodo.diam, comp_mm: D.eletrodo.comp, pares: D.eletrodo.pares });
    }
    if (u === '/api/eng/protecoes') {
      if (body.padrao_fabrica === true) {
        D.prot = { imax: 1.5, vmin: 10.5, vmax: 13.8, tmax: 60, trst: 50, frz: 30, bfb: 10, trate: 0.8, tabs: 50, tbase: 3, timin: 0.3, jalvo: 8, jmax: 10 };
      } else {
        ['imax','vmin','vmax','tmax','trst','trate','tabs','tbase','timin','jalvo','jmax'].forEach(function(k){
          var v = parseFloat(body[k == 'imax' ? 'corrente_max_a' : k == 'vmin' ? 'tensao_min_v' : k == 'vmax' ? 'tensao_max_v' :
            k == 'tmax' ? 'temp_max_c' : k == 'trst' ? 'temp_autoreset_c' : k == 'trate' ? 'term_rate_c_min' :
            k == 'tabs' ? 'term_abs_c' : k == 'tbase' ? 'term_margem_c' : k == 'timin' ? 'term_imin_a' :
            k == 'jalvo' ? 'eletrodo_j_alvo' : 'eletrodo_j_max']);
          if (!isNaN(v)) D.prot[k] = v;
        });
        ['frz','bfb'].forEach(function(k){
          var v = parseInt(body[k === 'frz' ? 'sensor_freeze_s' : 'bomba_feedback_s']);
          if (!isNaN(v)) D.prot[k] = v;
        });
      }
      return resp({ status: 'ok' });
    }
    if (u === '/api/eng/sensores') {
      if (body.padrao_fabrica === true) D.ntcBeta = 3950;
      else { var b = parseFloat(body.ntc_beta_k); if (!isNaN(b)) D.ntcBeta = Math.max(2000, Math.min(6000, b)); }
      return resp({ status: 'ok' });
    }
    if (u === '/api/eng/resistencia') {
      if (body.padrao_fabrica === true) { D.alphas = { dir: 0.05, rev: 0.05 }; }
      else {
        var ad = parseFloat(body.alpha_direta); if (!isNaN(ad)) D.alphas.dir = Math.max(0.001, Math.min(1, ad));
        var ar = parseFloat(body.alpha_reversa); if (!isNaN(ar)) D.alphas.rev = Math.max(0.001, Math.min(1, ar));
        if (!isNaN(parseFloat(body.alpha_media))) { D.alphas.dir = D.alphas.rev = parseFloat(body.alpha_media); }
      }
      return resp({ status: 'ok', alpha_direta: D.alphas.dir, alpha_reversa: D.alphas.rev });
    }
    if (u === '/api/reset') {
      var eletricoOk = (D.sim.tensao == null) && (D.corrente <= 1.5) && (D.tensao >= 10.5) && (D.tensao <= 13.8);
      var termicoOk = !D.tempHab || ((D.sim.temp == null) && D.temp < 50);
      if (D.estado === 'FAULT' && eletricoOk && termicoOk) {
        D.estado = 'OFF'; D.falha = null; console.log('[MOCK] Falha limpa.');
        return resp({ status: 'ok', mensagem: 'Falha resetada' });
      }
      if (D.estado === 'FAULT') {
        console.log('[MOCK] Reset recusado (condições inseguras).');
        return resp({ status: 'erro', mensagem: 'Falha mantida: verifique as condições elétricas e de temperatura, ou desative o monitoramento de temperatura antes de tentar novamente.' }, 140, 409);
      }
      return resp({ status: 'ok', mensagem: 'Nenhuma falha ativa' });
    }
    if (u === '/api/choque') {
      var ativar = (body.ativo === true);
      if (ativar && !D.choque && !D.falha && !D.manual) {
        var dm = body.duracao_min != null ? Math.max(1, Math.min(30, parseInt(body.duracao_min)||10)) : D.lim.durMin;
        D.lim.durMin = dm; D.choqueDurMin = dm;
        D.choque = true; D.choqueInicio = Date.now();
        D.limOrigemRepouso = (D.estado === 'OFF' || D.estado === 'BOOT');
        if (D.limOrigemRepouso) { D.target = 100; D.estado = 'RAMPA_SUBIDA'; }
        D.lim.sesAtiva = true; D.lim.fase = 1; D.lim.t0 = Date.now(); D.lim.pol0 = D.polDireta;
        D.lim.totalMs = dm * 60000;
      } else if (!ativar && D.choque) {
        D.choque = false; D.lim.sesAtiva = false; D.lim.fase = 0;
        D.target = 0; if (D.estado !== 'FAULT') D.estado = 'RAMPA_DESCIDA';
      }
      var rest = 0;
      if (D.choque) { var el2 = (Date.now() - D.choqueInicio)/1000; var tot2 = D.choqueDurMin*60; rest = Math.max(0, Math.round(tot2-el2)); }
      return resp({ status: 'ok', choque_ativo: D.choque, limpeza_ativa: D.choque, duracao_min: D.choqueDurMin, tempo_restante_s: rest });
    }
    if (u === '/api/eng/reset_fabrica') {
      if (body.confirmar !== 'SIM') return resp({ status: 'erro', mensagem: 'Confirmacao obrigatoria' }, 140, 400);
      D = JSON.parse(JSON.stringify(DEF)); D.uptime = 0;
      console.log('[MOCK] RESET DE FÁBRICA executado (NVS apagada).');
      return resp({ status: 'ok' });
    }
    if (u === '/api/perifericos') {
      if (body.temp != null) D.tempHab = !!body.temp;
      if (body.bomba != null) D.bombaHab = !!body.bomba;
      return resp({ status: 'ok', temp: D.tempHab, bomba: D.bombaHab });
    }
    if (u === '/api/diagnostico/config') {
      if (body.temp_ativa != null) D.tempHab = !!body.temp_ativa;
      if (body.volume_litros > 0) D.volume = body.volume_litros;
      return resp({ status: 'ok' });
    }
    if (u === '/api/volume') {
      if (body.volume_litros >= 5000 && body.volume_litros <= 400000) D.volume = body.volume_litros;
      return resp({ status: 'ok', volume_litros: D.volume });
    }
    if (u === '/api/ppm/calcular') {
      var alvo = Math.max(0.2, Math.min(0.4, parseFloat(body.ppm_alvo) || 0.3));
      var atual = parseFloat(body.ppm_atual) || 0;
      var delta = (alvo > atual) ? (alvo - atual) : 0;
      var massa = delta * D.volume / 1000;
      return resp({ status: 'ok', ppm_atual: atual, ppm_alvo: alvo, massa_cu_g: r2(massa), horas_recomendadas: r1(massa / 1.185), fase_inicial: body.fase !== 'manutencao' });
    }
    if (u === '/api/wifi/config') {
      if (body.esquecer) { D.wifi = { con: false, ssid: '', ip: '192.168.4.1', rssi: 0, ap: true }; return resp({ status: 'ok', mensagem: 'Rede esquecida' }); }
      if (body.ssid) { D.wifi.ssid = body.ssid; setTimeout(function(){ D.wifi.con = true; D.wifi.ip = '192.168.0.42'; }, 2500); }
      return resp({ status: 'ok', mensagem: 'Conectando ao Wi-Fi...' });
    }
    if (u === '/api/wifi/ap') {
      D.apSenha = String(body.senha == null ? '' : body.senha);
      return resp({ status: 'ok', mensagem: 'Senha do AP atualizada' });
    }
    if (u === '/api/semanal') {
      if (body.agenda && body.agenda.length === 7) { D.agenda = body.agenda; return resp({ status: 'ok', mensagem: 'Programacao salva na NVS' }); }
      return resp({ status: 'erro', mensagem: 'JSON da agenda invalido' }, 140, 400);
    }
        if (u === '/api/cobre/registrar') {
      var ppmN = Math.min(5, Math.max(0, parseFloat(body.ppm_medido) || 0));
      D.cu.hist.push({ ep: Math.floor(Date.now()/1000), up: D.uptime, pm: ppmN, pe: r2(D.cu.medPpm >= 0 ? D.cu.medPpm : 0), ma: r2(D.cu.massa), ca: r2(D.corrente) });
      D.cu.medPpm = ppmN; D.cu.carga = 0; D.cu.medEp = Math.floor(Date.now()/1000); D.cu.medUp = D.uptime;
      return resp({ status: 'ok', mensagem: 'Medição registrada', ppm_medido: ppmN, ppm_estimado: r2(ppmN) });
    }
    if (u === '/api/cobre/registrar') {
      var ppmN = Math.min(5, Math.max(0, parseFloat(body.ppm_medido) || 0));
      D.cu.hist.push({ ep: Math.floor(Date.now()/1000), up: D.uptime, pm: ppmN, pe: r2(D.cu.medPpm >= 0 ? D.cu.medPpm : 0), ma: r2(D.cu.massa), ca: r2(D.corrente) });
      D.cu.medPpm = ppmN; D.cu.carga = 0; D.cu.medEp = Math.floor(Date.now()/1000); D.cu.medUp = D.uptime;
      return resp({ status: 'ok', mensagem: 'Medição registrada', ppm_medido: ppmN, ppm_estimado: r2(ppmN) });
    }
return resp({ status: 'ok', mock: true });
  };

  function banner(){
    var b = document.createElement('div');
    b.textContent = '🔍 PRÉ-VISUALIZAÇÃO — dados SIMULADOS (mock). Nenhum hardware é acessado. Log das chamadas no console (F12).';
    b.style.cssText = 'position:fixed;bottom:8px;left:8px;right:8px;z-index:9999;background:#172554;border:1px solid #1e40af;color:#bfdbfe;font:700 0.68rem sans-serif;padding:8px 10px;border-radius:10px;text-align:center;opacity:0.96;box-shadow:0 4px 14px rgba(0,0,0,0.5);';
    (document.body || document.documentElement).appendChild(b);
  }
  if (document.body) banner(); else document.addEventListener('DOMContentLoaded', banner);
})();
