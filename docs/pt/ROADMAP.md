# Roadmap — MOONACID Firmware

O desenvolvimento é dividido em **12 fases automatizadas/assistidas (`F0`–`F11`)** executadas via `/goal` (sem tocar no hardware real) e **1 fase final manual (`F12`)** feita diretamente por você no M-VAVE FM-1.

## Dependências Entre Fases

```mermaid
flowchart LR
    F0["F0: Reconhecimento e Toolchain"] --> F1["F1: Esqueleto, HAL e CI"]
    F1 --> F2["F2: DSP Base"]
    F2 --> F3["F3: Vozes ACID A/B"]
    F2 --> F4["F4: Bateria 808/909 Synth"]
    F3 --> F5["F5: Mixer 8ch, Grupos e FX"]
    F4 --> F5
    F5 --> F6["F6: Sequenciador Completo"]
    F6 --> F7["F7: UI 240x240"]
    F6 --> F8["F8: Persistência e SysEx"]
    F7 --> F9["F9: Porte FM-1 (fm1-emu)"]
    F8 --> F9
    F9 --> F10["F10: Vitrine Web"]
    F10 --> F11["F11: Manual e Release v1.0"]
    F11 --> F12["F12: Flash Hardware (Manual)"]
```

---

## Plano Detalhado por Fase

| Fase | Entregas Principais | Critérios de Saída |
|---|---|---|
| **F0 — Reconhecimento** | Ambiente de build Linux x86-64 via Docker/WSL2; `felucca-bsp` adicionado como submodule em commit fixo; compilação do exemplo `hwtest` (**sem flashear**); checagem rápida de conflito de marca/nome para **MOONACID**; criação de `docs/pt/HARDWARE_NOTES.md`. | `.fwsc` de exemplo gerado com sucesso; `HARDWARE_NOTES.md` preenchido com dados verificados no código do BSP (FPU sim/não, sample rate, RAM/flash, pinout de teclas/encoders/rodas, API de áudio, suporte ao Core 1). |
| **F1 — Esqueleto e HAL** | `CMakeLists.txt` + `CMakePresets.json` (`host`, `test`, `web`); `hal/mna_hal.h`; esqueletos `platform/host-sdl`, `platform/test`, `platform/web`; framework de testes unitários; GitHub Actions. | Janela SDL toca um seno limpo sem falhas; `ctest --preset host` verde; build WASM abre e gera som no navegador. |
| **F2 — DSP Base** | Osciladores PolyBLEP (`saw`, `square`, `sine`, `tri`); filtros ZDF/TPT (SVF + base ladder); geradores de envelope; ruído branco/rosa; saturadores e oversampling 2×; smoothers; `tools/render_wav`. | Testes unitários de resposta em frequência, estabilidade e anti-aliasing passando; `render_wav` gera WAVs válidos. |
| **F3 — Vozes ACID ×2** | Motor próprio para `ACID A` e `ACID B`: oscilador saw/square, filtro diode-ladder ZDF (18/24 dB), envelope de filtro, circuito de accent (com acúmulo em accents seguidos), slide RC (~60 ms), VCA, extras opcionais estilo Devilfish e overdrive por voz. | Testes automáticos verdes; benchmark preliminar dentro do orçamento; **aprovação auditiva sua** sobre renders de referência em `out/renders/`. |
| **F4 — Bateria 808/909** | Vozes **100% sintetizadas** (zero samples), cada uma com seletor `808-style` / `909-style`: Kick (bridged-T vs pitch-env+click), Clap (rajadas + cauda), Hihats (banco metálico 6-osc + BPF/HPF, closed/open com choke), Ride (banco metálico + decay). | Renders A/B `808-style` vs `909-style` por peça gerados; **aprovação auditiva sua**. |
| **F5 — Mixer 8ch e FX** | Grafo completo na ordem oficial (`1:Drums`, `2:Kick`, `3:Elsekick`, `4:Ride`, `5:Clap`, `6:Hihats`, `7:AcidA`, `8:AcidB`); vol/pan/mute/solo/drive; compressor nos grupos com sidechain do Kick; sends de Delay sincronizado (tape/ping-pong) e Reverb leve; DJ filter; Bitcrusher; Master comp + Limiter. | Testes de roteamento (mute de grupo, sidechain reduzindo RMS) verdes; `tools/bench --worst-case` registra carga **≤ 70 %**. |
| **F6 — Sequenciador** | Modelo de padrões (16/32 steps, comprimento por pista); nota/oitava/accent/slide/tie; probabilidade e condições estilo Elektron; swing global e por pista; p-locks e gravação de motion; bancos + Song Chain; gerador/mutador acid; MIDI Clock IN/OUT (USB + TRS). | Testes no host comprovam **jitter de 0 amostra** nos limites de step; testes de mutador e MIDI Clock verdes. |
| **F7 — Interface 240×240** | Renderer RGB565 com dirty rectangles; mapeamento "performance first" alinhado ao `HARDWARE_NOTES.md` da F0; páginas `STEPS`, `VOICE`, `MIXER`, `FX`, `SONG`, `GLOBAL`, `ABOUT` (lendo `core/ui/about_links.h`) + Splash Screen. | Fluxo completo navegável e musicalmente usável no simulador `host-sdl`. |
| **F8 — Persistência e SysEx** | Formato binário versionado com magic + versão + CRC32; escrita atômica em slots A/B; protocolo SysEx de backup/restauração de projeto e padrões. | Testes de ida e volta `save -> load -> sysex_export -> sysex_import` bit-a-bit idênticos; teste de recuperação após corrupção simulada de um slot. |
| **F9 — Porte FM-1** | Implementação de `platform/fm1` sobre o `felucca-bsp`; particionamento dual-core (se suportado pela F0); geração de `build/moonacid.fwsc`; validação completa no `fm1-emu`. | `moonacid.fwsc` compila limpo, roda no `fm1-emu` sem underruns de áudio e com carga medida dentro do orçamento (≤ 70 %). |
| **F10 — Vitrine Web** | Site estático em `web/` pronto para GitHub Pages: emulador WASM interativo, instalador WebMIDI/SysEx para `.fwsc`, ferramenta de backup/restore de projetos via SysEx, espaço de divulgação lendo links configuráveis. | Página abre localmente sem erros de console; fluxo WASM + export/import SysEx validados. |
| **F11 — Documentação e v1.0** | Manual do usuário completo em **EN e PT** (`docs/en/`, `docs/pt/`); guia `docs/pt/FLASHING.md`; atualização final de `NOTICE`, `CHANGELOG.md` e tag `v1.0.0`. | Checklist completo de release verde; todas as suítes de testes e builds (`host`, `test`, `web`, `fm1`) passando. |
| **F12 — Hardware *(Manual)*** | **Executada somente por você:** backup do aparelho original, verificação da revisão de flash e gravação do `moonacid.fwsc` no FM-1 físico com `M-UPGRADE` pronto para reversão. | Firmware rodando estável no seu FM-1 físico. |
