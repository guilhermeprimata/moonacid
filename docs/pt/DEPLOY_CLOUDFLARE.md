# Deploy no Cloudflare Pages — Ecossistema Projeto Primata

Arquitetura oficial dos 3 endereços sob o domínio **`projetoprimata.com`** (100% gratuito no Cloudflare Pages, com SSL automático e CDN global):

| Subdomínio / URL | Papel | Pasta pronta neste repositório |
|---|---|---|
| **`https://www.projetoprimata.com`** | **Hub Unificado** (apresenta `pp.games` + `pp.audiotech` juntos com filtro interativo + portas claras para cada site dedicado) | [`sites/hub/`](../../sites/hub/) (artefato CI `pp-hub-site`) |
| **`https://audiotech.projetoprimata.com`** | **Portal Dedicado `pp.audiotech`** (`/` Hub AudioTech, `/moonacid/` Simulador FM-1 WASM + download `.fwsc`, `/moonix/` DAW em produção) | [`web/`](../../web/) (artefato CI `pp-audiotech-site`) |
| **`https://games.projetoprimata.com`** | **Portal Dedicado `pp.games`** (seu site atual de jogos: Capital Criminal, Quickplay, Collection Two + ponte discreta para AudioTech) | Seu projeto atual de jogos + snippet [`sites/games_bridge_snippet.html`](../../sites/games_bridge_snippet.html) |

---

## Passo a Passo Rápido no Painel Cloudflare

### 1. Publicar `audiotech.projetoprimata.com` (`pp.audiotech`)
1. No Cloudflare Dashboard → **Workers & Pages** → **Create** → **Pages** → **Upload assets** (Direct Upload) — ou via CLI:
   ```powershell
   npx wrangler pages deploy c:\Moominix\web --project-name pp-audiotech
   ```
   *(A pasta `c:\Moominix\web` já contém `wasm/moonacid.{js,wasm}` e `downloads/moonacid.fwsc` + `.sha256` prontos! Você também pode baixar o artefato `pp-audiotech-site` direto do GitHub Actions.)*
2. Na aba **Custom domains** do projeto `pp-audiotech`, adicione:
   - `audiotech.projetoprimata.com` *(o Cloudflare cria o CNAME e o certificado HTTPS automaticamente)*.

### 2. Migrar seu site atual de jogos para `games.projetoprimata.com` (`pp.games`)
1. No seu projeto Cloudflare Pages atual de jogos (ex.: `projeto-primata-games`):
   - Em **Custom domains**, adicione `games.projetoprimata.com`.
   - Opcionalmente, cole o bloco discreto de [`sites/games_bridge_snippet.html`](../../sites/games_bridge_snippet.html) no topo ou rodapé para manter a ponte mútua `pp.games` ↔ `pp.audiotech` ↔ `www.projetoprimata.com`.
   - Remova `www.projetoprimata.com` e `projetoprimata.com` do projeto antigo de jogos (para liberá-los para o novo Hub Unificado no passo 3).

### 3. Publicar o Hub Unificado em `www.projetoprimata.com` (e apex `projetoprimata.com`)
1. Crie um projeto Pages chamado `pp-hub` e faça upload da pasta `c:\Moominix\sites\hub` (ou via CLI):
   ```powershell
   npx wrangler pages deploy c:\Moominix\sites\hub --project-name pp-hub
   ```
2. Em **Custom domains** de `pp-hub`, adicione:
   - `www.projetoprimata.com`
   - `projetoprimata.com` (ou configure Redirect Rule `projetoprimata.com/*` → `https://www.projetoprimata.com/$1` 301).

---

## Verificação Pós-Deploy
1. Acesse `https://www.projetoprimata.com` e teste as abas `Tudo (Unificado)` / `pp.games` / `pp.audiotech` (atalhos `1`, `2`, `3`).
2. Acesse `https://audiotech.projetoprimata.com/moonacid/`, clique em **PLAY** e confira o áudio sem ruído inicial, o highlight do `MIXER`, a sensibilidade do `CUTOFF` e o botão **Baixar moonacid.fwsc**.
3. Abra a tela `ABOUT` no simulador (ou no `fm1-live`) e aponte a câmera do celular para o **QR Code** — ele deve abrir diretamente `https://audiotech.projetoprimata.com`.
