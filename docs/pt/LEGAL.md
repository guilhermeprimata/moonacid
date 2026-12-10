# Questões Legais, Licenças e Marcas — MOONACID

---

## 1. Licença do Projeto: GPL-3.0

O código original do **MOONACID Firmware** é distribuído sob a **GNU General Public License v3.0 (GPL-3.0)**.
- Qualquer pessoa pode baixar, estudar, usar, modificar e redistribuir o firmware gratuitamente.
- Qualquer trabalho derivado distribuído publicamente **deve permanecer open-source sob a mesma licença GPL-3.0** e preservar os avisos de autoria, direitos autorais e créditos do projeto original — alinhado ao objetivo de divulgação dos seus outros projetos.
- O texto oficial integral da GPL-3.0 deve ser salvo em `LICENSE` na raiz do repositório.

---

## 2. Compatibilidade com o `felucca-bsp` (MPL-2.0)

- O [`felucca-bsp`](https://github.com/hugelton/felucca-bsp) é licenciado sob a **Mozilla Public License 2.0 (MPL-2.0)** e inclui componentes do SDK JieLi (Apache-2.0), conforme seu próprio arquivo `NOTICE`.
- A **MPL-2.0 é compatível com a GPL-3.0** quando o projeto combinado é distribuído sob GPL-3.0, desde que:
  1. O `felucca-bsp` seja mantido intacto como `git submodule` em `third_party/felucca-bsp/`.
  2. Caso qualquer arquivo existente do `felucca-bsp` precise ser modificado no futuro, essas alterações permaneçam disponíveis sob MPL-2.0 (por regra deste projeto, **não modificaremos** arquivos do BSP sem autorização explícita).
  3. Todas as atribuições originais sejam preservadas em `NOTICE`.

---

## 3. Política de "Referência Sem Cópia"

Projetos comunitários como **X0X** (GPL-3.0), **Felucca** (GPL-3.0) e **Open303** (MIT) são referências valiosas para entender comportamento musical e restrições do chip, **mas o MOONACID é escrito 100% do zero**:
- **Proibido** copiar e colar código, tabelas ou headers desses projetos.
- O estudo serve apenas para confirmar convenções de hardware (junto ao BSP) e comparar sonoridade/fluxo musical.
- Todas as escolhas de implementação de DSP, sequenciador e UI pertencem ao código original em `core/` e `platform/`.

---

## 4. Marcas Registradas e Identidade

### Nome do Produto: **MOONACID**
- O projeto foi inicialmente esboçado com o nome "Moominix", mas foi renomeado antes do início do código para **MOONACID** (prefixo `mna_`) para evitar qualquer conflito com a marca registrada *Moomin* (Moomin Characters Oy).
- **Ação obrigatória na Fase 0:** realizar busca rápida por marcas registradas ou projetos de software/áudio já existentes com o nome "MOONACID" antes de congelar o nome para a release pública.

### Marcas de Terceiros (Roland e M-VAVE)
- **"TB-303"**, **"TR-808"**, **"TR-909"** e **"Roland"** são marcas registradas da Roland Corporation.
- **"M-VAVE"** e **"FM-1"** são marcas da fabricante do hardware.
- **Regras para UI e código:**
  - Na tela do aparelho, parâmetros e presets, usar exclusivamente rótulos genéricos/descritivos: **`ACID A`**, **`ACID B`**, **`808-style`**, **`909-style`**, **`x0x-style`**.
  - Menções a "TB-303", "TR-808" e "TR-909" são permitidas apenas de forma descritiva na documentação para explicar o som/inspiração.
  - **Zero ROMs ou samples proprietários:** toda bateria e síntese é 100% matemática/sintetizada em tempo real.
- Todo material público (`README.md`, manual, página web) deve conter o aviso:
  > *"MOONACID is an independent open-source project and is not affiliated with, endorsed by, or sponsored by Roland Corporation or M-VAVE."*

---

## 5. Modelo do Arquivo `NOTICE`

O arquivo `NOTICE` na raiz do repositório deverá seguir esta estrutura (atualizado na F1 e revisado na F11):

```text
MOONACID Firmware
Copyright (C) 2026 <Autor / Projeto>
Licensed under the GNU General Public License v3.0 (see LICENSE).

This project builds on and/or incorporates the following third-party components:

1. felucca-bsp
   Repository: https://github.com/hugelton/felucca-bsp
   License: Mozilla Public License 2.0 (MPL-2.0)
   Contains components from the JieLi SDK (Apache License 2.0) and community
   contributors; see third_party/felucca-bsp/NOTICE and LICENSING.md.

2. <Test framework header-only escolhido na F1>
   License: <MIT / BSD / etc.>

3. <Qualquer fonte tipografica open-source usada no renderer 240x240, ex. SIL OFL 1.1>
   License: <SIL OFL 1.1 / Public Domain>

Trademarks:
"Roland", "TB-303", "TR-808", and "TR-909" are registered trademarks of Roland
Corporation. "M-VAVE" is a trademark of its respective owner. MOONACID is an
independent community firmware and is not affiliated with either company.
```
