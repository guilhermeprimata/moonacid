# PROGRESS — MOONACID

## Estado atual: F3 concluída -> Iniciando F4 (Bateria 808-style / 909-style 100% sintetizada)

### Concluído
- **F0:** Submodule `felucca-bsp` (`eb01a61`), `HARDWARE_NOTES.md`, `tools/docker/*`, ambiente local (GCC 16.2.0 + CMake 4.4.1 + Ninja + Emscripten `emsdk`).
- **F1:** `CMakeLists.txt`, `CMakePresets.json` (`host`, `test`, `web`), `LICENSE` (GPL-3.0), `NOTICE`, `hal/mna_hal.h`, `core/include/mna/*`, `platform/{host-sdl,test,web}`, `third_party/mna_test`, `.github/workflows/ci.yml`.
- **F2:** Primitivas DSP em `core/dsp/`, `tools/render_wav`, `tests/unit/test_dsp.c`.
- **F3:** Vozes `ACID A` e `ACID B` (`core/include/mna/acid.h`, `core/voices/mna_acid.c`), `tests/unit/test_acid.c`, `tests/patterns/acid_demo.json`, `tools/bench/bench_main.c`. Renders `out/renders/f3_acid_demo.wav` e `f3_acid_devilfish.wav` gerados.

### Métricas
- Testes unitários: `test_spsc`, `test_dsp`, `test_acid` (100% passando).
- Benchmark preliminar (2× ACID): host=0.93%, est_fm1_360mhz=11.20% (limite ≤ 70%).
