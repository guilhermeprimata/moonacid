# PROGRESS — MOONACID

## Estado atual: F6 concluída -> Iniciando F7 (Interface 240x240)

### Concluído
- **F0–F5:** Toolchain, HAL, CI, DSP base, vozes ACID A/B, bateria 808/909-style, mixer 8ch + FX.
- **F6:** Modelo de dados estático (`core/model/mna_model.c`), sequenciador sample-accurate (`mna_seq.c`), gerador/mutador acid (`mna_acidgen.c`), MIDI Clock IN/OUT (`mna_midi_sync.c`), integração no `mna_engine_t`.

### Métricas
- Testes unitários: 6/6 (`test_spsc`, `test_dsp`, `test_acid`, `test_drums`, `test_mixer`, `test_seq`), 0 amostras de jitter em BPM fixo.
- Benchmark pior caso: `est_fm1_360mhz=34.63%` (meta ≤ 70%).
