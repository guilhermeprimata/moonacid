# MOONACID Firmware v1.0.0 — User Manual

> **Disclaimer:** MOONACID is an independent open-source project (GPL-3.0) and is **not affiliated with, endorsed by, or associated with Roland Corporation or M-VAVE**. References to `808-style`, `909-style`, or `x0x-style` are purely descriptive.

---

## 1. Architecture Overview

MOONACID is an 8-channel acid groovebox firmware built around two monophonic acid bass voices and four 100% synthesized drum pieces (zero samples):

1. `Drums Group` — sums channels 2–6 with bus compression
2. `Kick` — synthesized `808-style` (bridged-T) or `909-style` (pitch sweep + click)
3. `Elsekick Group` — sums channels 4–6 with bus compression + kick sidechain
4. `Ride` — synthesized `909-style` / `808-style` metallic cymbal
5. `Clap` — multi-burst filtered noise (`808-style` / `909-style`)
6. `Hihats` — closed & open with mutual choke (`808-style` / `909-style`)
7. `ACID A` — PolyBLEP saw/square, 18/24 dB ZDF diode-ladder filter, sweep accent, ~60 ms slide, dedicated 2× overdrive, kick sidechain
8. `ACID B` — independent second acid voice with identical features

## 2. Controls & Pages ("Performance First")

- **27 Note Keys:** Act as the 16 x0x-style steps of the selected track (`1..16` / `17..32`), or live acid keyboard in Note Mode.
- **Encoders 0–3:** Edit the active page parameters.
- **Encoder 4:** Direct **Cutoff** control of the active ACID voice (`ACID A` or `ACID B`).
- **Encoder 5:** Direct **Master DJ Filter** (`< 50%` LP, `50%` bypass, `> 50%` HP).
- **Encoder 6:** Page / cursor navigation.

### Pages
- `STEPS` — 16/32 step grid, accent, slide, probability, Elektron-style conditions (`1:2`, `FILL`, `PRE`, `!PRE`, `FIRST`).
- `VOICE` — `ACID A/B` filter/envelope/overdrive/extended params, or drum `808-style` / `909-style` selector.
- `MIXER` — all 8 channels in fixed order, volume, pan, mute/solo, drive, delay/reverb sends, kick sidechain.
- `FX` — synced Delay (`Tape` / `Ping-Pong`), lightweight FDN Reverb, DJ Filter, Bitcrusher, Master Comp & Limiter.
- `SONG` — pattern banks, Song Chain, and deterministic Acid Generator / Mutator.
- `GLOBAL` — BPM, global swing, USB/TRS MIDI Clock IN/OUT, flash save/load.
- `ABOUT` — firmware version, license info, and QR code.

## 3. Backup & Restore

Projects are stored atomically in dual A/B flash slots protected by CRC32. You can also export and restore full projects as 7-bit MIDI SysEx (`.syx`) using the companion page in `web/index.html` or `tools/sysex/sysex_tool`.
