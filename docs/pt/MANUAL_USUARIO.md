# MOONACID Firmware v1.0.0 — Manual do Usuário

> **Aviso:** O MOONACID é um projeto open-source independente (GPL-3.0) e **não tem afiliação com a Roland Corporation nem com a M-VAVE**. Termos como `808-style`, `909-style` e `x0x-style` são apenas descritivos.

---

## 1. Visão Geral dos 8 Canais

O MOONACID combina 2 vozes de acid bass e 4 peças de bateria **100% sintetizadas em tempo real** (zero samples), organizadas nesta ordem fixa no mixer:

1. `Drums Group` — soma os canais 2 a 6 com compressor de barramento
2. `Kick` — sintetizado `808-style` (bridged-T) ou `909-style` (varredura de pitch + click)
3. `Elsekick Group` — soma os canais 4 a 6 com compressor + sidechain do Kick
4. `Ride` — prato metálico sintetizado `909-style` / `808-style`
5. `Clap` — rajadas múltiplas de ruído filtrado (`808-style` / `909-style`)
6. `Hihats` — closed e open com choke mútuo (`808-style` / `909-style`)
7. `ACID A` — oscilador PolyBLEP saw/square, filtro diode-ladder ZDF 18/24 dB, circuito de accent acumulativo, slide ~60 ms, overdrive dedicado 2× e sidechain do Kick
8. `ACID B` — segunda voz acid independente

## 2. Controles e Páginas ("Performance First")

- **Teclas frontais:** funcionam como os 16 steps da pista selecionada (página `1..16` / `17..32`), ou teclado ao vivo no modo Note.
- **Encoders 0–3:** editam os parâmetros da página ativa.
- **Encoder 4:** controle direto de **Cutoff** da voz ACID ativa.
- **Encoder 5:** controle direto do **Filtro DJ** no Master (LP / Bypass / HP).
- **Encoder 6:** troca de página / navegação.

### Páginas
- `STEPS`, `VOICE`, `MIXER`, `FX`, `SONG`, `GLOBAL` e `ABOUT` (com QR Code e créditos).

## 3. Salvamento e Backup SysEx

Os projetos são gravados de forma atômica em dois slots A/B com verificação **CRC32**. Você também pode exportar e restaurar backups `.syx` completos pela vitrine web (`web/index.html`) ou pela ferramenta `sysex_tool`.
