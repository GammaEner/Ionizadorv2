// Gera include/web_assets.h a partir das imagens otimizadas em assets/.
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { readFileSync, writeFileSync } from 'node:fs';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const toArray = (buffer) => {
  const bytes = Array.from(buffer, (byte) => `0x${byte.toString(16).padStart(2, '0')}`);
  const lines = [];
  for (let i = 0; i < bytes.length; i += 16) lines.push(`    ${bytes.slice(i, i + 16).join(', ')}`);
  return lines.join(',\n');
};

const assets = [
  ['WEB_LOGO_JPG', 'assets/zion-logo.jpg'],
  ['WEB_ICON_PNG', 'assets/zion-icon-square.png'],
];

const output = [
  '#pragma once',
  '#include <Arduino.h>',
  '',
  '// Gerado por scripts/embed-web-assets.mjs. Edite as imagens em assets/.',
  ...assets.map(([symbol, relativePath]) =>
    `static const uint8_t ${symbol}[] PROGMEM = {\n${toArray(readFileSync(path.join(root, relativePath)))}\n};`
  ),
  '',
].join('\n');

writeFileSync(path.join(root, 'include/web_assets.h'), output);
