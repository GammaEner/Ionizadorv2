// ============================================================================
// Regen index.html / engenharia.html a partir de include/web_pages.h
// Uso: node scripts/regen-previews.mjs
// Fontes: include/web_pages.h (páginas) + mock/fetch-mock.js (mock fetch)
// O mock é injetado como <script> IRMÃO logo após o último </script> de cada
// página. Nunca copie o mock para o web_pages.h.
// ============================================================================
import { readFileSync, writeFileSync } from 'fs';

const H = readFileSync('include/web_pages.h', 'utf8');
// O arquivo do mock tem um cabeçalho de documentação; o corpo útil começa no IIFE
const MOCK = readFileSync('mock/fetch-mock.js', 'utf8')
  .slice(readFileSync('mock/fetch-mock.js', 'utf8').indexOf('(function(){'))
  .trimEnd();

const seg = (name) => {
  const marker = name + '[] PROGMEM = R"rawliteral(';
  const s = H.indexOf(marker);
  if (s < 0) throw new Error('Marcador não encontrado: ' + name);
  const start = s + marker.length;
  const end = H.indexOf(')rawliteral";', start);
  if (end < 0) throw new Error('Fechamento não encontrado: ' + name);
  return H.slice(start, end).replace(/^\n/, '').replace(/\n$/, '') + '\n';
};

const MOCK_HEADER =
  '<script>\n' +
  '// ===================== MOCK DE PRÉ-VISUALIZAÇÃO (NÃO COMPILAR) =====================\n' +
  '// Simula a API REST do firmware para testar a interface offline.\n' +
  '// REMOVER este bloco ao copiar o HTML de volta para o web_pages.h!\n\n';

const inject = (page) => {
  const close = page.lastIndexOf('</script>');
  if (close < 0) throw new Error('Sem <script> na página');
  const at = close + '</script>'.length;
  return page.slice(0, at) + '\n' + MOCK_HEADER + MOCK + '\n</script>\n' +
    page.slice(at).replace(/^\n+/, '');
};

const idx = seg('PAGE_INDEX');
const link = seg('PAGE_INDEX_ENG_LINK');
const fim = seg('PAGE_INDEX_FIM');
const teste = seg('PAGE_TESTE');

const indexHtml = inject(idx) + '\n' + link + fim;
const engHtml = inject(teste);

writeFileSync('index.html', indexHtml);
writeFileSync('engenharia.html', engHtml);

// ---- validação básica ----
const check = (t, name) => {
  const errs = [];
  if (!t.startsWith('<!DOCTYPE html>')) errs.push('sem DOCTYPE');
  if (!t.trimEnd().endsWith('</html>')) errs.push('sem </html>');
  const open = (t.match(/<script>/g) || []).length;
  const close = (t.match(/<\/script>/g) || []).length;
  if (open !== close) errs.push(`script desbalanceado (${open}/${close})`);
  const s1 = t.indexOf('<script>');
  const c1 = t.indexOf('</script>', s1);
  if (t.slice(s1 + 8, c1).includes('<script>')) errs.push('script aninhado');
  if (t.includes('rawliteral')) errs.push('resíduo de rawliteral');
  console.log(name + ': ' + (errs.length ? 'ERROS: ' + errs.join('; ') : 'OK') +
    ` (${(t.length / 1024).toFixed(1)} KB, ${open} scripts)`);
};
check(indexHtml, 'index.html');
check(engHtml, 'engenharia.html');
