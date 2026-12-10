# PROGRESS — MOONACID

## Estado atual: F0 concluída (ambiente host/web habilitado) -> Iniciando F1

### F0 — Concluído
- `third_party/felucca-bsp` adicionado como git submodule em commit fixo (`eb01a61`), sem modificações locais.
- Hardware verificado no código do BSP e documentado em `docs/pt/HARDWARE_NOTES.md`:
  - SoC JieLi AC791N (`pi32v2`), clock stock 360 MHz, áudio 44.117,647 Hz em `int32_t` Q23 via `ALNK0` DMA.
  - 7 encoders, 14 botões, 27 teclas de nota, pot `MASTER` (sem rodas Mod/Pitch).
  - Core 1 instável em algumas unidades → v1.0 usará single-core @ 360 MHz.
- Checagem de nome MOONACID: sem conflito sério.
- Decisões do usuário registradas: encoders dedicados para Cutoff ativo e DJ Filter; autorização de instalação de compiladores locais.
- Criados `tools/docker/Dockerfile` e `tools/docker/build_fm1.sh` (Docker/WSL não disponíveis neste host Windows, prontos para Linux/CI).
- Instalado localmente: WinLibs GCC 16.2.0 + Emscripten SDK (`emsdk`).

### Métricas
- RAM/Flash FM-1: a medir na F9.
- Carga CPU: meta ≤ 70% (@ 360 MHz single-core ≈ 8.160 ciclos/frame).
