# PROGRESS — MOONACID

## Estado atual: F8 concluída -> Iniciando F9 (Porte FM-1)

### Concluído
- **F0–F7:** Toolchain, HAL, CI, DSP base, vozes ACID A/B, bateria 808/909-style, mixer 8ch + FX, sequenciador sample-accurate, UI 240×240.
- **F8:** Persistência atômica A/B com CRC32 (`mna_crc32.c`, `mna_storage.c`), protocolo SysEx 7-bit (`mna_sysex.c`), `tools/sysex/sysex_tool.c`, `tests/unit/test_storage.c`.

### Métricas
- Testes unitários: 8/8 passando.
- Projeto serializado em SysEx: 57.219 bytes validados (`sysex_tool --verify`).
- Benchmark pior caso: `est_fm1_360mhz=34.63%` (meta ≤ 70%).
