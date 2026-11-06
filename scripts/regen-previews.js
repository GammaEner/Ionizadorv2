// ============================================================================
// Regen index.html / engenharia.html a partir da nova estrutura de páginas web
// Uso: node scripts/regen-previews.js
// Fontes:
//   include/web/pages/components/css/{vars,components,modal}.h
//   include/web/pages/components/js/{modal,utils,connection}.h
//   include/web/pages/page_home.h            (PAGE_INDEX — HTML principal)
//   include/web/pages/page_engineering.h     (PAGE_TESTE — HTML engenharia)
//   include/web/pages/page_links.h           (PAGE_INDEX_ENG_LINK, PAGE_INDEX_FIM)
//   mock/fetch-mock.js                       (mock fetch — NÃO COMPILAR no firmware)
// O mock é injetado como <script> IRMÃO logo após o último </script> de cada
// página. Nunca copie o mock para o web_pages.h.
// ============================================================================
const fs = require('fs');
const path = require('path');

const ROOT = path.join(__dirname, '..', 'include', 'web', 'pages');

// --- Helpers para extrair raw literais de arquivos .h ---

// Extrai o ÚNICO raw literal de um arquivo componente CSS/JS (ex.: vars.h, components.h)
const readRawLiteral = (filePath) => {
  const content = fs.readFileSync(filePath, 'utf8');
  const marker = 'R"rawliteral(';
  const start = content.indexOf(marker);
  if (start < 0) throw new Error(`rawliteral não encontrado em ${filePath}`);
  const bodyStart = start + marker.length;
  const end = content.indexOf(')rawliteral"', bodyStart);
  if (end < 0) throw new Error(`fechamento rawliteral não encontrado em ${filePath}`);
  return content.slice(bodyStart, end).replace(/^\n/, '').replace(/\n$/, '') + '\n';
};

// Extrai TODOS os raw literais de um arquivo de página (page_home.h, page_engineering.h, page_links.h)
// Retorna um array com os conteúdos, na ordem em que aparecem no arquivo.
const extractAllRawLiterals = (filePath) => {
  const content = fs.readFileSync(filePath, 'utf8');
  const literals = [];
  const marker = 'R"rawliteral(';
  let pos = 0;
  while (true) {
    const idx = content.indexOf(marker, pos);
    if (idx < 0) break;
    const bodyStart = idx + marker.length;
    const end = content.indexOf(')rawliteral"', bodyStart);
    if (end < 0) throw new Error(`fechamento rawliteral não encontrado em ${filePath}`);
    literals.push(content.slice(bodyStart, end).replace(/^\n/, '').replace(/\n$/, '') + '\n');
    pos = end + 1;
  }
  if (literals.length === 0) throw new Error(`nenhum rawliteral encontrado em ${filePath}`);
  return literals;
};

// Garante que o HTML termine com </body></html>
const ensureHtmlClosing = (html) => {
  let result = html.trimEnd();
  if (!result.endsWith('</html>')) {
    if (!result.endsWith('</body>')) {
      result += '</body>';
    }
    result += '</html>';
  }
  return result + '\n';
};

// --- 1. Componentes CSS compartilhados (ordem importa) ---
const CSS_VARS      = readRawLiteral(path.join(ROOT, 'components', 'css', 'vars.h'));
const CSS_COMPONENTS= readRawLiteral(path.join(ROOT, 'components', 'css', 'components.h'));
const CSS_MODAL     = readRawLiteral(path.join(ROOT, 'components', 'css', 'modal.h'));

// --- 2. Componentes JS compartilhados (para injeção após o HTML) ---
const JS_MODAL      = readRawLiteral(path.join(ROOT, 'components', 'js', 'modal.h'));
const JS_UTILS      = readRawLiteral(path.join(ROOT, 'components', 'js', 'utils.h'));
const JS_CONNECTION = readRawLiteral(path.join(ROOT, 'components', 'js', 'connection.h'));

// --- 3. Páginas principais (último raw literal de cada arquivo é o HTML corpo) ---
const homeLiterals   = extractAllRawLiterals(path.join(ROOT, 'page_home.h'));
const HTML_HOME      = homeLiterals[homeLiterals.length - 1];

const engLiterals    = extractAllRawLiterals(path.join(ROOT, 'page_engineering.h'));
const HTML_TESTE     = engLiterals[engLiterals.length - 1];

// --- 4. Links e fim de página (page_links.h) ---
const linksLiterals  = extractAllRawLiterals(path.join(ROOT, 'page_links.h'));
const PAGE_INDEX_ENG_LINK = linksLiterals[0]; // PAGE_INDEX_ENG_LINK[]
const PAGE_INDEX_FIM      = linksLiterals[1]; // PAGE_INDEX_FIM[]

// --- 5. Mock fetch ---
const mockRaw = fs.readFileSync(path.join(__dirname, '..', 'mock', 'fetch-mock.js'), 'utf8');
const MOCK = mockRaw.slice(mockRaw.indexOf('(function(){')).trimEnd();

const MOCK_HEADER =
  '<script>\n' +
  '// ===================== MOCK DE PRÉ-VISUALIZAÇÃO (NÃO COMPILAR) =====================\n' +
  '// Simula a API REST do firmware para testar a interface offline.\n' +
  '// REMOVER este bloco ao copiar o HTML de volta para o web_pages.h!\n\n';

const inject = (page) => {
  const close = page.lastIndexOf('</script>');
  if (close < 0) throw new Error('Sem </script> na página');
  const at = close + '</script>'.length;
  return page.slice(0, at) + '\n' + MOCK_HEADER + MOCK + '\n</script>\n' +
    page.slice(at).replace(/^\n+/, '');
};

// --- 6. Montar os previews ---

// index.html = CSS compartilhados + HTML principal + JS compartilhados + link eng + fim
const indexBody =
    CSS_VARS
  + CSS_COMPONENTS
  + CSS_MODAL
  + HTML_HOME
  + JS_MODAL
  + JS_UTILS
  + JS_CONNECTION
  + PAGE_INDEX_ENG_LINK
  + PAGE_INDEX_FIM;

// engenharia.html = CSS compartilhados + HTML engenharia + JS compartilhados
const engBody =
    CSS_VARS
  + CSS_COMPONENTS
  + CSS_MODAL
  + HTML_TESTE
  + JS_MODAL
  + JS_UTILS
  + JS_CONNECTION;

const indexHtml = inject(ensureHtmlClosing(indexBody));
const engHtml   = inject(ensureHtmlClosing(engBody));

fs.writeFileSync(path.join(__dirname, '..', 'index.html'), indexHtml);
fs.writeFileSync(path.join(__dirname, '..', 'engenharia.html'), engHtml);

// ---- validação básica ----
const check = (t, name) => {
  const errs = [];
  // DOCTYPE pode não estar no início (CSS vem primeiro), mas deve existir em algum lugar
  if (!t.includes('<!DOCTYPE html>')) errs.push('sem DOCTYPE');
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
