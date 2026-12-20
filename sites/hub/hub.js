/* PROJETO PRIMATA — Physical Lighting 3D Engine + Organic Canvas Artworks:
 * 1) Painterly Workbench Backdrop with floating studio dust motes & ink washes
 * 2) Contextualized 80s 12-City Smuggling Route & Police Blitz Radar Map (CAPITAL CRIMINAL)
 * 3) Truly Psychedelic Melting Liquid-Acid Plasma & Lissajous Scope (MOONACID)
 * 3B) Midnight Vinyl Platter, Tokyo Rain & Warm Tape Canvas (MOONLOFI)
 * 3C) Retro CRT Fliperama Attract-Mode Space Battle & Score HUD (QUICKPLAY ARCADE)
 * 3D) Live Multi-Track DAW Arrangement, Playhead & Stereo VU Meters (MOONIX DAW)
 * 3E) Open Indie Lab Blueprint: Orbital Sim, 3D Wireframe & Wave Mesh (COLLECTION TWO)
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
   * 3C. QUICKPLAY ARCADE — RETRO CRT FLIPERAMA ATTRACT-MODE BATTLE & HUD
   * ========================================================================= */
  const arcadeCanvas = document.getElementById('mini-arcade-canvas');
  if (arcadeCanvas && arcadeCanvas.getContext) {
    const ctx = arcadeCanvas.getContext('2d');
    const cw = arcadeCanvas.width, ch = arcadeCanvas.height;
    const hudH = 21;

    const stars = Array.from({ length: 26 }, (_, i) => ({
      x: (i * 53 + 17) % cw,
      y: hudH + 4 + ((i * 31) % (ch - hudH - 36)),
      sp: 0.45 + (i % 3) * 0.45,
      sz: i % 4 === 0 ? 2 : 1.2
    }));

    const invaderSprites = [
      [
        '01010',
        '11111',
        '10101',
        '01010'
      ],
      [
        '01010',
        '11111',
        '10101',
        '10001'
      ]
    ];
    const invColors = ['#c2ff34', '#2ef0e4', '#ffac33', '#a263ff'];
    const invaders = [];
    for (let col = 0; col < 3; col++) {
      for (let row = 0; row < 4; row++) {
        invaders.push({
          bx: 274 + col * 52,
          by: 34 + row * 21,
          col: invColors[(row + col) % invColors.length],
          alive: true,
          respawn: 0,
          phase: row * 0.7 + col * 1.1
        });
      }
    }

    const bolts = [
      { x: 132, y: 58, vx: 7.4 },
      { x: 218, y: 78, vx: 7.4 }
    ];
    const sparks = [
      { x: 274, y: 56, vx: 1.6, vy: -1.2, life: 16, col: '#ffac33' },
      { x: 276, y: 58, vx: -1.4, vy: 1.3, life: 14, col: '#ff4569' },
      { x: 278, y: 54, vx: 1.1, vy: 1.5, life: 18, col: '#c2ff34' }
    ];
    const popups = [
      { x: 268, y: 48, txt: '+200', life: 28, col: '#ffac33' }
    ];

    let af = 42;
    let score = 14800;
    let shipY = 68;
    let ufo = { x: 390, y: 31, active: true };

    function drawPixelSprite(pattern, cx, cy, px, color) {
      ctx.fillStyle = color;
      const rows = pattern.length, cols = pattern[0].length;
      const ox = cx - (cols * px) * 0.5;
      const oy = cy - (rows * px) * 0.5;
      for (let r = 0; r < rows; r++) {
        for (let c = 0; c < cols; c++) {
          if (pattern[r][c] === '1') ctx.fillRect(ox + c * px, oy + r * px, px - 0.3, px - 0.3);
        }
      }
    }

    function drawArcade() {
      af++;

      /* Deep arcade cabinet CRT backdrop */
      const bgGrad = ctx.createLinearGradient(0, hudH, 0, ch);
      bgGrad.addColorStop(0, '#0a0614');
      bgGrad.addColorStop(0.74, '#130a22');
      bgGrad.addColorStop(1, '#240b24');
      ctx.fillStyle = bgGrad;
      ctx.fillRect(0, 0, cw, ch);

      /* Scrolling retro synth-arcade floor grid */
      const horizonY = 114;
      ctx.strokeStyle = 'rgba(255, 69, 105, 0.28)';
      ctx.lineWidth = 1;
      ctx.beginPath(); ctx.moveTo(0, horizonY); ctx.lineTo(cw, horizonY); ctx.stroke();
      for (let r = 1; r <= 4; r++) {
        const y = horizonY + Math.pow(r / 4, 1.55) * (ch - horizonY);
        ctx.strokeStyle = `rgba(255, 69, 105, ${0.14 + r * 0.05})`;
        ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(cw, y); ctx.stroke();
      }
      const gridShift = (af * 1.35) % 32;
      for (let gx = -64; gx <= cw + 64; gx += 32) {
        const topX = gx - gridShift;
        const botX = cw * 0.5 + (topX - cw * 0.5) * 1.95;
        ctx.strokeStyle = 'rgba(162, 99, 255, 0.22)';
        ctx.beginPath(); ctx.moveTo(topX, horizonY); ctx.lineTo(botX, ch); ctx.stroke();
      }

      /* Parallax pixel stars */
      for (const s of stars) {
        s.x = (s.x - s.sp + cw) % cw;
        const tw = 0.45 + 0.55 * Math.sin(af * 0.08 + s.y);
        ctx.fillStyle = `rgba(243, 232, 210, ${tw * 0.72})`;
        ctx.fillRect(s.x, s.y, s.sz, s.sz);
      }

      /* Bonus retro UFO cruising across top lane */
      if (ufo.active) {
        ufo.x -= 1.35;
        if (ufo.x < -30) { ufo.x = cw + 70; }
        /* Subtle tractor beam cone */
        const beamGrad = ctx.createLinearGradient(ufo.x, ufo.y + 4, ufo.x, ufo.y + 34);
        beamGrad.addColorStop(0, 'rgba(46, 240, 228, 0.24)');
        beamGrad.addColorStop(1, 'rgba(46, 240, 228, 0)');
        ctx.fillStyle = beamGrad;
        ctx.beginPath();
        ctx.moveTo(ufo.x - 5, ufo.y + 5);
        ctx.lineTo(ufo.x + 5, ufo.y + 5);
        ctx.lineTo(ufo.x + 15, ufo.y + 34);
        ctx.lineTo(ufo.x - 15, ufo.y + 34);
        ctx.closePath();
        ctx.fill();

        ctx.fillStyle = '#2ef0e4';
        ctx.fillRect(ufo.x - 5, ufo.y - 4, 10, 4);
        ctx.fillStyle = '#ff4569';
        ctx.fillRect(ufo.x - 10, ufo.y, 20, 4);
        ctx.fillStyle = '#ffac33';
        ctx.fillRect(ufo.x - 7 + ((af >> 2) % 3) * 6, ufo.y + 1, 3, 2);
      }

      /* Compute live invader positions & pick autonomous aim target */
      let targetY = 66 + Math.sin(af * 0.04) * 26;
      let nearestX = 999;
      const animFrame = Math.floor(af / 20) % 2;

      for (const inv of invaders) {
        if (!inv.alive) {
          inv.respawn--;
          if (inv.respawn <= 0) inv.alive = true;
          continue;
        }
        inv.x = inv.bx + Math.sin(af * 0.032 + inv.phase) * 14;
        inv.y = inv.by + Math.cos(af * 0.048 + inv.phase) * 6;
        if (inv.x < nearestX) {
          nearestX = inv.x;
          targetY = inv.y;
        }
        ctx.shadowColor = inv.col;
        ctx.shadowBlur = 7;
        drawPixelSprite(invaderSprites[animFrame], inv.x, inv.y, 2.7, inv.col);
        ctx.shadowBlur = 0;
      }

      /* Autonomous arcade starfighter (left) */
      shipY += (Math.max(34, Math.min(102, targetY)) - shipY) * 0.085;
      const sx = 54, sy = shipY;
      /* Flickering plasma thruster */
      const flameLen = 7 + (af % 6) * 1.4;
      ctx.fillStyle = '#ffac33';
      ctx.fillRect(sx - 12 - flameLen, sy - 2, flameLen, 4);
      ctx.fillStyle = '#2ef0e4';
      ctx.fillRect(sx - 10 - flameLen * 0.55, sy - 1, flameLen * 0.55, 2);
      /* Pixel fighter hull */
      ctx.shadowColor = '#ff4569';
      ctx.shadowBlur = 8;
      ctx.fillStyle = '#ff4569';
      ctx.fillRect(sx - 11, sy - 9, 8, 5);
      ctx.fillRect(sx - 11, sy + 4, 8, 5);
      ctx.fillRect(sx - 8, sy - 4, 16, 8);
      ctx.fillStyle = '#ffac33';
      ctx.fillRect(sx - 10, sy - 7, 4, 3);
      ctx.fillRect(sx - 10, sy + 4, 4, 3);
      ctx.fillStyle = '#2ef0e4';
      ctx.fillRect(sx - 1, sy - 2, 6, 4);
      ctx.fillStyle = '#f3e8d2';
      ctx.fillRect(sx + 8, sy - 2, 6, 4);
      ctx.shadowBlur = 0;

      /* Fire laser bolts */
      if (af % 15 === 0) {
        bolts.push({ x: sx + 16, y: sy, vx: 7.4 });
      }

      /* Update bolts & check collisions */
      for (let i = bolts.length - 1; i >= 0; i--) {
        const b = bolts[i];
        b.x += b.vx;
        ctx.fillStyle = '#2ef0e4';
        ctx.shadowColor = '#2ef0e4';
        ctx.shadowBlur = 7;
        ctx.fillRect(b.x - 10, b.y - 1.4, 13, 2.8);
        ctx.fillStyle = '#ffffff';
        ctx.fillRect(b.x - 3, b.y - 0.8, 6, 1.6);
        ctx.shadowBlur = 0;

        let hit = false;
        for (const inv of invaders) {
          if (inv.alive && Math.abs(b.x - inv.x) < 10 && Math.abs(b.y - inv.y) < 9) {
            inv.alive = false;
            inv.respawn = 95;
            hit = true;
            score = (score + 200) % 999900;
            for (let k = 0; k < 10; k++) {
              const a = (k / 10) * Math.PI * 2 + (af % 7) * 0.2;
              const spd = 1.1 + (k % 3) * 0.85;
              sparks.push({ x: inv.x, y: inv.y, vx: Math.cos(a) * spd, vy: Math.sin(a) * spd, life: 22, col: k % 2 ? inv.col : '#ffac33' });
            }
            popups.push({ x: inv.x - 10, y: inv.y - 6, txt: '+200', life: 30, col: inv.col });
            break;
          }
        }
        if (hit || b.x > cw + 14) bolts.splice(i, 1);
      }

      /* Pixel explosion sparks */
      for (let i = sparks.length - 1; i >= 0; i--) {
        const p = sparks[i];
        p.x += p.vx;
        p.y += p.vy;
        p.life--;
        ctx.globalAlpha = Math.max(0, p.life / 22);
        ctx.fillStyle = p.col;
        ctx.fillRect(p.x, p.y, 2.6, 2.6);
        if (p.life <= 0) sparks.splice(i, 1);
      }
      ctx.globalAlpha = 1;

      /* Floating arcade score popups */
      ctx.font = 'bold 9px "IBM Plex Mono", Consolas, monospace';
      for (let i = popups.length - 1; i >= 0; i--) {
        const pp = popups[i];
        pp.y -= 0.42;
        pp.life--;
        ctx.globalAlpha = Math.max(0, pp.life / 30);
        ctx.fillStyle = pp.col;
        ctx.fillText(pp.txt, pp.x, pp.y);
        if (pp.life <= 0) popups.splice(i, 1);
      }
      ctx.globalAlpha = 1;

      /* Top Arcade Cabinet HUD Bar */
      ctx.fillStyle = '#12091c';
      ctx.fillRect(0, 0, cw, hudH);
      ctx.strokeStyle = 'rgba(255, 69, 105, 0.5)';
      ctx.beginPath(); ctx.moveTo(0, hudH); ctx.lineTo(cw, hudH); ctx.stroke();

      ctx.font = 'bold 10px "IBM Plex Mono", Consolas, monospace';
      ctx.fillStyle = '#ff4569';
      ctx.fillText('1UP', 10, 14);
      ctx.fillStyle = '#f3e8d2';
      ctx.fillText(String(score).padStart(6, '0'), 36, 14);

      if (Math.floor(af / 26) % 2 === 0) {
        ctx.fillStyle = '#ffac33';
        ctx.fillText('★ INSERT COIN · PRESS START ★', 132, 14);
      } else {
        ctx.fillStyle = '#c2ff34';
        ctx.fillText('▶ HTML5 ARCADE · 0 DOWNLOAD', 136, 14);
      }

      ctx.fillStyle = '#2ef0e4';
      ctx.fillText('HI 099900', cw - 68, 14);

      /* Subtle CRT scanlines */
      ctx.fillStyle = 'rgba(0, 0, 0, 0.2)';
      for (let y = 0; y < ch; y += 3) ctx.fillRect(0, y, cw, 1);

      if (!prefersReduced) requestAnimationFrame(drawArcade);
    }
    drawArcade();
  }

  /* =========================================================================
   * 3D. MOONIX DAW — LIVE MULTI-TRACK TIMELINE, PLAYHEAD & STEREO VU METERS
   * ========================================================================= */
  const moonixCanvas = document.getElementById('mini-moonix-canvas');
  if (moonixCanvas && moonixCanvas.getContext) {
    const ctx = moonixCanvas.getContext('2d');
    const cw = moonixCanvas.width, ch = moonixCanvas.height;
    const rulerH = 20, footH = 21;
    const leftW = 80, meterW = 64;
    const gridX = leftW + 4;
    const gridW = cw - leftW - meterW - 10;
    const lanesTop = rulerH + 3;
    const lanesH = ch - rulerH - footH - 6;

    const tracks = [
      { id: '01 ACID', col: '#c2ff34', type: 'wave', clips: [[0.02, 0.28], [0.34, 0.26], [0.64, 0.34]] },
      { id: '02 DRUM', col: '#2ef0e4', type: 'drum', clips: [[0.02, 0.46], [0.52, 0.46]] },
      { id: '03 CHRD', col: '#ffac33', type: 'midi', clips: [[0.10, 0.36], [0.54, 0.40]] },
      { id: '04 TAPE', col: '#ff4569', type: 'tape', clips: [[0.02, 0.96]] }
    ];

    let head = 0.38;
    let mf = 0;
    let peakL = 0.72, peakR = 0.68;

    function drawMoonix() {
      mf++;
      head += 0.0024;
      if (head > 0.98) head = 0.02;

      /* Dark console DAW backdrop */
      const bgGrad = ctx.createLinearGradient(0, 0, cw, ch);
      bgGrad.addColorStop(0, '#0e0a18');
      bgGrad.addColorStop(1, '#150f24');
      ctx.fillStyle = bgGrad;
      ctx.fillRect(0, 0, cw, ch);

      /* Top transport & ruler bar */
      ctx.fillStyle = '#191229';
      ctx.fillRect(0, 0, cw, rulerH);
      ctx.strokeStyle = 'rgba(46, 240, 228, 0.32)';
      ctx.lineWidth = 1;
      ctx.beginPath(); ctx.moveTo(0, rulerH); ctx.lineTo(cw, rulerH); ctx.stroke();

      /* Transport play LED + BPM */
      ctx.fillStyle = '#c2ff34';
      ctx.beginPath();
      ctx.moveTo(10, 6); ctx.lineTo(17, 10); ctx.lineTo(10, 14);
      ctx.closePath();
      ctx.fill();
      ctx.font = 'bold 9.5px "IBM Plex Mono", Consolas, monospace';
      ctx.fillStyle = '#f3e8d2';
      ctx.fillText('124 BPM', 22, 13.5);

      /* Bar ruler markings & vertical beat grid */
      for (let b = 0; b <= 16; b++) {
        const x = gridX + (b / 16) * gridW;
        const isBar = b % 4 === 0;
        ctx.strokeStyle = isBar ? 'rgba(243, 232, 210, 0.16)' : 'rgba(243, 232, 210, 0.06)';
        ctx.beginPath(); ctx.moveTo(x, rulerH); ctx.lineTo(x, ch - footH); ctx.stroke();
        if (isBar && b < 16) {
          ctx.fillStyle = 'rgba(197, 184, 163, 0.8)';
          ctx.fillText(`${b / 4 + 1}.1`, x + 3, 13.5);
        }
      }
      ctx.fillStyle = '#2ef0e4';
      ctx.fillText('OUT dB', cw - meterW + 8, 13.5);

      /* Multi-track arrangement lanes */
      const laneH = lanesH / tracks.length;
      tracks.forEach((tr, idx) => {
        const y0 = lanesTop + idx * laneH;
        const activeNow = tr.clips.some(([s, len]) => head >= s && head <= s + len);

        /* Lane bg & header strip */
        ctx.fillStyle = idx % 2 === 0 ? 'rgba(243, 232, 210, 0.03)' : 'rgba(0, 0, 0, 0.2)';
        ctx.fillRect(6, y0 + 1, cw - meterW - 12, laneH - 2);
        ctx.fillStyle = tr.col;
        ctx.fillRect(6, y0 + 1, 3.5, laneH - 2);

        /* Activity LED dot on track header */
        ctx.fillStyle = activeNow ? tr.col : 'rgba(243, 232, 210, 0.16)';
        if (activeNow) { ctx.shadowColor = tr.col; ctx.shadowBlur = 6; }
        ctx.beginPath(); ctx.arc(16, y0 + laneH * 0.5, 2.3, 0, Math.PI * 2); ctx.fill();
        ctx.shadowBlur = 0;

        ctx.font = 'bold 9px "IBM Plex Mono", Consolas, monospace';
        ctx.fillStyle = activeNow ? '#f3e8d2' : 'rgba(197, 184, 163, 0.72)';
        ctx.fillText(tr.id, 23, y0 + laneH * 0.5 + 3);

        /* Track clips */
        for (const [s, len] of tr.clips) {
          const cx = gridX + s * gridW;
          const clw = len * gridW;
          const cy = y0 + 3.5;
          const clh = laneH - 7;

          ctx.fillStyle = 'rgba(18, 13, 30, 0.92)';
          ctx.strokeStyle = tr.col;
          ctx.lineWidth = 1.25;
          ctx.beginPath();
          ctx.roundRect(cx, cy, clw, clh, 4);
          ctx.fill();
          ctx.stroke();

          if (tr.type === 'wave' || tr.type === 'tape') {
            ctx.beginPath();
            for (let px = 3; px < clw - 3; px += 2.5) {
              const u = px / clw;
              const freq = tr.type === 'wave' ? 30 : 20;
              const amp = (Math.sin(u * freq + mf * 0.05 + idx) * 0.58 + Math.cos(u * 13 - mf * 0.03) * 0.42) * (clh * 0.36);
              const wy = cy + clh * 0.5 + amp;
              if (px === 3) ctx.moveTo(cx + px, wy); else ctx.lineTo(cx + px, wy);
            }
            ctx.strokeStyle = tr.col;
            ctx.lineWidth = 1.2;
            ctx.stroke();

            /* Subtle glowing automation curve on Acid lane */
            if (tr.type === 'wave') {
              ctx.beginPath();
              for (let px = 3; px < clw - 3; px += 4) {
                const u = px / clw;
                const ay = cy + clh * (0.28 + 0.44 * (0.5 + 0.5 * Math.sin(u * 6.2 + mf * 0.025)));
                if (px === 3) ctx.moveTo(cx + px, ay); else ctx.lineTo(cx + px, ay);
              }
              ctx.strokeStyle = 'rgba(255, 240, 210, 0.45)';
              ctx.lineWidth = 1;
              ctx.stroke();
            }
          } else if (tr.type === 'drum') {
            const steps = 8;
            for (let st = 0; st < steps; st++) {
              const sx = cx + 4 + (st / steps) * (clw - 8);
              const hitPos = s + ((st + 0.35) / steps) * len;
              const isHit = Math.abs(head - hitPos) < 0.03;
              const hRatio = st % 4 === 0 ? 0.78 : (st % 2 === 0 ? 0.56 : 0.34);
              const bh = clh * hRatio;
              ctx.fillStyle = isHit ? '#ffffff' : tr.col;
              ctx.fillRect(sx, cy + (clh - bh) * 0.5, 3, bh);
            }
          } else if (tr.type === 'midi') {
            const notes = [[0.06, 0.24, 0.25], [0.06, 0.24, 0.65], [0.34, 0.26, 0.42], [0.64, 0.28, 0.22], [0.64, 0.28, 0.68]];
            for (const [ns, nl, ny] of notes) {
              const nx = cx + ns * clw;
              const nw = nl * clw;
              const absS = s + ns * len, absE = s + (ns + nl) * len;
              const lit = head >= absS && head <= absE;
              ctx.fillStyle = lit ? '#fff2c2' : tr.col;
              ctx.fillRect(nx, cy + ny * (clh - 3.5), Math.max(4, nw), 2.8);
            }
          }
        }
      });

      /* Playhead trail + vertical needle + ruler triangle */
      const hx = gridX + head * gridW;
      const trailGrad = ctx.createLinearGradient(hx - 18, 0, hx, 0);
      trailGrad.addColorStop(0, 'rgba(255, 69, 105, 0)');
      trailGrad.addColorStop(1, 'rgba(255, 69, 105, 0.22)');
      ctx.fillStyle = trailGrad;
      ctx.fillRect(Math.max(gridX, hx - 18), rulerH, Math.min(18, hx - gridX), ch - rulerH - footH);

      ctx.strokeStyle = '#ff4569';
      ctx.lineWidth = 1.8;
      ctx.shadowColor = '#ff4569';
      ctx.shadowBlur = 8;
      ctx.beginPath(); ctx.moveTo(hx, rulerH - 2); ctx.lineTo(hx, ch - footH); ctx.stroke();
      ctx.shadowBlur = 0;

      ctx.fillStyle = '#ff4569';
      ctx.beginPath();
      ctx.moveTo(hx - 4.5, rulerH - 7); ctx.lineTo(hx + 4.5, rulerH - 7); ctx.lineTo(hx, rulerH);
      ctx.closePath();
      ctx.fill();

      /* Right Stereo Master LED VU Meter Panel */
      const mx0 = cw - meterW + 4;
      const my0 = lanesTop + 1;
      const mh = lanesH - 2;
      ctx.fillStyle = 'rgba(9, 6, 16, 0.85)';
      ctx.strokeStyle = 'rgba(46, 240, 228, 0.28)';
      ctx.lineWidth = 1;
      ctx.beginPath(); ctx.roundRect(mx0, my0, meterW - 10, mh, 5); ctx.fill(); ctx.stroke();

      const beatPulse = Math.exp(-((head * 16) % 1) * 3.4);
      const lvlL = Math.min(0.96, 0.34 + beatPulse * 0.56 + 0.08 * Math.sin(mf * 0.17));
      const lvlR = Math.min(0.96, 0.32 + beatPulse * 0.52 + 0.11 * Math.cos(mf * 0.14 + 0.7));
      peakL = lvlL > peakL ? lvlL : Math.max(lvlL, peakL - 0.008);
      peakR = lvlR > peakR ? lvlR : Math.max(lvlR, peakR - 0.008);

      const segs = 11;
      const segGap = 2;
      const segH = (mh - 18 - segGap * (segs - 1)) / segs;
      [
        { x: mx0 + 10, lvl: lvlL, pk: peakL, lbl: 'L' },
        { x: mx0 + 30, lvl: lvlR, pk: peakR, lbl: 'R' }
      ].forEach((chM) => {
        for (let s = 0; s < segs; s++) {
          const frac = (s + 1) / segs;
          const sy = my0 + mh - 14 - (s + 1) * segH - s * segGap;
          const lit = chM.lvl >= frac - 0.04;
          const isPeak = Math.abs(chM.pk - frac) < 0.07;
          const segCol = s >= 9 ? '#ff4569' : (s >= 7 ? '#ffac33' : (s >= 4 ? '#c2ff34' : '#2ef0e4'));
          ctx.fillStyle = (lit || isPeak) ? segCol : 'rgba(243, 232, 210, 0.09)';
          ctx.fillRect(chM.x, sy, 14, segH);
        }
        ctx.font = 'bold 8.5px "IBM Plex Mono", Consolas, monospace';
        ctx.fillStyle = 'rgba(197, 184, 163, 0.75)';
        ctx.fillText(chM.lbl, chM.x + 4, my0 + mh - 4);
      });

      /* Bottom DAW Engine Telemetry Bar */
      ctx.fillStyle = '#140e22';
      ctx.fillRect(0, ch - footH, cw, footH);
      ctx.strokeStyle = 'rgba(46, 240, 228, 0.32)';
      ctx.beginPath(); ctx.moveTo(0, ch - footH); ctx.lineTo(cw, ch - footH); ctx.stroke();

      const dspLoad = 11 + Math.round(2.5 + 1.5 * Math.sin(mf * 0.05));
      ctx.font = 'bold 9.5px "IBM Plex Mono", Consolas, monospace';
      ctx.fillStyle = '#2ef0e4';
      ctx.fillText('DSP C11 · 48kHz / 64 SMP', 10, ch - 7);
      ctx.fillStyle = '#c2ff34';
      ctx.fillText(`CPU ${dspLoad}% · 0 XRUNS`, cw - 116, ch - 7);

      if (!prefersReduced) requestAnimationFrame(drawMoonix);
    }
    drawMoonix();
  }

  /* =========================================================================
   * 3E. COLLECTION TWO — INDIE LAB BLUEPRINT (ORBITAL + 3D WIREFRAME + MESH)
   * ========================================================================= */
  const c2Canvas = document.getElementById('mini-c2-canvas');
  if (c2Canvas && c2Canvas.getContext) {
    const ctx = c2Canvas.getContext('2d');
    const cw = c2Canvas.width, ch = c2Canvas.height;
    const footH = 22;
    const labH = ch - footH;

    /* 3D Octahedron vertices & edges for center prototype specimen */
    const octVerts = [
      [ 0,  1,  0], [ 0, -1,  0],
      [ 1,  0,  0], [-1,  0,  0],
      [ 0,  0,  1], [ 0,  0, -1]
    ];
    const octEdges = [
      [0, 2], [0, 3], [0, 4], [0, 5],
      [1, 2], [1, 3], [1, 4], [1, 5],
      [2, 4], [4, 3], [3, 5], [5, 2]
    ];

    let ct = 1.2;

    function drawCollectionTwo() {
      ct += 0.026;

      /* Deep Blueprint Sketchbook Backdrop */
      const bgGrad = ctx.createRadialGradient(cw * 0.5, labH * 0.48, 24, cw * 0.5, labH * 0.48, cw * 0.65);
      bgGrad.addColorStop(0, '#17102b');
      bgGrad.addColorStop(1, '#0b0716');
      ctx.fillStyle = bgGrad;
      ctx.fillRect(0, 0, cw, ch);

      /* Architectural Drafting Graph Grid */
      ctx.strokeStyle = 'rgba(162, 99, 255, 0.11)';
      ctx.lineWidth = 1;
      for (let gx = 20; gx < cw; gx += 22) {
        ctx.beginPath(); ctx.moveTo(gx, 0); ctx.lineTo(gx, labH); ctx.stroke();
      }
      for (let gy = 18; gy < labH; gy += 22) {
        ctx.beginPath(); ctx.moveTo(0, gy); ctx.lineTo(cw, gy); ctx.stroke();
      }

      /* Corner registration crosshairs */
      ctx.strokeStyle = 'rgba(243, 232, 210, 0.35)';
      [[12, 12], [cw - 12, 12], [12, labH - 12], [cw - 12, labH - 12]].forEach(([rx, ry]) => {
        ctx.beginPath();
        ctx.moveTo(rx - 4, ry); ctx.lineTo(rx + 4, ry);
        ctx.moveTo(rx, ry - 4); ctx.lineTo(rx, ry + 4);
        ctx.stroke();
      });

      /* Connecting dashed lab-bus wires between the 3 prototype modules */
      ctx.save();
      ctx.setLineDash([3, 4]);
      ctx.strokeStyle = 'rgba(162, 99, 255, 0.42)';
      ctx.lineWidth = 1.2;
      ctx.beginPath();
      ctx.moveTo(118, 68); ctx.lineTo(186, 68);
      ctx.moveTo(274, 68); ctx.lineTo(334, 68);
      ctx.stroke();
      ctx.restore();

      /* Traveling signal pulses on the lab-bus wires */
      const p1 = (ct * 0.45) % 1;
      const p2 = (ct * 0.45 + 0.5) % 1;
      ctx.fillStyle = '#2ef0e4';
      ctx.shadowColor = '#2ef0e4';
      ctx.shadowBlur = 7;
      ctx.beginPath(); ctx.arc(118 + p1 * 68, 68, 2.3, 0, Math.PI * 2); ctx.fill();
      ctx.fillStyle = '#ffac33';
      ctx.shadowColor = '#ffac33';
      ctx.beginPath(); ctx.arc(274 + p2 * 60, 68, 2.3, 0, Math.PI * 2); ctx.fill();
      ctx.shadowBlur = 0;

      /* --- BAY 1 (LEFT): ORBITAL GRAVITY PROTOTYPE --- */
      const ox = 76, oy = 68;
      ctx.save();
      ctx.setLineDash([2, 3]);
      ctx.strokeStyle = 'rgba(162, 99, 255, 0.38)';
      ctx.beginPath(); ctx.ellipse(ox, oy, 37, 17, -0.28, 0, Math.PI * 2); ctx.stroke();
      ctx.strokeStyle = 'rgba(46, 240, 228, 0.34)';
      ctx.beginPath(); ctx.ellipse(ox, oy, 26, 33, 0.42, 0, Math.PI * 2); ctx.stroke();
      ctx.restore();

      /* Central glowing planet + ring */
      const pGrad = ctx.createRadialGradient(ox - 3, oy - 3, 2, ox, oy, 11);
      pGrad.addColorStop(0, '#ffd480');
      pGrad.addColorStop(0.6, '#ff4569');
      pGrad.addColorStop(1, '#5d1e5e');
      ctx.fillStyle = pGrad;
      ctx.shadowColor = '#ff4569';
      ctx.shadowBlur = 10;
      ctx.beginPath(); ctx.arc(ox, oy, 9.5, 0, Math.PI * 2); ctx.fill();
      ctx.shadowBlur = 0;
      ctx.strokeStyle = 'rgba(255, 172, 51, 0.72)';
      ctx.lineWidth = 1.2;
      ctx.beginPath(); ctx.ellipse(ox, oy, 16, 4.5, -0.28, 0, Math.PI * 2); ctx.stroke();

      /* Orbiting probes with fading trails */
      [
        { rx: 37, ry: 17, rot: -0.28, sp: 1.45, ph: 0.4, col: '#2ef0e4' },
        { rx: 26, ry: 33, rot: 0.42, sp: -1.15, ph: 2.6, col: '#c2ff34' }
      ].forEach((orb) => {
        for (let tr = 4; tr >= 0; tr--) {
          const a = ct * orb.sp + orb.ph - tr * 0.14;
          const lx = Math.cos(a) * orb.rx, ly = Math.sin(a) * orb.ry;
          const px = ox + lx * Math.cos(orb.rot) - ly * Math.sin(orb.rot);
          const py = oy + lx * Math.sin(orb.rot) + ly * Math.cos(orb.rot);
          ctx.globalAlpha = tr === 0 ? 1 : (0.48 - tr * 0.1);
          ctx.fillStyle = orb.col;
          ctx.beginPath(); ctx.arc(px, py, tr === 0 ? 3 : 1.7, 0, Math.PI * 2); ctx.fill();
        }
        ctx.globalAlpha = 1;
      });

      /* --- BAY 2 (CENTER): 3D ROTATING WIREFRAME POLYHEDRON --- */
      const cx = 230, cy = 66;
      /* Rotating blueprint caliper ring */
      ctx.save();
      ctx.translate(cx, cy);
      ctx.rotate(ct * 0.25);
      ctx.strokeStyle = 'rgba(162, 99, 255, 0.32)';
      ctx.lineWidth = 1.1;
      ctx.setLineDash([7, 5]);
      ctx.beginPath(); ctx.arc(0, 0, 38, 0, Math.PI * 2); ctx.stroke();
      ctx.restore();

      /* Hover shadow ellipse */
      ctx.fillStyle = 'rgba(162, 99, 255, 0.18)';
      ctx.beginPath(); ctx.ellipse(cx, cy + 33, 20 + Math.sin(ct * 2) * 2.5, 4.5, 0, 0, Math.PI * 2); ctx.fill();

      const ay = ct * 0.95, ax = 0.48 + Math.sin(ct * 0.6) * 0.25;
      const bob = Math.sin(ct * 2) * 3.5;
      const proj = octVerts.map(([vx, vy, vz]) => {
        /* Rotate Y then X */
        const x1 = vx * Math.cos(ay) - vz * Math.sin(ay);
        const z1 = vx * Math.sin(ay) + vz * Math.cos(ay);
        const y2 = vy * Math.cos(ax) - z1 * Math.sin(ax);
        const z2 = vy * Math.sin(ax) + z1 * Math.cos(ax);
        const scale = 28 / (3.1 - z2 * 0.65);
        return { x: cx + x1 * scale * 2.6, y: cy + bob + y2 * scale * 2.6, z: z2 };
      });

      for (const [i, j] of octEdges) {
        const a = proj[i], b = proj[j];
        const depth = (a.z + b.z) * 0.5;
        ctx.strokeStyle = depth > 0 ? '#d8b4ff' : 'rgba(162, 99, 255, 0.36)';
        ctx.lineWidth = depth > 0 ? 1.8 : 1;
        if (depth > 0) { ctx.shadowColor = '#a263ff'; ctx.shadowBlur = 8; }
        ctx.beginPath(); ctx.moveTo(a.x, a.y); ctx.lineTo(b.x, b.y); ctx.stroke();
        ctx.shadowBlur = 0;
      }
      proj.forEach((v, idx) => {
        ctx.fillStyle = idx < 2 ? '#ffac33' : '#2ef0e4';
        ctx.beginPath(); ctx.arc(v.x, v.y, v.z > 0 ? 2.8 : 1.9, 0, Math.PI * 2); ctx.fill();
      });

      /* --- BAY 3 (RIGHT): PROCEDURAL ISOMETRIC WAVE / TERRAIN MESH --- */
      const mx = 384, my = 70;
      const cols = 6, rows = 6;
      const pts = [];
      for (let r = 0; r < rows; r++) {
        pts[r] = [];
        for (let c = 0; c < cols; c++) {
          const u = (c / (cols - 1)) * 2 - 1;
          const v = (r / (rows - 1)) * 2 - 1;
          const h = Math.sin(u * 2.6 + ct * 1.9) * Math.cos(v * 2.3 - ct * 1.3) * 11;
          const isoX = mx + (u - v) * 28;
          const isoY = my + (u + v) * 13.5 - h;
          pts[r][c] = { x: isoX, y: isoY, h };
        }
      }
      ctx.lineWidth = 1.1;
      for (let r = 0; r < rows; r++) {
        ctx.beginPath();
        for (let c = 0; c < cols; c++) {
          const p = pts[r][c];
          if (c === 0) ctx.moveTo(p.x, p.y); else ctx.lineTo(p.x, p.y);
        }
        ctx.strokeStyle = r % 2 === 0 ? 'rgba(46, 240, 228, 0.72)' : 'rgba(162, 99, 255, 0.62)';
        ctx.stroke();
      }
      for (let c = 0; c < cols; c++) {
        ctx.beginPath();
        for (let r = 0; r < rows; r++) {
          const p = pts[r][c];
          if (r === 0) ctx.moveTo(p.x, p.y); else ctx.lineTo(p.x, p.y);
        }
        ctx.strokeStyle = 'rgba(162, 99, 255, 0.45)';
        ctx.stroke();
      }
      /* Bobbing amber prototype probe above center wave crest */
      const crest = pts[2][3];
      ctx.fillStyle = '#ffac33';
      ctx.shadowColor = '#ffac33';
      ctx.shadowBlur = 8;
      ctx.beginPath();
      ctx.moveTo(crest.x, crest.y - 12);
      ctx.lineTo(crest.x + 4, crest.y - 7);
      ctx.lineTo(crest.x, crest.y - 2);
      ctx.lineTo(crest.x - 4, crest.y - 7);
      ctx.closePath();
      ctx.fill();
      ctx.shadowBlur = 0;

      /* Subtle module caption labels inside blueprint */
      ctx.font = 'bold 8.5px "IBM Plex Mono", Consolas, monospace';
      ctx.fillStyle = 'rgba(216, 180, 255, 0.78)';
      ctx.fillText('SIM-01 // ORBIT', 32, 18);
      ctx.fillText('EXP-02 // 3D WIRE', 184, 18);
      ctx.fillText('LAB-03 // MESH', 344, 18);

      /* Bottom Blueprint Ledger Bar */
      ctx.fillStyle = '#140d24';
      ctx.fillRect(0, labH, cw, footH);
      ctx.strokeStyle = 'rgba(162, 99, 255, 0.45)';
      ctx.beginPath(); ctx.moveTo(0, labH); ctx.lineTo(cw, labH); ctx.stroke();

      ctx.font = 'bold 9.5px "IBM Plex Mono", Consolas, monospace';
      ctx.fillStyle = '#d8b4ff';
      ctx.fillText('CADERNO INDIE · 12 PROTÓTIPOS', 10, ch - 7);
      const pulseDot = 0.55 + 0.45 * Math.sin(ct * 3.5);
      ctx.fillStyle = `rgba(46, 240, 228, ${pulseDot.toFixed(2)})`;
      ctx.fillText('● LAB ATIVO // EARLY ACCESS', cw - 172, ch - 7);

      if (!prefersReduced) requestAnimationFrame(drawCollectionTwo);
    }
    drawCollectionTwo();
  }

  /* =========================================================================
   * 3F. MOONDRUM 8-TRACK SYNTH DRUM MATRIX CANVAS
   * ========================================================================= */
  const drumC = document.getElementById('mini-drum-canvas');
  if (drumC && drumC.getContext) {
    const dctx = drumC.getContext('2d');
    const cols = ['#ff4569', '#ffac33', '#ff2a85', '#2ef0e4', '#c2ff34', '#a263ff', '#58c4ff', '#ffe066'];
    const pats = [
      [1,0,0,0, 1,0,0,0, 1,0,0,0, 1,0,1,0],
      [0,0,0,0, 1,0,0,0, 0,0,0,0, 1,0,0,0],
      [0,0,0,0, 1,0,0,0, 0,0,0,0, 1,0,0,1],
      [1,0,1,0, 1,0,1,1, 1,0,1,0, 1,0,1,0],
      [0,0,1,0, 0,0,0,0, 0,0,1,0, 0,0,0,0],
      [0,0,0,0, 0,0,0,1, 0,0,0,0, 0,1,0,0],
      [0,0,0,0, 0,0,0,0, 0,0,0,1, 0,0,0,1],
      [0,1,0,0, 0,0,1,0, 0,1,0,0, 0,0,1,0]
    ];
    let step = 0, lastTs = 0;
    function tickDrum(ts) {
      if (!prefersReduced && ts - lastTs > 120) {
        step = (step + 1) % 16;
        lastTs = ts;
      }
      dctx.fillStyle = '#0d0914';
      dctx.fillRect(0, 0, drumC.width, drumC.height);
      const pw = 24, ph = 13, ox = 20, oy = 10;
      for (let r = 0; r < 8; r++) {
        for (let s = 0; s < 16; s++) {
          const x = ox + s * (pw + 2);
          const y = oy + r * (ph + 3);
          const on = pats[r][s];
          const cur = (s === step);
          dctx.fillStyle = on ? cols[r] : '#1c1528';
          dctx.globalAlpha = cur ? 1.0 : (on ? 0.65 : 0.72);
          dctx.fillRect(x, y, pw - 2, ph);
          if (cur) {
            dctx.strokeStyle = '#fff5e0';
            dctx.lineWidth = 1.4;
            dctx.strokeRect(x, y, pw - 2, ph);
          }
        }
      }
      dctx.globalAlpha = 1.0;
      if (!prefersReduced) requestAnimationFrame(tickDrum);
    }
    requestAnimationFrame(tickDrum);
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
  const betaNotice = document.getElementById('firmware-beta-notice');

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
    if (betaNotice) betaNotice.classList.toggle('is-hidden', mode === 'games');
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
