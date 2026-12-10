# HARDWARE_NOTES — Achados da F0 (felucca-bsp @ eb01a61)

Fonte: leitura direta de `third_party/felucca-bsp` (commit `eb01a61b0a0fb0a356aadd34838ae6f215f1654b`). Nada foi flasheado.

## Divergências em relação ao plano (PONTOS DE PARADA)

| Tema | Plano assumia | BSP mostra | Impacto |
|---|---|---|---|
| Rodas Mod/Pitch | 2 rodas ADC | **Não existem.** Único canal analógico livre é o pot `MASTER` (`fm1_an.master`, 0..1023) + bateria. `fm1_adc.h`: "PB6 = MASTER pot, PB1 = battery"; as demais leituras ADC são das linhas de teclas (velocity/pressão) | Mapeamento "Mod Wheel = cutoff / Pitch Wheel = DJ filter" é inviável. Precisa redefinir (ex.: encoders) |
| Teclas/encoders | 27 teclas, 2–4 encoders | `FM1_NKEY 41` (ids 0..13 = botões, 14..40 = 27 teclas de nota) e **`FM1_NENC 7` encoders** (`fm1_input.h`) | Mais controles que o esperado (favorável); só `OCT-`/`OCT+` têm nome no BSP, os outros 12 botões precisam ser identificados |
| Clock da CPU | ~240 MHz | **360 MHz** stock (PLL1 540 MHz × 2/3; 320 MHz sob m-bootloader 1.2) — `chip/fm1_clock.h` | Orçamento maior: ~8.160 ciclos/frame (a 44.117 Hz) |
| Sample rate | 44.100–44.118 | Fixo **44.117,647 Hz** (24 MHz/544), nominal 44100; não suporta 48 kHz | OK |
| Formato de áudio | float/PCM | **int32 estéreo Q23** (bits 23:0, sign-extended), sem saturação no driver (`fm1_audio.h`) | HAL precisa converter float→Q23 com clip |
| Bloco de áudio | 64 frames | Metades DMA configuráveis; exemplo do BSP usa **256 frames/metade (~5,8 ms)**; mínimo prático menor, mas ISR `ALNK0` | 64 frames possível, a validar; latência/orçamento mudam |
| FPU | a confirmar | **O BSP não documenta FPU.** `docs/CPU.md` só cita que código float (minimp3) rodou sem o bug de multiplicação 64-bit | **Sem confirmação**; presumir soft-float até teste no `fm1-emu`/hardware |
| Core 1 | experimental | `fm1_cpu1.h`: **instável em algumas unidades** (lê RAM compartilhada errada); exige check word, `FM1_CPU1_FALLBACK`, reboot em falha | Não depender do core 1 no v1.0 |
| Bug de CPU | — | `docs/CPU.md`: multiplicações 64-bit inline junto de loads 16-bit corrompem registradores; mitigar com helper `noinline` | Regra extra para DSP em ponto fixo |

## Dados confirmados

- **Display:** ST7789 240×240 RGB565. `fm1_lcd_blit(x,y,w,h,pixels,count)` / `fm1_lcd_fill_rect`; bloqueante; buffer de linha 480 B; SPI1 compartilhado; não chamar de interrupção aninhada.
- **Áudio:** `fm1_audio_init_checked(buf, buffer_words, half_words, FM1_AUDIO_RATE, isr_alnk0, prio)`; buffer em SRAM `[0x01C00000, 0x01C7FD50)`; no ISR: `fm1_audio_pending()`, `fm1_audio_free_half()`, `fm1_audio_ack_half()`. Sem detecção de underrun.
- **Input:** matriz 11 colunas × 6 linhas via 2×74HC595; `fm1_in.notes` (bit n = tecla F3..G5), `fm1_in.buttons`, `fm1_enc_take()`; LEDs `fm1_led[]`.
- **Flash:** `chip/fm1_flash.h` (`fl_erase4k`, `fl_write`, rotinas em `.ram_text`); apagamento trava o XIP (silenciar áudio durante save); setor 4 KiB.
- **MIDI/USB:** `chip/usb.c` (MIDI, serial, UAC); UART em `fm1_uart.h`.
- **Licenças:** BSP MPL-2.0; README avisa que forks do Felucca não migram para MPL.
- **Toolchain:** `JIELI_TOOLCHAIN` apontando para toolchain Linux (`pi32v2/bin/clang -target pi32v2`); empacotamento via `tools/fm1pkg.py`; `tools/get_sdk.sh` baixa SDK AC79 do Gitee (hash verificado).

## Verificação de nome (MOONACID)
Busca web: nenhum produto/marca de áudio/synth com esse nome; apenas homônimos não relacionados (jogo "Lunacid" mal-escrito, faixa musical). **Sem conflito sério.**

## Decisões tomadas após revisão do usuário (2026-12-10)
- **Controles:** Sem rodas Mod/Pitch; um encoder dedicado controla o **Cutoff da voz ACID ativa** e outro controla o **Filtro DJ** do Master. Os 12 botões sem nome no BSP serão identificados/mapeados na F7.
- **Execução:** Single-core @ 360 MHz no v1.0 (Core 1 desabilitado por instabilidade em algumas unidades); orçamento bruto ~8.160 ciclos/frame a 44.117,6 Hz.
- **Ambiente local:** GCC 16.2.0 (WinLibs UCRT) + CMake 4.4.1 + Ninja + Python 3.14.7 + Emscripten SDK instalados localmente. Docker/WSL não disponíveis neste host Windows (build FM-1 via `tools/docker/` pronto para execução em ambiente Linux/CI).
