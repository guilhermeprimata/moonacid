# PROGRESS — MOONACID

## Estado atual: F2 concluída -> Iniciando F3 (Vozes ACID A e B)

### Concluído
- **F0:** Submodule `felucca-bsp` (`eb01a61`), `HARDWARE_NOTES.md`, `tools/docker/*`, ambiente local (GCC 16.2.0 + CMake 4.4.1 + Ninja + Emscripten `emsdk`).
- **F1:** `CMakeLists.txt`, `CMakePresets.json` (`host`, `test`, `web`), `LICENSE` (GPL-3.0), `NOTICE`, `hal/mna_hal.h`, `core/include/mna/*`, `platform/{host-sdl,test,web}`, `third_party/mna_test`, `.github/workflows/ci.yml`. Builds `host`, `test` e `web` verdes.
- **F2:** Primitivas DSP em `core/dsp/` (`mna_osc`, `mna_filter`, `mna_env`, `mna_noise`, `mna_sat`, `mna_smooth`, `mna_dsp_math`), `tools/render_wav`, `tests/unit/test_dsp.c`. Todos os testes verdes; `out/renders/f2_dsp_test.wav` gerado (88236 frames @ 44118 Hz).

### Métricas
- Testes unitários: `test_spsc`, `test_dsp` (100% passando).
- Zero headers de plataforma em `core/`.
