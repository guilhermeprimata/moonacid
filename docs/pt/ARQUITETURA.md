# Arquitetura — MOONACID Firmware

> **Idioma:** planejamento em português; identificadores de código, APIs e strings de UI do produto em inglês, usando o prefixo `mna_`.

---

## 1. Visão em Camadas e Regra de Ouro

O **MOONACID** separa completamente o núcleo musical/DSP do hardware específico por meio de uma única interface em C11 (`hal/mna_hal.h`).

```mermaid
flowchart TD
    subgraph CORE["mna_core (C11 puro, portável, zero I/O direto)"]
        DSP["dsp/ (osc PolyBLEP, ZDF, env, noise, sat, smoothers)"]
        VOX["voices/ (ACID A/B, Kick, Clap, Hihats, Ride 808/909)"]
        MIX["mixer/ (8 canais, grupos, sidechain, sends, master)"]
        SEQ["seq/ (patterns, p-locks, condições, swing, song, acidgen)"]
        MODEL["model/ (Project, Bank, Pattern, Track, Step + CRC32)"]
        UIL["ui/ (páginas, renderer RGB565, input mapping, About/QR)"]
    end

    HAL["hal/mna_hal.h — interface única de hardware"]

    CORE --> HAL
    HAL --> P1["platform/host-sdl (simulador desktop SDL2)"]
    HAL --> P2["platform/web (Emscripten / WASM)"]
    HAL --> P3["platform/fm1 (sobre felucca-bsp, MPL-2.0)"]
    HAL --> P4["platform/test (render offline WAV + testes unitários)"]
    HAL -.futuro.-> P5["platform/daisy, platform/deluge..."]
```

### Regra de Ouro da Portabilidade
- `core/` (`mna_core`) **não pode incluir nenhum header de sistema operacional, SDK ou placa** (`<windows.h>`, `SDL2`, headers do `felucca-bsp`, `<emscripten.h>`, etc.).
- Todo acesso a áudio, display, botões/encoders, MIDI, relógio, armazenamento não-volátil e medição de ciclos passa **exclusivamente** por `hal/mna_hal.h`.
- Cada plataforma alvo implementa `mna_hal.h` dentro de `platform/<alvo>/`.

---

## 2. Interface da HAL (`hal/mna_hal.h`)

Abaixo está a proposta de contrato C11 para a HAL. As assinaturas exatas serão validadas na F0/F1 após inspecionar as capacidades reais do `felucca-bsp`.

```c
#ifndef MNA_HAL_H
#define MNA_HAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* --- Audio --- */
typedef void (*mna_audio_cb_t)(float *out_lr, uint32_t frames, void *user);

bool     mna_hal_audio_start(mna_audio_cb_t cb, uint32_t sample_rate,
                             uint32_t block_size, void *user);
void     mna_hal_audio_stop(void);
uint32_t mna_hal_audio_sample_rate(void);

/* --- Input (teclas, encoders, rodas) --- */
typedef enum {
    MNA_EVT_KEY_DOWN = 1,
    MNA_EVT_KEY_UP,
    MNA_EVT_ENC_DELTA,
    MNA_EVT_WHEEL_MOD,
    MNA_EVT_WHEEL_PITCH
} mna_input_type_t;

typedef struct {
    mna_input_type_t type;
    uint16_t         code;   /* indice da tecla/encoder ou canal */
    int16_t          value;  /* delta do encoder ou valor 0..4095 / -2048..2047 */
    uint32_t         time_us;
} mna_input_event_t;

bool mna_hal_input_poll(mna_input_event_t *out_evt);
void mna_hal_led_set(uint16_t led_id, uint8_t r, uint8_t g, uint8_t b);

/* --- Display (240x240 RGB565) --- */
#define MNA_DISP_W 240
#define MNA_DISP_H 240

uint16_t *mna_hal_display_framebuffer(void);
void      mna_hal_display_flush_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h);

/* --- MIDI (USB + TRS) --- */
typedef enum {
    MNA_MIDI_USB = 0,
    MNA_MIDI_TRS = 1
} mna_midi_port_t;

bool   mna_hal_midi_send(mna_midi_port_t port, const uint8_t *data, size_t len);
size_t mna_hal_midi_recv(mna_midi_port_t port, uint8_t *buf, size_t max_len);

/* --- Storage (setores na flash / arquivo no host) --- */
size_t mna_hal_storage_sector_size(void);
size_t mna_hal_storage_slot_count(void);
bool   mna_hal_storage_read(uint32_t slot, uint32_t offset, void *dst, size_t len);
bool   mna_hal_storage_erase_slot(uint32_t slot);
bool   mna_hal_storage_write(uint32_t slot, uint32_t offset, const void *src, size_t len);

/* --- Tempo e telemetria de CPU --- */
uint32_t mna_hal_time_us(void);
uint32_t mna_hal_cycles_now(void);
uint8_t  mna_hal_cpu_load_pct(void); /* 0..100+ */

#ifdef __cplusplus
}
#endif

#endif /* MNA_HAL_H */
```

---

## 3. Grafo de Áudio (8 Canais)

Ordem fixa dos canais no mixer do MOONACID:
1. **Drums Group** (barramento que soma os canais 2 a 6)
2. **Kick** (808-style / 909-style sintetizado)
3. **Elsekick Group** (barramento que soma os canais 4 a 6)
4. **Ride** (808-style / 909-style sintetizado)
5. **Clap** (808-style / 909-style sintetizado)
6. **Hihats** (closed/open com choke, 808-style / 909-style sintetizado)
7. **ACID A** (voz monofônica estilo 303 com overdrive dedicado)
8. **ACID B** (voz monofônica estilo 303 com overdrive dedicado)

```mermaid
flowchart LR
    K["2: Kick (808/909 synth)"] --> DG
    R["4: Ride (808/909 synth)"] --> EG
    C["5: Clap (808/909 synth)"] --> EG
    H["6: Hihats (closed/open + choke)"] --> EG

    EG["3: Elsekick Group (bus comp)"] --> DG
    DG["1: Drums Group (bus comp)"] --> M

    A["7: ACID A (synth + overdrive)"] --> M
    B["8: ACID B (synth + overdrive)"] --> M

    K -. "sidechain env" .-> EG
    K -. "sidechain env" .-> A
    K -. "sidechain env" .-> B

    DG -. "sends" .-> SENDS
    A -. "sends" .-> SENDS
    B -. "sends" .-> SENDS
    SENDS["Sends: Delay sync + Reverb leve"] --> M

    M["Master: DJ Filter (LP/HP) -> Bitcrusher -> Comp/Limiter"] --> OUT["DAC / USB Audio"]
```

### Channel Strip (todos os 8 canais)
Cada um dos 8 canais (fontes e grupos) dispõe de:
- **Volume** (com smoothing por amostra/bloco)
- **Pan** (equal-power ou linear aproximado, aplicável nos canais estéreo/mono→estéreo)
- **Mute / Solo** (com lógica de grupo consistente)
- **Drive / Saturação** suave por canal
- **Send Delay** e **Send Reverb** (níveis independentes)

O **Limiter** no Master permanece **sempre ativo** no final da cadeia como proteção contra clipping digital e picos de ressonância extrema do filtro diode-ladder.

---

## 4. Modelo Real-Time e Comunicação Entre Tarefas

```mermaid
sequenceDiagram
    participant DMA as "Audio DMA (Codec IRQ)"
    participant AUD as "Audio Thread / Core 1 (Max Priority)"
    participant SEQ as "Sequencer Engine (Sample-Accurate)"
    participant UI as "UI & Input Task (Low Priority)"
    participant FL as "Flash / USB SysEx Task"

    DMA->>AUD: "Half-buffer IRQ (ping-pong, 64 frames)"
    AUD->>UI: "Consome comandos na fila SPSC lock-free"
    AUD->>SEQ: "Avanca clock por N frames (sample-accurate)"
    SEQ-->>AUD: "Dispara eventos (note, accent, slide, p-lock)"
    AUD->>AUD: "Render: Vozes -> Mixer/Grupos -> Sends -> Master"
    AUD->>DMA: "Entrega 64 frames estereo"
    AUD->>UI: "Publica snapshot (step atual, picos, CPU%)"
    UI->>FL: "Solicita save/load ou dump SysEx (fora do audio)"
```

### Regras de Concorrência
- **Fila SPSC (Single-Producer, Single-Consumer) lock-free** com barreiras atômicas para enviar comandos da UI/MIDI para o áudio (mudança de parâmetro, troca de padrão, edição de step, start/stop).
- **Snapshot atômico ou double-buffer** do áudio para a UI ler posição do playhead, medidores de pico e carga de CPU sem mutex.
- **Persistência em flash** acontece fora do callback de áudio; no hardware FM-1, se o XIP da flash pausar durante erase/write, o firmware entra em estado seguro (silencia/pausa áudio durante gravação de slot ou usa escrita em setores suportada pelo `felucca-bsp`).

---

## 5. Modelo de Dados (`core/model/`)

Hierarquia estática, sem alocação dinâmica:

```
Project (versão, BPM, swing global, master FX, routing sidechain, kit 808/909)
 └─ Bank [0..N-1]
     └─ Pattern [0..15]
         ├─ SongChain (lista ordenada de padrões + repetições)
         └─ Track [6 pistas de fonte: Kick, Ride, Clap, Hihats, ACID A, ACID B]
             ├─ length (1..32 steps), track_swing, clock_div
             ├─ mixer_state (para todos os 8 canais no padrão ou no projeto)
             └─ Step [0..31]
                 ├─ active (gate), note (MIDI 0..127), accent, slide, tie
                 ├─ hat_open (para Hihats)
                 ├─ probability (0..100%), condition (ALWAYS, 1:2, 2:2, 1:4, FILL, PRE, !PRE...)
                 └─ p_locks [lista fixa por step, ex.: até 4 params gravados por motion/p-lock]
```

Todas as structs têm tamanho fixo conhecido em tempo de compilação (`_Static_assert` no `sizeof`), garantindo **zero `malloc`** e serialização direta com header (`magic` + `format_version` + `payload_size` + `crc32`).

---

## 6. Orçamento de CPU e Memória

Alvo de referência do FM-1 (a confirmar na F0 em `docs/pt/HARDWARE_NOTES.md`):
- **Clock:** ~240 MHz (`pi32v2`, dual-core experimental no `felucca-bsp`)
- **Taxa de amostragem:** ~44.100 Hz (ou 44.118 Hz conforme divisor de PLL do chip)
- **Bloco DMA:** 64 frames ≈ **1,45 ms** por bloco
- **Orçamento bruto:** ~348.000 ciclos por bloco ≈ **~5.440 ciclos por frame estéreo**
- **Meta de projeto:** **≤ 70 % de carga no pior caso** (todas as 6 vozes soando juntas + grupos + sidechain + delay + reverb + DJ filter + bitcrusher + master comp/limiter), ou seja, **≤ ~3.800 ciclos/frame**.

### Estratégia para Caber no Orçamento
1. **Dual-core no FM-1 (se estável na F0/F9):** Core 1 dedicado exclusivamente ao loop de áudio + sequenciador; Core 0 com UI, USB, BLE e flash.
2. **Float32 se houver FPU de hardware** (confirmar na F0). Caso a F0 revele ausência de FPU ou float lento no `pi32v2`, adaptar as primitivas críticas de `dsp/` para ponto fixo `Q1.31` / `Q15` mantendo a mesma API pública.
3. **Tabelas e aproximações rápidas** para `tanh`/`exp`/`sin` onde necessário, testadas contra referência em float64 nos testes unitários.
4. **Oversampling 2× seletivo:** apenas no overdrive das 303 e nos pontos não lineares em que a análise de aliasing exigir.

---

## 7. Mapeamento de Interface ("Performance First")

> [!IMPORTANT]
> As fontes da comunidade divergem sobre a quantidade exata de encoders e botões do FM-1 (algumas citam 2 encoders, outras citam 4 encoders de parâmetro + Select + Presets, além de 27 teclas de silicone e rodas de pitch/mod). A **Fase 0** confirmará o hardware real no código do `felucca-bsp`, e o mapa fino de teclas/encoders será fechado antes da Fase 7.

Conceito base da UI no display **240×240 RGB565**:
- **Splash Screen** na inicialização com identidade visual do **MOONACID**.
- **Teclas frontais:** funcionam prioritariamente como os **16 steps** do canal selecionado (página `1..16` / `17..32`), com feedback visual na tela (e LEDs se existirem). Modos secundários permitem tocar notas ao vivo nas `ACID A/B` ou disparar mutes dos 8 canais.
- **Encoders (7 no hardware):** 4 encoders principais mapeados dinamicamente aos parâmetros da página ativa; **1 encoder dedicado ao Cutoff da voz ACID ativa** e **1 encoder dedicado ao Filtro DJ (LP/HP)** (substituindo as rodas Mod/Pitch ausentes no FM-1); 1 encoder de seleção/navegação de páginas e bancos.
- **Potenciômetro MASTER:** controle de volume analógico/digital conforme leitura ADC (`fm1_an.master`).
- **Páginas principais:**
  1. `STEPS` — grade de 16/32 steps, nota/oitava/accent/slide/tie/condição do step selecionado
  2. `VOICE` — parâmetros do canal atual (ACID A/B ou peça 808/909)
  3. `MIXER` — os 8 canais na ordem oficial (`1:Drums`, `2:Kick`, `3:Elsekick`, `4:Ride`, `5:Clap`, `6:Hats`, `7:AcidA`, `8:AcidB`) com barras de nível, mute/solo e sidechain
  4. `FX` — sends (Delay/Reverb), DJ Filter, Bitcrusher, Master Comp/Limiter
  5. `SONG` — bancos, padrão ativo, Song Chain, gerador/mutador acid
  6. `GLOBAL` — MIDI clock (USB/TRS in/out), swing global, brilho, salvar/carregar
  7. `ABOUT` — versão do firmware, créditos de licença e **QR Code + URLs** lidos de `core/ui/about_links.h` (placeholder até definição final)

---

## 8. Layout Alvo do Repositório

```text
c:\Moominix\                    (repositório moonacid)
├─ CMakeLists.txt
├─ CMakePresets.json            (host, test, web)
├─ LICENSE                      (GPL-3.0 oficial)
├─ NOTICE                       (atribuições: felucca-bsp MPL-2.0, etc.)
├─ README.md
├─ core/                        (mna_core — C11 puro, zero headers de plataforma)
│  ├─ include/mna/              (headers públicos do core)
│  ├─ dsp/
│  ├─ voices/
│  ├─ mixer/
│  ├─ seq/
│  ├─ model/
│  └─ ui/
│     └─ about_links.h          (TODO placeholder para links/QR do usuário)
├─ hal/
│  └─ mna_hal.h
├─ platform/
│  ├─ host-sdl/
│  ├─ web/
│  ├─ fm1/
│  └─ test/
├─ third_party/
│  └─ felucca-bsp/              (git submodule pinado, não modificado)
├─ tools/
│  ├─ render_wav/
│  ├─ bench/
│  ├─ sysex/
│  └─ docker/                   (Dockerfile + build_fm1.sh)
├─ web/                         (vitrine GitHub Pages: emulador WASM, instalador WebMIDI, backup SysEx)
├─ tests/
│  ├─ unit/
│  ├─ patterns/
│  └─ golden/
└─ docs/
   ├─ MASTER_PROMPT.md
   ├─ PROGRESS.md
   ├─ pt/                       (planejamento + manual PT)
   └─ en/                       (manual EN)
```
