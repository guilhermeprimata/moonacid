# Changelog

## [1.0.0] - 2026-12-10
### Added
- Portable C11 core (`mna_core`) isolated behind `hal/mna_hal.h`.
- Core DSP primitives: PolyBLEP oscillators, ZDF SVF & 4-pole diode-ladder filter (18/24 dB), exponential envelopes, white/pink noise, 2× oversampled saturation, parameter smoothers.
- Dual acid synthesizer voices (`ACID A`, `ACID B`) with accumulative accent sweep circuit, ~60 ms slide, dedicated overdrive, and optional extended parameters.
- 100% synthesized `808-style` / `909-style` drum voices (`Kick`, `Ride`, `Clap`, `Hihats` with mutual choke) — zero samples.
- 8-channel mixer (`Drums Group`, `Kick`, `Elsekick Group`, `Ride`, `Clap`, `Hihats`, `ACID A`, `ACID B`) with bus compressors, kick sidechain, synced Delay (`Tape` / `Ping-Pong`), lightweight 4×4 FDN Reverb, bipolar DJ Filter, Bitcrusher, and always-on Master Limiter.
- Sample-accurate 16/32-step sequencer with probability, Elektron-style conditions, swing, parameter locks, Song Chain, deterministic acid generator/mutator, and USB/TRS MIDI Clock I/O.
- 240×240 RGB565 UI with dirty rectangles, 5×7 font, QR generator on `ABOUT`, and `core/ui/about_links.h` placeholder.
- Atomic A/B flash persistence with CRC32 and 7-bit MIDI SysEx backup/restore.
- Platform backends for `host-sdl` (SDL2 / Win32), `test`, `web` (Emscripten WASM), and `fm1` (over `felucca-bsp` MPL-2.0).
- Web showcase (`web/`) with live WASM emulator, SysEx backup/restore, and WebMIDI flasher UI.
- English and Portuguese user manuals (`docs/en/USER_MANUAL.md`, `docs/pt/MANUAL_USUARIO.md`) and safe flashing guide (`docs/pt/FLASHING.md`).
