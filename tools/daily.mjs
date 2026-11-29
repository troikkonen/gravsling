// Makes src/daily.inc: a long list of daily challenge levels, each one flown on a grid of shots here first,
// so every level on the list is known to be beatable at the default gravity and throw.
//   node tools/daily.mjs [count]   (from the repo root, after tools/build.py has made netlify/shared/game.mjs)
// The list is fixed at build time, so every phone gets exactly the same level on the same day with no server.
import { writeFileSync } from 'node:fs';
import { cleanSpec, buildLevel, runShot } from '../netlify/shared/game.mjs';

const COUNT = +process.argv[2] || 400;
let seed = 20261129;
const rnd = () => { seed |= 0; seed = seed + 0x6D2B79F5 | 0; let t = Math.imul(seed ^ seed >>> 15, 1 | seed); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
const ri = (a, b) => Math.round(a + rnd() * (b - a));
const pick = a => a[Math.floor(rnd() * a.length)];
const PLANETS = ['earth', 'mars', 'venus', 'mercury', 'jupiter', 'saturn', 'uranus', 'neptune', 'pluto', 'ceres', 'kepler16b'];
const MOONS = ['moon', 'io', 'europa', 'ganymede', 'callisto', 'titan', 'mimas', 'enceladus', 'miranda', 'ariel', 'titania', 'triton', 'charon', 'vesta'];
const STARS = ['sun', 'star_yellow', 'star_orange', 'star_red', 'star_blue'];
const ROCKS = ['rock1', 'rock2', 'rock3', 'rock4'];
const NAMES = {
  earth: 'Earth', mars: 'Mars', venus: 'Venus', mercury: 'Mercury', jupiter: 'Jupiter', saturn: 'Saturn', uranus: 'Uranus', neptune: 'Neptune',
  pluto: 'Pluto', ceres: 'Ceres', kepler16b: 'Kepler-16b', moon: 'the Moon', io: 'Io', europa: 'Europa', ganymede: 'Ganymede', callisto: 'Callisto',
  titan: 'Titan', mimas: 'Mimas', enceladus: 'Enceladus', miranda: 'Miranda', ariel: 'Ariel', titania: 'Titania', triton: 'Triton', charon: 'Charon',
  vesta: 'Vesta', sun: 'the Sun', star_yellow: 'a yellow star', star_orange: 'an orange star', star_red: 'a red dwarf', star_blue: 'a blue star', blackhole: 'a black hole',
};
const far = (x, y, list, d) => list.every(q => Math.hypot(q[1] - x, q[2] - y) > q[3] + d);

function makeSpec(kind) {
  const s = [ri(120, 480), ri(900, 940)];
  const tl = pick(rnd() < 0.7 ? MOONS.concat(PLANETS) : STARS);
  const t = [tl, ri(80, 520), ri(100, 240), ri(18, 32), 0];
  const b = [];
  const place = (look, r, pull, ymin, ymax) => {
    for (let k = 0; k < 40; k++) {
      const x = ri(r < 40 ? 60 : 40, r < 40 ? 540 : 560), y = ri(ymin, ymax);
      if (Math.hypot(x - s[0], y - s[1]) < r + 90 || Math.hypot(x - t[1], y - t[2]) < r + t[3] + 50) continue;
      if (!far(x, y, b, r + 30)) continue;
      b.push([look, x, y, r, pull, 0]); return b.length - 1;
    }
    return -1;
  };
  let theme;
  if (kind < 0.30) { theme = 'planet'; place(pick(PLANETS), ri(55, 100), +(0.8 + rnd() * 0.6).toFixed(1), 380, 700); if (rnd() < 0.5) place(pick(MOONS), ri(22, 40), +(0.8 + rnd() * 0.6).toFixed(1), 280, 640); }
  else if (kind < 0.50) { theme = 'twin'; place(pick(PLANETS), ri(45, 80), +(0.8 + rnd() * 0.5).toFixed(1), 360, 560); place(pick(PLANETS), ri(45, 80), +(0.8 + rnd() * 0.5).toFixed(1), 520, 720); }
  else if (kind < 0.65) { theme = 'rocks'; const n = ri(4, 7); for (let i = 0; i < n; i++) place(pick(ROCKS), ri(14, 34), 1, 300, 720); if (rnd() < 0.6) place(pick(PLANETS), ri(45, 80), 1, 380, 680); }
  else if (kind < 0.78) { theme = 'star'; place(pick(STARS), ri(50, 105), +(0.8 + rnd() * 0.4).toFixed(1), 400, 680); if (rnd() < 0.5) place(pick(ROCKS), ri(14, 30), 1, 280, 600); }
  else if (kind < 0.90) { theme = 'moon'; const c = place(pick(PLANETS), ri(55, 85), +(0.9 + rnd() * 0.4).toFixed(1), 440, 620);
    if (c >= 0) { const P = b[c], a = rnd() * 6.283, R = P[3] + ri(45, 80), mx = Math.round(P[1] + Math.cos(a) * R), my = Math.round(P[2] + Math.sin(a) * R);
      b.push([pick(MOONS), Math.max(0, Math.min(600, mx)), Math.max(0, Math.min(1000, my)), ri(16, 26), 1, [c, pick([-1, 1]) * ri(8, 14)]]); } }
  else { theme = 'hole'; place('blackhole', ri(12, 20), +(0.6 + rnd() * 0.5).toFixed(1), 420, 640); if (rnd() < 0.5) place(pick(ROCKS), ri(14, 28), 1, 300, 700); }
  if (!b.length) return null;
  const big = b.filter(q => !ROCKS.includes(q[0])).sort((p, q) => q[3] - p[3])[0];
  const tn = NAMES[tl].replace(/^(a|an) /, '').replace(/^the /, 'the ');
  const cap = s => s.charAt(0).toUpperCase() + s.slice(1);
  let n;
  if (theme === 'rocks') n = pick(['Through the rocks to ', 'Rock dodge to ', 'Asteroid alley to ']) + NAMES[tl];
  else if (theme === 'hole') n = pick(['Past the black hole to ', 'Edge of the void to ', 'Dark detour to ']) + NAMES[tl];
  else if (theme === 'moon') n = pick(['Moon in the way to ', 'Dodge the moon to ']) + NAMES[tl];
  else if (theme === 'twin') n = pick(['Double bend to ', 'Two-step to ', 'Weave to ']) + NAMES[tl];
  else n = pick(['Around ', 'Past ', 'Swing by ', 'Skim ']) + NAMES[big[0]] + ' to ' + NAMES[tl];
  n = cap(n);
  if (n.length > 28) n = cap(pick(['Slingshot to ', 'Run to ', 'Off to ']) + NAMES[tl]);
  void tn;
  return { v: 1, n, par: 3, s, t, b, f: 0, k: 0 };
}

// fly a grid of shots; returns how many win and the shortest winning flight in seconds
const ANG = 140, POW = 36;
function survey(lv) {
  let wins = 0, best = 99, cells = new Set();
  for (let i = 0; i < ANG; i++) {
    const a = -Math.PI * (0.02 + 0.96 * i / (ANG - 1));
    for (let j = 0; j < POW; j++) {
      const p = 0.12 + 0.88 * j / (POW - 1);
      let tmax = 0;
      const ev = runShot(lv, { a, p, g: 1, w: 1, n: 0 }, q => { tmax = q.t; });
      if (ev === 'win') { wins++; best = Math.min(best, tmax); cells.add(i); }
    }
  }
  return { wins, frac: wins / (ANG * POW), best, spread: cells.size };
}
// a straight shot should not just work: fly the direct line with no gravity
function straightWins(lv) {
  const a = Math.atan2(lv.target.y - lv.start.y, lv.target.x - lv.start.x);
  let n = 0;
  for (const p of [0.5, 0.7, 0.9, 1]) if (runShot(lv, { a, p, g: 1, w: 1, n: 0 }) === 'win') n++;
  return n >= 2;
}

const out = [];
let tries = 0;
while (out.length < COUNT && tries < COUNT * 60) {
  tries++;
  const raw = makeSpec(rnd()); if (!raw) continue;
  let spec; try { spec = cleanSpec(raw); } catch (e) { continue; }
  const lv = buildLevel(spec);
  if (straightWins(lv)) continue;
  const r = survey(lv);
  // not too hard (some room to hit it) and not too easy (most shots must miss)
  if (r.frac < 0.006 || r.frac > 0.05 || r.spread < 3) continue;
  spec.par = r.frac >= 0.025 ? 2 : 3;
  const fast = Math.round(Math.max(15, r.best * 3 + 10));
  if (process.env.SHOW) console.error(spec.n, spec.par, r.frac.toFixed(4), r.spread, r.best.toFixed(1), fast);
  out.push([spec.n, spec.par, spec.s, spec.t, spec.b, fast]);
  if (out.length % 25 === 0) process.stderr.write(out.length + ' levels after ' + tries + ' tries\n');
}
if (out.length < COUNT) throw new Error('only made ' + out.length);
const body = '/*DAILY START*/\n// Made by tools/daily.mjs. Do not edit by hand. Each entry: [name, par, start, target, bodies, seconds for the fast star].\n' +
  '// Daily #1 is 29 November 2026; the list then repeats.\nconst DAILY = [\n' + out.map(e => JSON.stringify(e)).join(',\n') + '\n];\n/*DAILY END*/\n';
writeFileSync(new URL('../src/daily.inc', import.meta.url), body);
console.log('wrote', out.length, 'levels,', body.length, 'bytes,', tries, 'tries');
