import fs from 'node:fs';

const path = 'include/web/pages/page_home.h';
let content = fs.readFileSync(path, 'utf8');

// 1. Remover linha do elétrico (R envelhecido)
const eletricoStart = content.indexOf("El\u00e9trico (R envelhecido)");
if (eletricoStart >= 0) {
  // Encontrar o início da string que contém essa linha
  const lineStart = content.lastIndexOf("'<div style=", eletricoStart);
  if (lineStart >= 0) {
    // Encontrar o fim dessa string (o '</div>' + )
    const lineEnd = content.indexOf("'</div>' +\n        (r.demanda_ok", eletricoStart);
    if (lineEnd >= 0) {
      content = content.slice(0, lineStart) + content.slice(lineEnd);
    }
  }
}

// 2. Corrigir a estrutura do if (!resultadoNOK) - adicionar fechamento }
const cardsStart = content.indexOf("'<div style=\"display:grid; grid-template-columns:1fr 1fr; gap:8px;\">'");
const fonteOkIdx = content.indexOf("(!r.fonte_ok", cardsStart);
if (cardsStart >= 0 && fonteOkIdx >= 0) {
  // Encontrar o '</div>' + que fecha os cards
  const cardsCloseIdx = content.indexOf("'</div>' +\n        (!r.fonte_ok", cardsStart);
  if (cardsCloseIdx >= 0) {
    // Inserir '}' após '</div>' para fechar o if (!resultadoNOK)
    const afterCardsClose = cardsCloseIdx + "</div>' +\n        (!r.fonte_ok".length;
    content = content.slice(0, afterCardsClose) + "\n      }\n" + content.slice(afterCardsClose);
  }
}

fs.writeFileSync(path, content, 'utf8');
console.log('Correções adicionais aplicadas com sucesso em', path);
