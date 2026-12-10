# Guia Seguro de Gravação (Fase 12 Manual) — M-VAVE FM-1

> [!CAUTION]
> **Leia tudo antes de conectar seu M-VAVE FM-1.** Nenhuma etapa automatizada deste repositório grava firmware no hardware. A gravação na Fase 12 é feita manualmente por você, por sua conta e risco.

---

## 1. Pré-requisitos de Segurança
1. **Faça backup completo** dos seus patches e projetos de fábrica usando as ferramentas oficiais da M-VAVE.
2. **Tenha o `M-UPGRADE` oficial da M-VAVE** e a imagem do firmware original de fábrica baixados no PC para poder reverter a qualquer momento.
3. **Verifique a revisão do chip de flash** do seu FM-1 conforme as notas da comunidade e do `third_party/felucca-bsp/docs/FLASH.md` (lotes recentes podem usar chips de flash diferentes).
4. **Teste antes no emulador `fm1-emu`** no navegador para confirmar o comportamento esperado antes de gravar no aparelho real.

## 2. Gerando o `build/moonacid.fwsc` (em Linux x86-64 / Docker)
Em uma máquina com Docker e o toolchain Linux x86-64 da JieLi (`pi32v2`):

```bash
docker build -t moonacid-fm1-builder -f tools/docker/Dockerfile .
docker run --rm -v "${PWD}:/work" -w /work \
  -e JIELI_TOOLCHAIN=/opt/jieli/toolchain \
  moonacid-fm1-builder ./tools/docker/build_fm1.sh
```

O arquivo gerado estará em `build/moonacid.fwsc`.

## 3. Gravando no FM-1 (Manual)
Você pode usar:
- A aba **FM-1 Firmware Installer** na vitrine web (`web/index.html`) em Chrome/Edge via WebMIDI, **ou**
- O utilitário do BSP: `python3 third_party/felucca-bsp/tools/fm1_install.py build/moonacid.fwsc`

## 4. Recuperação em Caso de Falha
O `felucca-bsp` inclui proteção de boot: se duas inicializações consecutivas falharem antes de alcançar o loop principal saudável, o aparelho cai no modo **UBOOT**, permitindo regravar outro `.fwsc` ou restaurar o firmware original via **M-UPGRADE**.
