# MOONACID Firmware

> **Status:** Planning / Planejamento (v1.0 em definição — ainda sem código de firmware neste repositório).
> *(Nota: o repositório local pode residir em `c:\Moominix`, podendo ser renomeado para `moonacid` quando desejado.)*

---

## English

**MOONACID** is an open-source (GPL-3.0) acid groovebox firmware designed from the ground up in portable C11. Its primary target is the **M-VAVE FM-1** pocket synthesizer (built cleanly on top of [`felucca-bsp`](https://github.com/hugelton/felucca-bsp)), while keeping the DSP, sequencer, and data model hardware-agnostic via a strict Hardware Abstraction Layer (`hal/mna_hal.h`) for future ports (Electro-Smith Daisy, Synthstrom Deluge, desktop SDL2, and WebAssembly).

### Core Concept
- **2× Acid Bass voices** (`ACID A`, `ACID B`) with custom anti-aliased oscillators, zero-delay-feedback diode-ladder filter, faithful accent/slide behavior, and optional extended mods.
- **4× 100% synthesized drum pieces** (`Kick`, `Ride`, `Clap`, `Hihats`) — zero samples — each selectable between `808-style` and `909-style` synthesis models.
- **8-channel mixer architecture:**
  1. `Drums Group` (sums channels 2–6, bus compressor)
  2. `Kick`
  3. `Elsekick Group` (sums channels 4–6, bus compressor + kick sidechain)
  4. `Ride`
  5. `Clap`
  6. `Hihats` (closed/open with choke)
  7. `ACID A` (dedicated overdrive + kick sidechain)
  8. `ACID B` (dedicated overdrive + kick sidechain)
- **x0x-style sequencer:** 16/32 steps with per-track length, probability & step conditions, swing, parameter locks / motion recording, pattern banks + song chain, acid pattern generator/mutator, and USB/TRS MIDI Clock I/O.

> **Disclaimer:** This project is **not affiliated with, endorsed by, or associated with Roland Corporation or M-VAVE**. Any references to classic hardware ("808-style", "909-style", "x0x-style", "303-style") are purely descriptive.

---

## Português

O **MOONACID** é um firmware open-source (GPL-3.0) de groovebox acid criado do zero em C11 portável. O primeiro hardware-alvo é o **M-VAVE FM-1** (sobre o `felucca-bsp`), mantendo o núcleo de áudio, sequenciador e modelo de dados isolado por uma camada de abstração de hardware (`hal/mna_hal.h`).

### Documentação de Planejamento e Prompt Mestre
- [Arquitetura](docs/pt/ARQUITETURA.md) — camadas, HAL (`mna_hal.h`), grafo de áudio de 8 canais, modelo real-time, orçamento de CPU/RAM e layout alvo.
- [Boas Práticas](docs/pt/BOAS_PRATICAS.md) — 12 regras obrigatórias para áudio em tempo real, testes, licenças e segurança.
- [Roadmap](docs/pt/ROADMAP.md) — fases F0 a F12 com critérios de saída e dependências.
- [Ecossistema FM-1](docs/pt/ECOSSISTEMA_FM1.md) — chip JieLi `pi32v2`, toolchain Linux x86-64 via Docker/WSL2, `felucca-bsp`, `fm1-emu` e diferenciação.
- [Questões Legais e Licenças](docs/pt/LEGAL.md) — GPL-3.0, MPL-2.0, marcas e política de referência sem cópia.
- [**MASTER_PROMPT.md**](docs/MASTER_PROMPT.md) — prompt mestre completo para execução autônoma via `/goal`.

> **Aviso:** Este projeto **não tem afiliação com a Roland Corporation nem com a M-VAVE**.
