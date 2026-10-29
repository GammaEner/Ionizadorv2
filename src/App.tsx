import React, { useState, useEffect } from 'react';
import { 
  Cpu, 
  Wifi, 
  ShieldAlert, 
  Zap, 
  CheckCircle2, 
  AlertTriangle, 
  Copy, 
  Check, 
  FileCode, 
  Play, 
  Square, 
  RotateCcw, 
  Activity, 
  Calendar, 
  Clock, 
  Sliders, 
  Wrench, 
  Download,
  Waves,
  Gauge,
  Thermometer,
  Lock,
  Unlock,
  CheckSquare,
  Square as SquareIcon
} from 'lucide-react';
import { 
  CONFIG_H_CODE, 
  WEB_PAGES_H_CODE, 
  MAIN_CPP_CODE, 
  PLATFORMIO_INI_CODE 
} from './firmwareCode';

type Tab = 'auditoria' | 'firmware' | 'simulador' | 'preview_web';
type FileKey = 'main.cpp' | 'config.h' | 'web_pages.h' | 'platformio.ini';
type PreviewTab = 'manual' | 'semanal' | 'diagnostico' | 'auditoria' | 'testes';

interface RegistroFalhaUI {
  id: number;
  hora: string;
  codigo: string;
  motivo: string;
  tensao: number;
  corrente: number;
  temp: number;
  resistividade: number;
}

interface JanelaSemanal {
  hab: boolean;
  ini: string;
  fim: string;
  pwm: number;
}

const NOMES_DIAS = ['DOMINGO', 'SEGUNDA', 'TERÇA', 'QUARTA', 'QUINTA', 'SEXTA', 'SÁBADO'];
const SIGLAS_DIAS = ['DOM', 'SEG', 'TER', 'QUA', 'QUI', 'SEX', 'SAB'];

export default function App() {
  const [activeTab, setActiveTab] = useState<Tab>('simulador');
  const [selectedFile, setSelectedFile] = useState<FileKey>('main.cpp');
  const [copied, setCopied] = useState(false);
  const [previewTab, setPreviewTab] = useState<PreviewTab>('manual');

  // Estados do Sistema e Hardware ESP32
  const [simEstado, setSimEstado] = useState<'BOOT_WAIT' | 'OFF' | 'RUNNING' | 'RAMP_UP' | 'RAMP_DOWN' | 'FAULT'>('OFF');
  const [simTensao, setSimTensao] = useState(12.0);
  const [simCorrente, setSimCorrente] = useState(0.0);
  const [simTemp, setSimTemp] = useState(25.0);
  const [simPwmTarget, setSimPwmTarget] = useState(100);
  const [simPwmAtual, setSimPwmAtual] = useState(0);

  // DRV8871 Ponte H
  const [polaridadeDireta, setPolaridadeDireta] = useState(true); // true = IN1, false = IN2
  const [emDeadTime, setEmDeadTime] = useState(false);

  // Monitor de Resistividade (R = V / I) & Divergência
  const [resistividadeInst, setResistividadeInst] = useState(24.0);
  const [resistividadeMedia, setResistividadeMedia] = useState(24.0);
  const [divergenciaPct, setDivergenciaPct] = useState(0.0);
  const [alarmeDivergencia, setAlarmeDivergencia] = useState(false);
  const [horasAtivas, setHorasAtivas] = useState(12.5);
  const [piscinaVolumeLitros, setPiscinaVolumeLitros] = useState(40000);

  // Sensores Opcionais Configuráveis
  const [fluxostatoHab, setFluxostatoHab] = useState(true);
  const [fluxoAguaDetectado, setFluxoAguaDetectado] = useState(true);
  const [sensorTempHab, setSensorTempHab] = useState(true);

  // Bomba Auxiliar (GPIO 26)
  const [bombaHab, setBombaHab] = useState(true);
  const [bombaLigada, setBombaLigada] = useState(false);

  // Trava de Segurança da Potência Física (Dry-Run permanente)
  const [saidaPotenciaHabilitada, setSaidaPotenciaHabilitada] = useState(false);

  // Falha Ativa
  const [falhaCodigo, setFalhaCodigo] = useState<string | null>(null);
  const [falhaMsg, setFalhaMsg] = useState<string | null>(null);

  // Histórico de 20 Falhas com Snapshot
  const [historicoFalhas, setHistoricoFalhas] = useState<RegistroFalhaUI[]>([
    { id: 1, hora: '10:14:02', codigo: 'E_OVERCURRENT', motivo: 'Sobrecorrente DRV8871 (>2.5A)', tensao: 12.1, corrente: 2.75, temp: 28.4, resistividade: 4.4 },
    { id: 2, hora: '09:42:15', codigo: 'E_UNDERVOLTAGE', motivo: 'Subtensão de barramento (<10.5V)', tensao: 9.8, corrente: 0.40, temp: 26.1, resistividade: 24.5 },
    { id: 3, hora: '08:11:50', codigo: 'E_OVERTEMP', motivo: 'Sobretemperatura controlador (>60°C)', tensao: 12.0, corrente: 1.10, temp: 64.2, resistividade: 10.9 }
  ]);

  // Programação Semanal: 7 Dias x 6 Janelas
  const [diaSemanalAtivo, setDiaSemanalAtivo] = useState(1); // 1 = Segunda
  const [agendaSemanal, setAgendaSemanal] = useState<JanelaSemanal[][]>(() => {
    return Array.from({ length: 7 }, () => 
      Array.from({ length: 6 }, (_, idx) => ({
        hab: idx === 0,
        ini: '08:00',
        fim: '12:00',
        pwm: 100
      }))
    );
  });

  const [logTerminal, setLogTerminal] = useState<string[]>([
    '[BOOT] ESP32 Inicializado com sucesso.',
    '[DRV8871] Ponte H nos pinos IN1=GPIO 18 e IN2=GPIO 19 (LEDC 5 kHz).',
    '[INA226] Sensor I2C em SDA=GPIO 21 e SCL=GPIO 22 pronto.',
    '[FLUXOSTATO] Entrada no GPIO 33 com debounce 500ms ativa.',
    '[RESISTIVIDADE] Monitor R = V / I ativo com alarme de divergência > 50%.',
    '[RAMPA] Rampa suave de PWM ajustada para ~8.0 segundos.',
    '[WATCHDOG] Watchdog de conectividade de 15 minutos e zero delay() habilitados.',
    '[RAM] Zero fragmentação de Heap: buffers estáticos char[] e snprintf().'
  ]);

  const adicionarLog = (msg: string) => {
    setLogTerminal(prev => [msg, ...prev.slice(0, 18)]);
  };

  // Rampa Suave de PWM (~8s de 0 a 100%, 160 passos de 50ms)
  useEffect(() => {
    const t = setInterval(() => {
      // Intertravamento com fluxostato: se ativado e sem fluxo, alvo vira 0
      const alvoEfetivo = (fluxostatoHab && !fluxoAguaDetectado) ? 0 : simPwmTarget;

      setSimPwmAtual(prev => {
        if (prev < alvoEfetivo) {
          const prox = Math.min(alvoEfetivo, prev + 1);
          if (prox === alvoEfetivo && simEstado === 'RAMP_UP') {
            setSimEstado('RUNNING');
            adicionarLog(`[RAMPA DRV8871] Alvo de ${alvoEfetivo}% PWM alcançado suavemente.`);
          }
          return prox;
        } else if (prev > alvoEfetivo) {
          const prox = Math.max(alvoEfetivo, prev - 1);
          if (prox === 0 && simEstado === 'RAMP_DOWN') {
            setSimEstado('OFF');
            adicionarLog('[RAMPA DRV8871] Potência zerada com desaceleração suave.');
          }
          return prox;
        }
        return prev;
      });
    }, 50);
    return () => clearInterval(t);
  }, [simPwmTarget, simEstado, fluxostatoHab, fluxoAguaDetectado]);

  // Simulação de Corrente e Cálculo de Resistividade R = V / I
  useEffect(() => {
    if (!saidaPotenciaHabilitada || emDeadTime || simPwmAtual === 0) {
      setSimCorrente(0.0);
      setResistividadeInst(0.0);
      setDivergenciaPct(0.0);
      setAlarmeDivergencia(false);
      return;
    }

    // Corrente base proporcional ao PWM e resistividade da água
    const iCalc = (simPwmAtual / 100) * (simTensao / resistividadeMedia);
    const iFinal = Number(iCalc.toFixed(2));
    setSimCorrente(iFinal);

    if (iFinal >= 0.10 && simTensao > 5.0) {
      const rCalc = Number((simTensao / iFinal).toFixed(1));
      setResistividadeInst(rCalc);

      const dev = Math.abs(rCalc - resistividadeMedia) / resistividadeMedia * 100;
      setDivergenciaPct(Number(dev.toFixed(1)));
      setAlarmeDivergencia(dev > 50.0);
    }
  }, [simPwmAtual, simTensao, saidaPotenciaHabilitada, emDeadTime, resistividadeMedia]);

  // Horímetro
  useEffect(() => {
    const t = setInterval(() => {
      if (simEstado === 'RUNNING' && simCorrente >= 0.10) {
        setHorasAtivas(prev => Number((prev + 1 / 3600).toFixed(4)));
      }
    }, 1000);
    return () => clearInterval(t);
  }, [simEstado, simCorrente]);

  // Ações de Controle
  const handleStart = () => {
    if (simEstado === 'FAULT') {
      adicionarLog('[ERRO] Falha ativa! Execute o Reset de Proteção antes de iniciar.');
      return;
    }
    if (fluxostatoHab && !fluxoAguaDetectado) {
      adicionarLog('[INTERTRAVAMENTO] Não é possível iniciar: Ausência de fluxo de água no fluxostato (GPIO 33).');
      return;
    }
    setSimEstado('RAMP_UP');
    setSimPwmTarget(simPwmTarget === 0 ? 100 : simPwmTarget);
    if (bombaHab) setBombaLigada(true);
    adicionarLog(`[START] Rampa suave iniciada em direção a ${simPwmTarget}%.`);
  };

  const handleStop = () => {
    setSimEstado('RAMP_DOWN');
    setSimPwmTarget(0);
    adicionarLog('[STOP] Descendo rampa suave até 0% no DRV8871.');
  };

  const handleReset = () => {
    if (simTensao < 10.5 || simTensao > 13.8 || simTemp > 60.0 || simCorrente > 2.5) {
      adicionarLog('[RESET NEGADO] Parâmetros elétricos ou térmicos anormais.');
      return;
    }
    setSimEstado('OFF');
    setFalhaCodigo(null);
    setFalhaMsg(null);
    adicionarLog('[RESET] Falha limpa com sucesso. Sistema em Standby.');
  };

  const inverterPolaridadeComDeadTime = () => {
    adicionarLog('[DRV8871] Iniciando inversão de polaridade. Corte imediato e dead-time de 500ms...');
    setEmDeadTime(true);
    const alvoAnterior = simPwmTarget;
    setSimPwmTarget(0);

    setTimeout(() => {
      setPolaridadeDireta(prev => {
        const nova = !prev;
        adicionarLog(`[DRV8871] Polaridade comutada para: ${nova ? 'DIRETA (IN1=GPIO 18)' : 'REVERSA (IN2=GPIO 19)'}. Zero arco.`);
        return nova;
      });
      setEmDeadTime(false);
      setSimPwmTarget(alvoAnterior);
    }, 500);
  };

  const aplicarCenario = (cenario: string) => {
    if (cenario === 'normal') {
      setSimTensao(12.0);
      setSimTemp(25.0);
      setFluxoAguaDetectado(true);
      setResistividadeMedia(24.0);
      adicionarLog('[SIM] Sensores normalizados: 12.0V, 25°C, Fluxo OK.');
    } else if (cenario === 'subtensao') {
      setSimTensao(9.2);
      dispararFalha('E_UNDERVOLTAGE', 'Subtensão de barramento (<10.5V)');
    } else if (cenario === 'sobretensao') {
      setSimTensao(14.5);
      dispararFalha('E_OVERVOLTAGE', 'Sobretensão de barramento (>13.8V)');
    } else if (cenario === 'sobrecorrente') {
      setSimCorrente(2.85);
      dispararFalha('E_OVERCURRENT', 'Sobrecorrente DRV8871 (>2.5A)');
    } else if (cenario === 'sobretemperatura') {
      setSimTemp(68.0);
      if (sensorTempHab) {
        dispararFalha('E_OVERTEMP', 'Sobretemperatura controlador (>60°C)');
      } else {
        adicionarLog('[SIM] Sobretemperatura ignorada pois o Sensor de Temperatura está desativado (fallback 25°C ativo).');
      }
    } else if (cenario === 'sem_fluxo') {
      setFluxoAguaDetectado(false);
      adicionarLog('[FLUXOSTATO] Simulação: Fluxo de água interrompido! Intertravamento disparado.');
    } else if (cenario === 'calcificacao') {
      // Simula aumento brusco de resistividade por incrustação
      setResistividadeMedia(24.0);
      setResistividadeInst(42.0);
      setDivergenciaPct(75.0);
      setAlarmeDivergencia(true);
      adicionarLog('[RESISTIVIDADE] Incrustação injetada: Resistência saltou para 42 Ω (+75% divergência). Alarme ativo!');
    }
  };

  const dispararFalha = (cod: string, msg: string) => {
    setSimEstado('FAULT');
    setFalhaCodigo(cod);
    setFalhaMsg(msg);
    setSimPwmTarget(0);
    setSimPwmAtual(0);

    const novoReg: RegistroFalhaUI = {
      id: historicoFalhas.length + 1,
      hora: new Date().toLocaleTimeString(),
      codigo: cod,
      motivo: msg,
      tensao: simTensao,
      corrente: simCorrente,
      temp: sensorTempHab ? simTemp : 25.0,
      resistividade: resistividadeInst
    };
    setHistoricoFalhas(prev => [novoReg, ...prev.slice(0, 19)]);
    adicionarLog(`[FALHA] ${cod}: ${msg}`);
  };

  const exportarCSV = () => {
    let csv = 'ID;Hora;Codigo;Motivo;Tensao_V;Corrente_A;Temp_C;Resistividade_Ohm\r\n';
    historicoFalhas.forEach(f => {
      csv += `${f.id};${f.hora};${f.codigo};${f.motivo};${f.tensao.toFixed(2)};${f.corrente.toFixed(2)};${f.temp.toFixed(1)};${f.resistividade.toFixed(1)}\r\n`;
    });
    const blob = new Blob([csv], { type: 'text/csv;charset=utf-8;' });
    const link = document.createElement('a');
    link.href = URL.createObjectURL(blob);
    link.setAttribute('download', 'historico_falhas_ionizador.csv');
    document.body.appendChild(link);
    link.click();
    document.body.removeChild(link);
    adicionarLog('[AUDITORIA] Arquivo CSV gerado e baixado com sucesso!');
  };

  const copiarCodigo = (cod: string) => {
    navigator.clipboard.writeText(cod);
    setCopied(true);
    setTimeout(() => setCopied(false), 2000);
  };

  const getActiveCode = () => {
    switch (selectedFile) {
      case 'main.cpp': return MAIN_CPP_CODE;
      case 'config.h': return CONFIG_H_CODE;
      case 'web_pages.h': return WEB_PAGES_H_CODE;
      case 'platformio.ini': return PLATFORMIO_INI_CODE;
      default: return '';
    }
  };

  return (
    <div className="min-h-screen bg-slate-950 text-slate-100 flex flex-col font-sans">
      {/* HEADER SUPERIOR */}
      <header className="border-b border-slate-800 bg-slate-900/90 backdrop-blur sticky top-0 z-30 px-4 py-3">
        <div className="max-w-6xl mx-auto flex items-center justify-between">
          <div className="flex items-center gap-3">
            <div className="w-10 h-10 rounded-xl bg-cyan-500/10 border border-cyan-500/30 flex items-center justify-center text-cyan-400 font-black text-xl shadow-inner">
              ⚡
            </div>
            <div>
              <div className="flex items-center gap-2">
                <h1 className="font-bold text-base sm:text-lg tracking-tight">Ionizador Smart <span className="text-cyan-400">V1</span></h1>
                <span className="text-[10px] bg-cyan-950 text-cyan-300 font-mono px-2 py-0.5 rounded border border-cyan-800">ESP32 &bull; DRV8871</span>
              </div>
              <p className="text-xs text-slate-400">INA226 &bull; Fluxostato &bull; R = V/I (&gt;50% Divergência) &bull; Zero Delay</p>
            </div>
          </div>

          <div className="flex items-center gap-2">
            <div className={`hidden sm:flex items-center gap-2 px-3 py-1 rounded-lg border text-xs ${
              saidaPotenciaHabilitada ? 'bg-emerald-950 border-emerald-800 text-emerald-300' : 'bg-amber-950 border-amber-800 text-amber-300'
            }`}>
              {saidaPotenciaHabilitada ? <Unlock className="w-3.5 h-3.5" /> : <Lock className="w-3.5 h-3.5" />}
              <span className="font-mono text-[11px] font-bold">
                {saidaPotenciaHabilitada ? 'POTÊNCIA: LIBERADA' : 'POTÊNCIA: BLOQUEADA (DRY-RUN)'}
              </span>
            </div>

            <div className="flex items-center gap-2 px-3 py-1.5 rounded-lg bg-slate-800/80 border border-slate-700 text-xs">
              <span className={`w-2 h-2 rounded-full ${
                simEstado === 'RUNNING' ? 'bg-emerald-400 animate-pulse' : 
                simEstado === 'FAULT' ? 'bg-red-400 animate-ping' : 
                simEstado === 'RAMP_UP' ? 'bg-cyan-400' : 'bg-slate-400'
              }`} />
              <span className="font-mono text-slate-300">{simEstado}</span>
            </div>
          </div>
        </div>
      </header>

      {/* NAVEGAÇÃO ENTRE AS ABAS PRINCIPAIS */}
      <div className="border-b border-slate-800 bg-slate-900/50 px-4">
        <div className="max-w-6xl mx-auto flex gap-1 sm:gap-2 overflow-x-auto py-2">
          <button
            onClick={() => setActiveTab('simulador')}
            className={`px-3 py-2 rounded-lg text-xs font-semibold flex items-center gap-2 transition ${
              activeTab === 'simulador' ? 'bg-cyan-500 text-slate-950 shadow-md font-bold' : 'text-slate-400 hover:text-slate-200 hover:bg-slate-800'
            }`}
          >
            <Zap className="w-4 h-4" /> Bancada de Testes &amp; Simulador
          </button>

          <button
            onClick={() => setActiveTab('preview_web')}
            className={`px-3 py-2 rounded-lg text-xs font-semibold flex items-center gap-2 transition ${
              activeTab === 'preview_web' ? 'bg-cyan-500 text-slate-950 shadow-md font-bold' : 'text-slate-400 hover:text-slate-200 hover:bg-slate-800'
            }`}
          >
            <Wifi className="w-4 h-4" /> Prévia da Web Embarcada (PROGMEM)
          </button>

          <button
            onClick={() => setActiveTab('auditoria')}
            className={`px-3 py-2 rounded-lg text-xs font-semibold flex items-center gap-2 transition ${
              activeTab === 'auditoria' ? 'bg-cyan-500 text-slate-950 shadow-md font-bold' : 'text-slate-400 hover:text-slate-200 hover:bg-slate-800'
            }`}
          >
            <Activity className="w-4 h-4" /> Resumo de Hardware &amp; Auditoria
          </button>

          <button
            onClick={() => setActiveTab('firmware')}
            className={`px-3 py-2 rounded-lg text-xs font-semibold flex items-center gap-2 transition ${
              activeTab === 'firmware' ? 'bg-cyan-500 text-slate-950 shadow-md font-bold' : 'text-slate-400 hover:text-slate-200 hover:bg-slate-800'
            }`}
          >
            <FileCode className="w-4 h-4" /> Copiar Código ESP32 (.cpp / .h)
          </button>
        </div>
      </div>

      {/* CONTEÚDO PRINCIPAL */}
      <main className="flex-1 max-w-6xl w-full mx-auto p-4 sm:p-6 space-y-6">

        {/* 1. ABA SIMULADOR INTERATIVO */}
        {activeTab === 'simulador' && (
          <div className="space-y-6">
            {/* Banner de Alerta de Resistividade Divergente */}
            {alarmeDivergencia && (
              <div className="p-4 bg-red-950/80 border-2 border-red-600 rounded-xl text-red-200 text-xs flex items-center justify-between animate-pulse">
                <div className="flex items-center gap-3">
                  <AlertTriangle className="w-6 h-6 text-red-400 flex-shrink-0" />
                  <div>
                    <strong className="text-sm font-bold block text-red-300">⚠️ ALERTA: RESISTIVIDADE DIVERGENTE (&gt;50%)</strong>
                    <span>A resistência da célula desviou <strong>{divergenciaPct}%</strong> da média de referência ({resistividadeMedia} Ω). Inspecione calcificação nos eletrodos ou salinidade da piscina.</span>
                  </div>
                </div>
                <button
                  onClick={() => { setResistividadeMedia(resistividadeInst); setAlarmeDivergencia(false); adicionarLog('[RESISTIVIDADE] Média de referência recalibrada.'); }}
                  className="bg-red-800 hover:bg-red-700 text-white font-bold px-3 py-1.5 rounded-lg text-xs flex-shrink-0 ml-2"
                >
                  Recalibrar Média
                </button>
              </div>
            )}

            {/* Banner de Intertravamento do Fluxostato */}
            {fluxostatoHab && !fluxoAguaDetectado && (
              <div className="p-3 bg-amber-950/80 border border-amber-600 rounded-xl text-amber-200 text-xs flex items-center justify-between">
                <div className="flex items-center gap-2">
                  <Waves className="w-5 h-5 text-amber-400" />
                  <span><strong>Intertravamento Ativo:</strong> Sem fluxo de água no fluxostato (GPIO 33). Ionização mantida em 0% por segurança hidráulica.</span>
                </div>
                <button
                  onClick={() => { setFluxoAguaDetectado(true); adicionarLog('[FLUXOSTATO] Fluxo de água normalizado.'); }}
                  className="bg-amber-800 text-white font-bold px-2.5 py-1 rounded text-xs"
                >
                  Simular Fluxo OK
                </button>
              </div>
            )}

            {/* BOTÃO DE BLOQUEIO/DESBLOQUEIO PERMANENTEMENTE VISÍVEL */}
            <div className="bg-slate-900 border border-slate-800 p-4 rounded-xl flex flex-col sm:flex-row items-center justify-between gap-3">
              <div>
                <span className="text-xs uppercase font-bold text-slate-400 block mb-1">Comissionamento de Bancada</span>
                <span className="text-sm text-slate-300">
                  {saidaPotenciaHabilitada 
                    ? '⚡ Corrente física LIBERADA nos eletrodos da ponte H DRV8871.' 
                    : '🔒 Modo Seguro (Dry-Run): Saída física desligada. Testes de relés, rampa e lógica sem corrente.'}
                </span>
              </div>
              <button
                onClick={() => {
                  setSaidaPotenciaHabilitada(!saidaPotenciaHabilitada);
                  adicionarLog(`[POTÊNCIA] Estágio de potência ${!saidaPotenciaHabilitada ? 'LIBERADO' : 'BLOQUEADO'}.`);
                }}
                className={`w-full sm:w-auto px-5 py-2.5 rounded-xl font-bold text-xs flex items-center justify-center gap-2 transition border ${
                  saidaPotenciaHabilitada 
                    ? 'bg-emerald-600 hover:bg-emerald-500 text-white border-emerald-400 shadow-lg shadow-emerald-950' 
                    : 'bg-amber-600 hover:bg-amber-500 text-slate-950 border-amber-400 shadow-lg shadow-amber-950'
                }`}
              >
                {saidaPotenciaHabilitada ? <Unlock className="w-4 h-4" /> : <Lock className="w-4 h-4" />}
                {saidaPotenciaHabilitada ? 'DESBLOQUEADO (CLIQUE PARA BLOQUEAR)' : 'BLOQUEADO (CLIQUE PARA LIBERAR)'}
              </button>
            </div>

            {/* CARDS DE SENSORES EM DESTAQUE */}
            <div className="grid grid-cols-2 sm:grid-cols-4 gap-3">
              <div className="bg-slate-900 border border-slate-800 p-3 rounded-xl">
                <span className="text-[10px] uppercase font-bold text-slate-400 block mb-1">Tensão (INA226)</span>
                <span className="text-xl font-extrabold text-white font-mono">{simTensao.toFixed(1)} <span className="text-xs text-cyan-400">V</span></span>
              </div>

              <div className="bg-slate-900 border border-slate-800 p-3 rounded-xl">
                <span className="text-[10px] uppercase font-bold text-slate-400 block mb-1">Corrente (INA226)</span>
                <span className="text-xl font-extrabold text-white font-mono">{simCorrente.toFixed(2)} <span className="text-xs text-cyan-400">A</span></span>
              </div>

              <div className="bg-slate-900 border border-slate-800 p-3 rounded-xl">
                <span className="text-[10px] uppercase font-bold text-slate-400 block mb-1">Resistência Célula</span>
                <span className={`text-xl font-extrabold font-mono ${alarmeDivergencia ? 'text-red-400' : 'text-emerald-400'}`}>
                  {resistividadeInst > 0 ? resistividadeInst.toFixed(1) : '--.-'} <span className="text-xs text-slate-400">Ω</span>
                </span>
              </div>

              <div className="bg-slate-900 border border-slate-800 p-3 rounded-xl">
                <span className="text-[10px] uppercase font-bold text-slate-400 block mb-1">Horímetro Total</span>
                <span className="text-xl font-extrabold text-sky-400 font-mono">{horasAtivas.toFixed(1)} <span className="text-xs text-slate-400">h</span></span>
              </div>
            </div>

            {/* CONTROLE MANUAL COM SLIDER & RAMPA SUAVE */}
            <div className="grid grid-cols-1 md:grid-cols-2 gap-4">
              <div className="bg-slate-900 border border-slate-800 p-4 rounded-xl space-y-4">
                <div className="flex items-center justify-between">
                  <span className="text-xs font-bold uppercase text-slate-300 flex items-center gap-2">
                    <Sliders className="w-4 h-4 text-cyan-400" /> Controle Manual do PWM (0 a 100%)
                  </span>
                  <span className="text-cyan-400 font-mono font-extrabold text-base">{simPwmTarget}%</span>
                </div>

                {/* Slider */}
                <input
                  type="range"
                  min="0"
                  max="100"
                  value={simPwmTarget}
                  onChange={(e) => {
                    const v = parseInt(e.target.value);
                    setSimPwmTarget(v);
                    if (v > 0 && simEstado === 'OFF') setSimEstado('RAMP_UP');
                    adicionarLog(`[PWM] Alvo ajustado para ${v}%. Rampa em curso.`);
                  }}
                  className="w-full h-2 bg-slate-800 rounded-lg appearance-none cursor-pointer accent-cyan-400"
                />

                {/* Barra de Rampa Suave */}
                <div className="bg-slate-950 border border-slate-800 rounded-lg p-2.5">
                  <div className="flex justify-between text-[11px] font-mono mb-1.5">
                    <span className="text-slate-400">Rampa DRV8871 (5-10s):</span>
                    <span className={simPwmAtual === simPwmTarget ? 'text-emerald-400 font-bold' : 'text-cyan-400 font-bold'}>
                      {simPwmAtual === simPwmTarget ? `Estável em ${simPwmAtual}%` : `Transição: ${simPwmAtual}% ➔ ${simPwmTarget}%`}
                    </span>
                  </div>
                  <div className="w-full bg-slate-800 rounded-full h-2 overflow-hidden">
                    <div 
                      className="bg-gradient-to-r from-cyan-500 to-emerald-400 h-full transition-all duration-75"
                      style={{ width: `${simPwmAtual}%` }}
                    />
                  </div>
                </div>

                {/* Botões de Ação */}
                <div className="flex gap-2">
                  <button
                    onClick={handleStart}
                    className="flex-1 bg-emerald-500 hover:bg-emerald-400 text-slate-950 font-bold py-2.5 rounded-lg text-xs flex items-center justify-center gap-1.5 transition"
                  >
                    <Play className="w-4 h-4 fill-current" /> Iniciar Rampa
                  </button>
                  <button
                    onClick={handleStop}
                    className="flex-1 bg-slate-800 hover:bg-slate-700 text-slate-200 font-bold py-2.5 rounded-lg text-xs flex items-center justify-center gap-1.5 transition border border-slate-700"
                  >
                    <Square className="w-4 h-4 fill-current" /> Parar Rampa
                  </button>
                  {simEstado === 'FAULT' && (
                    <button
                      onClick={handleReset}
                      className="flex-1 bg-amber-500 hover:bg-amber-400 text-slate-950 font-bold py-2.5 rounded-lg text-xs flex items-center justify-center gap-1.5 transition"
                    >
                      <RotateCcw className="w-4 h-4" /> Reset Falha
                    </button>
                  )}
                </div>
              </div>

              {/* HARDWARE DRV8871 & SENSORES OPCIONAIS */}
              <div className="bg-slate-900 border border-slate-800 p-4 rounded-xl space-y-3">
                <span className="text-xs font-bold uppercase text-slate-300 block mb-2">
                  Ponte H DRV8871 &amp; Entradas Opcionais
                </span>

                {/* Polaridade DRV8871 */}
                <div className="bg-slate-950 p-3 rounded-lg border border-slate-800 flex items-center justify-between">
                  <div>
                    <span className="text-xs font-bold text-slate-200 block">Polaridade de Saída</span>
                    <span className="text-[11px] text-slate-400">
                      {emDeadTime ? 'Dead-time ativo (0% PWM)' : polaridadeDireta ? 'IN1=GPIO 18 ativo (Direta)' : 'IN2=GPIO 19 ativo (Reversa)'}
                    </span>
                  </div>
                  <button
                    onClick={inverterPolaridadeComDeadTime}
                    className="bg-slate-800 hover:bg-slate-700 text-cyan-300 border border-slate-700 text-xs font-bold px-3 py-1.5 rounded-lg transition"
                  >
                    Inverter ({polaridadeDireta ? '➔ Reversa' : '➔ Direta'})
                  </button>
                </div>

                {/* Checkboxes Sensores Opcionais */}
                <div className="space-y-2 pt-1 text-xs">
                  <label className="flex items-center gap-2 cursor-pointer bg-slate-950 p-2.5 rounded-lg border border-slate-800">
                    <input
                      type="checkbox"
                      checked={fluxostatoHab}
                      onChange={(e) => {
                        setFluxostatoHab(e.target.checked);
                        adicionarLog(`[CONFIG] Intertravamento de Fluxostato ${e.target.checked ? 'HABILITADO' : 'DESABILITADO'}.`);
                      }}
                      className="rounded accent-cyan-400 w-4 h-4"
                    />
                    <div>
                      <span className="font-bold text-slate-200">Intertravamento de Fluxostato (GPIO 33)</span>
                      <span className="text-slate-400 block text-[10px]">Corta ionização imediatamente se bomba parar ou não houver fluxo de água.</span>
                    </div>
                  </label>

                  <label className="flex items-center gap-2 cursor-pointer bg-slate-950 p-2.5 rounded-lg border border-slate-800">
                    <input
                      type="checkbox"
                      checked={sensorTempHab}
                      onChange={(e) => {
                        setSensorTempHab(e.target.checked);
                        adicionarLog(`[CONFIG] Sensor de Temperatura ${e.target.checked ? 'HABILITADO' : 'DESABILITADO (Fallback 25°C)'}.`);
                      }}
                      className="rounded accent-cyan-400 w-4 h-4"
                    />
                    <div>
                      <span className="font-bold text-slate-200">Sensor de Temperatura (GPIO 32)</span>
                      <span className="text-slate-400 block text-[10px]">Se desativado, o firmware utiliza fallback seguro de 25.0 °C sem alarmes falsos.</span>
                    </div>
                  </label>
                </div>
              </div>
            </div>

            {/* INJEÇÃO DE CENÁRIOS DE FALHA */}
            <div className="bg-slate-900 border border-slate-800 p-4 rounded-xl space-y-3">
              <span className="text-xs font-bold uppercase text-slate-300 block">
                Injetar Cenários de Bancada (Simulação Não-Destrutiva)
              </span>
              <div className="grid grid-cols-2 sm:grid-cols-3 md:grid-cols-6 gap-2">
                <button onClick={() => aplicarCenario('normal')} className="bg-slate-800 hover:bg-slate-700 text-emerald-400 text-xs font-semibold py-2 px-2.5 rounded-lg border border-slate-700">
                  Normalizar
                </button>
                <button onClick={() => aplicarCenario('subtensao')} className="bg-slate-800 hover:bg-slate-700 text-amber-300 text-xs font-semibold py-2 px-2.5 rounded-lg border border-amber-900/50">
                  Subtensão (&lt;10.5V)
                </button>
                <button onClick={() => aplicarCenario('sobretensao')} className="bg-slate-800 hover:bg-slate-700 text-amber-300 text-xs font-semibold py-2 px-2.5 rounded-lg border border-amber-900/50">
                  Sobretensão (&gt;13.8V)
                </button>
                <button onClick={() => aplicarCenario('sobrecorrente')} className="bg-slate-800 hover:bg-slate-700 text-orange-300 text-xs font-semibold py-2 px-2.5 rounded-lg border border-orange-900/50">
                  Sobrecorrente (&gt;2.5A)
                </button>
                <button onClick={() => aplicarCenario('sobretemperatura')} className="bg-slate-800 hover:bg-slate-700 text-red-300 text-xs font-semibold py-2 px-2.5 rounded-lg border border-red-900/50">
                  Sobretemp (&gt;60°C)
                </button>
                <button onClick={() => aplicarCenario('calcificacao')} className="bg-slate-800 hover:bg-slate-700 text-purple-300 text-xs font-semibold py-2 px-2.5 rounded-lg border border-purple-900/50">
                  Incrustação (&gt;50%)
                </button>
              </div>
            </div>

            {/* LOG DO CONSOLE SERIAL VIRTUAL */}
            <div className="bg-slate-950 border border-slate-800 rounded-xl p-4 font-mono text-xs">
              <span className="text-[11px] font-bold text-slate-400 uppercase tracking-wider block mb-2">
                Monitor Serial ESP32 (115200 Baud)
              </span>
              <div className="space-y-1 text-slate-300 max-h-40 overflow-y-auto">
                {logTerminal.map((log, i) => (
                  <div key={i} className="leading-tight">{log}</div>
                ))}
              </div>
            </div>
          </div>
        )}

        {/* 2. ABA PRÉVIA DA PÁGINA WEB EMBARCADA (5 ABAS MODULARES) */}
        {activeTab === 'preview_web' && (
          <div className="space-y-4">
            <div className="p-3 bg-cyan-950/60 border border-cyan-800/60 rounded-xl text-cyan-200 text-xs flex items-center justify-between">
              <span><strong>Visualização Fiel da Interface Embarcada em PROGMEM:</strong> Servida diretamente pelo ESP32 via WebServer nativo. Totalmente responsiva e sem bibliotecas externas pesadas.</span>
            </div>

            {/* Sub-Navegação interna da página embarcada */}
            <div className="bg-slate-900 border border-slate-800 rounded-xl p-4 space-y-4">
              <div className="flex gap-2 overflow-x-auto pb-2 border-b border-slate-800">
                <button
                  onClick={() => setPreviewTab('manual')}
                  className={`px-3 py-1.5 rounded-lg text-xs font-bold transition ${
                    previewTab === 'manual' ? 'bg-cyan-500 text-slate-950' : 'bg-slate-800 text-slate-300 hover:bg-slate-700'
                  }`}
                >
                  ⚡ Manual
                </button>
                <button
                  onClick={() => setPreviewTab('semanal')}
                  className={`px-3 py-1.5 rounded-lg text-xs font-bold transition ${
                    previewTab === 'semanal' ? 'bg-cyan-500 text-slate-950' : 'bg-slate-800 text-slate-300 hover:bg-slate-700'
                  }`}
                >
                  📅 Semanal
                </button>
                <button
                  onClick={() => setPreviewTab('diagnostico')}
                  className={`px-3 py-1.5 rounded-lg text-xs font-bold transition ${
                    previewTab === 'diagnostico' ? 'bg-cyan-500 text-slate-950' : 'bg-slate-800 text-slate-300 hover:bg-slate-700'
                  }`}
                >
                  🔬 Diagnóstico
                </button>
                <button
                  onClick={() => setPreviewTab('auditoria')}
                  className={`px-3 py-1.5 rounded-lg text-xs font-bold transition ${
                    previewTab === 'auditoria' ? 'bg-cyan-500 text-slate-950' : 'bg-slate-800 text-slate-300 hover:bg-slate-700'
                  }`}
                >
                  📋 Auditoria (20 Falhas)
                </button>
                <button
                  onClick={() => setPreviewTab('testes')}
                  className={`px-3 py-1.5 rounded-lg text-xs font-bold transition ${
                    previewTab === 'testes' ? 'bg-cyan-500 text-slate-950' : 'bg-slate-800 text-slate-300 hover:bg-slate-700'
                  }`}
                >
                  🛠️ Testes &amp; Comissionamento
                </button>
              </div>

              {/* Sub-tela Manual */}
              {previewTab === 'manual' && (
                <div className="space-y-4 text-xs">
                  <div className="bg-slate-950 p-4 rounded-xl border border-slate-800 space-y-3">
                    <div className="flex justify-between items-center">
                      <span className="font-bold text-slate-200">Potência Manual do PWM</span>
                      <span className="text-cyan-400 font-mono font-bold text-sm">{simPwmTarget}%</span>
                    </div>
                    <input 
                      type="range" min="0" max="100" value={simPwmTarget} 
                      onChange={(e) => setSimPwmTarget(parseInt(e.target.value))}
                      className="w-full accent-cyan-400"
                    />
                    <div className="flex justify-between text-slate-400 text-[11px]">
                      <span>Rampa Suave (DRV8871):</span>
                      <span className="text-emerald-400 font-mono font-bold">{simPwmAtual}%</span>
                    </div>
                    <div className="flex gap-2 pt-2">
                      <button onClick={handleStart} className="flex-1 bg-emerald-500 text-slate-950 font-bold py-2 rounded-lg">▶ Iniciar</button>
                      <button onClick={handleStop} className="flex-1 bg-slate-800 text-slate-200 font-bold py-2 rounded-lg">⏹ Parar</button>
                    </div>
                  </div>

                  <div className="bg-slate-950 p-4 rounded-xl border border-slate-800 space-y-3">
                    <span className="font-bold text-slate-200 block">Opções de Entrada &amp; Periféricos</span>
                    <div className="flex justify-between items-center py-1 border-b border-slate-900">
                      <span>Fluxostato (GPIO 33)</span>
                      <input type="checkbox" checked={fluxostatoHab} onChange={(e) => setFluxostatoHab(e.target.checked)} className="accent-cyan-400" />
                    </div>
                    <div className="flex justify-between items-center py-1 border-b border-slate-900">
                      <span>Sensor de Temperatura (GPIO 32)</span>
                      <input type="checkbox" checked={sensorTempHab} onChange={(e) => setSensorTempHab(e.target.checked)} className="accent-cyan-400" />
                    </div>
                    <div className="flex justify-between items-center py-1 border-b border-slate-900">
                      <span>Bomba Auxiliar (GPIO 26)</span>
                      <input type="checkbox" checked={bombaLigada} onChange={(e) => setBombaLigada(e.target.checked)} className="accent-cyan-400" />
                    </div>
                    <div className="flex justify-between items-center py-1">
                      <span>Polaridade DRV8871</span>
                      <button onClick={inverterPolaridadeComDeadTime} className="bg-slate-800 text-cyan-300 px-2 py-1 rounded text-[11px] font-bold">
                        {polaridadeDireta ? 'DIRETA (IN1)' : 'REVERSA (IN2)'}
                      </button>
                    </div>
                  </div>
                </div>
              )}

              {/* Sub-tela Semanal */}
              {previewTab === 'semanal' && (
                <div className="space-y-3 text-xs">
                  <div className="flex justify-between items-center">
                    <span className="font-bold text-slate-200">Programação Semanal Exclusiva (6 Janelas/Dia)</span>
                    <button 
                      onClick={() => alert('Configurações replicadas para toda a semana!')}
                      className="bg-slate-800 hover:bg-slate-700 text-cyan-300 px-3 py-1 rounded-lg text-xs font-bold"
                    >
                      Copiar para toda semana
                    </button>
                  </div>
                  <div className="flex gap-1 overflow-x-auto pb-1">
                    {SIGLAS_DIAS.map((sigla, idx) => (
                      <button
                        key={sigla}
                        onClick={() => setDiaSemanalAtivo(idx)}
                        className={`px-3 py-1.5 rounded-lg font-bold font-mono ${
                          diaSemanalAtivo === idx ? 'bg-cyan-500 text-slate-950' : 'bg-slate-950 text-slate-400 border border-slate-800'
                        }`}
                      >
                        {sigla}
                      </button>
                    ))}
                  </div>

                  <div className="grid grid-cols-1 sm:grid-cols-2 md:grid-cols-3 gap-2">
                    {agendaSemanal[diaSemanalAtivo].map((j, idx) => (
                      <div key={idx} className="bg-slate-950 p-2.5 rounded-lg border border-slate-800 space-y-1.5">
                        <div className="flex justify-between items-center">
                          <span className="font-bold text-slate-300">Janela {idx + 1}</span>
                          <input type="checkbox" checked={j.hab} onChange={() => {}} className="accent-cyan-400" />
                        </div>
                        <div className="grid grid-cols-3 gap-1 text-[11px]">
                          <div><span className="text-slate-500 block">Início</span><input type="time" value={j.ini} readOnly className="bg-slate-900 border border-slate-800 rounded px-1 py-0.5 w-full text-slate-200" /></div>
                          <div><span className="text-slate-500 block">Fim</span><input type="time" value={j.fim} readOnly className="bg-slate-900 border border-slate-800 rounded px-1 py-0.5 w-full text-slate-200" /></div>
                          <div><span className="text-slate-500 block">PWM</span><input type="number" value={j.pwm} readOnly className="bg-slate-900 border border-slate-800 rounded px-1 py-0.5 w-full text-slate-200" /></div>
                        </div>
                      </div>
                    ))}
                  </div>
                </div>
              )}

              {/* Sub-tela Diagnóstico */}
              {previewTab === 'diagnostico' && (
                <div className="space-y-4 text-xs">
                  <div className="bg-slate-950 p-4 rounded-xl border border-slate-800 space-y-3">
                    <span className="font-bold text-slate-200 block text-sm">Resistividade da Célula &amp; Qualidade da Água</span>
                    <div className="grid grid-cols-2 gap-3">
                      <div className="bg-slate-900 p-3 rounded-lg border border-slate-800">
                        <span className="text-slate-400 block text-[10px]">R INSTANTÂNEA</span>
                        <span className="text-xl font-bold font-mono text-cyan-400">{resistividadeInst.toFixed(1)} Ω</span>
                      </div>
                      <div className="bg-slate-900 p-3 rounded-lg border border-slate-800">
                        <span className="text-slate-400 block text-[10px]">R MÉDIA DE REFERÊNCIA</span>
                        <span className="text-xl font-bold font-mono text-emerald-400">{resistividadeMedia.toFixed(1)} Ω</span>
                      </div>
                    </div>
                    <div className="flex justify-between items-center py-1">
                      <span>Desvio da Média:</span>
                      <strong className={`font-mono ${divergenciaPct > 50 ? 'text-red-400 font-bold' : 'text-slate-200'}`}>{divergenciaPct}%</strong>
                    </div>
                    <div className="flex justify-between items-center py-1">
                      <span>Status do Alarme:</span>
                      <span className={`px-2 py-0.5 rounded text-[10px] font-bold ${divergenciaPct > 50 ? 'bg-red-950 text-red-300 border border-red-800' : 'bg-emerald-950 text-emerald-300 border border-emerald-800'}`}>
                        {divergenciaPct > 50 ? 'DIVERGENTE (>50%)' : 'NORMAL (ESTÁVEL)'}
                      </span>
                    </div>
                  </div>

                  <div className="bg-slate-950 p-4 rounded-xl border border-slate-800 flex justify-between items-center">
                    <div>
                      <span className="font-bold text-slate-200 block">Volume da Piscina</span>
                      <span className="text-slate-400 text-[11px]">Capacidade volumétrica para dosagem</span>
                    </div>
                    <div className="flex gap-2 items-center">
                      <input 
                        type="number" 
                        value={piscinaVolumeLitros} 
                        onChange={(e) => setPiscinaVolumeLitros(parseInt(e.target.value) || 40000)}
                        className="bg-slate-900 border border-slate-800 rounded px-2 py-1 text-slate-200 font-mono w-24 text-right"
                      />
                      <span className="text-slate-400">L</span>
                    </div>
                  </div>
                </div>
              )}

              {/* Sub-tela Auditoria */}
              {previewTab === 'auditoria' && (
                <div className="space-y-3 text-xs">
                  <div className="flex justify-between items-center">
                    <span className="font-bold text-slate-200">Histórico de Falhas Gravadas (Últimas 20 Ocorrências)</span>
                    <button 
                      onClick={exportarCSV}
                      className="bg-indigo-900 hover:bg-indigo-800 text-indigo-200 px-3 py-1 rounded-lg text-xs font-bold flex items-center gap-1.5 border border-indigo-700"
                    >
                      <Download className="w-3.5 h-3.5" /> Exportar CSV
                    </button>
                  </div>

                  <div className="overflow-x-auto bg-slate-950 rounded-xl border border-slate-800">
                    <table className="w-full text-left font-mono">
                      <thead className="bg-slate-900/80 text-slate-400 text-[11px] border-b border-slate-800">
                        <tr>
                          <th className="py-2 px-3">Hora</th>
                          <th className="py-2 px-3">Código</th>
                          <th className="py-2 px-3">Motivo</th>
                          <th className="py-2 px-3">Tensão</th>
                          <th className="py-2 px-3">Corrente</th>
                          <th className="py-2 px-3">Temp</th>
                          <th className="py-2 px-3">Resistência</th>
                        </tr>
                      </thead>
                      <tbody className="divide-y divide-slate-900 text-slate-300">
                        {historicoFalhas.map(f => (
                          <tr key={f.id}>
                            <td className="py-2 px-3">{f.hora}</td>
                            <td className="py-2 px-3 text-red-400 font-bold">{f.codigo}</td>
                            <td className="py-2 px-3 font-sans">{f.motivo}</td>
                            <td className="py-2 px-3">{f.tensao.toFixed(1)}V</td>
                            <td className="py-2 px-3">{f.corrente.toFixed(2)}A</td>
                            <td className="py-2 px-3">{f.temp.toFixed(1)}°C</td>
                            <td className="py-2 px-3">{f.resistividade.toFixed(1)}Ω</td>
                          </tr>
                        ))}
                      </tbody>
                    </table>
                  </div>
                </div>
              )}

              {/* Sub-tela Testes */}
              {previewTab === 'testes' && (
                <div className="space-y-4 text-xs">
                  <div className="bg-slate-950 p-4 rounded-xl border border-slate-800 space-y-3">
                    <span className="font-bold text-slate-200 block text-sm">Comissionamento de Bancada</span>
                    <button
                      onClick={() => setSaidaPotenciaHabilitada(!saidaPotenciaHabilitada)}
                      className={`w-full py-3 rounded-xl font-bold text-xs flex items-center justify-center gap-2 border ${
                        saidaPotenciaHabilitada ? 'bg-emerald-950 text-emerald-300 border-emerald-700' : 'bg-amber-950 text-amber-300 border-amber-700'
                      }`}
                    >
                      {saidaPotenciaHabilitada ? <Unlock className="w-4 h-4" /> : <Lock className="w-4 h-4" />}
                      {saidaPotenciaHabilitada ? 'ESTÁGIO DE POTÊNCIA: LIBERADO (CORRENTE ATIVA)' : 'ESTÁGIO DE POTÊNCIA: BLOQUEADO (DRY-RUN)'}
                    </button>
                    <p className="text-[11px] text-slate-400">
                      O botão acima permanece permanentemente visível nesta aba, garantindo total controle antes e depois de liberar a corrente física.
                    </p>
                  </div>
                </div>
              )}
            </div>
          </div>
        )}

        {/* 3. ABA RESUMO DE HARDWARE & AUDITORIA */}
        {activeTab === 'auditoria' && (
          <div className="space-y-6">
            <div className="grid grid-cols-1 md:grid-cols-3 gap-4">
              <div className="bg-slate-900 border border-slate-800 rounded-xl p-4">
                <div className="flex items-center gap-2 text-cyan-400 font-semibold text-sm mb-2">
                  <Cpu className="w-4 h-4" /> Ponte H DRV8871
                </div>
                <p className="text-xs text-slate-400 leading-relaxed">
                  Elimina o relé mecânico DPDT ruidoso e propenso a centelhamento. Comuta polaridade direta (IN1 no GPIO 18) e reversa (IN2 no GPIO 19) com dead-time automático de 500ms e controle PWM de 5 kHz.
                </p>
              </div>

              <div className="bg-slate-900 border border-slate-800 rounded-xl p-4">
                <div className="flex items-center gap-2 text-cyan-400 font-semibold text-sm mb-2">
                  <Gauge className="w-4 h-4" /> Sensor Digital INA226
                </div>
                <p className="text-xs text-slate-400 leading-relaxed">
                  Comunicação I2C no GPIO 21 (SDA) e GPIO 22 (SCL). Conversão analógica de 16 bits de alta imunidade a ruídos, eliminando o jitter do ADC interno do ESP32 na medição de corrente de barramento.
                </p>
              </div>

              <div className="bg-slate-900 border border-slate-800 rounded-xl p-4">
                <div className="flex items-center gap-2 text-cyan-400 font-semibold text-sm mb-2">
                  <Activity className="w-4 h-4" /> Monitor de Resistividade (R = V/I)
                </div>
                <p className="text-xs text-slate-400 leading-relaxed">
                  Substitui modelos estáticos de desgaste da barra de cobre. Monitora continuamente a resistência elétrica aparente e alerta se houver divergência superior a 50% em relação à linha de base.
                </p>
              </div>
            </div>

            {/* TABELA DE HARDWARE */}
            <div className="bg-slate-900 border border-slate-800 rounded-xl p-5 space-y-4">
              <h2 className="text-sm font-bold uppercase tracking-wider text-slate-300 flex items-center gap-2">
                <Cpu className="w-4 h-4 text-cyan-400" /> Mapeamento de GPIOs Atualizado
              </h2>

              <div className="overflow-x-auto">
                <table className="w-full text-left text-xs border-collapse font-mono">
                  <thead>
                    <tr className="border-b border-slate-800 text-slate-400">
                      <th className="py-2 px-3">Pino</th>
                      <th className="py-2 px-3">Periférico</th>
                      <th className="py-2 px-3">Tipo</th>
                      <th className="py-2 px-3">Função &amp; Racional</th>
                    </tr>
                  </thead>
                  <tbody className="divide-y divide-slate-800/60 text-slate-300">
                    <tr>
                      <td className="py-2 px-3 font-bold text-cyan-400">GPIO 18</td>
                      <td className="py-2 px-3">DRV8871 IN1</td>
                      <td className="py-2 px-3 text-slate-400">LEDC Ch 0</td>
                      <td className="py-2 px-3 text-emerald-400">Ponte H Entrada 1 (Polaridade Direta + Rampa ~8s)</td>
                    </tr>
                    <tr>
                      <td className="py-2 px-3 font-bold text-cyan-400">GPIO 19</td>
                      <td className="py-2 px-3">DRV8871 IN2</td>
                      <td className="py-2 px-3 text-slate-400">LEDC Ch 1</td>
                      <td className="py-2 px-3 text-emerald-400">Ponte H Entrada 2 (Polaridade Reversa + Rampa ~8s)</td>
                    </tr>
                    <tr>
                      <td className="py-2 px-3 font-bold text-blue-400">GPIO 21</td>
                      <td className="py-2 px-3">INA226 SDA</td>
                      <td className="py-2 px-3 text-slate-400">I2C Data</td>
                      <td className="py-2 px-3 text-slate-300">Barramento I2C para leitura precisa de V e I</td>
                    </tr>
                    <tr>
                      <td className="py-2 px-3 font-bold text-blue-400">GPIO 22</td>
                      <td className="py-2 px-3">INA226 SCL</td>
                      <td className="py-2 px-3 text-slate-400">I2C Clock</td>
                      <td className="py-2 px-3 text-slate-300">Clock 400 kHz Fast Mode</td>
                    </tr>
                    <tr>
                      <td className="py-2 px-3 font-bold text-amber-400">GPIO 33</td>
                      <td className="py-2 px-3">Fluxostato</td>
                      <td className="py-2 px-3 text-slate-400">INPUT_PULLUP</td>
                      <td className="py-2 px-3 text-amber-300">Opcional via Web: Intertravamento hidráulico com debounce 500ms</td>
                    </tr>
                    <tr>
                      <td className="py-2 px-3 font-bold text-cyan-400">GPIO 32</td>
                      <td className="py-2 px-3">Sensor Temp</td>
                      <td className="py-2 px-3 text-slate-400">ADC1_CH4</td>
                      <td className="py-2 px-3 text-slate-300">Opcional via Web: NTC com fallback neutro a 25.0 °C</td>
                    </tr>
                    <tr>
                      <td className="py-2 px-3 font-bold text-purple-400">GPIO 26</td>
                      <td className="py-2 px-3">Relé Bomba Auxiliar</td>
                      <td className="py-2 px-3 text-slate-400">Saída Digital</td>
                      <td className="py-2 px-3 text-purple-300">Comando da motobomba (30s pré-fluxo e 30s pós-purga)</td>
                    </tr>
                  </tbody>
                </table>
              </div>
            </div>
          </div>
        )}

        {/* 4. ABA COPIAR CÓDIGO FONTE */}
        {activeTab === 'firmware' && (
          <div className="space-y-4">
            <div className="flex flex-wrap items-center justify-between gap-2 border-b border-slate-800 pb-3">
              <div className="flex gap-1.5">
                {(['main.cpp', 'config.h', 'web_pages.h', 'platformio.ini'] as FileKey[]).map(f => (
                  <button
                    key={f}
                    onClick={() => setSelectedFile(f)}
                    className={`px-3 py-1.5 rounded-lg text-xs font-mono font-bold transition ${
                      selectedFile === f ? 'bg-cyan-500 text-slate-950' : 'bg-slate-900 text-slate-400 hover:bg-slate-800'
                    }`}
                  >
                    {f}
                  </button>
                ))}
              </div>

              <button
                onClick={() => copiarCodigo(getActiveCode())}
                className="bg-emerald-500 hover:bg-emerald-400 text-slate-950 font-bold px-4 py-2 rounded-lg text-xs flex items-center gap-1.5 shadow"
              >
                {copied ? <Check className="w-4 h-4" /> : <Copy className="w-4 h-4" />}
                {copied ? 'Código Copiado!' : `Copiar ${selectedFile}`}
              </button>
            </div>

            <div className="relative">
              <pre className="bg-slate-950 border border-slate-800 rounded-xl p-4 font-mono text-xs overflow-x-auto text-slate-300 max-h-[600px] leading-relaxed">
                <code>{getActiveCode()}</code>
              </pre>
            </div>
          </div>
        )}

      </main>
    </div>
  );
}
