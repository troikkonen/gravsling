// ---------- sound ----------
// Every sound is made once when the page loads (rendered offline into a buffer), then played on demand.
// Phones only let a page make sound after a tap, so any tap or touch unlocks audio. If the live audio
// engine is still locked, short effects play through plain audio elements; music waits for the engine.
const AC = window.AudioContext || window.webkitAudioContext;
const OAC = window.OfflineAudioContext || window.webkitOfflineAudioContext;
const SND = {};
const MUSIC_VOL = 0.32;
let musicOn = store.get('music', true), fxOn = store.get('fx', true);
let ac = null, master = null, musicSrc = null, musicGain = null, musicEl = null;

function envAt(g, t, a, peak, dec) { g.gain.value = 0.0001; g.gain.setValueAtTime(0.0001, t); g.gain.exponentialRampToValueAtTime(peak, t + a); g.gain.exponentialRampToValueAtTime(0.0001, t + a + dec); }
function noiseSrc(c, dur, seed) {
  const n = Math.ceil(c.sampleRate * dur), buf = c.createBuffer(1, n, c.sampleRate), d = buf.getChannelData(0); let s = seed || 99;
  for (let i = 0; i < n; i++) { s = (s * 16807) % 2147483647; d[i] = s / 1073741823.5 - 1; }
  const src = c.createBufferSource(); src.buffer = buf; return src;
}
function tone(c, out, type, f0, f1, t, a, peak, dec) {
  const o = c.createOscillator(), g = c.createGain(); o.type = type; o.frequency.setValueAtTime(f0, t);
  if (f1 && f1 !== f0) o.frequency.exponentialRampToValueAtTime(f1, t + a + dec);
  envAt(g, t, a, peak, dec); o.connect(g).connect(out); o.start(t); o.stop(t + a + dec + 0.05);
}
const hz = m => 440 * Math.pow(2, (m - 69) / 12);
// a bright brass note: two detuned saws through a filter that opens as the note starts
function brass(c, out, f, t, len, vol) {
  const g = c.createGain(), lp = c.createBiquadFilter(); lp.type = 'lowpass';
  lp.frequency.setValueAtTime(900, t); lp.frequency.linearRampToValueAtTime(2800, t + 0.06); lp.frequency.setTargetAtTime(1500, t + 0.1, 0.3);
  g.gain.value = 0.0001; g.gain.setValueAtTime(0.0001, t); g.gain.exponentialRampToValueAtTime(vol, t + 0.025); g.gain.setValueAtTime(vol, t + Math.max(0.04, len - 0.06)); g.gain.exponentialRampToValueAtTime(0.0001, t + len + 0.14);
  for (const d of [-7, 7]) { const o = c.createOscillator(); o.type = 'sawtooth'; o.frequency.value = f; o.detune.value = d; o.connect(lp); o.start(t); o.stop(t + len + 0.18); }
  lp.connect(g).connect(out);
}
// a cymbal or snare: filtered noise
function hiss(c, out, t, len, vol, hp, seed) {
  const n = noiseSrc(c, len + 0.05, seed), f = c.createBiquadFilter(), g = c.createGain(); f.type = 'highpass'; f.frequency.value = hp;
  g.gain.value = 0.0001; g.gain.setValueAtTime(vol, t); g.gain.exponentialRampToValueAtTime(0.0001, t + len); n.connect(f).connect(g).connect(out); n.start(t);
}
function starChime(c, o, m, big) {
  tone(c, o, 'sine', hz(m), 0, 0, 0.004, 0.22, big ? 0.9 : 0.7); tone(c, o, 'triangle', hz(m + 12), 0, 0, 0.004, 0.06, 0.4);
  tone(c, o, 'sine', hz(m + 7), 0, 0.06, 0.004, 0.08, 0.6);
  if (big) hiss(c, o, 0, 0.6, 0.08, 6500, 5);
}
function whoosh(c, out, p) {
  const n = noiseSrc(c, 0.8, 7), f = c.createBiquadFilter(), g = c.createGain();
  f.type = 'bandpass'; f.Q.value = 1.2; f.frequency.setValueAtTime(500 + 2200 * p, 0); f.frequency.exponentialRampToValueAtTime(170, 0.65);
  envAt(g, 0, 0.012, 0.5 + 0.3 * p, 0.6); n.connect(f).connect(g).connect(out); n.start(0);
  tone(c, out, 'sine', 120 + 60 * p, 42, 0, 0.005, 0.3 + 0.35 * p, 0.28);
}
const RECIPES = {
  launch1: [0.9, 44100, (c, o) => whoosh(c, o, 0.3)],
  launch2: [0.9, 44100, (c, o) => whoosh(c, o, 0.65)],
  launch3: [0.9, 44100, (c, o) => whoosh(c, o, 1)],
  grab: [0.12, 44100, (c, o) => tone(c, o, 'sine', 330, 260, 0, 0.004, 0.18, 0.08)],
  tap: [0.1, 44100, (c, o) => tone(c, o, 'sine', 990, 880, 0, 0.003, 0.14, 0.06)],
  shard: [1.0, 44100, (c, o) => {
    [88, 93, 97, 100].forEach((m, i) => { tone(c, o, 'sine', hz(m), 0, i * 0.055, 0.004, 0.2, 0.55); tone(c, o, 'triangle', hz(m + 12), 0, i * 0.055, 0.004, 0.045, 0.3); });
    const n = noiseSrc(c, 0.5, 3), f = c.createBiquadFilter(), g = c.createGain(); f.type = 'highpass'; f.frequency.value = 6500; envAt(g, 0.02, 0.02, 0.12, 0.35); n.connect(f).connect(g).connect(o); n.start(0);
  }],
  crash: [1.0, 44100, (c, o) => {
    const n = noiseSrc(c, 0.9, 11), f = c.createBiquadFilter(), g = c.createGain(); f.type = 'lowpass';
    f.frequency.setValueAtTime(1400, 0); f.frequency.exponentialRampToValueAtTime(70, 0.75); envAt(g, 0, 0.004, 0.75, 0.75); n.connect(f).connect(g).connect(o); n.start(0);
    tone(c, o, 'sine', 130, 32, 0, 0.004, 0.75, 0.55);
  }],
  lost: [1.1, 44100, (c, o) => { tone(c, o, 'triangle', 640, 105, 0, 0.03, 0.28, 0.95); tone(c, o, 'sine', 960, 160, 0.05, 0.03, 0.1, 0.9); }],
  win: [2.4, 44100, (c, o) => {
    [72, 76, 79, 84, 88].forEach((m, i) => { tone(c, o, 'triangle', hz(m), 0, i * 0.1, 0.008, 0.24, 0.9); tone(c, o, 'sine', hz(m - 12), 0, i * 0.1, 0.008, 0.12, 0.9); });
    [60, 67, 72, 76].forEach(m => tone(c, o, 'sine', hz(m), 0, 0.5, 0.25, 0.07, 1.5));
  }],
  // one chime per star on the win card, each a step higher
  star0: [0.9, 44100, (c, o) => starChime(c, o, 84)],
  star1: [0.9, 44100, (c, o) => starChime(c, o, 88)],
  star2: [1.1, 44100, (c, o) => starChime(c, o, 91, true)],
  // a bigger call for finishing a world
  world: [2.8, 44100, (c, o) => {
    [67, 72, 76, 79].forEach((m, i) => brass(c, o, hz(m), i * 0.13, i < 3 ? 0.11 : 1.3, 0.13));
    [48, 60].forEach(m => tone(c, o, 'sine', hz(m), 0, 0.39, 0.02, 0.22, 1.9));
    [60, 64, 67, 72].forEach(m => brass(c, o, hz(m), 0.39, 1.3, 0.05));
    hiss(c, o, 0.39, 1.4, 0.18, 5000, 21);
    [84, 88, 91, 96].forEach((m, i) => tone(c, o, 'sine', hz(m), 0, 0.6 + i * 0.12, 0.005, 0.06, 0.8));
  }],
  // the end of the game: three rising brass calls, a drum roll, then a full chord with cymbals and a two-hit ending
  victory: [7.4, 32000, (c, o) => {
    const b = 60 / 140, t0 = 0.05, out = c.createGain(), comp = c.createDynamicsCompressor(); out.gain.value = 0.55; out.connect(comp).connect(o);
    const B = (m, at, len, v) => brass(c, out, hz(m), t0 + at * b, len * b, v), S = (m, at, len, v) => tone(c, out, 'sine', hz(m), 0, t0 + at * b, 0.01, v, len * b);
    const H = (at, len, v, hp) => hiss(c, out, t0 + at * b, len, v, hp, 40 + Math.round(at * 10)), chord = (ms, at, len, v) => ms.forEach(m => B(m, at, len, v));
    H(0, 1.2, 0.22, 5200);
    [[67, 72, 76, 79, 48, [60, 64, 67]], [69, 72, 77, 81, 41, [60, 65, 69]], [71, 74, 79, 83, 43, [62, 67, 71]]].forEach((p, i) => { const at = i * 3;
      B(p[0], at, .3, .15); B(p[1], at + .33, .3, .15); B(p[2], at + .67, .3, .15); B(p[3], at + 1, 1.7, .19);
      S(p[4], at + 1, 1.9, .32); S(p[4] + 12, at + 1, 1.6, .12); chord(p[5], at + 1, 1.7, .06); H(at + 1, 0.12, 0.16, 1800); });
    for (let k = 0; k < 12; k++) H(8 + k / 12, 0.07, 0.05 + k * 0.014, 1500);
    chord([60, 64, 67, 72, 76], 9, 2.8, .065); B(84, 9, 2.8, .17); B(79, 9, 2.8, .1); S(36, 9, 3, .3); S(48, 9, 3, .2); H(9, 1.8, 0.3, 4800);
    [84, 88, 91, 96, 100, 103].forEach((m, i) => S(m, 9.4 + i * 0.25, 1.2, .07));
    chord([55, 62, 67, 71, 74], 12, .45, .08); S(43, 12, .5, .28); H(12, 0.15, 0.2, 1800);
    chord([60, 64, 67, 72, 76, 84], 12.75, 2.6, .075); B(96, 12.75, 2.6, .09); S(36, 12.75, 3, .32); S(48, 12.75, 3, .2); H(12.75, 2, 0.32, 4800);
  }],
  // space music, 120 BPM: warm pad, a rippling arpeggio with echo, soft bass, a light beat and a bell melody.
  // Four chords of four bars make a 32 second loop; it is rendered a little long and the tail fades into the head.
  music: [36, 32000, (c, o) => {
    const B = 0.5, BAR = 2, LOOP = 32, END = 36;
    const bus = c.createGain(); bus.gain.value = 1.6; bus.connect(o);
    const echo = c.createDelay(1), fb = c.createGain(), wet = c.createGain(), damp = c.createBiquadFilter();
    echo.delayTime.value = 0.375; fb.gain.value = 0.4; wet.gain.value = 0.55; damp.type = 'lowpass'; damp.frequency.value = 2600;
    echo.connect(damp).connect(fb).connect(echo); damp.connect(wet).connect(bus);
    const chords = [[38, 50, 57, 62, 64, 65, 69], [34, 46, 53, 58, 62, 65, 69], [31, 43, 50, 55, 58, 62, 67], [33, 45, 52, 57, 61, 64, 69]];
    const at = t => chords[Math.floor((t % LOOP) / 8)];
    // pad
    const padF = c.createBiquadFilter(); padF.type = 'lowpass'; padF.frequency.value = 2200; padF.connect(bus);
    for (let i = 0; i * 8 < END; i++) {
      const ch = chords[i % 4], t = i * 8;
      [ch[1], ch[2], ch[3], ch[4]].forEach(m => {
        const g = c.createGain(); g.gain.value = 0.0001; g.gain.setValueAtTime(0.0001, t); g.gain.exponentialRampToValueAtTime(0.03, t + 1.5);
        g.gain.setValueAtTime(0.03, t + 7.6); g.gain.exponentialRampToValueAtTime(0.0001, t + 9); g.connect(padF);
        for (const [type, det] of [['sawtooth', -7], ['sawtooth', 7], ['triangle', 0]]) {
          const osc = c.createOscillator(), vg = c.createGain(); osc.type = type; osc.frequency.value = hz(m); osc.detune.value = det; vg.gain.value = type === 'triangle' ? 0.9 : 0.22;
          osc.connect(vg).connect(g); osc.start(t); osc.stop(t + 9.1);
        }
      });
    }
    // arpeggio: eighth notes walking up and down the chord, its filter slowly opening and closing
    const arpF = c.createBiquadFilter(); arpF.type = 'lowpass'; arpF.Q.value = 4; arpF.connect(bus); arpF.connect(echo);
    for (let t = 0; t < END; t += 8) { arpF.frequency.setValueAtTime(900, t); arpF.frequency.linearRampToValueAtTime(3200, t + 4); arpF.frequency.linearRampToValueAtTime(900, t + 8); }
    const shape = [0, 2, 4, 6, 5, 3, 4, 2];
    for (let k = 0; k * B / 2 < END; k++) {
      const t = k * B / 2, ch = at(t), m = ch[1 + shape[k % 8] % 6] + 12, g = c.createGain(), osc = c.createOscillator();
      osc.type = 'sawtooth'; osc.frequency.value = hz(m); envAt(g, t, 0.004, k % 2 ? 0.035 : 0.05, 0.22); osc.connect(g).connect(arpF); osc.start(t); osc.stop(t + 0.3);
    }
    // bass on beat one and the and of three
    for (let bar = 0; bar * BAR < END; bar++) for (const off of [0, 1.5 * B, 2.5 * B]) {
      const t = bar * BAR + off, m = at(t)[0], g = c.createGain(), osc = c.createOscillator(), osc2 = c.createOscillator();
      osc.type = 'sine'; osc2.type = 'triangle'; osc.frequency.value = osc2.frequency.value = hz(m);
      envAt(g, t, 0.01, off ? 0.07 : 0.11, 0.42); osc.connect(g); const g2 = c.createGain(); g2.gain.value = 0.3; osc2.connect(g2).connect(g); g.connect(bus);
      osc.start(t); osc2.start(t); osc.stop(t + 0.5); osc2.stop(t + 0.5);
    }
    // light beat: soft kick on one and three, a shaker on the off-beats
    const hat = c.createBiquadFilter(); hat.type = 'highpass'; hat.frequency.value = 7000; hat.connect(bus);
    for (let b = 0; b * B < END; b++) {
      const t = b * B;
      if (b % 2 === 0) tone(c, bus, 'sine', 110, 42, t, 0.003, 0.16, 0.22);
      const n = noiseSrc(c, 0.06, 300 + (b % 64)), g = c.createGain(); envAt(g, t + B / 2, 0.002, b % 4 === 3 ? 0.05 : 0.03, 0.05); n.connect(g).connect(hat); n.start(t + B / 2);
    }
    // bell melody, same notes every pass so the loop repeats cleanly
    const mel = [[0, 81], [1.5, 79], [3, 76], [6, 74], [8, 77], [9.5, 76], [11, 72], [14, 74], [16, 79], [17.5, 77], [19, 74], [22, 70], [24, 76], [25.5, 73], [27, 76], [28.5, 81]];
    for (let p = 0; p * LOOP < END; p++) for (const [beat, m] of mel) {
      const t = p * LOOP + beat; if (t >= END) continue;
      const g = c.createGain(), osc = c.createOscillator(), osc2 = c.createOscillator(); osc.type = 'sine'; osc2.type = 'sine';
      osc.frequency.value = hz(m); osc2.frequency.value = hz(m) * 2.76;
      envAt(g, t, 0.006, 0.06, 1.6); osc.connect(g); const g2 = c.createGain(); g2.gain.value = 0.15; osc2.connect(g2).connect(g); g.connect(bus); g.connect(echo);
      osc.start(t); osc2.start(t); osc.stop(t + 1.8); osc2.stop(t + 1.8);
    }
  }, (c, buf) => { // fade the tail into the head so the loop has no seam (linear: both halves play the same notes)
    const sr = buf.sampleRate, L = 32 * sr, X = 4 * sr, src = buf.getChannelData(0), out = c.createBuffer(1, L, sr), d = out.getChannelData(0);
    for (let i = 0; i < L; i++) { if (i < X) { const a = i / X; d[i] = src[i] * a + src[L + i] * (1 - a); } else d[i] = src[i]; }
    return out;
  }],
};
function wavBlob(buf) {
  const d = buf.getChannelData(0), n = d.length, sr = buf.sampleRate, ab = new ArrayBuffer(44 + n * 2), v = new DataView(ab);
  const w = (o, s) => { for (let i = 0; i < s.length; i++) v.setUint8(o + i, s.charCodeAt(i)); };
  w(0, 'RIFF'); v.setUint32(4, 36 + n * 2, true); w(8, 'WAVE'); w(12, 'fmt '); v.setUint32(16, 16, true); v.setUint16(20, 1, true); v.setUint16(22, 1, true);
  v.setUint32(24, sr, true); v.setUint32(28, sr * 2, true); v.setUint16(32, 2, true); v.setUint16(34, 16, true); w(36, 'data'); v.setUint32(40, n * 2, true);
  for (let i = 0; i < n; i++) { const s = Math.max(-1, Math.min(1, d[i])); v.setInt16(44 + i * 2, s * 32767, true); }
  return new Blob([ab], { type: 'audio/wav' });
}
function renderSounds() {
  if (!OAC) return;
  for (const [name, [dur, rate, make, post]] of Object.entries(RECIPES)) {
    try {
      const c = new OAC(1, Math.ceil(dur * rate), rate); make(c, c.destination);
      const p = c.startRendering();
      if (p && p.then) p.then(buf => {
        if (post) buf = post(c, buf);
        SND[name] = { buf, url: null }; try { SND[name].url = URL.createObjectURL(wavBlob(buf)); } catch (e) {}
        if (name === 'music') startMusic();
      }).catch(() => {});
    } catch (e) {}
  }
}
function live() { return ac && ac.state === 'running'; }
// Sound stops the moment the page is hidden, closed or loses focus, and stays off until the next tap.
// Music only ever plays through Web Audio, never an <audio> element, so the phone never shows a media
// player for it and nothing can keep it going after you leave.
let asleep = false; const fxEls = new Set();
function quiet() { return asleep || document.hidden; }
function play(name, vol) {
  if (!soundOn || !fxOn || quiet()) return false; const s = SND[name]; if (!s) return false; vol = vol == null ? 1 : vol;
  if (live()) { try { const src = ac.createBufferSource(), g = ac.createGain(); src.buffer = s.buf; g.gain.value = vol; src.connect(g).connect(master); src.start(); } catch (e) {} return true; }
  // short effects can fall back to a plain audio element while Web Audio is still locked; they are tracked so sleep() can stop them
  if (s.url && name !== 'music' && name !== 'victory') {
    try { const a = new Audio(s.url); a.volume = Math.min(1, vol); fxEls.add(a); a.onended = a.onpause = () => fxEls.delete(a); const pr = a.play(); if (pr && pr.catch) pr.catch(() => fxEls.delete(a)); } catch (e) {}
    return true;
  }
  return false;
}
function startMusic() {
  if (!soundOn || !musicOn || !SND.music || quiet() || !live() || musicSrc) return;
  try {
    musicGain = ac.createGain(); musicGain.gain.setValueAtTime(0.0001, ac.currentTime); musicGain.gain.exponentialRampToValueAtTime(MUSIC_VOL, ac.currentTime + 4);
    musicSrc = ac.createBufferSource(); musicSrc.buffer = SND.music.buf; musicSrc.loop = true; musicSrc.connect(musicGain).connect(master); musicSrc.start();
  } catch (e) { musicSrc = null; }
}
function stopMusic() {
  if (musicSrc) { try { musicSrc.stop(); } catch (e) {} try { musicSrc.disconnect(); } catch (e) {} musicSrc = null; }
  if (musicEl) { try { musicEl.pause(); } catch (e) {} musicEl = null; }
}
function sleep() {
  asleep = true; stopMusic(); clearTimeout(sfx.vT);
  for (const a of fxEls) { try { a.pause(); a.removeAttribute('src'); a.load(); } catch (e) {} } fxEls.clear();
  if (ac && ac.state !== 'closed') { try { const pr = ac.suspend(); if (pr && pr.catch) pr.catch(() => {}); } catch (e) {} }
  try { if (navigator.mediaSession) { navigator.mediaSession.metadata = null; navigator.mediaSession.playbackState = 'none'; } } catch (e) {}
}
function unlock(e) {
  if (document.hidden) return;
  asleep = false;
  if (AC) {
    try {
      if (!ac) {
        ac = new AC(); master = ac.createGain(); master.gain.value = 0.9;
        const comp = ac.createDynamicsCompressor(); master.connect(comp).connect(ac.destination);
        ac.onstatechange = () => { if (live() && !quiet()) startMusic(); };
      }
      if (ac.state === 'suspended' || ac.state === 'interrupted') { const pr = ac.resume(); if (pr && pr.then) pr.then(() => { if (quiet()) sleep(); else startMusic(); }, () => {}); }
      const b = ac.createBuffer(1, 1, 22050), s = ac.createBufferSource(); s.buffer = b; s.connect(ac.destination); s.start(0);
    } catch (e) {}
  }
  startMusic();
}
for (const ev of ['pointerdown', 'pointerup', 'touchend', 'click', 'keydown']) addEventListener(ev, unlock, { capture: true, passive: true });
addEventListener('click', e => { const b = e.target && e.target.closest && e.target.closest('button'); if (b && b.id !== 'snd') play('tap', 0.7); }, true);
document.addEventListener('visibilitychange', () => { if (document.hidden) sleep(); });
addEventListener('pagehide', sleep);
addEventListener('blur', sleep);
document.addEventListener('freeze', sleep);
const sfx = {
  launch(p) { play(p < 0.45 ? 'launch1' : p < 0.8 ? 'launch2' : 'launch3'); },
  ping() { play('shard'); },
  crash() { play('crash'); },
  lost() { play('lost', 0.9); },
  win() { play('win'); },
  star(i) { play('star' + Math.min(2, i), 0.9); },
  world() { play('world'); },
  // the finale: the music steps aside while it plays, then comes back
  victory() {
    if (!soundOn || !fxOn || !SND.victory) return 0;
    if (quiet()) return 0;
    stopMusic(); clearTimeout(sfx.vT); play('victory');
    sfx.vT = setTimeout(startMusic, 7400);
    return 7.0;
  },
  grab() { play('grab', 0.8); },
};
renderSounds();
