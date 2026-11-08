# Regeneração dos Previews — Fluxo de Trabalho

Fontes da verdade:
- **Páginas**: `include/web/pages/` (`page_home.h`, `page_engineering.h`, `page_links.h`)
- **Componentes**: `include/web/pages/components/` (CSS, JS e sprite `icons.h`)
- **Mock fetch**: `mock/fetch-mock.js` (nunca vai para o `.h`!)

## Regra de fluxo

| Situação | Ação |
|---|---|
| Iterando na UI (layout, CSS, textos, JS) | Editar **direto** em `index.html` / `engenharia.html` (rápido, diff pequeno, mock já ativo) |
| UI finalizada / validada | **Push**: copiar as mudanças para os headers correspondentes em `include/web/pages/` **sem o bloco do mock** |
| `.h` mudou (fonte) | **Pull**: rodar `node scripts/regen-previews.mjs` |

⚠️ Nunca faça os dois sentidos pendentes ao mesmo tempo — antes de regenerar,
garanta que as edições dos previews já foram incorporadas ao `.h` (ou serão perdidas).

## Regenerar

```bash
node scripts/regen-previews.mjs
```

O script extrai os blocos `rawliteral` dos headers fonte, inclui o sprite Tabler
dentro do `<body>` de cada página e injeta o mock (de
`mock/fetch-mock.js`) como `<script>` **irmão** após o último `</script>` de
cada página e valida estrutura (DOCTYPE, `</html>`, balanceamento de scripts,
sem `rawliteral` residual, sem scripts aninhados e referências SVG resolvidas).
Falhas de validação encerram o processo com erro antes de gravar os arquivos.

Para validar sem atualizar `index.html` / `engenharia.html`, execute:

```bash
node scripts/regen-previews.mjs --check
```

## Prompt pronto (para o agente)

```
Regenere os previews: rode node scripts/regen-previews.mjs e confirme a
saída OK das duas páginas. Se houver erro, corrija scripts/regen-previews.mjs.
```

Variações:
- Mudou o mock também → troque `mock/fetch-mock.js` e rode o mesmo comando.
- Mudou o firmware (.h) mas os previews têm edições não sincronizadas →
  "sincronize as edições dos previews para os headers correspondentes em `include/web/pages/` (sem o mock), depois rode scripts/regen-previews.mjs".

## Pegadinhas conhecidas (se fizer manualmente, sem o script)

- As páginas fonte são divididas entre `page_home.h` e `page_engineering.h`:
  leia os headers relevantes antes de sincronizar mudanças.
- `grep` falha nestes arquivos grandes — usar busca por índice (`indexOf`).
- Mock como script irmão, **nunca aninhado** dentro do `<script>` da página.
- A interface de usuário comum usa `/api/cobre/*` (não `/api/eng/cobre`).
