# MOONACID Firmware v1.0.0

Open-source (**GPL-3.0**) acid groovebox firmware built from scratch in portable C11 for the **M-VAVE FM-1** (on top of [`felucca-bsp`](https://github.com/hugelton/felucca-bsp)) and future hardware targets via `hal/mna_hal.h`.

*(Local folder `c:\Moominix` may be renamed to `moonacid` freely.)*

---

## Features
- **8-Channel Mixer (Fixed Order):** `1: Drums Group` · `2: Kick` · `3: Elsekick Group` · `4: Ride` · `5: Clap` · `6: Hihats` · `7: ACID A` · `8: ACID B`
- **2× Acid Voices (`ACID A/B`):** PolyBLEP saw/square, 18/24 dB ZDF diode-ladder filter, accumulative accent sweep, ~60 ms RC slide, 2× oversampled overdrive, optional extended mode.
- **4× 100% Synthesized Drum Voices (Zero Samples):** `Kick`, `Ride`, `Clap`, `Hihats` (with open/closed choke), each switchable between `808-style` and `909-style`.
- **Effects & Dynamics:** Group bus compressors + Kick sidechain ducking, BPM-synced Delay (`Tape` / `Ping-Pong`), lightweight FDN Reverb, bipolar DJ Filter, Bitcrusher, Master Compressor + always-active Limiter.
- **Sample-Accurate Sequencer:** 16/32 steps, per-track length, probability, Elektron-style conditions, global/track swing, parameter locks, Song Chain, deterministic Acid Generator/Mutator, USB/TRS MIDI Clock I/O.
- **Safe Storage & Web Showcase:** Atomic A/B flash slots with CRC32, 7-bit MIDI SysEx backup/restore, and a browser-based WASM emulator + WebMIDI installer in `web/`.

## Quick Build (Host & WebAssembly)
```powershell
# Host simulator & unit tests
cmake --preset host
cmake --build --preset host
ctest --preset host --output-on-failure

# WebAssembly showcase (requires Emscripten SDK)
cmake --preset web
cmake --build --preset web
```

## Documentation
- **English:** [User Manual](docs/en/USER_MANUAL.md) · [Changelog](CHANGELOG.md)
- **Português:** [Manual do Usuário](docs/pt/MANUAL_USUARIO.md) · [Guia Seguro de Flash (F12)](docs/pt/FLASHING.md) · [Arquitetura](docs/pt/ARQUITETURA.md) · [Boas Práticas](docs/pt/BOAS_PRATICAS.md) · [Roadmap](docs/pt/ROADMAP.md) · [Hardware Notes](docs/pt/HARDWARE_NOTES.md) · [Questões Legais](docs/pt/LEGAL.md)

> **Disclaimer:** MOONACID is an independent open-source project and is **not affiliated with, endorsed by, or associated with Roland Corporation or M-VAVE**.
