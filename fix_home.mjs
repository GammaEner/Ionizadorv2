import fs from 'node:fs';

const path = 'include/web/pages/page_home.h';
let content = fs.readFileSync(path, 'utf8');

// 1. Mudar mensagem de erro da fonte
content = content.replace(
  'Fonte 24 V n\u00e3o cobre essa corrente no pior caso (duty > 85%): reduza corrente ou aumente pares/bitola',
  'Aumente pares/bitola ou aumente tempo de bomba'
);

// 2. Remover linha do elétrico (R envelhecido)
const eletricoStart = content.indexOf("' + '<div style=\"font-size:0.68rem; color:var(--muted); margin-top:4px;\">El\u00e9trico (R envelhecido)");
if (eletricoStart >= 0) {
  const eletricoEnd = content.indexOf("'</div>' +\n        (r.demanda_ok", eletricoStart);
  if (eletricoEnd >= 0) {
    content = content.slice(0, eletricoStart) + content.slice(eletricoEnd);
  }
}

// 3. Mudar última frase
content = content.replace(
  'Valores somente estimativa indicativa. Confirme o PPM com o kit de teste.',
  'Os valores acima s\u00e3o somente estimativa indicativa, n\u00e3o s\u00e3o uma garantia de desempenho real da c\u00e9lula. Confirme o PPM com o kit de teste.'
);

// 4. Adicionar lógica de resultadoNOK para não mostrar cards quando NOK
const okInicialIdx = content.indexOf("const okInicial = r.pwm_recomendado_pct > 0");
if (okInicialIdx >= 0) {
  const okManutencaoIdx = content.indexOf("const okManutencao = r.pwm_demanda_pct > 0", okInicialIdx);
  const elInnerIdx = content.indexOf("el.innerHTML =", okManutencaoIdx);
  
  if (elInnerIdx >= 0) {
    // Inserir a linha resultadoNOK após okManutencao
    const afterOkManutencao = content.indexOf("\n", okManutencaoIdx) + 1;
    const resultadoNOKLine = "\n      const resultadoNOK = !r.j_ok || !r.demanda_ok;\n      let cards = '';\n      if (!resultadoNOK) {\n";
    content = content.slice(0, afterOkManutencao) + resultadoNOKLine + content.slice(afterOkManutencao);
    
    // Envolver os cards HTML na variável cards
    const cardsStart = content.indexOf("'<div style=\"display:grid; grid-template-columns:1fr 1fr; gap:8px;\">'");
    const cardsEnd = content.indexOf("'</div>' +\n        (!r.fonte_ok", cardsStart);
    
    if (cardsStart >= 0 && cardsEnd >= 0) {
      const cardsContent = content.slice(cardsStart, cardsEnd);
      const cardsEndFull = cardsEnd + "</div>' +\n        (!r.fonte_ok".length;
      
      // Substituir o bloco de cards por cards =
      content = content.slice(0, cardsStart) + "cards = " + cardsContent + content.slice(cardsEnd);
      
      // Ajustar o el.innerHTML para começar com cards +
      const innerHTMLStart = content.indexOf("el.innerHTML =", afterOkManutencao);
      if (innerHTMLStart >= 0) {
        const semicolonIdx = content.indexOf("';", innerHTMLStart);
        if (semicolonIdx >= 0) {
          const innerHTMLContent = content.slice(innerHTMLStart, semicolonIdx + 2);
          const newInnerHTML = innerHTMLContent.replace("el.innerHTML = cards = ", "el.innerHTML = cards + ");
          content = content.slice(0, innerHTMLStart) + newInnerHTML + content.slice(semicolonIdx + 2);
        }
      }
    }
  }
}

fs.writeFileSync(path, content, 'utf8');
console.log('Todas as correções aplicadas com sucesso em', path);

