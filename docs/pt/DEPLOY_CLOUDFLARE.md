# Deploy no Cloudflare Workers (Static Assets) — Ecossistema Projeto Primata

Arquitetura oficial em produção dos 3 endereços sob o domínio **`projetoprimata.com`** (Cloudflare Workers com Static Assets + Custom Domains, SSL automático e CDN global):

| Subdomínio / URL | Worker Cloudflare | Papel | Pasta / Config neste repositório |
|---|---|---|---|
| **`https://www.projetoprimata.com`**<br>**`https://projetoprimata.com`** | **`pp-hub`** | **Hub Unificado** (apresenta `pp.games` + `pp.audiotech` em equilíbrio 50/50 com filtro interativo + portas claras para cada site dedicado) | [`sites/hub/`](../../sites/hub/) · [`deploy/hub/cloudflare.config.ts`](../../deploy/hub/cloudflare.config.ts) |
| **`https://audiotech.projetoprimata.com`** | **`pp-audiotech`** | **Portal Dedicado `pp.audiotech`** (`/` Hub AudioTech, `/moonacid/` Simulador FM-1 WASM + download `.fwsc`, `/moonix/` DAW em produção) | [`web/`](../../web/) · [`deploy/audiotech/cloudflare.config.ts`](../../deploy/audiotech/cloudflare.config.ts) |
| **`https://games.projetoprimata.com`** | **`projeto-primata-portal`** | **Portal Dedicado `pp.games`** (site original de jogos preservado sem alterações: Capital Criminal, Quickplay, Collection Two) | Repositório próprio de jogos + snippet opcional [`sites/games_bridge_snippet.html`](../../sites/games_bridge_snippet.html) |

---

## Como Republicar Atualizações (1 comando via `cf` CLI)

Pré-requisito: estar autenticado no CLI oficial da Cloudflare (`npx cf@latest auth login` na conta dona da zona `projetoprimata.com`).

### Atualizar `audiotech.projetoprimata.com` (`pp-audiotech`)
*(Certifique-se antes de que `web/wasm/moonacid.{js,wasm}` e `web/downloads/moonacid.fwsc` + `.sha256` estão atualizados.)*
```powershell
cd c:\Moominix\deploy\audiotech
cmd /c "npx.cmd --yes cf@latest deploy ../../web"
```

### Atualizar `www.projetoprimata.com` e `projetoprimata.com` (`pp-hub`)
```powershell
cd c:\Moominix\deploy\hub
cmd /c "npx.cmd --yes cf@latest deploy ../../sites/hub"
```

### Adicionar a ponte discreta no site `games.projetoprimata.com` (opcional)
No repositório do `projeto-primata-portal`, cole o bloco HTML/CSS de [`sites/games_bridge_snippet.html`](../../sites/games_bridge_snippet.html) no topo ou rodapé para manter a navegação mútua `pp.games` ↔ `pp.audiotech` ↔ `www.projetoprimata.com`.

---

## Checklist de Verificação Pós-Deploy
1. `https://www.projetoprimata.com/` e `https://projetoprimata.com/` → Hub Unificado (50/50 `pp.games` + `pp.audiotech`), abas `Tudo junto` / `pp.games` / `pp.audiotech`.
2. `https://games.projetoprimata.com/` → Portal de Jogos intacto (`Projeto Primata Games | Arcade & Steam`).
3. `https://audiotech.projetoprimata.com/` → Hub `pp.audiotech`.
4. `https://audiotech.projetoprimata.com/moonacid/` → Simulador interativo FM-1 WASM + download `moonacid.fwsc` (`SHA-256` verificado) + guia de flash seguro.
5. `https://audiotech.projetoprimata.com/moonix/` → Página dedicada do MOONIX DAW em produção.
6. Tela `ABOUT` no simulador ou no `fm1-live` → QR Code apontando para `https://audiotech.projetoprimata.com`.
