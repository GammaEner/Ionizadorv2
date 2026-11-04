// ============================================================================
// IONIZADOR SMART V1 — CÓDIGOS-FONTE EMBUTIDOS (SEMPRE SINCRONIZADOS)
// Os conteúdos são lidos diretamente dos arquivos REAIS do projeto via Vite
// (`?raw`), eliminando a cópia manual que ficava desatualizada em relação a
// src/main.cpp, include/config.h e include/web_pages.h.
// ============================================================================

import platformioIni from '../platformio.ini?raw';
import configH from '../include/config.h?raw';
import webPagesH from '../include/web_pages.h?raw';
import mainCpp from './main.cpp?raw';

export const PLATFORMIO_INI_CODE: string = platformioIni;
export const CONFIG_H_CODE: string = configH;
export const WEB_PAGES_H_CODE: string = webPagesH;
export const MAIN_CPP_CODE: string = mainCpp;
