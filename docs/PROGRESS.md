# PROGRESS — MOONACID

## Estado atual: F10 concluída -> Iniciando F11 (Documentação e Release v1.0.0)

### Concluído
- **F0–F9:** Toolchain local, HAL, CI, DSP base, vozes ACID A/B, bateria 808/909-style, mixer 8ch + FX, sequenciador sample-accurate, UI 240×240, persistência A/B + SysEx, `platform/fm1/`.
- **F10:** Vitrine web em `web/` (`index.html`, `style.css`, `app.js`), `platform/web/main_web.c` exportando controles e SysEx para WASM; build Emscripten gerou `web/wasm/moonacid.js` (149 KB) e `web/wasm/moonacid.wasm` (690 KB).

### Métricas
- Testes unitários: 8/8 passando.
- Benchmark pior caso: `est_fm1_360mhz=34.63%` (meta ≤ 70%).
- Submodule `felucca-bsp`: intacto (`eb01a61`).
