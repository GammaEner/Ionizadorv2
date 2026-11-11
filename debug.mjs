import fs from 'node:fs';

const content = fs.readFileSync('include/web/pages/page_home.h', 'utf8');
const idx = content.indexOf('tensao_prevista_v');
console.log('Índice de tensao_prevista_v:', idx);
if (idx >= 0) {
  console.log('Contexto antes:', JSON.stringify(content.slice(idx-100, idx)));
  console.log('Contexto depois:', JSON.stringify(content.slice(idx, idx+300)));
  const divEnd = content.indexOf("'</div>' +", idx);
  console.log('Índice de </div>\' +:', divEnd);
}
