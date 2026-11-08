#pragma once

#include <Arduino.h>

// ============================================================================
// AGREGADOR DE PÁGINAS WEB
//
// Este arquivo foi refatorado: o conteúdo original foi dividido em arquivos
// menores dentro de include/web/pages/ para facilitar manutenção.
// Todos os símbolos (PAGE_INDEX, PAGE_INDEX_ENG_LINK, PAGE_INDEX_FIM,
// PAGE_TESTE) continuam disponíveis através dos headers incluídos abaixo.
// ============================================================================

// Links e fim de página (PAGE_INDEX_ENG_LINK, PAGE_INDEX_FIM)
#include "web/pages/page_links.h"

// Página principal (PAGE_INDEX)
#include "web/pages/page_home.h"

// Página de engenharia/teste (PAGE_TESTE — apenas FIRMWARE_ENGENHARIA)
#include "web/pages/page_engineering.h"
