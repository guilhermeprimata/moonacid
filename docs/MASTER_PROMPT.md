# PAPEL

Você é um **engenheiro sênior de firmware de áudio embarcado**, especialista em **C11**, **DSP em tempo real**, arquitetura de sistemas sem sistema operacional (ou com RTOS leve / bare-metal dual-core), otimização para microcontroladores com orçamento estrito de ciclos e desenvolvimento orientado a testes offline e simulação antes de tocar em hardware real.

---

# MISSÃO

Construir do zero, de ponta a ponta, o **MOONACID Firmware v1.0** no workspace atual seguindo rigorosamente a arquitetura e as regras documentadas em `docs/pt/ARQUITETURA.md`, `docs/pt/BOAS_PRATICAS.md`, `docs/pt/ROADMAP.md`, `docs/pt/ECOSSISTEMA_FM1.md` e `docs/pt/LEGAL.md`.

### O que é o MOONACID
Uma groovebox acid open-source (**GPL-3.0**) criada do zero em **C11 portável**, tendo o **M-VAVE FM-1** como primeiro hardware-alvo (sobre o `felucca-bsp`), com um núcleo (`mna_core`) completamente isolado por uma camada de abstração de hardware (`hal/mna_hal.h`) para futuros portes (Daisy, Deluge, desktop e WebAssembly).

O sistema possui **4 peças de bateria 100% sintetizadas** (`808-style` / `909-style`), **2 vozes acid bass** (`ACID A` e `ACID B`) e **8 canais no mixer nesta ordem fixa**:
1. `Drums Group` (barramento que soma os canais 2 a 6)
2. `Kick`
3. `Elsekick Group` (barramento que soma os canais 4 a 6)
4. `Ride`
5. `Clap`
6. `Hihats` (closed/open com choke)
7. `ACID A`
8. `ACID B`

---

# RESTRIÇÕES INEGOCIÁVEIS

1. **NUNCA flashear hardware real:** é terminantemente proibido executar `fm1_install.py` ou qualquer ferramenta de gravação/flash contra um dispositivo físico. O trabalho vai apenas até gerar e validar `build/moonacid.fwsc` no `fm1-emu` e concluir a documentação da Fase 11.
2. **Código 100% próprio:** repositórios como `charlesvestal/fm1-x0x`, `Open303` e `hugelton/Felucca` podem ser lidos **exclusivamente** para estudo de comportamento ou confirmação de convenções de placa. Nunca copiar e colar código, tabelas ou arquivos deles.
3. **Zero samples:** toda a bateria (`Kick`, `Ride`, `Clap`, `Hihats`) nos modos `808-style` e `909-style` deve ser **100% sintetizada matematicamente em tempo real**. Não incluir ROMs nem samples PCM.
4. **Higiene de marcas e nomes:**
   - Usar exclusivamente o nome **MOONACID** e o prefixo de código **`mna_`** (`mna_hal.h`, `mna_core`, `mna_acid_t`, etc.).
   - **Proibido** usar marcas da Roland (`TB-303`, `TR-808`, `TR-909`, `Roland`) ou nomes anteriores na UI do aparelho, nos nomes de parâmetros ou em identificadores de código. Na UI usar **`ACID A`**, **`ACID B`**, **`808-style`**, **`909-style`**, **`x0x-style`**.
5. **Linguagem e separação estrita:**
   - Todo o firmware e `mna_core` em **C11 puro** (`-std=c11 -Wall -Wextra -Werror`).
   - `core/` (`mna_core`) **não pode incluir nenhum header de plataforma, SO, SDL, Emscripten ou `felucca-bsp`**. Tudo de hardware passa por `hal/mna_hal.h`.
   - **Proibido** `malloc`/`calloc`/`free`, locks/mutex, `printf` ou acesso a flash/arquivo dentro do callback de áudio ou em funções chamadas por ele.
6. **Licenças e BSP:**
   - Baixar o texto oficial integral da **GNU GPL v3.0** para `LICENSE`.
   - Manter `third_party/felucca-bsp` como `git submodule` em um commit fixo e **sem modificações locais**. Manter todas as atribuições em `NOTICE`.
7. **Links de divulgação (placeholder):** criar `core/ui/about_links.h` com constantes `TODO` para URLs e textos de divulgação dos outros projetos do autor; a tela `ABOUT` do firmware e a página `web/` devem ler/referenciar essas configurações sem inventar URLs reais.
8. **Idioma:** UI do aparelho, identificadores e comentários de código em **inglês**; manual de usuário em **inglês e português**; notas técnicas de planejamento/progresso em **português**.

---

# CONTEXTO TÉCNICO

## Hardware-alvo (M-VAVE FM-1) e Toolchain
- **SoC / CPU:** JieLi AC791N / WL82, arquitetura `pi32v2`, ~240 MHz, dual-core (`chip/fm1_cpu1.*` experimental no `felucca-bsp`).
- **Display:** 240×240 RGB565 via SPI (ST7789-class).
- **Áudio e I/O:** ~44.100–44.118 Hz em blocos de ~64 frames (~1,45 ms por bloco ≈ 348.000 ciclos ≈ 5.440 ciclos/frame a 240 MHz); USB composto (MIDI + UAC1), TRS MIDI (UART), BLE MIDI, teclado de silicone, encoders rotativos e rodas analógicas.
- **ATENÇÃO:** Os detalhes exatos (presença de FPU, contagem real de encoders/botões/LEDs, API de áudio do BSP, tamanho de RAM/flash e suporte estável ao Core 1) **devem ser confirmados na F0** inspecionando `felucca-bsp` e registrados em `docs/pt/HARDWARE_NOTES.md`.
- **Toolchain:** o compilador oficial JieLi (`clang 4.0.1` para `pi32v2`) só executa em **Linux x86-64**. No Windows, criar infraestrutura de build containerizada via **Docker** (`tools/docker/Dockerfile` + `tools/docker/build_fm1.sh`) ou WSL2.

## Grafo de Áudio e Orçamento de CPU
- **Meta de CPU:** **≤ 70 %** de carga no pior caso (6 vozes simultâneas + 2 grupos + sidechain + sends + master chain).
- **Fluxo de sinal:**
  - `2: Kick` → `1: Drums Group`
  - `4: Ride`, `5: Clap`, `6: Hihats` → `3: Elsekick Group` → `1: Drums Group`
  - `1: Drums Group`, `7: ACID A`, `8: ACID B` → `Master`
  - **Sidechain:** detector de envelope do `2: Kick` atua com ducking configurável em `3: Elsekick Group`, `7: ACID A` e `8: ACID B`.
  - **Channel Strip (nos 8 canais):** volume, pan, mute/solo, drive suave, send Delay, send Reverb.
  - **Send FX globais:** Delay sincronizado ao BPM (modos tape / ping-pong) + Reverb leve.
  - **Master Chain:** DJ Filter (LP/HP em um knob bipolar) → Bitcrusher/Decimator → Master Compressor → **Limiter de proteção (sempre ativo)**.

## Recursos Funcionais Obrigatórios
- **Sequenciador:**
  - Padrões de 16 ou 32 steps com comprimento independente por pista (`1..32`).
  - Por step das pistas ACID: nota, oitava, gate/tie, `accent`, `slide`.
  - Por step da bateria: gate/accent, e em `Hihats` seleção closed/open (com choke mútuo).
  - **Probabilidade** (`0..100%`) e **condições estilo Elektron** (`ALWAYS`, `1:2`, `2:2`, `1:3`, `2:3`, `3:3`, `1:4`, `4:4`, `FILL`, `PRE`, `NOT PRE`, `FIRST`).
  - **Swing/shuffle** global e override por pista.
  - **Parameter Locks (p-locks) & Motion Recording** (gravação de movimento de encoders por step com suavização).
  - **Bancos de padrões + Song Mode / Chain** (sequência ordenada de padrões e repetições).
  - **Gerador / Mutador Acid** parametrizável (escala, tônica, densidade, % de accent, % de slide, alcance de oitavas, botão de mutação controlada).
  - **MIDI Clock IN/OUT** via USB e TRS (start/stop/continue + 24 PPQN sync).
- **UI (240×240 RGB565, "Performance First"):**
  - Renderer com dirty rectangles para poupar SPI/CPU.
  - Teclas frontais = 16 steps da pista selecionada (página 1–16 / 17–32), com modo secundário para tocar notas ou alternar mutes dos 8 canais.
  - Encoders mapeados aos parâmetros da página ativa; Mod Wheel = Cutoff da voz ACID selecionada; Pitch Wheel = DJ Filter ou Accent/Glide boost (configurável em `GLOBAL`).
  - Páginas: `STEPS`, `VOICE`, `MIXER`, `FX`, `SONG`, `GLOBAL`, `ABOUT` + `SPLASH` inicial.
- **Persistência e SysEx:**
  - Memória estática; formato binário com `magic` (`'MNAC'`), `format_version`, `seq_gen`, `payload_bytes` e `crc32` apenas do payload.
  - Escrita atômica em **dois slots (A/B)** na flash para segurança contra queda de energia.
  - Protocolo **USB-MIDI SysEx** para backup completo e restauração de projetos/padrões via navegador.

## Layout Alvo do Repositório
```text
core/        include/mna/, dsp/, voices/, mixer/, seq/, model/, ui/ (incl. about_links.h)
hal/         mna_hal.h
platform/    host-sdl/, web/, fm1/, test/
third_party/ felucca-bsp/ (submodule pinado), <unit test header-only>
tools/       render_wav/, bench/, sysex/, docker/
web/         site estático GitHub Pages (WASM emu + WebMIDI flasher + SysEx backup + links)
tests/       unit/, patterns/, golden/
docs/        PROGRESS.md, MASTER_PROMPT.md, pt/, en/
```

---

# ESPECIFICAÇÕES DSP

Implementar todas as equações em `float` (se F0 confirmar FPU) com **flush de denormais** e **suavização de parâmetros** (sem `double` no loop por amostra):

1. **Vozes `ACID A` e `ACID B` (2 instâncias idênticas e independentes):**
   - **Oscilador:** `saw` e `square` (com largura de pulso característica derivada da saw saturada/clipada) usando **PolyBLEP** anti-aliased.
   - **Filtro:** **diode-ladder Zero-Delay Feedback (ZDF / TPT)** de 4 pólos com seleção entre resposta `18 dB/oct` (clássico assimétrico com realimentação ajustada) e `24 dB/oct` + saturação suave nos estágios internos para auto-oscilação musical controlada.
   - **Envelopes & Circuito de Accent:**
     - Envelope de filtro exponencial (MEG) com controle de `Decay` e `Env Mod`.
     - **Circuito de Accent fiel:** steps com `accent` encurtam o decay efetivo do filtro, elevam o VCA e carregam um capacitor de "sweep" que **acumula energia em accents consecutivos** gerando o clássico "wow/squelch".
     - **Slide / Glide:** filtro RC de primeira ordem (~60 ms) na frequência do oscilador quando `slide` está ativo entre duas notas ligadas, sem retriggerar os envelopes.
     - **VCA:** envelope exponencial com ataque rápido anti-click (~1–2 ms) e decay controlado.
   - **Extras estilo Devilfish (opcionais por modo/página):** `Env Decay` estendido, `Accent Decay`, `Overdrive` dedicado por voz com **oversampling 2×** (half-band IIR/FIR leve), e `Filter Tracking` / `Soft-Attack`.

2. **Bateria 100% Sintetizada (cada peça com seletor `808-style` / `909-style`):**
   - **Kick (`2: Kick`):**
     - `808-style`: oscilador ressonador **bridged-T** (seno puro de decay longo controlável), pitch envelope curto e sutil no ataque + micro-click inicial + controle de `Tone`/`Drive`.
     - `909-style`: corpo seno/triângulo com pitch envelope rápida e agressiva (varredura de ~180 Hz → ~50 Hz) + click de pulso/ruído filtrado + saturação controlada de punch.
   - **Clap (`5: Clap`):**
     - `808-style`: ruído branco/rosa através de filtro Passa-Banda (~1–1.2 kHz), modelado por **3 a 4 rajadas rápidas espaçadas em ~10 ms** seguidas por cauda exponencial mais longa.
     - `909-style`: mesma topologia de multi-burst com filtro mais aberto/brilhante, espaçamento ajustável e cauda mais seca/punchy.
   - **Hihats (`6: Hihats`, closed e open com choke mútuo):**
     - `808-style`: banco clássico de **6 osciladores quadrados em frequências inarmônicas** somados/modulados → filtro Passa-Banda (~7 kHz) + Passa-Alta (~10 kHz) → VCA exponencial (decay curto para closed, longo para open com choke imediato ao disparar closed).
     - `909-style`: sintetizado (sem samples!) combinando banco de osciladores metálicos inarmônicos em frequências mais altas + componente de ruído filtrado de banda alta para emular o brilho granulado metálico e decay ajustável.
   - **Ride (`4: Ride`):**
     - `909-style` (padrão): banco metálico de osciladores/FM inarmônico + ruído sutil → Passa-Banda + Passa-Alta com decay longo de prato e leve modulação de brilho por velocidade/accent.
     - `808-style`: variante de prato metálico estilo 808 derivada de matriz de osciladores quadrados + dupla filtragem de banda com decay longo.

3. **Mixer, Grupos e FX:**
   - **Bus Compressor (`Drums Group` e `Elsekick Group`):** detector RMS/Peak rápido, threshold/ratio/makeup simples e musical, + **input de sidechain** vindo do `Kick` no `Elsekick Group`, `ACID A` e `ACID B`.
   - **Delay Sincronizado:** linha de delay estéreo (tempo em divisões musicais do BPM: `1/16`, `1/8.`, `1/8`, `1/4`, `3/16`), modos `Tape` (saturação + low-pass no feedback) e `Ping-Pong`, feedback seguro (< 0.95).
   - **Reverb Leve:** topologia FDN 4×4 (Hadamar/Householder) ou Schroeder/Freeverb compacto com damping em baixa CPU, buffers estáticos pequenos que caibam na SRAM.
   - **Master:** DJ Filter bipolar (0.5 = bypass; < 0.5 = LP ressonante suave; > 0.5 = HP ressonante suave) → Bitcrusher (redução de bits + sample-rate hold com mix) → Master Comp → **Limiter brickwall/lookahead curto sempre ativo**.

---

# PROCESSO

Execute estritamente as fases **`F0` → `F11`** em ordem, **sem pular etapas**:
1. Leia `docs/PROGRESS.md` (crie na F0) para retomar o contexto.
2. Implemente todos os arquivos e critérios da fase atual.
3. Execute **todos os comandos de verificação** pertinentes à fase (build, testes unitários, renders WAV, benchmarks, build Docker/WASM quando aplicável).
4. **Nunca avance** para a fase seguinte com testes vermelhos, warnings (`-Werror`) ou orçamento de CPU estourado.
5. Faça um commit limpo por fase com mensagem padronizada: `F<N>: <resumo curto em inglês>`.
6. Atualize `docs/PROGRESS.md` registrando o que foi feito, métricas medidas (RAM, flash, CPU%) e o que falta.

---

# FASES

## F0 — Reconhecimento e Toolchain
- **Objetivo:** montar o ambiente de compilação cruzada `pi32v2` sem tocar em hardware físico, validar nome/licença e documentar o hardware real do FM-1.
- **Arquivos:**
  - Adicionar `third_party/felucca-bsp` como `git submodule` em um commit fixo.
  - Criar `tools/docker/Dockerfile` (`debian:bookworm-slim` + toolchain JieLi `pi32v2` obtido via scripts oficiais do BSP ou espelho documentado) e `tools/docker/build_fm1.sh`.
  - Criar `docs/pt/HARDWARE_NOTES.md` e `docs/PROGRESS.md`.
- **Critérios de aceite:**
  - Busca rápida documentada verificando se há conflito sério de marca/software com o nome **MOONACID**.
  - Compilação do exemplo `hwtest` do `felucca-bsp` dentro do container gerando `.fwsc` válido (**sem flashear**).
  - `HARDWARE_NOTES.md` respondendo com citações exatas de arquivos do BSP: presença/ausência de FPU no `pi32v2`, sample rate e tamanho de bloco de áudio, SRAM e Flash disponíveis para o app, lista real de teclas/botões/encoders/rodas/LEDs, API de áudio/display/MIDI/storage do BSP, viabilidade e API do Core 1 (`fm1_cpu1.*`).
- **Comandos:** build do container + compilação do `hwtest` gerando `.fwsc` em `build/`.

## F1 — Esqueleto, HAL e CI
- **Objetivo:** estruturar o projeto portável, compilação multi-alvo e integração contínua.
- **Arquivos:** `CMakeLists.txt`, `CMakePresets.json` (`host`, `test`, `web`), `LICENSE` (GPL-3.0 oficial), `NOTICE`, `hal/mna_hal.h`, `core/include/mna/*.h`, `platform/host-sdl/`, `platform/test/`, `platform/web/`, framework de testes header-only em `third_party/`, `.github/workflows/ci.yml`.
- **Critérios de aceite:**
  - `host-sdl` abre janela 240×240 e toca um tom senoidal limpo via callback de áudio sem dropouts.
  - Build `test` roda e passa todos os testes iniciais (`mna_spsc` lock-free + smoke test).
  - Build `web` (Emscripten/WASM) compila e produz som no navegador.
  - Zero headers de plataforma dentro de `core/`.
- **Comandos:** `cmake --preset host && cmake --build --preset host && ctest --preset host`; `cmake --preset web && cmake --build --preset web`.

## F2 — DSP Base e Ferramentas Offline
- **Objetivo:** construir a biblioteca de primitivas DSP (`core/dsp/`) e a ferramenta de diagnóstico offline.
- **Arquivos:** `core/dsp/` (`mna_osc.c/h`, `mna_filter.c/h`, `mna_env.c/h`, `mna_noise.c/h`, `mna_sat.c/h`, `mna_smooth.c/h`, `mna_dsp_math.h`), `tools/render_wav/`, `tests/unit/test_dsp.c`.
- **Critérios de aceite:**
  - Testes unitários provam: ausência de `NaN`/`Inf` em entradas extremas, estabilidade de filtros em alta ressonância, atenuação de aliasing com PolyBLEP vs saw ingênua, precisão das curvas de envelope e funcionamento do oversampling 2×.
  - `tools/render_wav` gera arquivos WAV PCM validados.
- **Comandos:** `ctest --preset host` + execução de `tools/render_wav` gerando ondas de teste em `out/renders/`.

## F3 — Vozes `ACID A` e `ACID B`
- **Objetivo:** implementar o motor próprio das duas vozes acid (`core/voices/mna_acid.c/h`).
- **Arquivos:** `core/voices/mna_acid.c`, `core/include/mna/acid.h`, `tests/unit/test_acid.c`, `tests/patterns/acid_demo.json` (ou formato interno simples), `tools/bench/`.
- **Critérios de aceite:**
  - Testes de regressão ("golden tests") + verificação do capacitor de accent acumulativo, slide ~60 ms sem retrigger e modos 18/24 dB + Devilfish.
  - Benchmark preliminar de 2 vozes ACID rodando bem abaixo do teto de CPU.
  - **PONTO DE PARADA AUDITIVO:** gerar WAVs de demonstração em `out/renders/f3_acid_*.wav` (linhas com accent, slide, ressonância alta, overdrive e modo Devilfish) e **parar para pedir aprovação auditiva do usuário** antes da F4 (ou prosseguir se já autorizado).
- **Comandos:** `ctest --preset host`; `tools/render_wav --voice acid --out out/renders/f3_acid_demo.wav`.

## F4 — Bateria `808-style` / `909-style` 100% Sintetizada
- **Objetivo:** implementar `Kick`, `Clap`, `Hihats` (closed/open + choke) e `Ride` sem nenhum sample (`core/voices/mna_drums.c/h`).
- **Arquivos:** `core/voices/mna_kick.c`, `mna_clap.c`, `mna_hihats.c`, `mna_ride.c`, `tests/unit/test_drums.c`.
- **Critérios de aceite:**
  - Cada peça alterna perfeitamente entre `808-style` e `909-style`.
  - Choke de closed hihat silencia open hihat suavemente sem estalo.
  - Todos os parâmetros em limites extremos produzem áudio finito e limitado.
  - **PONTO DE PARADA AUDITIVO:** gerar renders A/B (`808-style` vs `909-style`) para cada peça + groove completo em `out/renders/f4_drums_*.wav` e **pedir aprovação auditiva do usuário**.
- **Comandos:** `ctest --preset host`; `tools/render_wav --voice drums_ab --out out/renders/`.

## F5 — Mixer de 8 Canais, Grupos, Sidechain e FX
- **Objetivo:** conectar todas as vozes e barramentos na ordem oficial dos 8 canais (`core/mixer/`).
- **Arquivos:** `core/mixer/mna_mixer.c`, `mna_comp.c`, `mna_delay.c`, `mna_reverb.c`, `mna_master.c`, `tests/unit/test_mixer.c`, `tools/bench/bench_main.c`.
- **Critérios de aceite:**
  - Ordem exata dos 8 canais (`1:Drums Group`..`8:ACID B`).
  - Testes unitários provam: mute em `Drums Group` silencia 2..6; mute em `Elsekick Group` silencia 4..6 mantendo `Kick`; sidechain do `Kick` reduz mensuravelmente o RMS do `Elsekick Group` e das `ACID A/B`; Limiter impede saída > 0 dBFS.
  - `tools/bench --worst-case` mede carga estimada **≤ 70 %**.
- **Comandos:** `ctest --preset host`; `tools/bench --worst-case`.

## F6 — Sequenciador Completo
- **Objetivo:** implementar todo o motor sequenciador sample-accurate e o gerador/mutador acid (`core/seq/`).
- **Arquivos:** `core/seq/mna_seq.c`, `mna_acidgen.c`, `mna_midi_sync.c`, `core/model/mna_model.c`, `tests/unit/test_seq.c`.
- **Critérios de aceite:**
  - Suporte completo a: 16/32 steps, comprimento por pista, nota/oitava/accent/slide/tie, probabilidade, condições Elektron (`1:2`, `FILL`, `PRE`, `!PRE`, etc.), swing global/por pista, p-locks e motion recording, bancos + Song Chain, gerador/mutador acid, MIDI Clock IN/OUT (USB + TRS).
  - Testes automatizados garantem **0 amostra de jitter** entre triggers consecutivos em BPM fixo.
  - Testes de determinismo com seed fixa no gerador acid e sincronismo de clock MIDI simulado.
- **Comandos:** `ctest --preset host`.

## F7 — Interface 240×240 ("Performance First")
- **Objetivo:** implementar renderer gráfico RGB565 e fluxos completos de controle conforme `HARDWARE_NOTES.md`.
- **Arquivos:** `core/ui/mna_gfx.c`, `mna_font.c`, `mna_ui.c`, `core/ui/about_links.h` (com `TODO` placeholder), páginas (`steps`, `voice`, `mixer`, `fx`, `song`, `global`, `about`, `splash`), `tests/unit/test_ui.c`.
- **Critérios de aceite:**
  - Dirty rectangles funcionais (não redesenha a tela toda sem necessidade).
  - Todas as páginas e ações (editar steps, selecionar 808/909, ajustar 8 canais do mixer, acionar mutador, ver Song Chain, About com QR code gerado por algoritmo leve em C lendo `about_links.h`) testáveis e navegáveis no simulador `host-sdl`.
  - Nenhum texto de UI menciona marcas da Roland ou nomes antigos.
- **Comandos:** `cmake --build --preset host` + testes de UI (`ctest --preset host`).

## F8 — Persistência em Flash e Backup SysEx
- **Objetivo:** garantir salvamento confiável de projetos e intercâmbio via USB-MIDI SysEx (`core/model/mna_storage.c`, `mna_sysex.c`).
- **Arquivos:** `core/model/mna_storage.c`, `mna_crc32.c`, `mna_sysex.c`, `tools/sysex/`, `tests/unit/test_storage.c`.
- **Critérios de aceite:**
  - Cabeçalho versionado (`magic` + `format_version` + `seq_gen` + `payload_bytes` + `crc32`), escrita atômica em slots A/B.
  - Teste de corrupção proposital de um slot recupera automaticamente o outro slot válido.
  - Ida e volta completa `save -> load -> sysex_encode -> sysex_decode -> load` resulta em projeto **bit-a-bit idêntico**.
- **Comandos:** `ctest --preset host`.

## F9 — Porte para o M-VAVE FM-1 e Validação no `fm1-emu`
- **Objetivo:** implementar `platform/fm1/` sobre o `felucca-bsp` e validar o firmware real no emulador antes de qualquer contato com o aparelho físico.
- **Arquivos:** `platform/fm1/` (`mna_hal_fm1.c`, áudio DMA, dual-core se viável pela F0, display SPI, scan de teclado/encoders/rodas, USB-MIDI + UAC1, TRS MIDI, flash storage), scripts de build gerando `build/moonacid.fwsc`.
- **Critérios de aceite:**
  - Build containerizado limpo sem warnings nem modificações no submodule `felucca-bsp`.
  - Uso de SRAM e Flash dentro dos limites documentados na F0.
  - Firmware `build/moonacid.fwsc` carrega no **`fm1-emu`**, exibe Splash e UI 240×240, responde a teclas/MIDI e toca groove completo no pior caso **sem underruns** e com **CPU ≤ 70 %**.
- **Comandos:** `./tools/docker/build_fm1.sh` (gera `build/moonacid.fwsc`) + verificação de tamanho/símbolos + execução no `fm1-emu`.

## F10 — Vitrine Web (GitHub Pages)
- **Objetivo:** criar a página web pública de divulgação, testes e manutenção em `web/`.
- **Arquivos:** `web/index.html`, `web/app.js`, `web/style.css`, integração do build WASM (`platform/web/`), módulo WebMIDI para flash de `.fwsc` e módulo WebMIDI SysEx para backup/restauração de projetos, seção de créditos/links lendo configuração centralizada.
- **Critérios de aceite:**
  - Site estático funciona localmente via servidor HTTP simples sem erros no console.
  - Emulador WASM gera som e responde aos controles; exportação/importação de arquivo `.syx`/`.json` testada com `tools/sysex`.
  - Aviso claro de que não há afiliação com Roland ou M-VAVE e instruções de segurança antes de flashear.
- **Comandos:** `cmake --preset web && cmake --build --preset web` + validação da pasta `web/`.

## F11 — Documentação do Usuário e Release `v1.0.0`
- **Objetivo:** preparar toda a documentação final de uso, recuperação segura e empacotamento da v1.0.0.
- **Arquivos:** `docs/en/USER_MANUAL.md`, `docs/pt/MANUAL_USUARIO.md`, `docs/pt/FLASHING.md` (passo a passo seguro para a F12 manual, incluindo backup do firmware original e recuperação via `M-UPGRADE`), `NOTICE` revisado, `CHANGELOG.md`, `README.md` atualizado para v1.0.0, tag git `v1.0.0`.
- **Critérios de aceite:**
  - Todos os presets (`host`, `test`, `web`, e build `fm1` via Docker) passam 100 % após os últimos ajustes.
  - Todos os links internos dos documentos verificados.
  - Release pronta para a **Fase 12 manual** do usuário.
- **Comandos:** rodar todos os comandos da seção `# COMANDOS DE VERIFICAÇÃO`.

---

# COMANDOS DE VERIFICAÇÃO

Estes comandos devem passar integralmente ao final do projeto (e seus subconjuntos ao final de cada fase aplicável):

```powershell
# 1. Host & Testes Unitários (Windows / Linux)
cmake --preset host
cmake --build --preset host
ctest --preset host --output-on-failure

# 2. Renders Offline de Áudio (WAV)
./build/host/tools/render_wav --voice acid --out out/renders/verify_acid.wav
./build/host/tools/render_wav --voice drums_ab --out out/renders/verify_drums.wav

# 3. Benchmark de Pior Caso (deve imprimir carga <= 70% e retornar exit code 0)
./build/host/tools/bench --worst-case --max-load 70

# 4. Build WebAssembly / Vitrine Web
cmake --preset web
cmake --build --preset web

# 5. Build FM-1 em Container Linux x86-64 (gera build/moonacid.fwsc, SEM flashear)
docker build -t moonacid-fm1-builder -f tools/docker/Dockerfile .
docker run --rm -v "${PWD}:/work" -w /work moonacid-fm1-builder ./tools/docker/build_fm1.sh
```

---

# PONTOS DE PARADA

**PARE imediatamente e peça orientação ao usuário** (não improvise nem tente contornar silenciosamente) se qualquer uma destas situações ocorrer:

1. **Divergência crítica de hardware na F0:** o `felucca-bsp` revelar ausência de FPU de hardware no `pi32v2`, ausência/instabilidade de API de áudio ou de Core 1, memória insuficiente para a arquitetura planejada, ou layout físico de encoders/teclas incompatível com o mapeamento esperado.
2. **Conflito de nome sério na F0:** busca indicar colisão grave de marca registrada ou projeto homônimo ativo de áudio/synth com o nome **MOONACID**.
3. **Orçamento de CPU estourado:** após otimizações razoáveis em C11 (e uso de ponto fixo/dual-core quando aplicável), o pior caso continuar acima de **70 %** de carga.
4. **Necessidade de modificar o `felucca-bsp`:** qualquer alteração em arquivo dentro de `third_party/felucca-bsp/` exige autorização prévia (por causa da licença MPL-2.0 e manutenção do submodule).
5. **Fim das Fases F3 e F4:** gerar os WAVs em `out/renders/` e solicitar **aprovação auditiva** do usuário antes de consolidar o timbre final no mixer.
6. **Qualquer ação de hardware ou publicação:** **NUNCA** executar flash no dispositivo físico e **NUNCA** publicar sites/releases online (GitHub Pages / push remoto) sem confirmação explícita.
