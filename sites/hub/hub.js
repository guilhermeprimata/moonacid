/* PROJETO PRIMATA — Organic Hand-Painted Canvas Engines:
 * 1) Painterly Ink-Wash & Organic Spore Backdrop
 * 2) Truly Psychedelic Melting Liquid-Acid Lissajous & Plasma Scope (MOONACID)
 * 3) Contextualized 80s 12-City Smuggling Route & Police Heat Radar Map (CAPITAL CRIMINAL) */
(function () {
  const prefersReduced = window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches;
  let activeMode = 'all';

  /* =========================================================================
   * 1. PAINTERLY INK-WASH & DRIFTING ORGANIC BLOBS BACKDROP
   * ========================================================================= */
  const bg = document.getElementById('hub-canvas');
  if (bg && bg.getContext) {
    const ctx = bg.getContext('2d');
    let w = 0, h = 0, dpr = Math.min(window.devicePixelRatio || 1, 2);
    let mx = 0.5, my = 0.35;

    const blobs = [
      { x: 0.14, y: 0.22, r: 220, col: '#ffae34', sp: 0.4, side: 'games' },
      { x: 0.85, y: 0.26, r: 250, col: '#c4ff2e', sp: 0.55, side: 'audio' },
      { x: 0.72, y: 0.78, r: 230, col: '#2cf3e6', sp: 0.45, side: 'audio' },
      { x: 0.24, y: 0.82, r: 210, col: '#ff476f', sp: 0.5, side: 'games' },
      { x: 0.52, y: 0.48, r: 190, col: '#9e5cff', sp: 0.35, side: 'both' }
    ];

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

    function drawOrganicBlob(cx, cy, baseR, seed, t, color, alpha) {
      ctx.save();
      ctx.globalAlpha = alpha;
      ctx.fillStyle = color;
      ctx.beginPath();
      const pts = 18;
      for (let i = 0; i <= pts; i++) {
        const a = (i / pts) * Math.PI * 2;
        const wobble = 1
          + 0.18 * Math.sin(a * 3 + t + seed)
          + 0.12 * Math.cos(a * 5 - t * 1.3 + seed * 2);
        const px = cx + Math.cos(a) * baseR * wobble;
        const py = cy + Math.sin(a) * baseR * wobble;
        if (i === 0) ctx.moveTo(px, py);
        else ctx.lineTo(px, py);
      }
      ctx.closePath();
      ctx.filter = 'blur(38px)';
      ctx.fill();
      ctx.restore();
    }

    let t = 0;
    function tickBg() {
      t += 0.008;
      ctx.clearRect(0, 0, w, h);
      blobs.forEach((b, i) => {
        const dim = (activeMode === 'games' && b.side === 'audio') ||
                    (activeMode === 'audiotech' && b.side === 'games');
        const cx = b.x * w + Math.sin(t * b.sp + i) * 32 + (mx - 0.5) * 24;
        const cy = b.y * h + Math.cos(t * b.sp * 1.1 + i) * 26 + (my - 0.5) * 18;
        drawOrganicBlob(cx, cy, b.r, i * 1.7, t * b.sp, b.col, dim ? 0.03 : 0.11);
      });
      if (!prefersReduced) requestAnimationFrame(tickBg);
    }
    tickBg();
  }

  /* =========================================================================
   * 2. PSYCHEDELIC LIQUID-ACID CANVAS (MOONACID CARD)
   *    Melting plasma rings + hue-cycling Lissajous acid ribbons + glowing trails
   * ========================================================================= */
  const acidCanvas = document.getElementById('mini-acid-canvas');
  if (acidCanvas && acidCanvas.getContext) {
    const ctx = acidCanvas.getContext('2d');
    const cw = acidCanvas.width, ch = acidCanvas.height;
    let ph = 0;

    const spores = Array.from({ length: 16 }, (_, i) => ({
      a: (i / 16) * Math.PI * 2,
      r: 18 + (i % 5) * 14,
      sp: 0.015 + (i % 4) * 0.008,
      sz: 2 + (i % 3) * 1.6
    }));

    ctx.fillStyle = '#090412';
    ctx.fillRect(0, 0, cw, ch);

    function drawPsychedelicAcid() {
      ph += 0.036;

      /* Persistence veil creates rich psychedelic glowing motion trails! */
      ctx.fillStyle = 'rgba(10, 4, 20, 0.18)';
      ctx.fillRect(0, 0, cw, ch);

      /* Swirling liquid oil-lamp plasma blobs in background */
      for (let b = 0; b < 4; b++) {
        const bx = cw * (0.2 + 0.6 * (0.5 + 0.5 * Math.sin(ph * 0.55 + b * 1.9)));
        const by = ch * (0.5 + 0.34 * Math.cos(ph * 0.7 + b * 2.3));
        const hue = (ph * 48 + b * 85) % 360;
        const rg = ctx.createRadialGradient(bx, by, 4, bx, by, 72);
        rg.addColorStop(0, `hsla(${hue}, 100%, 58%, 0.28)`);
        rg.addColorStop(0.55, `hsla(${(hue + 65) % 360}, 95%, 48%, 0.11)`);
        rg.addColorStop(1, 'rgba(10,4,20,0)');
        ctx.fillStyle = rg;
        ctx.beginPath();
        ctx.arc(bx, by, 72, 0, Math.PI * 2);
        ctx.fill();
      }

      /* Morphing Acid Orbital Lissajous Ring in center */
      const cx = cw * 0.5, cy = ch * 0.5;
      ctx.save();
      ctx.beginPath();
      for (let i = 0; i <= 140; i++) {
        const u = (i / 140) * Math.PI * 2;
        const warp = 1 + 0.28 * Math.sin(u * 5 - ph * 2.2) + 0.16 * Math.cos(u * 3 + ph * 1.5);
        const rx = cx + Math.cos(u * 2 + ph * 0.6) * 58 * warp;
        const ry = cy + Math.sin(u * 3 - ph * 0.9) * 34 * warp;
        if (i === 0) ctx.moveTo(rx, ry); else ctx.lineTo(rx, ry);
      }
      const ringHue = (ph * 70 + 110) % 360;
      ctx.strokeStyle = `hsla(${ringHue}, 100%, 62%, 0.65)`;
      ctx.lineWidth = 2;
      ctx.shadowColor = `hsl(${ringHue}, 100%, 55%)`;
      ctx.shadowBlur = 12;
      ctx.stroke();
      ctx.restore();

      /* 3 melting psychedelic resonant acid waveforms */
      for (let wIdx = 0; wIdx < 3; wIdx++) {
        const hue = (ph * 55 + wIdx * 115 + 85) % 360;
        ctx.beginPath();
        for (let x = 0; x <= cw; x += 3) {
          const u = x / cw;
          const env = Math.sin(u * Math.PI);
          const squelch = Math.sin(u * 20 + ph * (1.8 + wIdx * 0.5)) * 18
                        + Math.sin(u * 48 - ph * 3.1 + wIdx) * 11 * Math.sin(ph * 0.7 + u * 4)
                        + Math.cos(u * 90 + ph * 4.2) * 5;
          const y = cy + squelch * env + (wIdx - 1) * 10 * Math.sin(u * 6 + ph);
          if (x === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
        }
        ctx.strokeStyle = `hsla(${hue}, 100%, 62%, 0.92)`;
        ctx.lineWidth = wIdx === 0 ? 2.6 : 1.5;
        ctx.shadowColor = `hsl(${hue}, 100%, 55%)`;
        ctx.shadowBlur = 10;
        ctx.stroke();
        ctx.shadowBlur = 0;
      }

      /* Floating psychedelic acid bubbles */
      spores.forEach((s, i) => {
        s.a += s.sp;
        const sx = cx + Math.cos(s.a * 1.3 + i) * (s.r * 2.5);
        const sy = cy + Math.sin(s.a * 2.1) * (ch * 0.38);
        const shue = (ph * 80 + i * 35) % 360;
        ctx.fillStyle = `hsla(${shue}, 100%, 68%, 0.85)`;
        ctx.beginPath();
        ctx.arc(sx, sy, s.sz, 0, Math.PI * 2);
        ctx.fill();
      });

      if (!prefersReduced) requestAnimationFrame(drawPsychedelicAcid);
    }
    drawPsychedelicAcid();
  }

  /* =========================================================================
   * 3. CAPITAL CRIMINAL — CONTEXTUALIZED 80s 12-CITY SMUGGLING & POLICE RADAR MAP
   *    (Zero audio bars! Authentic syndicate map, moving contraband routes,
   *     police siren raid alert & 1980s DOS debt/heat ticker!)
   * ========================================================================= */
  const gameCanvas = document.getElementById('mini-game-canvas');
  if (gameCanvas && gameCanvas.getContext) {
    const ctx = gameCanvas.getContext('2d');
    const cw = gameCanvas.width, ch = gameCanvas.height;

    /* 12 stylized syndicate cities on an 80s amber CRT vector map */
    const cities = [
      { id: 'MIA', x: 0.14, y: 0.34 },
      { id: 'BOG', x: 0.24, y: 0.64 },
      { id: 'RIO', x: 0.38, y: 0.72 },
      { id: 'SP',  x: 0.33, y: 0.56 },
      { id: 'NYC', x: 0.26, y: 0.22 },
      { id: 'LIS', x: 0.50, y: 0.36 },
      { id: 'PAR', x: 0.58, y: 0.22 },
      { id: 'ROM', x: 0.65, y: 0.42 },
      { id: 'CAS', x: 0.54, y: 0.62 },
      { id: 'CAI', x: 0.74, y: 0.54 },
      { id: 'HKG', x: 0.84, y: 0.66 },
      { id: 'TKY', x: 0.91, y: 0.30 }
    ];

    const routes = [
      [0, 1], [1, 3], [3, 2], [0, 4], [4, 5], [5, 6],
      [6, 7], [5, 8], [7, 9], [8, 9], [9, 10], [10, 11], [2, 8], [6, 11]
    ];

    /* Moving smuggling shipments along active routes */
    const shipments = [
      { r: 0, p: 0.1, sp: 0.008 },
      { r: 4, p: 0.4, sp: 0.0065 },
      { r: 9, p: 0.7, sp: 0.009 },
      { r: 12, p: 0.2, sp: 0.007 }
    ];

    let frame = 0;
    let raidedCity = 2; /* RIO initially, rotates periodically */

    function drawCrimeMap() {
      frame++;
      if (frame % 150 === 0) {
        raidedCity = (raidedCity + 3) % cities.length;
      }

      /* Gritty 80s dark sepia-noir CRT map paper */
      ctx.fillStyle = '#0e0a0c';
      ctx.fillRect(0, 0, cw, ch);

      /* Map longitude/latitude hand-ruled grid */
      ctx.strokeStyle = 'rgba(255, 174, 52, 0.09)';
      ctx.lineWidth = 1;
      for (let gx = 24; gx < cw; gx += 36) {
        ctx.beginPath(); ctx.moveTo(gx, 0); ctx.lineTo(gx, ch - 20); ctx.stroke();
      }
      for (let gy = 18; gy < ch - 20; gy += 24) {
        ctx.beginPath(); ctx.moveTo(0, gy); ctx.lineTo(cw, gy); ctx.stroke();
      }

      /* Smuggling routes (dotted vintage amber ink) */
      ctx.save();
      ctx.setLineDash([3, 4]);
      ctx.strokeStyle = 'rgba(255, 174, 52, 0.35)';
      ctx.lineWidth = 1.2;
      for (const [a, b] of routes) {
        const ca = cities[a], cb = cities[b];
        ctx.beginPath();
        ctx.moveTo(ca.x * cw, ca.y * (ch - 22));
        ctx.lineTo(cb.x * cw, cb.y * (ch - 22));
        ctx.stroke();
      }
      ctx.restore();

      /* Moving contraband cargo blips along routes */
      for (const s of shipments) {
        s.p += s.sp;
        if (s.p >= 1) {
          s.p = 0;
          s.r = (s.r + 3) % routes.length;
        }
        const [a, b] = routes[s.r];
        const ca = cities[a], cb = cities[b];
        const x = (ca.x + (cb.x - ca.x) * s.p) * cw;
        const y = (ca.y + (cb.y - ca.y) * s.p) * (ch - 22);
        ctx.fillStyle = '#c4ff2e';
        ctx.shadowColor = '#c4ff2e';
        ctx.shadowBlur = 7;
        ctx.beginPath();
        ctx.arc(x, y, 2.7, 0, Math.PI * 2);
        ctx.fill();
        ctx.shadowBlur = 0;
      }

      /* Police Raid / Heat Radar Pulse on raidedCity */
      const rc = cities[raidedCity];
      const rx = rc.x * cw, ry = rc.y * (ch - 22);
      const pulse = (frame % 45) / 45;
      const sirenRed = Math.floor(frame / 8) % 2 === 0;
      ctx.strokeStyle = sirenRed ? `rgba(255, 56, 92, ${1 - pulse})` : `rgba(44, 180, 255, ${1 - pulse})`;
      ctx.lineWidth = 2;
      ctx.beginPath();
      ctx.arc(rx, ry, 5 + pulse * 22, 0, Math.PI * 2);
      ctx.stroke();

      /* Draw all 12 city pins + 80s codes */
      ctx.font = 'bold 8.5px "JetBrains Mono", Consolas, monospace';
      cities.forEach((c, i) => {
        const cx = c.x * cw, cy = c.y * (ch - 22);
        const isHot = i === raidedCity;
        ctx.fillStyle = isHot ? (sirenRed ? '#ff385c' : '#2cb4ff') : '#ffae34';
        ctx.beginPath();
        ctx.arc(cx, cy, isHot ? 3.8 : 2.5, 0, Math.PI * 2);
        ctx.fill();

        ctx.fillStyle = isHot ? '#ffffff' : 'rgba(244, 235, 216, 0.78)';
        ctx.fillText(c.id, cx + 5, cy + 3);
      });

      /* Retro DOS Bottom Status Ticker */
      ctx.fillStyle = '#191114';
      ctx.fillRect(0, ch - 20, cw, 20);
      ctx.strokeStyle = 'rgba(255, 174, 52, 0.45)';
      ctx.beginPath(); ctx.moveTo(0, ch - 20); ctx.lineTo(cw, ch - 20); ctx.stroke();

      const day = 1 + (Math.floor(frame / 35) % 30);
      ctx.fillStyle = '#ffae34';
      ctx.font = 'bold 9.5px "JetBrains Mono", Consolas, monospace';
      ctx.fillText(`DIA ${String(day).padStart(2, '0')}/30`, 8, ch - 7);
      ctx.fillStyle = '#ff476f';
      ctx.fillText(`BLITZ: ${rc.id}`, 86, ch - 7);
      ctx.fillStyle = '#c4ff2e';
      ctx.fillText(`DIVIDA: -$42K`, 178, ch - 7);

      /* Subtle CRT scanline sheen */
      ctx.fillStyle = 'rgba(0, 0, 0, 0.16)';
      for (let y = 0; y < ch; y += 3) ctx.fillRect(0, y, cw, 1);

      if (!prefersReduced) requestAnimationFrame(drawCrimeMap);
    }
    drawCrimeMap();
  }

  /* =========================================================================
   * 4. INTERACTIVE UNIVERSE FILTER (Tudo / pp.games / pp.audiotech)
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
        ? 'tudo junto e misturado na mesa do estúdio'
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

  applyFilter('all');
})();
