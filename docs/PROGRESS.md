# PROGRESS — MOONACID

## Estado atual: F9 implementada (build FM-1 aguarda container Linux x86-64) -> Iniciando F10 (Vitrine Web)

### Concluído
- **F0–F8:** Toolchain local, HAL, CI, DSP base, vozes ACID A/B, bateria 808/909-style, mixer 8ch + FX, sequenciador sample-accurate, UI 240×240, persistência A/B + SysEx.
- **F9:** Implementado `platform/fm1/` (`app.ld`, `mna_hal_fm1.c`, `main_fm1.c`, `build_fm1_app.sh`) sobre `third_party/felucca-bsp` (zero modificações no submodule).
  - Nota: Compilação cruzada `.fwsc` e execução no `fm1-emu` aguardam ambiente Docker/WSL2 Linux x86-64 (indisponível neste host Windows).

### Métricas
- Testes unitários: 8/8 passando.
- Benchmark pior caso: `est_fm1_360mhz=34.63%` (meta ≤ 70%).
- Submodule `felucca-bsp`: intacto (`eb01a61`).
