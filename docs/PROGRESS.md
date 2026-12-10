# PROGRESS — MOONACID

## Estado atual: F0 parcialmente concluída — PARADA para decisão do usuário

### Feito
- `third_party/felucca-bsp` adicionado como submodule (commit fixo `eb01a61`), sem modificações.
- Hardware analisado a partir do código do BSP → `docs/pt/HARDWARE_NOTES.md`.
- Checagem de nome MOONACID: sem conflito sério.

### Pendente na F0
- Docker/WSL e toolchain JieLi indisponíveis nesta máquina → `hwtest` não compilado; `tools/docker/*` não criados (não verificáveis).
- Sem compilador C/Emscripten para builds host/web.

### Pontos de parada acionados
1. Não existem rodas Mod/Pitch no FM-1 (há 7 encoders + 14 botões + 27 teclas + pot MASTER).
2. FPU não confirmada; Core 1 instável em algumas unidades; CPU a 360 MHz (não 240).
3. Ambiente sem Docker/WSL/compilador.

### Métricas
RAM/Flash/CPU%: n/a (nenhum código ainda).
