(function () {
  const stepGrid = document.getElementById('step-keys');
  for (let i = 0; i < 16; i++) {
    const b = document.createElement('button');
    b.textContent = String(i + 1);
    b.onclick = () => window.mnaKey(i);
    stepGrid.appendChild(b);
  }

  const randDiv = document.getElementById('rand-faders');
  if (randDiv) {
    const chNames = ['1:Drums', '2:Kick', '3:Elsek', '4:Ride', '5:Clap', '6:Hats', '7:AcidA', '8:AcidB'];
    chNames.forEach((nm, idx) => {
      const lbl = document.createElement('label');
      lbl.style.fontSize = '0.75rem';
      lbl.textContent = nm + ' ';
      const inp = document.createElement('input');
      inp.type = 'range'; inp.min = '0'; inp.max = '100'; inp.value = '50';
      inp.style.width = '75px';
      inp.oninput = () => {
        if (window.Module && Module._mna_web_set_randmix) {
          Module._mna_web_set_randmix(idx, parseInt(inp.value, 10));
        }
      };
      lbl.appendChild(inp);
      randDiv.appendChild(lbl);
    });
  }

  window.mnaBtn = (id) => {
    if (window.Module && Module._mna_web_btn) Module._mna_web_btn(id);
  };
  window.mnaKey = (id) => {
    if (window.Module && Module._mna_web_key) Module._mna_web_key(id);
  };
  window.mnaEnc = (id, delta) => {
    if (window.Module && Module._mna_web_enc) Module._mna_web_enc(id, delta);
  };
  window.mnaGenCfg = () => {
    if (!window.Module || !Module._mna_web_set_acidgen) return;
    const d = parseInt(document.getElementById('gen-density').value, 10);
    const a = parseInt(document.getElementById('gen-accent').value, 10);
    const s = parseInt(document.getElementById('gen-slide').value, 10);
    const sc = parseInt(document.getElementById('gen-scale').value, 10);
    Module._mna_web_set_acidgen(d, a, s, sc);
  };

  let midiOut = null;
  const midiStatus = document.getElementById('midi-status');
  const flashBtn = document.getElementById('btn-flash');
  const flashStatus = document.getElementById('flash-status');
  let fwBytes = null;

  document.getElementById('btn-midi-connect').onclick = async () => {
    if (!navigator.requestMIDIAccess) {
      midiStatus.textContent = 'WebMIDI not supported in this browser (use Chrome/Edge).';
      return;
    }
    try {
      const access = await navigator.requestMIDIAccess({ sysex: true });
      const outs = Array.from(access.outputs.values());
      if (outs.length === 0) {
        midiStatus.textContent = 'WebMIDI enabled, no MIDI output devices found.';
        return;
      }
      midiOut = outs[0];
      midiStatus.textContent = 'Connected to: ' + midiOut.name;
      if (fwBytes) flashBtn.disabled = false;
    } catch (err) {
      midiStatus.textContent = 'WebMIDI permission denied: ' + err.message;
    }
  };

  document.getElementById('btn-export-syx').onclick = () => {
    if (!window.Module || !Module._mna_web_export_sysex) return;
    const maxLen = Module._mna_web_get_sysex_max();
    const ptr = Module._malloc(maxLen);
    const len = Module._mna_web_export_sysex(ptr, maxLen);
    const bytes = new Uint8Array(Module.HEAPU8.buffer, ptr, len).slice();
    Module._free(ptr);

    const blob = new Blob([bytes], { type: 'application/octet-stream' });
    const a = document.createElement('a');
    a.href = URL.createObjectURL(blob);
    a.download = 'moonacid_project.syx';
    a.click();
  };

  document.getElementById('file-syx').onchange = async (e) => {
    const file = e.target.files[0];
    if (!file || !window.Module || !Module._mna_web_import_sysex) return;
    const buf = new Uint8Array(await file.arrayBuffer());
    const ptr = Module._malloc(buf.length);
    Module.HEAPU8.set(buf, ptr);
    const ok = Module._mna_web_import_sysex(ptr, buf.length);
    Module._free(ptr);
    midiStatus.textContent = ok ? 'Project imported into emulator!' : 'Invalid or corrupted .syx file.';
  };

  document.getElementById('file-fwsc').onchange = async (e) => {
    const file = e.target.files[0];
    if (!file) return;
    fwBytes = new Uint8Array(await file.arrayBuffer());
    const digest = await crypto.subtle.digest('SHA-256', fwBytes);
    const hex = Array.from(new Uint8Array(digest)).map(b => b.toString(16).padStart(2, '0')).join('');
    flashStatus.textContent = `${file.name} (${fwBytes.length} bytes) SHA-256: ${hex.slice(0, 16)}...`;
    if (midiOut) flashBtn.disabled = false;
  };

  flashBtn.onclick = () => {
    if (!fwBytes || !midiOut) return;
    if (!confirm('Flash firmware to connected MIDI device? Ensure you have a backup first.')) return;
    flashStatus.textContent = 'Ready: use felucca-bsp / M-UPGRADE compatible SysEx loader protocol.';
  };
})();
