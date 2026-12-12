/* Projeto Primata AudioTech — Advanced HTML5 Interactive Visuals (Canvas2D + Pointer FX + IntersectionObserver) */
(function () {
  const prefersReduced = window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches;

  /* 1. Ambient Orbital Starfield + Interactive Harmonic Acid Wave Canvas */
  const bg = document.getElementById('bg-canvas');
  if (bg && bg.getContext) {
    const ctx = bg.getContext('2d');
    let w = 0, h = 0, dpr = Math.min(window.devicePixelRatio || 1, 2);
    let mouseX = 0.5, mouseY = 0.35;
    let targetX = 0.5, targetY = 0.35;

    const stars = Array.from({ length: 78 }, () => ({
      x: Math.random(),
      y: Math.random(),
      r: 0.5 + Math.random() * 1.4,
      a: 0.18 + Math.random() * 0.55,
      sp: 0.00008 + Math.random() * 0.00022,
      hue: Math.random() > 0.72 ? '#00f6ff' : (Math.random() > 0.5 ? '#39ff7a' : '#d8d0ff')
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
      targetX = e.clientX / Math.max(1, w);
      targetY = e.clientY / Math.max(1, h);
    }, { passive: true });

    let t = 0;
    function drawBg() {
      t += 0.014;
      mouseX += (targetX - mouseX) * 0.06;
      mouseY += (targetY - mouseY) * 0.06;

      ctx.clearRect(0, 0, w, h);

      /* Subtle radial nebula following pointer */
      const gx = w * (0.25 + mouseX * 0.5);
      const gy = h * (0.1 + mouseY * 0.45);
      const neb = ctx.createRadialGradient(gx, gy, 20, gx, gy, Math.max(w, h) * 0.65);
      neb.addColorStop(0, 'rgba(0, 246, 255, 0.075)');
      neb.addColorStop(0.45, 'rgba(176, 64, 255, 0.045)');
      neb.addColorStop(1, 'rgba(7, 4, 14, 0)');
      ctx.fillStyle = neb;
      ctx.fillRect(0, 0, w, h);

      /* Parallax stars */
      const pxOff = (mouseX - 0.5) * 18;
      const pyOff = (mouseY - 0.5) * 12;
      for (let i = 0; i < stars.length; i++) {
        const s = stars[i];
        s.y -= s.sp;
        if (s.y < -0.02) s.y = 1.02;
        const sx = (s.x * w + pxOff * s.r + w) % w;
        const sy = (s.y * h + pyOff * s.r + h) % h;
        ctx.globalAlpha = s.a * (0.7 + 0.3 * Math.sin(t * 2 + i));
        ctx.fillStyle = s.hue;
        ctx.beginPath();
        ctx.arc(sx, sy, s.r, 0, Math.PI * 2);
        ctx.fill();
      }
      ctx.globalAlpha = 1;

      /* Subtle dual harmonic ribbon along upper-mid viewport */
      const baseY = Math.min(h * 0.34, 310);
      const reso = 0.6 + mouseY * 1.4;
      const freq = 0.0045 + mouseX * 0.0055;
      const waves = [
        { col: 'rgba(57, 255, 122, 0.14)', amp: 24, phase: t * 1.25, mul: 1.0 },
        { col: 'rgba(0, 246, 255, 0.13)',  amp: 18, phase: -t * 0.9, mul: 1.75 },
        { col: 'rgba(255, 42, 133, 0.10)', amp: 14, phase: t * 1.65, mul: 2.4 }
      ];
      for (const wv of waves) {
        ctx.beginPath();
        for (let x = 0; x <= w; x += 8) {
          const env = Math.sin((x / w) * Math.PI);
          const y = baseY + Math.sin(x * freq * wv.mul + wv.phase) * wv.amp * env
                  + Math.sin(x * freq * 3.1 - wv.phase * 1.4) * (6 * reso) * env;
          if (x === 0) ctx.moveTo(x, y);
          else ctx.lineTo(x, y);
        }
        ctx.strokeStyle = wv.col;
        ctx.lineWidth = 1.35;
        ctx.stroke();
      }

      if (!prefersReduced) requestAnimationFrame(drawBg);
    }
    drawBg();
  }

  /* 2. Interactive Hero Filter / Resonance Scope (Hub page) */
  const heroScope = document.getElementById('hero-scope');
  if (heroScope && heroScope.getContext) {
    const ctx = heroScope.getContext('2d');
    let cutoff = 0.44, resonance = 0.72, drag = false;

    function updateFromEvent(e) {
      const rect = heroScope.getBoundingClientRect();
      cutoff = Math.max(0.08, Math.min(0.92, (e.clientX - rect.left) / rect.width));
      resonance = Math.max(0.1, Math.min(0.98, 1 - (e.clientY - rect.top) / rect.height));
      const read = document.getElementById('scope-readout');
      if (read) {
        const hz = Math.round(60 * Math.pow(180, cutoff));
        read.textContent = `CUTOFF ${hz} HZ · RESO ${Math.round(resonance * 100)}% · DRAG TO SWEEP`;
      }
    }
    heroScope.addEventListener('pointerdown', (e) => { drag = true; updateFromEvent(e); });
    window.addEventListener('pointerup', () => { drag = false; });
    heroScope.addEventListener('pointermove', (e) => { if (drag) updateFromEvent(e); });

    let ph = 0;
    function drawScope() {
      ph += 0.045;
      const cw = heroScope.width, ch = heroScope.height;
      ctx.fillStyle = '#090514';
      ctx.fillRect(0, 0, cw, ch);

      /* Fine oscilloscope graticule */
      ctx.strokeStyle = 'rgba(0, 246, 255, 0.09)';
      ctx.lineWidth = 1;
      for (let x = 0; x <= cw; x += 36) {
        ctx.beginPath(); ctx.moveTo(x, 0); ctx.lineTo(x, ch); ctx.stroke();
      }
      for (let y = 0; y <= ch; y += 26) {
        ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(cw, y); ctx.stroke();
      }

      /* Resonant Diode-Ladder response curve */
      ctx.beginPath();
      for (let x = 0; x < cw; x += 2) {
        const u = x / cw;
        const dist = u - cutoff;
        const peak = resonance * 58 * Math.exp(-(dist * dist) / 0.0045);
        const roll = u < cutoff ? 0 : Math.pow((u - cutoff) * 2.4, 1.7) * 85;
        const y = Math.max(10, Math.min(ch - 8, ch * 0.56 - peak + roll));
        if (x === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
      }
      ctx.strokeStyle = '#00f6ff';
      ctx.lineWidth = 2;
      ctx.stroke();

      /* Live animated acid waveform overlaid */
      ctx.beginPath();
      for (let x = 0; x < cw; x += 2) {
        const u = x / cw;
        const s1 = Math.sin(u * 26 + ph);
        const s2 = Math.sin(u * 52 + ph * 2.0) * (0.35 + cutoff * 0.45);
        const s3 = Math.sin(u * (85 + cutoff * 90) + ph * 3.0) * (resonance * 0.28);
        const y = ch * 0.54 + (s1 + s2 + s3) * 18;
        if (x === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
      }
      ctx.strokeStyle = '#39ff7a';
      ctx.lineWidth = 2.1;
      ctx.shadowColor = 'rgba(57, 255, 122, 0.55)';
      ctx.shadowBlur = 8;
      ctx.stroke();
      ctx.shadowBlur = 0;

      /* Cutoff crosshair dot */
      const cx = cutoff * cw;
      const cy = Math.max(14, ch * 0.56 - resonance * 58);
      ctx.fillStyle = '#ff2a85';
      ctx.beginPath(); ctx.arc(cx, cy, 4.5, 0, Math.PI * 2); ctx.fill();

      if (!prefersReduced) requestAnimationFrame(drawScope);
    }
    drawScope();
  }

  /* 3. MOONIX Conceptual DAW Timeline Canvas */
  const dawCanvas = document.getElementById('moonix-daw-canvas');
  if (dawCanvas && dawCanvas.getContext) {
    const ctx = dawCanvas.getContext('2d');
    const tracks = [
      { name: 'ACID ENGINE A', col: '#39ff7a', clips: [[0.04, 0.26], [0.34, 0.28], [0.66, 0.30]] },
      { name: 'SYNTH DRUMS',   col: '#00f6ff', clips: [[0.04, 0.44], [0.52, 0.44]] },
      { name: 'MODULAR PAD',   col: '#b040ff', clips: [[0.14, 0.34], [0.56, 0.36]] },
      { name: 'MASTER BUS FX', col: '#ff2a85', clips: [[0.04, 0.92]] }
    ];
    let head = 0.04;
    let frame = 0;

    function drawDaw() {
      frame++;
      head += 0.0018;
      if (head > 0.96) head = 0.04;
      const cw = dawCanvas.width, ch = dawCanvas.height;
      ctx.fillStyle = '#080512';
      ctx.fillRect(0, 0, cw, ch);

      const headerH = 26;
      const laneH = (ch - headerH - 12) / tracks.length;
      const leftW = 128;
      const gridW = cw - leftW - 12;

      /* Beat grid */
      ctx.strokeStyle = 'rgba(147, 158, 192, 0.12)';
      ctx.fillStyle = '#7c86a8';
      ctx.font = '10px ui-monospace, Consolas, monospace';
      for (let b = 0; b <= 16; b++) {
        const x = leftW + (b / 16) * gridW;
        ctx.beginPath(); ctx.moveTo(x, headerH); ctx.lineTo(x, ch - 8); ctx.stroke();
        if (b % 4 === 0 && b < 16) ctx.fillText(`BAR ${b / 4 + 1}`, x + 4, 17);
      }

      /* Track lanes + animated audio waveforms inside clips */
      tracks.forEach((tr, idx) => {
        const y0 = headerH + idx * laneH;
        ctx.fillStyle = idx % 2 === 0 ? 'rgba(255,255,255,0.02)' : 'rgba(0,0,0,0.14)';
        ctx.fillRect(8, y0 + 2, cw - 16, laneH - 4);

        /* Track label strip */
        ctx.fillStyle = tr.col;
        ctx.fillRect(8, y0 + 2, 3, laneH - 4);
        ctx.fillStyle = '#dde5ff';
        ctx.font = 'bold 10px ui-monospace, Consolas, monospace';
        ctx.fillText(tr.name, 18, y0 + laneH * 0.5 + 3);

        /* Clips */
        for (const [s, len] of tr.clips) {
          const cx = leftW + s * gridW;
          const clw = len * gridW;
          const cy = y0 + 7;
          const clh = laneH - 14;
          ctx.fillStyle = 'rgba(16, 12, 34, 0.88)';
          ctx.strokeStyle = tr.col;
          ctx.lineWidth = 1.2;
          ctx.beginPath();
          ctx.roundRect(cx, cy, clw, clh, 5);
          ctx.fill();
          ctx.stroke();

          /* Procedural mini waveform inside clip */
          ctx.beginPath();
          for (let px = 4; px < clw - 4; px += 3) {
            const u = px / clw;
            const amp = (Math.sin(u * 38 + idx * 2.1 + frame * 0.03) * 0.55 + Math.cos(u * 17 + idx) * 0.45) * (clh * 0.34);
            const wy = cy + clh * 0.5 + amp;
            if (px === 4) ctx.moveTo(cx + px, wy); else ctx.lineTo(cx + px, wy);
          }
          ctx.strokeStyle = tr.col;
          ctx.globalAlpha = 0.72;
          ctx.lineWidth = 1.2;
          ctx.stroke();
          ctx.globalAlpha = 1;
        }
      });

      /* Playhead */
      const hx = leftW + head * gridW;
      ctx.strokeStyle = '#ff2a85';
      ctx.lineWidth = 2;
      ctx.shadowColor = '#ff2a85';
      ctx.shadowBlur = 10;
      ctx.beginPath(); ctx.moveTo(hx, headerH - 4); ctx.lineTo(hx, ch - 6); ctx.stroke();
      ctx.shadowBlur = 0;

      if (!prefersReduced) requestAnimationFrame(drawDaw);
    }
    drawDaw();
  }

  /* 4. Interactive 3D Specular Hover Glow on .fx-card elements */
  document.querySelectorAll('.fx-card').forEach((card) => {
    card.addEventListener('pointermove', (e) => {
      const r = card.getBoundingClientRect();
      const x = ((e.clientX - r.left) / r.width) * 100;
      const y = ((e.clientY - r.top) / r.height) * 100;
      card.style.setProperty('--mx', x.toFixed(1) + '%');
      card.style.setProperty('--my', y.toFixed(1) + '%');
    });
  });

  /* 5. Scroll Reveal via IntersectionObserver */
  const reveals = document.querySelectorAll('.reveal');
  if ('IntersectionObserver' in window && reveals.length) {
    const io = new IntersectionObserver((entries) => {
      entries.forEach((en) => {
        if (en.isIntersecting) {
          en.target.classList.add('visible');
          io.unobserve(en.target);
        }
      });
    }, { threshold: 0.08 });
    reveals.forEach((el) => io.observe(el));
  } else {
    reveals.forEach((el) => el.classList.add('visible'));
  }

  /* 6. Native HTML5 <dialog> Safe Flash Guide Modal */
  const dlg = document.getElementById('flash-guide-dialog');
  const openBtn = document.getElementById('btn-open-guide');
  const closeBtn = document.getElementById('btn-close-guide');
  if (dlg && openBtn) {
    openBtn.addEventListener('click', () => dlg.showModal());
    if (closeBtn) closeBtn.addEventListener('click', () => dlg.close());
    dlg.addEventListener('click', (e) => {
      if (e.target === dlg) dlg.close();
    });
  }

  /* 7. Copy SHA-256 button */
  const copySha = document.getElementById('btn-copy-sha');
  if (copySha) {
    copySha.addEventListener('click', async () => {
      const box = document.getElementById('fwsc-sha-box');
      if (!box) return;
      const hash = box.dataset.sha || box.textContent;
      try {
        await navigator.clipboard.writeText(hash);
        const old = copySha.textContent;
        copySha.textContent = '✓ SHA-256 Copiado';
        setTimeout(() => { copySha.textContent = old; }, 1800);
      } catch (_) {}
    });
  }
})();
