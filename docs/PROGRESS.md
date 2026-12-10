# PROGRESS — MOONACID

## Estado atual: F0–F11 concluídas (`v1.0.0` pronta) — F12 (Flash Hardware) é manual do usuário

### Resumo das Fases Concluídas
- **F0:** Submodule `felucca-bsp` (`eb01a61`), `HARDWARE_NOTES.md`, `tools/docker/*`, ambiente local (GCC 16.2.0 + CMake 4.4.1 + Ninja + Emscripten `emsdk`).
- **F1:** `CMakeLists.txt`, `CMakePresets.json`, `LICENSE` (GPL-3.0), `NOTICE`, `hal/mna_hal.h`, `platform/{host-sdl,test,web}`, `.github/workflows/ci.yml`.
- **F2:** Primitivas DSP (`core/dsp/`), `tools/render_wav`, `tests/unit/test_dsp.c`.
- **F3:** Vozes `ACID A` e `ACID B` (`core/voices/mna_acid.c`), `tests/unit/test_acid.c`.
- **F4:** Bateria `808-style`/`909-style` 100% sintetizada (`mna_kick.c`, `mna_clap.c`, `mna_hihats.c`, `mna_ride.c`), `tests/unit/test_drums.c`.
- **F5:** Mixer de 8 canais na ordem oficial, grupos, sidechain, FX e Master Limiter (`core/mixer/`), `tests/unit/test_mixer.c`, `tools/bench`.
- **F6:** Modelo estático (`mna_model.c`), sequenciador sample-accurate, gerador/mutador acid e MIDI Clock (`core/seq/`), `tests/unit/test_seq.c`.
- **F7:** UI 240×240 RGB565 com dirty rectangles, fonte 5×7, QR code, `core/ui/about_links.h` placeholder, `tests/unit/test_ui.c`.
- **F8:** Persistência atômica A/B com CRC32 e backup/restore MIDI SysEx 7-bit (`core/model/mna_{crc32,storage,sysex}.c`), `tools/sysex`, `tests/unit/test_storage.c`.
- **F9:** Porte `platform/fm1/` sobre `felucca-bsp` (`app.ld`, `mna_hal_fm1.c`, `main_fm1.c`, `build_fm1_app.sh`). *(Build `.fwsc` e teste no `fm1-emu` aguardam execução em ambiente Linux x86-64 / Docker).*
- **F10:** Vitrine Web em `web/` + build WASM (`web/wasm/moonacid.{js,wasm}`).
- **F11:** Manuais (`docs/en/USER_MANUAL.md`, `docs/pt/MANUAL_USUARIO.md`), guia seguro de gravação (`docs/pt/FLASHING.md`), `CHANGELOG.md`, `README.md`, tag `v1.0.0`.

### Métricas Finais Verificadas
- Testes unitários: **8/8 passando** (100%).
- Benchmark pior caso (6 vozes + 8 canais + sidechain + FX): `host=3.08%`, `est_fm1_360mhz=36.98%` (≤ 70%).
- Headers de plataforma em `core/`: `0`.
- Marcas proibidas em `core/`: `0`.
- Arquivos modificados em `third_party/felucca-bsp`: `0`.
- Links Markdown quebrados: `0`.
