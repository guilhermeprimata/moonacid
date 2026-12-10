# PROGRESS — MOONACID

## Estado atual: F7 concluída -> Iniciando F8 (Persistência e Backup SysEx)

### Concluído
- **F0–F6:** Toolchain, HAL, CI, DSP base, vozes ACID A/B, bateria 808/909-style, mixer 8ch + FX, sequenciador sample-accurate.
- **F7:** Interface 240×240 RGB565 com dirty rectangles (`mna_gfx.c`, `mna_font.c`, `mna_qr.c`, `mna_ui.c`), placeholder `core/ui/about_links.h`, todas as páginas (`SPLASH`, `STEPS`, `VOICE`, `MIXER`, `FX`, `SONG`, `GLOBAL`, `ABOUT`), `tests/unit/test_ui.c`.

### Métricas
- Testes unitários: 7/7 passando.
- Benchmark pior caso: `est_fm1_360mhz=34.63%` (meta ≤ 70%).
