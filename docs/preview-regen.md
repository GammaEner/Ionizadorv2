# Regeneração dos Previews — Fluxo de Trabalho

Fontes da verdade:
- **Páginas**: `include/web_pages.h` (`PAGE_INDEX`, `PAGE_INDEX_ENG_LINK`, `PAGE_INDEX_FIM`, `PAGE_TESTE`)
- **Mock fetch**: `mock/fetch-mock.js` (nunca vai para o `.h`!)

## Regra de fluxo

| Situação | Ação |
|---|---|
| Iterando na UI (layout, CSS, textos, JS) | Editar **direto** em `index.html` / `engenharia.html` (rápido, diff pequeno, mock já ativo) |
| UI finalizada / validada | **Push**: copiar a página de volta para `web_pages.h` **sem o bloco do mock** |
| `.h` mudou (fonte) | **Pull**: rodar `node scripts/regen-previews.mjs` |

⚠️ Nunca faça os dois sentidos pendentes ao mesmo tempo — antes de regenerar,
garanta que as edições dos previews já foram incorporadas ao `.h` (ou serão perdidas).

## Regenerar

```bash
node scripts/regen-previews.mjs
```

O script extrai os 4 blocos `rawliteral` do `.h`, injeta o mock (de
`mock/fetch-mock.js`) como `<script>` **irmão** após o último `</script>` de
cada página e valida estrutura (DOCTYPE, `</html>`, balanceamento de scripts,
sem `rawliteral` residual, sem scripts aninhados).

## Prompt pronto (para o agente)

```
Regenere os previews: rode node scripts/regen-previews.mjs e confirme a
saída OK das duas páginas. Se houver erro, corrija scripts/regen-previews.mjs.
```

Variações:
- Mudou o mock também → troque `mock/fetch-mock.js` e rode o mesmo comando.
- Mudou o firmware (.h) mas os previews têm edições não sincronizadas →
  "sincronize as edições dos previews para o web_pages.h (sem o mock), depois rode scripts/regen-previews.mjs".

## Pegadinhas conhecidas (se fizer manualmente, sem o script)

- `web_pages.h` tem ~130 KB: leitura em blocos de ~50 KB (truncamento em linha
  parcial; `offset` é 1-indexado e precisa descontar a sobreposição).
- `grep` falha nestes arquivos grandes — usar busca por índice (`indexOf`).
- Mock como script irmão, **nunca aninhado** dentro do `<script>` da página.
- A interface de usuário comum usa `/api/cobre/*` (não `/api/eng/cobre`).
