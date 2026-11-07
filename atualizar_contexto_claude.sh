#!/bin/bash
# atualizar_contexto_claude.sh
# Regenera o arquivo CONTEXTO_CLAUDE.md com a estrutura atual do projeto.
# Rode dentro da pasta raiz do projeto (V403):  ./atualizar_contexto_claude.sh

set -e

RAIZ="$(pwd)"
SAIDA="$RAIZ/CONTEXTO_CLAUDE.md"
DATA="$(date '+%d/%m/%Y %H:%M')"

# Arquivos que serão copiados na íntegra (se existirem)
ARQUIVOS_INTEIROS=(
    "platformio.ini"
    ".gitignore"
    "include/config.h"
    "include/estado.h"
    "src/main.cpp"
    "docs/arquitetura.md"
    "docs/arquitetura-software.md"
)

# Pastas para listar árvore
PASTAS_ARVORE="include src docs scripts mock"

echo "[atualizar_contexto_claude] Gerando $SAIDA ..."

{
    echo "# CONTEXTO PARA CLAUDE — Projeto Ionizador Smart V1 (ESP32 / PlatformIO)"
    echo ""
    echo "> Gerado automaticamente em: $DATA"
    echo "> Copie e cole este conteúdo no Claude para analisar o projeto."
    echo ""
    echo "---"
    echo ""
    echo "## 1. Visão geral"
    echo ""
    echo "- **Produto:** Ionizador Smart V1 — firmware de controle de ionização de piscina."
    echo "- **MCU:** ESP32 DevKit 38 pinos (Arduino-ESP32 core 3.x via PlatformIO)."
    echo "- **Plataforma:** PlatformIO (\`platformio.ini\`), framework Arduino."
    echo "- **Linguagem:** C++."
    echo "- **Pasta raiz:** \`$RAIZ\`"
    echo ""
    echo "---"
    echo ""
    echo "## 2. Estrutura de pastas (árvore)"
    echo ""
    echo "\`\`\`"
    echo "V403/"
    for p in $PASTAS_ARVORE; do
        if [ -d "$RAIZ/$p" ]; then
            echo "├── $p/"
            ls -1 "$RAIZ/$p" | sed 's/^/│   ├── /'
        fi
    done
    echo "└── CONTEXTO_CLAUDE.md (gerado)"
    echo "\`\`\`"
    echo ""
    echo "---"
    echo ""
    echo "## 3. Arquivos-chave (conteúdo na íntegra)"
    echo ""

    for f in "${ARQUIVOS_INTEIROS[@]}"; do
        CAMINHO="$RAIZ/$f"
        if [ -f "$CAMINHO" ]; then
            echo "### $f"
            echo ""
            echo "\`\`\`"
            cat "$CAMINHO"
            echo "\`\`\`"
            echo ""
        else
            echo "### $f"
            echo ""
            echo "*(arquivo não encontrado)*"
            echo ""
        fi
    done

    echo "---"
    echo ""
    echo "## 4. Como usar com o Claude"
    echo ""
    echo "1. Cole este conteúdo numa nova conversa no Claude."
    echo "2. Peça a análise desejada (segurança, refatoração, correção de bug, documentação, etc)."
    echo "3. Se precisar de mais módulos, forneça o nome do arquivo (ex.: \`src/protecoes.cpp\`)."
    echo ""
    echo "---"
    echo ""
    echo "## 5. Atualizar este arquivo"
    echo ""
    echo "Rode novamente: \`./atualizar_contexto_claude.sh\`"

} > "$SAIDA"

echo "[atualizar_contexto_claude] Pronto: $SAIDA"
