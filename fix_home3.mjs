import fs from 'node:fs';

const path = 'include/web/pages/page_home.h';
let content = fs.readFileSync(path, 'utf8');

// 1. Remover linha do elétrico (R envelhecido) - usar regex mais flexível
const eletricoRegex = /' \+\s*'<div style="font-size:0\.68rem; color:var\(--muted\); margin-top:4px;">El[ée]trico \(R envelhecido\).*?<\/div>' \+/s;
const match = content.match(eletricoRegex);
if (match) {
  content = content.replace(eletricoRegex, '');
  console.log('Linha do elétrico removida');
} else {
  console.log('Linha do elétrico não encontrada com regex');
}

// 2. Adicionar fechamento } do if (!resultadoNOK) antes de el.innerHTML
const resultadoNOKIdx = content.indexOf('const resultadoNOK');
const elInnerIdx = content.indexOf('el.innerHTML =', resultadoNOKIdx);
if (resultadoNOKIdx >= 0 && elInnerIdx >= 0) {
  // Inserir '}' antes de el.innerHTML =
  content = content.slice(0, elInnerIdx) + '\n      }\n' + content.slice(elInnerIdx);
  console.log('Fechamento } do if adicionado');
} else {
  console.log('Não foi possível encontrar resultadoNOK ou el.innerHTML');
}

fs.writeFileSync(path, content, 'utf8');
console.log('Correções aplicadas com sucesso');
