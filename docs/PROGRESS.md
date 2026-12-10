# PROGRESS — MOONACID

## Estado atual: F5 concluída -> Iniciando F6 (Sequenciador Completo)

### Concluído
- **F0–F4:** Toolchain, HAL, CI, DSP base, vozes ACID A/B, bateria 808/909-style 100% sintetizada.
- **F5:** Mixer de 8 canais na ordem oficial (`core/include/mna/mixer.h`, `core/mixer/mna_{mixer,comp,delay,reverb,master}.c`), `tests/unit/test_mixer.c`, `tools/bench/bench_main.c`.

### Métricas
- Testes unitários: 5/5 (`test_spsc`, `test_dsp`, `test_acid`, `test_drums`, `test_mixer`).
- Benchmark pior caso (6 vozes + 8ch + sidechain + FX): `host=2.89%`, `est_fm1_360mhz=34.63%` (meta ≤ 70%).
