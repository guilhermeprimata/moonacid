# Ecossistema do M-VAVE FM-1

> [!IMPORTANT]
> As especificações técnicas abaixo foram levantadas a partir de repositórios e documentação da comunidade antes da inspeção local do SDK. **Todos os números, pinagens, memória livre e contagem exata de controles físicos devem ser verificados no código do `felucca-bsp` durante a Fase 0** e registrados em `docs/pt/HARDWARE_NOTES.md`.

---

## 1. Hardware do M-VAVE FM-1 (a confirmar na F0)

| Componente | Especificação levantada na comunidade |
|---|---|
| **SoC / MCU** | JieLi **AC791N / WL82** |
| **Arquitetura de CPU** | JieLi `pi32v2` (RISC 32-bit com palavras de 16-bit, linhagem derivada de Blackfin), dual-core |
| **Clock** | ~240 MHz via PLL (cristal externo de 24 MHz) |
| **Memória** | NOR Flash XIP mapeada em `0x02000000` + SRAM interna; kernel baseado em FreeRTOS SMP no SDK original |
| **Áudio** | Codec/DAC interno com DMA em blocos (tipicamente 64 amostras @ ~44.100–44.118 Hz) |
| **Display** | TFT colorido **240×240** (classe ST7789, RGB565 via SPI) |
| **Controles** | 27 teclas de silicone em layout piano; rodas de Pitch/Mod via ADC; encoders rotativos (fontes divergem entre 2 encoders e 4 encoders + Select/Presets — **verificar na F0**) |
| **Conectividade** | USB composto (USB-MIDI + USB Audio Class 1), UART MIDI via TRS 3,5 mm, BLE-MIDI |

> [!CAUTION]
> **Revisões de hardware:** relatos da comunidade indicam que lotes mais recentes do FM-1 podem trazer **chips de flash interna diferentes**. Antes de flashear na Fase 12, conferir compatibilidade com o `felucca-bsp` e ter o **M-UPGRADE** oficial da M-VAVE preparado para restaurar o firmware original se necessário.

---

## 2. Toolchain e Ambiente de Build (Windows → Linux x86-64)

- O compilador oficial da JieLi (`clang 4.0.1` com target `pi32v2`) é distribuído **exclusivamente para Linux x86-64**.
- Como o desenvolvimento ocorre no Windows (`c:\Moominix`), o build do alvo `fm1` roda dentro de um **container Docker** (`debian:bookworm-slim`) ou **WSL2**, mantendo o ambiente reprodutível e isolado.
- O núcleo `mna_core`, o simulador `host-sdl` e os testes unitários compilam nativamente no Windows (CMake + compilador C11 local) e no Linux (CI).

---

## 3. Componentes do Ecossistema

### Base escolhida
- **`hugelton/felucca-bsp`** (licença **MPL-2.0**): Board Support Package que isola clocks, interrupções, layout de flash, DMA de áudio, display SPI, USB e boot dual-core (`chip/fm1_cpu1.*` experimental). **Não inclui engine de som nem UI** — ponto de partida ideal para um firmware 100% próprio.

### Ferramentas de Empacotamento e Emulação
- **`fm1pkg.py`**: empacota o binário compilado no formato flashável `.fwsc`.
- **`fm1_install.py` / instaladores WebMIDI**: enviam o `.fwsc` ao aparelho via USB-MIDI SysEx *(proibido executar contra hardware durante as fases automatizadas)*.
- **`joakimeriksson/fm1-emu`**: emulador em Rust/WASM capaz de rodar `.fwsc` diretamente no navegador (CPU `pi32v2`, tela 240×240, áudio e entrada MIDI/teclado), permitindo validar o firmware antes de encostar no aparelho físico.

### Referências de Estudo (Sem Cópia de Código)
- **`hugelton/Felucca`**: firmware open-source original sobre o `felucca-bsp`.
- **`charlesvestal/fm1-x0x` (X0X, GPL-3.0)**: groovebox estilo ReBirth no FM-1 com duas 303 (via `Open303` MIT), bateria 808/909 e breakbeat slicer.
- **`ATEK303` / `ASS-ID`**: outro projeto de acid groovebox para o FM-1.
- **`m-vave/fm1_open`**: SDK oficial da M-VAVE (mantém o motor FM fechado em blob binário — **não serve** ao MOONACID e não será usado).
- **Documentação reversa:** `fm1-dev/wiki`, `AL-255/FM-1-RE`, `aroum/fm1-custom-fw`, `2bbb/fm1-firmware-collection`.

---

## 4. Diferenciação do MOONACID vs Projetos Existentes (X0X / ATEK303)

Embora já existam firmwares acid no FM-1, o **MOONACID** ocupa uma proposta própria:
1. **Arquitetura de mixer em 8 canais com barramentos reais:** `Drums Group` e `Elsekick Group` ordenados explicitamente para controle rítmico e **sidechain do Kick** atuando tanto no `Elsekick Group` quanto nas duas linhas `ACID A/B`.
2. **Bateria 100% sintetizada e comutável:** todas as peças (`Kick`, `Ride`, `Clap`, `Hihats`) sintetizadas em tempo real sem nenhum sample, com seletor `808-style` / `909-style` por peça.
3. **Sequenciador moderno completo:** condições de disparo estilo Elektron (`1:2`, `FILL`, `PRE`…), probabilidade por step, p-locks/motion, swing por pista e gerador acid integrados.
4. **Núcleo portátil (`mna_core`):** projetado desde o dia 1 com `hal/mna_hal.h` limpa para migrar futuramente para **Electro-Smith Daisy**, **Synthstrom Deluge** e versões desktop/web.
5. **Vitrine e identidade próprias:** distribuição gratuita com página web integrada (emulador, instalador, backup SysEx) voltada a divulgar seus demais projetos.
