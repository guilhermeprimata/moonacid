# Handoff Técnico — Desenvolvimento de Firmware Customizado para M-VAVE FM-1

> **Objetivo deste documento:** condensar todo o conhecimento real, verificado em código, CI e emulador (`fm1-emu` / `fm1-live`) durante a criação do **MOONACID Firmware v1.0** (`c:\Moominix`, commit `aef1326`), para iniciar qualquer novo firmware para o **M-VAVE FM-1** diretamente na implementação, sem repetir a fase de reconhecimento.

---

## 1. Hardware Real do M-VAVE FM-1 (Verificado no `felucca-bsp @ eb01a61`)

Muitas especificações informais na internet divergem do que o hardware realmente possui. Estes são os **dados confirmados diretamente no BSP e validados no emulador**:

| Item | Especificação Real Verificada | Impacto Prático no Projeto |
|---|---|---|
| **SoC / ISA** | JieLi AC791N / WL82, arquitetura **`pi32v2`** | Compilador proprietário JieLi (`clang` 4.x Linux x86-64). |
| **Clock da CPU** | **360 MHz** stock (`fm1_clock_stock()`, PLL1 540 MHz × 2/3; 320 MHz sob m-bootloader 1.2) | ~8.160 ciclos/frame @ 44.117,6 Hz. |
| **FPU** | **Hardware FPU single-precision** ativada com **`-mfprev1`** | Usar `float` puro no DSP (nunca `double` no loop por amostra) + flush de denormais. |
| **Dual-Core (Core 1)** | **Instável em parte das unidades** (`fm1_cpu1.h` pode ler RAM errada) | **Projetar 100% single-core** (360 MHz + `-mfprev1` sobra para synth completo!). |
| **Bug de CPU (`docs/CPU.md`)** | Multiplicações `int64_t` inline junto com loads 16-bit corrompem registradores | Se usar aritmética 64-bit em ponto fixo, isolar em função `noinline`. |
| **Flash App (XIP)** | `0x02000120` .. `+0x8DFBC` (**581.564 bytes máx.**) | `_start` **DEVE** ficar exatamente em `0x02000120`. (MOONACID inteiro usou só 47 KB = 8,1%.) |
| **SRAM Útil (`.data`/`.bss`)** | `0x01C08000`, **432 KiB** (abaixo das guardas de stack) | Alocar tudo estaticamente (zero `malloc`). Framebuffer 240×240 RGB565 já consome 115,2 KB! |
| **RAMTEXT (`.ram_text`)** | `0x01C00000`, **24 KiB** (`0x6000`) | Código que executa durante apagamento/escrita da Flash (quando XIP trava). |
| **Stacks & Guardas** | User stack `0x01C74100..0x01C7A000` (24 KiB) · Sup stack `0x01C7A100..0x01C7C000` (8 KiB) | Protegidas por hardware via `fm1_guard_enable(...)` + `fm1_guard_lock_top()`. |
| **NOINIT RAM** | `0x01C7C000`, **~15 KiB** (`0x3D50`) | Sobrevive soft-reboot — usar para **boot-loop guard** anti-brick. |
| **Flash de Dados (`FL_DATA`)** | `[0x97000, 0xE0000)` (~292 KiB), setores de **4 KiB** | Ex.: 2 slots A/B de 64 KiB em `0x0A0000` e `0x0B0000`. Chips reais: Puya (`0x856014`) e UC (`0xB36014`). |
| **Áudio** | **44.117,647 Hz fixo** (`24 MHz / 544`, `FM1_AUDIO_RATE`), **sem 48 kHz** | Formato DMA: **`int32_t` estéreo Q23** (24 bits sign-extended; multiplicar float clipado em `[-1, 1]` por `8388607.0f` — driver não satura). |
| **Bloco DMA de Áudio** | Ping-pong em SRAM (`[0x01C00000, 0x01C7FD50)`), alinhado em 4 B | **128 frames/metade** (`256 int32_t`, ~2,90 ms, `69.632` ticks TIMER4 @ 24 MHz) — baixa latência (< 3 ms) com **0 underruns (`starvedHalves: 0`) em `FM1_STRICT=1` @ 360 MHz**! |
| **Display** | ST7789 **240×240 RGB565** via SPI1 compartilhado | `fm1_lcd_blit` / `fm1_lcd_fill_rect` são **bloqueantes** — nunca chamar de ISR; usar **dirty rectangles**. |
| **Teclas e Botões (`FM1_NKEY=41`)** | IDs **`0..13`** = 14 botões de painel (`0=OCT-`, `1=OCT+`, `2..13` botões do painel) · IDs **`14..40`** = **27 teclas musicais** (`F3..G5`) | `fm1_input_edges(&released)`, `fm1_input_note_edges()`, `fm1_in.notes`, `fm1_in.buttons`. |
| **Encoders (`FM1_NENC=7`)** | **7 encoders rotativos** lidos via `fm1_enc_take(e)` | **Não existem rodas Pitch/Mod analógicas!** O único potenciômetro analógico livre é o **`MASTER` (`PB6`, 0..1023)** + bateria (`PB1`). |
| **LEDs** | `fm1_led_key(id, on)` (`0..40`, monocromático liga/desliga) | Atualizar em taxa moderada no loop principal (ex.: 40 Hz / a cada 25 ms). |
| **USB / MIDI / OTA** | `chip/usb.c` (MIDI, CDC, UAC) + `ota.c` (atualização `.fwsc` via USB) + UART TRS (`fm1_uart.h`) | Chamar `usb_poll()` no `TIMER5` e `usb_retry()` + `ota_service()` no loop principal. |

> **Dica de ergonomia aprendida na prática:** os encoders físicos têm poucos detents por volta. Use incrementos generosos (ex.: ~6–8% por clique em parâmetros lineares e fator multiplicativo `~1.22×` por clique em Cutoff de filtro), senão o músico precisa dar várias voltas para varrer um filtro.

---

## 2. Base BSP (`felucca-bsp`) e Sequência Obrigatória de Boot (Anti-Brick)

- **Submodule oficial:** `https://github.com/hugelton/felucca-bsp` (licença **MPL-2.0**; manter pinado sem edições locais, ex. commit `eb01a61b0a0fb0a356aadd34838ae6f215f1654b`).
- **Regra de licença:** nunca copiar código de firmwares GPL/proprietários externos; usar apenas o BSP MPL-2.0 como submodule intocado e escrever 100% do app próprio.
- **Assembly obrigatório do BSP no link:** `chip/crt0.S`, `chip/fm1_vec.S`, `chip/fm1_isr.S`.

### Ordem Exata de Inicialização (validada em hardware real e `fm1-base` / `mna_hal_fm1.c`)
1. **`fm1_cstart()`** (chamada por `crt0.S`):
   - **`fm1_cpu1_stop()`** (segurar CPU1 antes de tocar na RAM), `fm1_time_init()`, `fm1_reset_reason()` e `fm1_wdt_arm(0x0Du)` (armar watchdog).
   - **Boot-loop guard em `.noinit` (NÃO-`static` `volatile`):** struct com `magic`, `pending`, `failed`. Se `failed >= 2`, zerar e chamar **`fm1_enter_uboot()`** imediatamente (salva o aparelho de qualquer firmware travado!).
   - `fm1_irq_init()`.
   - Zerar `.bss`, copiar `.data` (`_data_load → _data_start`) e `.ram_text` (`_rt_load → _rt_start`).
   - **`fm1_mailbox_clear()`** (antes de ligar os guardas).
   - `fm1_guard_enable(FM1_GUARD_STACK | FM1_GUARD_WRITE | FM1_GUARD_BUS | FM1_GUARD_PC)`.
   - Chamar `main()`.
2. **Boot de periféricos (`main` com IRQs DESABILITADAS e topo da RAM AINDA DESTRAVADO):**
   - **Rails de energia antes da carga 360 MHz:** loop de até 3 tentativas de `fm1_vdc14_raise(7u)` (1,60 V) + `fm1_sysvdd_raise(15u)` (1,38 V) checando readback, depois `fm1_power_stock()` e `fm1_clock_stock()`.
   - **Flash:** `fl_jedec()` primeiro (`0x856014u || 0xB36014u`); somente se OK chamar `ota_boot_cleanup()`, restaurar `g_audio_muted = 0u` (pois `ota_boot_cleanup() → ota_erase()` pode silenciar DMA!) e então `fl_plain_window_init()`.
   - `fm1_lcd_init()`, `fm1_input_init()`, `fm1_adc_init()`.
   - Inicializar engine, carregar estado salvo da flash e renderizar primeira tela (Splash) no LCD.
   - **CRÍTICO (NUNCA TRAVAR O TOPO ANTES DISSO!):** chamar **`fm1_audio_init_checked(dma_buf, total_words, half_words, FM1_AUDIO_RATE, isr_alnk0, 3u)`** (grava `FM1_VEC[11]` = `0x01C7FE2C`), `usb_start()` e `fm1_timer5_start(isr_timer5, 4u)` (grava `FM1_VEC[63]` = `0x01C7FEFC`) com **IRQs globais DESABILITADAS** e **`fm1_guard_lock_top()` AINDA NÃO CHAMADO**!
   - **SOMENTE APÓS O ÚLTIMO `fm1_irq_attach()`:** chamar **`fm1_guard_lock_top()`** (trava escrita em `0x01C7FD50..0x01C7FFFF` — travar antes faz o hardware AC791N disparar exceção `DBG_MSG` bit 13 ao registrar `FM1_IRQ_ALNK0`, derrubando o aparelho da splash para tela preta em UBOOT!).
   - **Backlight ANTES das IRQs:** chamar `fm1_lcd_backlight(1u)` **ANTES** de `fm1_irq_enable_all()` (`PA2` divide a Porta A com a varredura `TIMER5` de 10 kHz — RMW com IRQ ligada causa corrida!).
   - Por fim, chamar **`fm1_irq_enable_all()`**.
   - **Atalho físico de recuperação no boot:** `fm1_delay_ms(30u)`; se `REC` (`fm1_in.buttons & (1u << 13)`) estiver pressionado, exibir aviso e entrar em `fm1_enter_uboot()`.
3. **ISRs obrigatórias:**
   - `fm1_alnk0_irq()`: `p = fm1_audio_pending(); fm1_audio_ack_aux(p);` se `p & FM1_AUDIO_HALF`: pegar `half = fm1_audio_free_half()`, rodar DSP (sem `powf`/`tanf`/`logf`/`expf` de software por amostra!), converter `float → int32_t Q23` com clip, chamar `fm1_audio_ack_half()` e medir `dt` cobrindo toda a rotina (`128 frames = 69.632 ticks @ 24 MHz`).
   - `fm1_timer5_irq()`: `fm1_timer5_ack()`, `fm1_input_tick()`, incrementar `g_ms` com contador `if (++sub_ms >= 10u)` (nunca loop `while` com `last_t = 0`!) e chamar `usb_poll()` a cada 5 ticks.
4. **Loop principal (`for (;;)`):**
   - `fm1_wdt_feed()`, `usb_retry(now)`, `ota_service()`.
   - Tratar `usb.uboot_req` (`usb_detach(); fm1_delay_ms(30); fm1_clock_restore(); fm1_enter_uboot();`) e `usb.ota_req` (`if (g_flash_ok) { silence_dma(); ota_session(); g_audio_muted = 0; }`).
   - Checar retorno de `fm1_lcd_blit()` (`-1` desliga SPI1 → chamar `fm1_lcd_init()` para recuperar!).
   - Após `now > 2000u` ms estáveis, limpar `boot_guard.pending = 0; boot_guard.failed = 0;` (confirma boot saudável).
   - **Flash save:** apagar/escrever na Flash trava o XIP — pausar/silenciar o áudio durante o save e gravar em slots A/B atômicos com cabeçalho `magic + version + seq_gen + len + crc32`.
5. **Fault handler (`fm1_fault`)** exigido por `fm1_irq.h`: chamar `fm1_audio_stop()`, garantir SPI1/backlight ON, imprimir na tela vermelha os registradores `VEC`, `PC`, `RET`, `EMU`, `DBG`, `SP`, `UP`, `CNT`, esperar `4000 ms` alimentando `fm1_wdt_feed()`, chamar `fm1_clock_restore()` e `fm1_reboot()`.

---

## 3. Pegadinhas Críticas de Compilação, Linker e CI (Resolvidas!)

Estas 6 armadilhas consumiram bastante depuração no MOONACID — já comece com todas mitigadas:

1. **Toolchain JieLi só existe para Linux x86-64 (não roda nativamente no Windows):**
   - Neste host Windows não há Docker nem WSL instalados.
   - **Solução ideal já provada:** compilar `.fwsc` via **GitHub Actions (`ubuntu-latest`)** com `actions/cache@v4` em `~/.jieli` (chave `jieli-pi32v2-ac79-v1`). Com cache quente, o build completo do `.fwsc` leva **~18 segundos**!
   - Download oficial do toolchain: `curl -fL --retry 4 https://pkgman.jieliapp.com/s/linux-toolchain | tar -xJ -C "$HOME/.jieli"` → symlink `jieli-linux-toolchains-*` para `~/.jieli/toolchain`.
2. **Gitee `curl 56` connection reset ao baixar AC79 SDK (`get_sdk.sh`):**
   - Antes de rodar `third_party/felucca-bsp/tools/get_sdk.sh`, configurar obrigatoriamente:
     ```sh
     git config --global http.version HTTP/1.1
     git config --global http.postBuffer 524288000
     ```
   - Envolver em loop de 4 tentativas com `sleep 5` e guardar o resultado no mesmo cache `~/.jieli`!
3. **`<stdatomic.h>` quebra no Clang `pi32v2` e `__pi32v2__` NÃO é definido pelo compilador:**
   - Sintoma: erro de link `undefined symbol: __sync_val_compare_and_swap_4`.
   - **Fix:** passar flag explícita `-D<PROJ>_TARGET_FM1=1` no script de build; quando definida, implementar a fila lock-free SPSC (UI ↔ Áudio) com `volatile uint32_t` + barreira de compilador `__asm__ volatile("" ::: "memory")` (suficiente e seguro em single-core).
4. **Ambiente 100% freestanding (`-fno-builtin`, sem `libm`/`libc`):**
   - Flags exatas (incluir obrigatoriamente `-mcpu=r3 -ffp-contract=off` e validar no link que não existem símbolos soft-double `__adddf3`/`__muldf3`/`__divdf3`):
     `clang -target pi32v2 -Os -mcpu=r3 -mfprev1 -ffp-contract=off -D<PROJ>_TARGET_FM1=1 -std=c11 -ffunction-sections -fno-builtin -Wall -Wextra -Werror`
   - O `felucca-bsp` fornece `chip/libc.c` (`memset`, `memcpy`, `memcmp`). Você precisa manter:
     - Headers locais mínimos em `platform/fm1/include/{math.h,stdio.h,string.h}` (antes dos includes do sistema).
     - Um `fm1_libc_math.c` próprio (~160 linhas, pode copiar direto de `c:\Moominix\platform\fm1\fm1_libc_math.c`) com `fabsf`, `fmaxf`, `floorf`, `sqrtf`, `sinf`, `cosf`, `tanf`, `expf`, `logf`, `powf`, `strlen` e `snprintf`.
5. **`objcopy`, falta do utilitário `size` e CONTÊINER LZ4 OBRIGATÓRIO do `ota.bin` (CRÍTICO PARA M-UPGRADE!):**
   - **Não existe** binário `size` no toolchain JieLi → usar `$TC/common/bin/objdump -h app.elf`.
   - `objcopy -O binary` direto no ELF inteiro falha/infla endereços → extrair separadamente `-j .text`, `-j .data`, `-j .ram_text` e montar o `app.bin` flat com Python alinhando aos símbolos `_data_load` e `_rt_load` relativos a `0x02000120` com padding `0xFF`.
   - **ARMADILHA FATAL DO M-UPGRADE / SPL (`ota.bin`):** **NUNCA** passar o `objcopy -O binary -j .text loader.elf` cru direto como `ota.bin` para o `fm1pkg.py`! O firmware stock da M-VAVE (`FM-1_015`/`FM-1_016`), o `chip/ota.c` e o SPL da JieLi **rejeitam** um `ota.bin` cru (M-UPGRADE falha no stage `prepare-read` com timeout `error 258` logo após ler os primeiros 512 bytes de `ota.bin`!).
   - **Formato obrigatório de `ota.bin` (`tools/pack_ota.py`):** compilar `loader/crt0_ldr.S` + `loader/loader.c` com **`-DLDR_SLOT_SWITCH=1`** (`loader/loader.ld`) → `loader.bin` cru → embrulhar via **`python3 tools/pack_ota.py loader.bin ota.bin`**, que gera:
     - **Header JLFS externo (32 B):** `crc16`, `dcrc(inner+blocks)`, `offset=0x20`, `size <= 0x4E00`, `flags=0x41`, `name="usb_hid_ota.bin\0"`.
     - **Header interno (32 B):** `crc16`, `dcrc(loader.bin cru)`, `raw_size <= 0x14000`, `load_addr=0x01C0A800`, `flags=0`, `name="usb_hid_ota.bin\0"`.
     - **Blocos LZ4 raw de 4096 B:** `[clen:u32][dlen:u32][lz4_bytes]` (`clen <= 4096`), preservando `"FELUCCA-LOADER-1"` legível nos primeiros literais LZ4 (`ota[0x48..0x88]`).
   - **Identidade única por firmware (`--product` e `FELUCCA_ID`):** usar formato `FM-1_NNN` (3 dígitos, limite do M-UPGRADE 3.11) e um número distinto por projeto (ex.: `FM-1_701` para MOONACID, `FM-1_702` para MOONLOFI), definindo também `FELUCCA_USB_PRODUCT` contendo `"FM-1"`, `OTA_FLASH_ID()` e silenciando o DMA de áudio durante `ota_erase`/`ota_session`.
   - **Empacotar `.fwsc`:**
     ```sh
     AC79_SDK="$SDK" python3 third_party/felucca-bsp/tools/fm1pkg.py \
       app.bin ota.bin build/<nome>.fwsc --product FM-1_70X
     ```
6. **Higiene de inicialização e áudio:**
   - Sempre fazer `memset(engine, 0, sizeof(*engine))` no `init()` (evita `SIGBUS`/UB em testes Linux).
   - Nunca deixar tom de teste/ruído ativo no boot (`test_tone_enabled = false`).
   - Zero `malloc`, `free`, locks, `printf` ou acesso a flash dentro do callback de áudio.

---

## 4. Ferramentas Já Instaladas Neste PC Windows & Fluxo de Testes

Você já tem o ambiente local pronto em Windows (sem precisar reinstalar nada):
- **Compilação Host/Testes:** GCC 16.2.0 (WinLibs MinGW64 UCRT), CMake 4.4.1, Ninja, Python 3.14, GitHub CLI (`gh`).
- **Emulador Oficial FM-1 (`fm1-emu` 0.6.0):** já baixado em:
  `c:\Moominix\out\fm1-emu\bin\fm1-emu-0.6.0-windows-x86_64\`
  - **Teste interativo (tela 240×240 + painel + áudio WASAPI + MIDI):**
    ```powershell
    .\fm1-live.exe --fwsc build\meu_fw.fwsc
    # Se o áudio engasgar por JIT pesado no host: adicionar --mhz 160
    ```
  - **Teste automatizado headless (regressão de CPU, áudio WAV, tela BMP e chips de flash):**
    ```powershell
    .\fm1-emu.exe --fwsc build\meu_fw.fwsc --ms 2500 --keys "300:k4,600:n0,900:enc0:+3" --wav out\test.wav --snap 1000,2000
    # Também testar com os 2 chips de flash existentes nas unidades FM-1:
    # --flash-chip p25q80   e   --flash-chip uc25hq80
    ```
  - **Critérios objetivos no `fm1-emu`:** `starvedHalves == 0`, saída sem `halt` (exit code 0), WAV com RMS esperado e sem clipping/NaN, `.bmp` renderizado corretamente.
- **Notas do Shell Windows PowerShell 5.1:** nunca usar `&&`/`||` (usar `;` + checar `$LASTEXITCODE`); para CLIs npm (`npx`, `cf`), executar via `cmd /c "npx.cmd ..."`.
- **Regra inegociável de segurança:** **NUNCA** executar `fm1_install.py` ou gravar hardware físico automaticamente. O trabalho automatizado vai até validar o `.fwsc` no `fm1-emu` / `fm1-live` e gerar `.sha256` + instruções de recuperação M-UPGRADE.

---

## 5. Arquitetura Multi-Alvo Comprovada (Template Pronto)

Estruture qualquer novo firmware FM-1 separando 100% o núcleo portável do hardware:

```text
core/        include/<pfx>/, dsp/, voices/, seq/, model/, ui/   ← C11 puro, ZERO headers de SO/BSP/SDL/Emscripten
hal/         <pfx>_hal.h                                         ← Contrato único (áudio, input, display, MIDI, flash, tempo)
platform/
  fm1/       app.ld, build_fm1_app.sh, fm1_libc_math.c, include/, <pfx>_hal_fm1.c, main_fm1.c
  host-sdl/  Simulador desktop Windows/Linux 240×240 + áudio real (desenvolvimento ultra-rápido!)
  web/       Build Emscripten WASM (mesmo core/ rodando no navegador com skin interativa do FM-1)
  test/      HAL mock headless para testes unitários determinísticos
tools/       render_wav/, bench/ (benchmark worst-case <= 70% CPU), sysex/
third_party/ felucca-bsp/ (git submodule pinado em eb01a61)
tests/       unit/
.github/workflows/ci.yml  (host-and-tests + web-wasm + fm1-firmware com cache ~/.jieli)
```

### Arquivos de Referência Já Validados para Reaproveitar como Molde (em `c:\Moominix`)
- Linker script pronto: `c:\Moominix\platform\fm1\app.ld`
- Script de build `.fwsc` + `ota.bin` pronto: `c:\Moominix\platform\fm1\build_fm1_app.sh`
- Freestanding math/libc pronto: `c:\Moominix\platform\fm1\fm1_libc_math.c` e `c:\Moominix\platform\fm1\include\`
- HAL completa sobre `felucca-bsp` (boot guard, Q23 DMA, OTA, Flash A/B, encoders, LCD dirty-rect): `c:\Moominix\platform\fm1\mna_hal_fm1.c`
- SPSC lock-free compatível com `pi32v2`: `c:\Moominix\core\include\mna\spsc.h`
- Pipeline GitHub Actions (18s com cache): `c:\Moominix\.github\workflows\ci.yml`

---

## 6. Publicação Web (Se for da Família Projeto Primata AudioTech)

Caso o novo firmware também seja distribuído no portal **Projeto Primata AudioTech (`pp.audiotech`)**:
- Conta Cloudflare já autenticada via `cf@latest`: conta `ca3f5e76acabb826d75190d0967600e0`, zona `projetoprimata.com`.
- Workers ativos em produção:
  - `pp-hub` → `https://www.projetoprimata.com` e `https://projetoprimata.com`
  - `pp-audiotech` → `https://audiotech.projetoprimata.com` (subrotas `/moonacid/`, `/moonix/`, etc.)
  - `projeto-primata-portal` → `https://games.projetoprimata.com`
- Deploy em 1 comando (sem Wrangler, usando `cf` CLI + `cloudflare.config.ts`):
  `cmd /c "npx.cmd --yes cf@latest deploy <pasta-estatica>"`

---

## 7. Prompt Pronto para Abrir o Novo Chat

Copie e cole o bloco abaixo no início do próximo chat (substituindo apenas o bloco `[DESCRIÇÃO DO NOVO FIRMWARE]`):

```text
Quero criar um novo firmware customizado do zero em C11 para o hardware musical M-VAVE FM-1 (sobre o felucca-bsp), seguindo a mesma engenharia multi-alvo validada no MOONACID.

ANTES de pesquisar qualquer coisa sobre o FM-1 ou o felucca-bsp, leia integralmente o meu guia de handoff técnico já consolidado em:
c:\Moominix\docs\pt\FM1_FIRMWARE_HANDOFF.md

Use esse handoff como verdade técnica (hardware real, 360 MHz single-core, -mfprev1, sem rodas pitch/mod, 7 encoders, 41 teclas/botões, Q23 44.117 Hz DMA 64 frames, linker app.ld, freestanding math/libc, boot-loop guard, CI GitHub Actions com cache ~/.jieli e testes no fm1-emu já instalado em c:\Moominix\out\fm1-emu\).
Você também pode consultar os arquivos de infraestrutura em c:\Moominix\platform\fm1\ e c:\Moominix\.github\workflows\ci.yml como molde estrutural.

Regras fixas:
- NUNCA flashear hardware físico (validar no host-sdl, testes unitários, WASM e fm1-emu/fm1-live).
- Núcleo 100% C11 portável isolado por HAL, zero malloc/locks no callback de áudio, orçamento <= 70% CPU.
- Manter third_party/felucca-bsp como git submodule pinado sem modificações locais.

Agora vamos planejar e construir o novo firmware:
[DESCRIÇÃO DO NOVO FIRMWARE: ex. nome, tipo de synth/sampler/efeito/sequenciador, recursos principais e pasta do novo projeto]
```
