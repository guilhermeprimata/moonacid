/* PROJETO PRIMATA — Unified Hub Interactive HTML5 Engine */
(function () {
  const prefersReduced = window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches;
  let activeMode = 'all'; /* 'all' | 'games' | 'audiotech' */

  /* 1. Dual-Universe Adaptive Canvas2D Backdrop */
  const bg = document.getElementById('hub-canvas');
  if (bg && bg.getContext) {
    const ctx = bg.getContext('2d');
    let w = 0, h = 0, dpr = Math.min(window.devicePixelRatio || 1, 2);
    let mx = 0.5, my = 0.3, tx = 0.5, ty = 0.3;

    const nodes = Array.from({ length: 64 }, () => ({
      x: Math.random(),
      y: Math.random(),
      vx: (Math.random() - 0.5) * 0.00022,
      vy: (Math.random() - 0.5) * 0.00022,
      r: 0.7 + Math.random() * 1.5,
      side: Math.random() > 0.5 ? 'audio' : 'games'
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
      tx = e.clientX / Math.max(1, w);
      ty = e.clientY / Math.max(1, h);
    }, { passive: true });

    let t = 0;
    function drawBg() {
      t += 0.012;
      mx += (tx - mx) * 0.05;
      my += (ty - my) * 0.05;
      ctx.clearRect(0, 0, w, h);

      /* Adaptive ambient nebula shifts smoothly with active universe tab */
      const gamesAlpha = activeMode === 'audiotech' ? 0.02 : (activeMode === 'games' ? 0.11 : 0.065);
      const audioAlpha = activeMode === 'games' ? 0.02 : (activeMode === 'audiotech' ? 0.11 : 0.065);

      const g1 = ctx.createRadialGradient(w * (0.2 + mx * 0.25), h * 0.18, 20, w * 0.25, h * 0.25, w * 0.6);
      g1.addColorStop(0, `rgba(255, 157, 46, ${gamesAlpha})`);
      g1.addColorStop(0.5, `rgba(255, 46, 122, ${gamesAlpha * 0.55})`);
      g1.addColorStop(1, 'rgba(5,4,10,0)');
      ctx.fillStyle = g1;
      ctx.fillRect(0, 0, w, h);

      const g2 = ctx.createRadialGradient(w * (0.55 + mx * 0.25), h * 0.22, 20, w * 0.75, h * 0.28, w * 0.6);
      g2.addColorStop(0, `rgba(0, 246, 255, ${audioAlpha})`);
      g2.addColorStop(0.5, `rgba(57, 255, 122, ${audioAlpha * 0.55})`);
      g2.addColorStop(1, 'rgba(5,4,10,0)');
      ctx.fillStyle = g2;
      ctx.fillRect(0, 0, w, h);

      /* Subtle dual-color constellation particles */
      for (let i = 0; i < nodes.length; i++) {
        const n = nodes[i];
        n.x = (n.x + n.vx + 1) % 1;
        n.y = (n.y + n.vy + 1) % 1;
        const x = n.x * w + (mx - 0.5) * 14 * n.r;
        const y = n.y * h + (my - 0.5) * 10 * n.r;
        const isAudio = n.side === 'audio';
        const dim = (activeMode === 'games' && isAudio) || (activeMode === 'audiotech' && !isAudio);
        ctx.globalAlpha = dim ? 0.12 : (0.32 + 0.22 * Math.sin(t * 2 + i));
        ctx.fillStyle = isAudio ? '#39ff7a' : '#ff9d2e';
        ctx.beginPath();
        ctx.arc(x, y, n.r, 0, Math.PI * 2);
        ctx.fill();
      }
      ctx.globalAlpha = 1;

      /* Subtle harmonic thread across upper viewport */
      const yMid = Math.min(h * 0.36, 330);
      ctx.beginPath();
      for (let x = 0; x <= w; x += 10) {
        const env = Math.sin((x / w) * Math.PI);
        const y = yMid + Math.sin(x * 0.006 + t * 1.4) * 18 * env + Math.cos(x * 0.015 - t) * 7 * env;
        if (x === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
      }
      ctx.strokeStyle = activeMode === 'games'
        ? 'rgba(255, 157, 46, 0.12)'
        : (activeMode === 'audiotech' ? 'rgba(57, 255, 122, 0.14)' : 'rgba(0, 246, 255, 0.1)');
      ctx.lineWidth = 1.25;
      ctx.stroke();

      if (!prefersReduced) requestAnimationFrame(drawBg);
    }
    drawBg();
  }

  /* 2. Mini Live Oscilloscope inside MOONACID card */
  const acidMini = document.getElementById('mini-acid-canvas');
  if (acidMini && acidMini.getContext) {
    const ctx = acidMini.getContext('2d');
    let ph = 0;
    function drawAcid() {
      ph += 0.06;
      const cw = acidMini.width, ch = acidMini.height;
      ctx.fillStyle = '#070412';
      ctx.fillRect(0, 0, cw, ch);

      ctx.strokeStyle = 'rgba(0, 246, 255, 0.1)';
      ctx.lineWidth = 1;
      ctx.beginPath(); ctx.moveTo(0, ch / 2); ctx.lineTo(cw, ch / 2); ctx.stroke();

      ctx.beginPath();
      const mod = 0.5 + 0.45 * Math.sin(ph * 0.35);
      for (let x = 0; x < cw; x += 2) {
        const u = x / cw;
        const s = Math.sin(u * 22 + ph) + 0.5 * Math.sin(u * 44 + ph * 2) * mod + 0.3 * Math.sin(u * 88 - ph * 1.6);
        const y = ch * 0.5 + s * (ch * 0.25);
        if (x === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
      }
      ctx.strokeStyle = '#39ff7a';
      ctx.lineWidth = 2;
      ctx.shadowColor = 'rgba(57, 255, 122, 0.5)';
      ctx.shadowBlur = 7;
      ctx.stroke();
      ctx.shadowBlur = 0;

      if (!prefersReduced) requestAnimationFrame(drawAcid);
    }
    drawAcid();
  }

  /* 3. Retro Market Ticker / CRT Radar inside Capital Criminal card */
  const gameMini = document.getElementById('mini-game-canvas');
  if (gameMini && gameMini.getContext) {
    const ctx = gameMini.getContext('2d');
    let f = 0;
    const bars = Array.from({ length: 24 }, (_, i) => 0.3 + 0.5 * Math.abs(Math.sin(i * 0.55)));
    function drawMarket() {
      f++;
      const cw = gameMini.width, ch = gameMini.height;
      ctx.fillStyle = '#0c070f';
      ctx.fillRect(0, 0, cw, ch);

      /* Retro CRT scanlines */
      ctx.fillStyle = 'rgba(255, 157, 46, 0.04)';
      for (let y = 0; y < ch; y += 4) ctx.fillRect(0, y, cw, 1);

      /* Animated 12-city economy chart */
      const step = cw / bars.length;
      for (let i = 0; i < bars.length; i++) {
        const hRatio = 0.2 + 0.65 * Math.abs(Math.sin(i * 0.45 + f * 0.018));
        const bh = hRatio * (ch - 14);
        ctx.fillStyle = i % 3 === 0 ? '#ff2e7a' : '#ff9d2e';
        ctx.globalAlpha = 0.78;
        ctx.fillRect(i * step + 3, ch - bh - 6, step - 6, bh);
      }
      ctx.globalAlpha = 1;

      if (!prefersReduced) requestAnimationFrame(drawMarket);
    }
    drawMarket();
  }

  /* 4. Interactive Universe Filter (All / pp.games / pp.audiotech) */
  const buttons = document.querySelectorAll('.seg-btn');
  const items = document.querySelectorAll('.bento-item');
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
      const label = mode === 'all' ? 'Games + AudioTech juntos' : (mode === 'games' ? 'Setor pp.games' : 'Setor pp.audiotech');
      countEl.textContent = `${shown} projetos · ${label}`;
    }
    if (focusGames) focusGames.classList.toggle('show', mode === 'games');
    if (focusAudio) focusAudio.classList.toggle('show', mode === 'audiotech');
  }

  buttons.forEach((btn) => btn.addEventListener('click', () => applyFilter(btn.dataset.filter)));

  /* Keyboard shortcuts 1 / 2 / 3 for instant sector switching */
  window.addEventListener('keydown', (e) => {
    if (e.target.tagName === 'INPUT' || e.target.tagName === 'TEXTAREA') return;
    if (e.key === '1') applyFilter('all');
    else if (e.key === '2') applyFilter('games');
    else if (e.key === '3') applyFilter('audiotech');
  });

  /* 5. Specular Pointer Tracking on Glass Cards */
  document.querySelectorAll('.glass-card').forEach((card) => {
    card.addEventListener('pointermove', (e) => {
      const r = card.getBoundingClientRect();
      card.style.setProperty('--mx', (((e.clientX - r.left) / r.width) * 100).toFixed(1) + '%');
      card.style.setProperty('--my', (((e.clientY - r.top) / r.height) * 100).toFixed(1) + '%');
    });
  });

  /* 6. IntersectionObserver Scroll Reveals */
  const reveals = document.querySelectorAll('.reveal');
  if ('IntersectionObserver' in window) {
    const io = new IntersectionObserver((entries) => {
      entries.forEach((en) => {
        if (en.isIntersecting) {
          en.target.classList.add('visible');
          io.unobserve(en.target);
        }
      });
    }, { threshold: 0.06 });
    reveals.forEach((el) => io.observe(el));
  } else {
    reveals.forEach((el) => el.classList.add('visible'));
  }

  /* 7. Native HTML5 <dialog> Studio Manifesto */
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
