/* PROJETO PRIMATA — Physical Lighting 3D Engine + Organic Canvas Artworks:
 * 1) Painterly Workbench Backdrop with floating studio dust motes & ink washes
 * 2) Contextualized 80s 12-City Smuggling Route & Police Blitz Radar Map (CAPITAL CRIMINAL)
 * 3) Truly Psychedelic Melting Liquid-Acid Plasma & Lissajous Scope (MOONACID)
 * 4) Real 3D Perspective Tilt + Dynamic Directional Lamp Glare & Shifting Cast Shadows */
(function () {
  const prefersReduced = window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches;
  let activeMode = 'all';

  /* =========================================================================
   * 1. PAINTERLY INK-WASH + FLOATING STUDIO LAMP DUST MOTES BACKDROP
   * ========================================================================= */
  const bg = document.getElementById('hub-canvas');
  if (bg && bg.getContext) {
    const ctx = bg.getContext('2d');
    let w = 0, h = 0, dpr = Math.min(window.devicePixelRatio || 1, 2);
    let mx = 0.5, my = 0.3;

    const blobs = [
      { x: 0.15, y: 0.22, r: 235, col: '#ffac33', sp: 0.42, side: 'games' },
      { x: 0.85, y: 0.24, r: 245, col: '#c2ff34', sp: 0.48, side: 'audio' },
      { x: 0.74, y: 0.78, r: 225, col: '#2ef0e4', sp: 0.44, side: 'audio' },
      { x: 0.22, y: 0.80, r: 225, col: '#ff4569', sp: 0.50, side: 'games' },
      { x: 0.50, y: 0.46, r: 195, col: '#a263ff', sp: 0.34, side: 'both' }
    ];

    /* Organic floating dust motes catching the warm overhead desk lamp */
    const dust = Array.from({ length: 42 }, () => ({
      x: Math.random(),
      y: Math.random(),
      r: 0.6 + Math.random() * 1.6,
      vx: (Math.random() - 0.5) * 0.00018,
      vy: -0.00006 - Math.random() * 0.00014,
      a: 0.12 + Math.random() * 0.36,
      ph: Math.random() * Math.PI * 2
    }));

    function resize() {
      w = window.innerWidth;
      h = window.innerHeight;
      bg.width = Math.floor(w * dpr);
      bg.height = Math.floor(h * dpr);
      ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    }
    resize();
    window.addEventListener('resize', resize, { passive: true });
    window.addEventListener('pointermove', (e) => {
      mx = e.clientX / Math.max(1, w);
      my = e.clientY / Math.max(1, h);
    }, { passive: true });

    let t = 0;
    function tickBg() {
      t += 0.008;
      ctx.clearRect(0, 0, w, h);

      /* Painterly translucent pigment washes */
      blobs.forEach((b, i) => {
        const dim = (activeMode === 'games' && b.side === 'audio') ||
                    (activeMode === 'audiotech' && b.side === 'games');
        ctx.save();
        ctx.globalAlpha = dim ? 0.025 : 0.095;
        ctx.fillStyle = b.col;
        ctx.filter = 'blur(44px)';
        ctx.beginPath();
        const cx = b.x * w + Math.sin(t * b.sp + i * 1.4) * 30 + (mx - 0.5) * 20;
        const cy = b.y * h + Math.cos(t * b.sp * 1.1 + i) * 24 + (my - 0.5) * 16;
        for (let k = 0; k <= 16; k++) {
          const a = (k / 16) * Math.PI * 2;
          const wb = 1 + 0.18 * Math.sin(a * 3 + t + i) + 0.11 * Math.cos(a * 5 - t * 1.2);
          const px = cx + Math.cos(a) * b.r * wb;
          const py = cy + Math.sin(a) * b.r * wb;
          if (k === 0) ctx.moveTo(px, py); else ctx.lineTo(px, py);
        }
        ctx.closePath();
        ctx.fill();
        ctx.restore();
      });

      /* Floating illuminated dust particles in studio lamp beam */
      for (const d of dust) {
        d.x = (d.x + d.vx + 1) % 1;
        d.y = (d.y + d.vy + 1) % 1;
        const twinkle = 0.55 + 0.45 * Math.sin(t * 3.2 + d.ph);
        ctx.globalAlpha = d.a * twinkle;
        ctx.fillStyle = '#fff0cc';
        ctx.beginPath();
        ctx.arc(d.x * w + (mx - 0.5) * 10 * d.r, d.y * h + (my - 0.5) * 8 * d.r, d.r, 0, Math.PI * 2);
        ctx.fill();
      }
      ctx.globalAlpha = 1;

      if (!prefersReduced) requestAnimationFrame(tickBg);
    }
    tickBg();
  }

  /* =========================================================================
   * 2. CAPITAL CRIMINAL — 80s NOIR 12-CITY SMUGGLING & POLICE BLITZ RADAR MAP
   * ========================================================================= */
  const gameCanvas = document.getElementById('mini-game-canvas');
  if (gameCanvas && gameCanvas.getContext) {
    const ctx = gameCanvas.getContext('2d');
    const cw = gameCanvas.width, ch = gameCanvas.height;
    const mapH = ch - 24;

    const cities = [
      { id: 'MIA', x: 0.12, y: 0.34 },
      { id: 'BOG', x: 0.23, y: 0.68 },
      { id: 'SP',  x: 0.34, y: 0.56 },
      { id: 'RIO', x: 0.41, y: 0.74 },
      { id: 'NYC', x: 0.25, y: 0.20 },
      { id: 'LIS', x: 0.51, y: 0.36 },
      { id: 'PAR', x: 0.59, y: 0.20 },
      { id: 'ROM', x: 0.67, y: 0.40 },
      { id: 'CAS', x: 0.56, y: 0.64 },
      { id: 'CAI', x: 0.75, y: 0.54 },
      { id: 'HKG', x: 0.85, y: 0.68 },
      { id: 'TKY', x: 0.91, y: 0.28 }
    ];

    const routes = [
      [0, 1], [1, 2], [2, 3], [0, 4], [4, 5], [5, 6],
      [6, 7], [5, 8], [7, 9], [8, 9], [9, 10], [10, 11], [3, 8], [6, 11]
    ];

    const shipments = [
      { r: 0, p: 0.08, sp: 0.0075 },
      { r: 4, p: 0.35, sp: 0.0062 },
      { r: 9, p: 0.68, sp: 0.0085 },
      { r: 12, p: 0.20, sp: 0.0068 }
    ];

    let frame = 0;
    let raidedCity = 3; /* RIO */

    function drawCrimeMap() {
      frame++;
      if (frame % 165 === 0) raidedCity = (raidedCity + 5) % cities.length;

      /* Gritty aged paper-CRT surface */
      const bgGrad = ctx.createRadialGradient(cw * 0.5, mapH * 0.5, 18, cw * 0.5, mapH * 0.5, cw * 0.65);
      bgGrad.addColorStop(0, '#181116');
      bgGrad.addColorStop(1, '#090608');
      ctx.fillStyle = bgGrad;
      ctx.fillRect(0, 0, cw, ch);

      /* Hand-ruled cartography grid */
      ctx.strokeStyle = 'rgba(255, 172, 51, 0.09)';
      ctx.lineWidth = 1;
      for (let gx = 28; gx < cw; gx += 42) {
        ctx.beginPath(); ctx.moveTo(gx, 0); ctx.lineTo(gx, mapH); ctx.stroke();
      }
      for (let gy = 22; gy < mapH; gy += 28) {
        ctx.beginPath(); ctx.moveTo(0, gy); ctx.lineTo(cw, gy); ctx.stroke();
      }

      /* Rotating subtle radar sweep arm from raided city */
      const rc = cities[raidedCity];
      const rx = rc.x * cw, ry = rc.y * mapH;
      const sweepA = (frame * 0.045) % (Math.PI * 2);
      ctx.save();
      ctx.translate(rx, ry);
      ctx.fillStyle = 'rgba(255, 69, 105, 0.14)';
      ctx.beginPath();
      ctx.moveTo(0, 0);
      ctx.arc(0, 0, 44, sweepA, sweepA + 0.55);
      ctx.closePath();
      ctx.fill();
      ctx.restore();

      /* Dotted smuggling routes */
      ctx.save();
      ctx.setLineDash([3, 4]);
      ctx.strokeStyle = 'rgba(255, 172, 51, 0.36)';
      ctx.lineWidth = 1.25;
      for (const [a, b] of routes) {
        const ca = cities[a], cb = cities[b];
        ctx.beginPath();
        ctx.moveTo(ca.x * cw, ca.y * mapH);
        ctx.lineTo(cb.x * cw, cb.y * mapH);
        ctx.stroke();
      }
      ctx.restore();

      /* Moving contraband packets */
      for (const s of shipments) {
        s.p += s.sp;
        if (s.p >= 1) {
          s.p = 0;
          s.r = (s.r + 3) % routes.length;
        }
        const [a, b] = routes[s.r];
        const ca = cities[a], cb = cities[b];
        const x = (ca.x + (cb.x - ca.x) * s.p) * cw;
        const y = (ca.y + (cb.y - ca.y) * s.p) * mapH;
        ctx.fillStyle = '#c2ff34';
        ctx.shadowColor = '#c2ff34';
        ctx.shadowBlur = 8;
        ctx.beginPath(); ctx.arc(x, y, 2.8, 0, Math.PI * 2); ctx.fill();
        ctx.shadowBlur = 0;
      }

      /* Police Siren Pulse Ring */
      const pulse = (frame % 48) / 48;
      const sirenRed = Math.floor(frame / 8) % 2 === 0;
      ctx.strokeStyle = sirenRed ? `rgba(255, 56, 92, ${1 - pulse})` : `rgba(46, 184, 255, ${1 - pulse})`;
      ctx.lineWidth = 2.2;
      ctx.beginPath();
      ctx.arc(rx, ry, 5 + pulse * 26, 0, Math.PI * 2);
      ctx.stroke();

      /* City markers & 80s codes */
      ctx.font = 'bold 9.5px "IBM Plex Mono", Consolas, monospace';
      cities.forEach((c, i) => {
        const cx = c.x * cw, cy = c.y * mapH;
        const isHot = i === raidedCity;
        ctx.fillStyle = isHot ? (sirenRed ? '#ff385c' : '#2eb8ff') : '#ffac33';
        ctx.beginPath();
        ctx.arc(cx, cy, isHot ? 4.2 : 2.7, 0, Math.PI * 2);
        ctx.fill();
        ctx.fillStyle = isHot ? '#ffffff' : 'rgba(243, 232, 210, 0.84)';
        ctx.fillText(c.id, cx + 6, cy + 3);
      });

      /* 80s DOS Bottom Status Bar */
      ctx.fillStyle = '#181014';
      ctx.fillRect(0, mapH, cw, 24);
      ctx.strokeStyle = 'rgba(255, 172, 51, 0.45)';
      ctx.beginPath(); ctx.moveTo(0, mapH); ctx.lineTo(cw, mapH); ctx.stroke();

      const day = 1 + (Math.floor(frame / 32) % 30);
      ctx.font = 'bold 10px "IBM Plex Mono", Consolas, monospace';
      ctx.fillStyle = '#ffac33';
      ctx.fillText(`DIA ${String(day).padStart(2, '0')}/30`, 10, ch - 8);
      ctx.fillStyle = sirenRed ? '#ff4569' : '#4cc6ff';
      ctx.fillText(`BLITZ: ${rc.id}`, 106, ch - 8);
      ctx.fillStyle = '#c2ff34';
      ctx.fillText(`DIVIDA: -$42,000`, cw - 122, ch - 8);

      /* Subtle CRT scanline sheen */
      ctx.fillStyle = 'rgba(0, 0, 0, 0.18)';
      for (let y = 0; y < ch; y += 3) ctx.fillRect(0, y, cw, 1);

      if (!prefersReduced) requestAnimationFrame(drawCrimeMap);
    }
    drawCrimeMap();
  }

  /* =========================================================================
   * 3. PSYCHEDELIC LIQUID-ACID PLASMA & LISSAJOUS CANVAS (MOONACID CARD)
   * ========================================================================= */
  const acidCanvas = document.getElementById('mini-acid-canvas');
  if (acidCanvas && acidCanvas.getContext) {
    const ctx = acidCanvas.getContext('2d');
    const cw = acidCanvas.width, ch = acidCanvas.height;
    let ph = 0;

    const spores = Array.from({ length: 18 }, (_, i) => ({
      a: (i / 18) * Math.PI * 2,
      r: 20 + (i % 5) * 15,
      sp: 0.014 + (i % 4) * 0.008,
      sz: 1.8 + (i % 3) * 1.6
    }));

    ctx.fillStyle = '#090412';
    ctx.fillRect(0, 0, cw, ch);

    function drawPsychedelicAcid() {
      ph += 0.036;
      ctx.fillStyle = 'rgba(10, 4, 20, 0.17)';
      ctx.fillRect(0, 0, cw, ch);

      for (let b = 0; b < 4; b++) {
        const bx = cw * (0.18 + 0.64 * (0.5 + 0.5 * Math.sin(ph * 0.55 + b * 1.9)));
        const by = ch * (0.5 + 0.34 * Math.cos(ph * 0.72 + b * 2.3));
        const hue = (ph * 52 + b * 88) % 360;
        const rg = ctx.createRadialGradient(bx, by, 4, bx, by, 78);
        rg.addColorStop(0, `hsla(${hue}, 100%, 58%, 0.3)`);
        rg.addColorStop(0.55, `hsla(${(hue + 65) % 360}, 95%, 48%, 0.11)`);
        rg.addColorStop(1, 'rgba(10,4,20,0)');
        ctx.fillStyle = rg;
        ctx.beginPath(); ctx.arc(bx, by, 78, 0, Math.PI * 2); ctx.fill();
      }

      const cx = cw * 0.5, cy = ch * 0.5;
      ctx.beginPath();
      for (let i = 0; i <= 150; i++) {
        const u = (i / 150) * Math.PI * 2;
        const warp = 1 + 0.3 * Math.sin(u * 5 - ph * 2.2) + 0.16 * Math.cos(u * 3 + ph * 1.6);
        const rx = cx + Math.cos(u * 2 + ph * 0.65) * 62 * warp;
        const ry = cy + Math.sin(u * 3 - ph * 0.9) * 38 * warp;
        if (i === 0) ctx.moveTo(rx, ry); else ctx.lineTo(rx, ry);
      }
      const rh = (ph * 72 + 105) % 360;
      ctx.strokeStyle = `hsla(${rh}, 100%, 64%, 0.68)`;
      ctx.lineWidth = 2.1;
      ctx.shadowColor = `hsl(${rh}, 100%, 55%)`;
      ctx.shadowBlur = 12;
      ctx.stroke();

      for (let wIdx = 0; wIdx < 3; wIdx++) {
        const hue = (ph * 58 + wIdx * 115 + 85) % 360;
        ctx.beginPath();
        for (let x = 0; x <= cw; x += 3) {
          const u = x / cw;
          const env = Math.sin(u * Math.PI);
          const sq = Math.sin(u * 20 + ph * (1.8 + wIdx * 0.5)) * 20
                   + Math.sin(u * 48 - ph * 3.1 + wIdx) * 12 * Math.sin(ph * 0.72 + u * 4)
                   + Math.cos(u * 90 + ph * 4.2) * 5;
          const y = cy + sq * env + (wIdx - 1) * 11 * Math.sin(u * 6 + ph);
          if (x === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
        }
        ctx.strokeStyle = `hsla(${hue}, 100%, 63%, 0.94)`;
        ctx.lineWidth = wIdx === 0 ? 2.6 : 1.5;
        ctx.shadowColor = `hsl(${hue}, 100%, 55%)`;
        ctx.shadowBlur = 10;
        ctx.stroke();
        ctx.shadowBlur = 0;
      }

      spores.forEach((s, i) => {
        s.a += s.sp;
        const sx = cx + Math.cos(s.a * 1.3 + i) * (s.r * 2.5);
        const sy = cy + Math.sin(s.a * 2.1) * (ch * 0.39);
        const sh = (ph * 82 + i * 35) % 360;
        ctx.fillStyle = `hsla(${sh}, 100%, 68%, 0.88)`;
        ctx.beginPath(); ctx.arc(sx, sy, s.sz, 0, Math.PI * 2); ctx.fill();
      });

      if (!prefersReduced) requestAnimationFrame(drawPsychedelicAcid);
    }
    drawPsychedelicAcid();
  }

  /* =========================================================================
   * 3B. MIDNIGHT VINYL PLATTER, TOKYO RAIN & WARM TAPE CANVAS (MOONLOFI CARD)
   * ========================================================================= */
  const lofiCanvas = document.getElementById('mini-lofi-canvas');
  if (lofiCanvas && lofiCanvas.getContext) {
    const ctx = lofiCanvas.getContext('2d');
    const cw = lofiCanvas.width, ch = lofiCanvas.height;
    let lf = 0;
    const drops = Array.from({ length: 24 }, (_, i) => ({
      x: (i * 41) % cw, y: (i * 29) % ch, sp: 1.4 + (i % 4) * 0.55
    }));
    function drawLofiDeck() {
      lf += 0.032;
      const g = ctx.createLinearGradient(0, 0, cw, ch);
      g.addColorStop(0, '#181116'); g.addColorStop(1, '#0e0a0f');
      ctx.fillStyle = g; ctx.fillRect(0, 0, cw, ch);

      /* Rainy midnight streaks */
      ctx.strokeStyle = 'rgba(181, 156, 255, 0.22)';
      ctx.lineWidth = 1.2;
      for (const d of drops) {
        d.y = (d.y + d.sp) % ch;
        d.x = (d.x - d.sp * 0.35 + cw) % cw;
        ctx.beginPath(); ctx.moveTo(d.x, d.y); ctx.lineTo(d.x - 4, d.y + 10); ctx.stroke();
      }

      /* Spinning Vinyl Platter (left) */
      const cx = 92, cy = ch * 0.5, rad = 52;
      ctx.fillStyle = '#141015';
      ctx.beginPath(); ctx.arc(cx, cy, rad, 0, Math.PI * 2); ctx.fill();
      ctx.strokeStyle = '#ffb443'; ctx.lineWidth = 2; ctx.stroke();
      for (const r of [42, 33, 24]) {
        ctx.strokeStyle = 'rgba(245, 236, 225, 0.14)'; ctx.lineWidth = 1;
        ctx.beginPath(); ctx.arc(cx, cy, r, 0, Math.PI * 2); ctx.stroke();
      }
      ctx.fillStyle = '#f26b6b';
      ctx.beginPath(); ctx.arc(cx, cy, 16, 0, Math.PI * 2); ctx.fill();
      ctx.fillStyle = '#141115';
      ctx.beginPath(); ctx.arc(cx, cy, 4, 0, Math.PI * 2); ctx.fill();
      /* Strobe marker + subtle baby-scratch oscillation */
      const ang = lf * 1.4 + Math.sin(lf * 2.2) * 0.55;
      ctx.strokeStyle = '#4ce0b3'; ctx.lineWidth = 2.4;
      ctx.beginPath();
      ctx.moveTo(cx + Math.cos(ang) * 18, cy + Math.sin(ang) * 18);
      ctx.lineTo(cx + Math.cos(ang) * 49, cy + Math.sin(ang) * 49);
      ctx.stroke();

      /* Warm Amber Rhodes / Tape Waveform (right) */
      ctx.beginPath();
      for (let x = 166; x <= cw - 14; x += 3) {
        const u = (x - 166) / (cw - 180);
        const y = cy + Math.sin(u * 14 + lf * 2.4) * 18 * Math.sin(u * Math.PI)
                     + Math.cos(u * 29 - lf * 1.7) * 7 * Math.sin(u * Math.PI);
        if (x === 166) ctx.moveTo(x, y); else ctx.lineTo(x, y);
      }
      ctx.strokeStyle = '#ffb443'; ctx.lineWidth = 2.4;
      ctx.shadowColor = '#ffb443'; ctx.shadowBlur = 10; ctx.stroke(); ctx.shadowBlur = 0;

      ctx.font = 'bold 10px "IBM Plex Mono", Consolas, monospace';
      ctx.fillStyle = '#4ce0b3';
      ctx.fillText('FM9 -> Bb13 · 84 BPM · DILLA +13ms', 170, ch - 14);
      ctx.fillStyle = '#ffb443';
      ctx.fillText('VINYL DECK // LIVE SCRATCH', 170, 22);

      if (!prefersReduced) requestAnimationFrame(drawLofiDeck);
    }
    drawLofiDeck();
  }

  /* =========================================================================
   * 4. PHYSICAL 3D PERSPECTIVE TILT + DYNAMIC DIRECTIONAL LAMP & SHADOW SHIFT
   * ========================================================================= */
  if (!prefersReduced) {
    document.querySelectorAll('.art-card, .hero').forEach((card) => {
      const isCard = card.classList.contains('art-card');
      card.addEventListener('pointermove', (e) => {
        const r = card.getBoundingClientRect();
        const nx = (e.clientX - r.left) / r.width;   /* 0..1 */
        const ny = (e.clientY - r.top) / r.height;   /* 0..1 */
        card.style.setProperty('--lx', (nx * 100).toFixed(1) + '%');
        card.style.setProperty('--ly', (ny * 100).toFixed(1) + '%');
        if (isCard) {
          const rx = ((0.5 - ny) * 5.2).toFixed(2) + 'deg';
          const ry = ((nx - 0.5) * 5.2).toFixed(2) + 'deg';
          const sx = ((0.5 - nx) * 16).toFixed(1) + 'px';
          const sy = (18 + (0.5 - ny) * 12).toFixed(1) + 'px';
          card.style.setProperty('--rx', rx);
          card.style.setProperty('--ry', ry);
          card.style.setProperty('--sx', sx);
          card.style.setProperty('--sy', sy);
        }
      });
      card.addEventListener('pointerleave', () => {
        card.style.setProperty('--rx', '0deg');
        card.style.setProperty('--ry', '0deg');
        card.style.setProperty('--sx', '0px');
        card.style.setProperty('--sy', '18px');
      });
    });
  }

  /* =========================================================================
   * 5. INTERACTIVE UNIVERSE FILTER (Tudo / pp.games / pp.audiotech)
   * ========================================================================= */
  const buttons = document.querySelectorAll('.seg-btn');
  const items = document.querySelectorAll('.art-card');
  const countEl = document.getElementById('filter-count');
  const focusGames = document.getElementById('focus-games');
  const focusAudio = document.getElementById('focus-audiotech');

  function applyFilter(mode) {
    activeMode = mode;
    let shown = 0;
    buttons.forEach((b) => b.setAttribute('aria-selected', b.dataset.filter === mode ? 'true' : 'false'));
    items.forEach((el) => {
      const match = (mode === 'all') || (el.dataset.cat === mode);
      el.classList.toggle('is-hidden', !match);
      if (match) shown++;
    });
    if (countEl) {
      const label = mode === 'all'
        ? 'pp.games & pp.audiotech em pé de igualdade na bancada'
        : (mode === 'games' ? 'só os jogos do pp.games' : 'só os synths & DAW do pp.audiotech');
      countEl.textContent = `${shown} projetos — ${label}`;
    }
    if (focusGames) focusGames.classList.toggle('show', mode === 'games');
    if (focusAudio) focusAudio.classList.toggle('show', mode === 'audiotech');
  }

  buttons.forEach((btn) => btn.addEventListener('click', () => applyFilter(btn.dataset.filter)));
  window.addEventListener('keydown', (e) => {
    if (e.target.tagName === 'INPUT' || e.target.tagName === 'TEXTAREA') return;
    if (e.key === '1') applyFilter('all');
    else if (e.key === '2') applyFilter('games');
    else if (e.key === '3') applyFilter('audiotech');
  });

  /* Native HTML5 <dialog> Studio Manifesto */
  const dlg = document.getElementById('studio-dialog');
  const openDlg = document.getElementById('btn-studio-about');
  const closeDlg = document.getElementById('btn-studio-close');
  if (dlg && openDlg) {
    openDlg.addEventListener('click', () => dlg.showModal());
    if (closeDlg) closeDlg.addEventListener('click', () => dlg.close());
    dlg.addEventListener('click', (e) => { if (e.target === dlg) dlg.close(); });
  }

  /* During local preview (localhost:8081), route audiotech links to local preview server (localhost:8080)
   * while keeping real https://audiotech.projetoprimata.com URLs intact for production deploy */
  if (location.hostname === 'localhost' || location.hostname === '127.0.0.1') {
    document.querySelectorAll('a[href^="https://audiotech.projetoprimata.com"]').forEach((a) => {
      a.href = a.href.replace('https://audiotech.projetoprimata.com', 'http://localhost:8080');
    });
  }

  applyFilter('all');
})();
