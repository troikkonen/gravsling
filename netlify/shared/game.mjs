// Made by tools/build.py from the game's own code, so the server checks levels exactly the way the game plays them.
// Do not edit by hand.
/*CORE START*/
const WORLD = { w: 600, h: 1000, margin: 260 };
const DT = 1 / 120, MAX_FLIGHT = 14, PROBE_R = 7, MAX_DRAG = 150, BASE_SPEED = 260;
// a probe that stays past the screen edge this long has flown away: end the shot instead of waiting
const OFF_LIMIT = 2;
function attractors(lv) { return lv.bodies.concat([lv.target]); }
// where a body is at flight time t: still, sliding back and forth between two points, or circling a centre
function bodyAt(b, t) {
  const m = b.move; if (!m) return b;
  if (m.orbit) { const a = (m.phase || 0) * 2 * Math.PI + 2 * Math.PI * t / m.period; return { x: m.cx + Math.cos(a) * m.R, y: m.cy + Math.sin(a) * m.R }; }
  const s = 0.5 - 0.5 * Math.cos(2 * Math.PI * (t / m.period + (m.phase || 0)));
  return { x: b.x + (m.x2 - b.x) * s, y: b.y + (m.y2 - b.y) * s };
}
function launchVel(angle, power, tune) {
  const sp = BASE_SPEED * tune.power * power;
  return { vx: Math.cos(angle) * sp, vy: Math.sin(angle) * sp };
}
// one fixed step; returns null or an event string
function stepProbe(p, lv, tune) {
  let ax = 0, ay = 0;
  for (const b of attractors(lv)) {
    const q = bodyAt(b, p.t), dx = q.x - p.x, dy = q.y - p.y, d2 = dx * dx + dy * dy + 400;
    const k = b.mu * tune.gravity / (d2 * Math.sqrt(d2));
    ax += dx * k; ay += dy * k;
  }
  p.vx += ax * DT; p.vy += ay * DT; p.x += p.vx * DT; p.y += p.vy * DT; p.t += DT;
  const t = lv.target, tq = bodyAt(t, p.t), tx = p.x - tq.x, ty = p.y - tq.y;
  if (tx * tx + ty * ty < t.zone * t.zone) return 'win';
  for (const b of lv.bodies) {
    const q = bodyAt(b, p.t), dx = p.x - q.x, dy = p.y - q.y;
    // a black hole only takes you once you are past its edge; anything else you just hit
    if (b.hole) { if (dx * dx + dy * dy < b.r * b.r) return 'hole:' + b.name; }
    else if (dx * dx + dy * dy < (b.r + PROBE_R) ** 2) return 'crash:' + b.name;
  }
  const m = WORLD.margin;
  if (p.x < -m || p.x > WORLD.w + m || p.y < -m || p.y > WORLD.h + m) return 'lost';
  if (p.t > MAX_FLIGHT) return 'lost';
  p.off = (p.x < -12 || p.x > WORLD.w + 12 || p.y < -60 || p.y > WORLD.h + 60) ? (p.off || 0) + DT : 0;
  if (p.off > OFF_LIMIT) return 'lost';
  return null;
}
// World 4 fuel: fly through the canister, then one tap mid-flight gives a small push toward where you tapped
const NUDGE = 110;
function touchesFuel(p, lv) { const k = lv.fuel; if (!k) return false; const dx = p.x - k.x, dy = p.y - k.y; return dx * dx + dy * dy < (k.r + PROBE_R + 4) ** 2; }
function nudge(p, tx, ty) { const dx = tx - p.x, dy = ty - p.y, l = Math.hypot(dx, dy) || 1; p.vx += dx / l * NUDGE; p.vy += dy / l * NUDGE; }
function touchesPickup(p, lv) { const k = lv.pickup; if (!k) return false; const dx = p.x - k.x, dy = p.y - k.y; return dx * dx + dy * dy < (k.r + PROBE_R + 4) ** 2; }
/*CORE END*/
/*CUSTOM START*/
// ---------- player-made levels ----------
// A level is saved as a small "spec". The game and the server both turn a spec into a playable level
// with buildLevel(), so the server can replay the maker's winning shot and know the level can be beaten.
// spec: { v: 1, n: name, a: maker's name (optional), par, s: [x, y], t: [look, x, y, r, orbit], b: [[look, x, y, r, pull, orbit], ...], f: [x, y] or 0, k: [x, y] or 0 }
// orbit: 0, or [index of the body it circles, seconds per lap]; a minus lap time circles the other way.
const LOOKS = {
  earth: ['Earth', 'planet'], mars: ['Mars', 'planet'], venus: ['Venus', 'planet'], mercury: ['Mercury', 'planet'],
  jupiter: ['Jupiter', 'planet'], saturn: ['Saturn', 'planet'], uranus: ['Uranus', 'planet'], neptune: ['Neptune', 'planet'],
  pluto: ['Pluto', 'planet'], ceres: ['Ceres', 'planet'], kepler16b: ['Kepler-16b', 'planet'],
  moon: ['the Moon', 'planet'], io: ['Io', 'planet'], europa: ['Europa', 'planet'], ganymede: ['Ganymede', 'planet'], callisto: ['Callisto', 'planet'],
  titan: ['Titan', 'planet'], mimas: ['Mimas', 'planet'], enceladus: ['Enceladus', 'planet'], miranda: ['Miranda', 'planet'], ariel: ['Ariel', 'planet'],
  titania: ['Titania', 'planet'], triton: ['Triton', 'planet'], charon: ['Charon', 'planet'], vesta: ['Vesta', 'planet'],
  sun: ['the Sun', 'star'], star_yellow: ['a yellow star', 'star'], star_orange: ['an orange star', 'star'], star_red: ['a red dwarf', 'star'], star_blue: ['a blue star', 'star'],
  rock1: ['an asteroid', 'rock'], rock2: ['an asteroid', 'rock'], rock3: ['an asteroid', 'rock'], rock4: ['an asteroid', 'rock'],
  blackhole: ['a black hole', 'hole'],
};
const LOOK_SETS = {
  planet: ['earth', 'mars', 'venus', 'mercury', 'jupiter', 'saturn', 'uranus', 'neptune', 'pluto', 'ceres', 'kepler16b'],
  moon: ['moon', 'io', 'europa', 'ganymede', 'callisto', 'titan', 'mimas', 'enceladus', 'miranda', 'ariel', 'titania', 'triton', 'charon', 'vesta'],
  star: ['sun', 'star_yellow', 'star_orange', 'star_red', 'star_blue'],
  rock: ['rock1', 'rock2', 'rock3', 'rock4'],
  hole: ['blackhole'],
};
const MAX_BODIES = 12, NAME_MAX = 28, BY_MAX = 20;
const SIZE = { planet: [14, 110], star: [16, 120], rock: [10, 40], hole: [10, 26] };
const PULL = [0.4, 1.8];
const clampN = (v, a, b) => Math.min(b, Math.max(a, v));
function numIn(v, a, b, what) { v = +v; if (!Number.isFinite(v)) throw new Error('Bad ' + what); return clampN(v, a, b); }
function lookKind(look) { const L = LOOKS[look]; if (!L) throw new Error('Unknown object: ' + String(look).slice(0, 20)); return L[1]; }
function bodyMu(kind, r, pull) { return kind === 'rock' ? 40 * r * r : kind === 'hole' ? 14000 * r * r * pull : 360 * r * r * pull; }
const targetZone = r => Math.max(28, Math.round(r + 16));
function cleanName(s) {
  s = String(s == null ? '' : s).normalize('NFC').replace(/[\u0000-\u001f\u007f-\u009f<>​-‏‪-‮⁦-⁩]/g, '').replace(/\s+/g, ' ').trim();
  return Array.from(s).slice(0, NAME_MAX).join('').trim() || 'Untitled level';
}
// the maker's name, shown as "by ..."; empty when they leave it blank
function cleanBy(s) {
  s = String(s == null ? '' : s).normalize('NFC').replace(/[\u0000-\u001f\u007f-\u009f<>\u200b-\u200f\u202a-\u202e\u2066-\u2069]/g, '').replace(/\s+/g, ' ').trim();
  return Array.from(s).slice(0, BY_MAX).join('').trim();
}
// check every field and round it, so a spec from anywhere becomes a safe, exact level
function cleanSpec(sp) {
  if (!sp || typeof sp !== 'object') throw new Error('No level');
  const xy = (p, what) => { if (!Array.isArray(p)) throw new Error('Bad ' + what); return [Math.round(numIn(p[0], 0, WORLD.w, what)), Math.round(numIn(p[1], 0, WORLD.h, what))]; };
  const bodiesIn = Array.isArray(sp.b) ? sp.b : [];
  if (bodiesIn.length > MAX_BODIES) throw new Error('Too many objects (the most is ' + MAX_BODIES + ')');
  const b = bodiesIn.map((q, i) => {
    if (!Array.isArray(q)) throw new Error('Bad object');
    const kind = lookKind(q[0]), [x, y] = xy([q[1], q[2]], 'position'), sz = SIZE[kind];
    return [q[0], x, y, Math.round(numIn(q[3], sz[0], sz[1], 'size')), Math.round(numIn(q[4] == null ? 1 : q[4], PULL[0], PULL[1], 'pull') * 10) / 10, q[5]];
  });
  // a body can circle another only if that one stands still
  const raw = b.map(q => q[5]), still = raw.map(o => !(Array.isArray(o) && o.length));
  const orbit = (o, self) => {
    if (!Array.isArray(o) || !o.length) return 0;
    const c = Math.round(+o[0]); if (!(c >= 0 && c < b.length) || c === self || !still[c]) return 0;
    let per = Math.round(numIn(o[1], -20, 20, 'lap time') * 2) / 2; if (Math.abs(per) < 3) per = per < 0 ? -3 : 3;
    return [c, per];
  };
  b.forEach((q, i) => { q[5] = orbit(raw[i], i); });
  const t0 = sp.t; if (!Array.isArray(t0)) throw new Error('No target');
  const tk = lookKind(t0[0]); if (tk === 'rock' || tk === 'hole') throw new Error('The target must be a planet, moon or star');
  const [tx, ty] = xy([t0[1], t0[2]], 'target');
  const t = [t0[0], tx, ty, Math.round(numIn(t0[3], 14, 60, 'target size')), orbit(t0[4], -1)];
  const out = {
    v: 1, n: cleanName(sp.n), par: Math.round(numIn(sp.par == null ? 3 : sp.par, 1, 5, 'par')),
    s: xy(sp.s, 'start'), t, b,
    f: Array.isArray(sp.f) ? xy(sp.f, 'fuel') : 0, k: Array.isArray(sp.k) ? xy(sp.k, 'star shard') : 0,
  };
  const by = cleanBy(sp.a); if (by) out.a = by; // older levels have no maker's name, and still load the same
  return out;
}
function orbitMove(x, y, o, bodies) {
  const c = bodies[o[0]], dx = x - c.x, dy = y - c.y;
  return { orbit: true, cx: c.x, cy: c.y, R: Math.max(1, Math.hypot(dx, dy)), period: o[1], phase: Math.atan2(dy, dx) / (2 * Math.PI) };
}
// a cleaned spec to a level the game can play
function buildLevel(sp) {
  const still = sp.b.map(q => ({ x: q[1], y: q[2] }));
  const bodies = sp.b.map(q => {
    const [look, x, y, r, pull, o] = q, kind = LOOKS[look][1];
    const body = { id: look, name: LOOKS[look][0], x, y, r, mu: bodyMu(kind, r, pull) };
    if (kind === 'rock') body.rock = true; else if (kind === 'hole') body.hole = true; else if (kind === 'star') body.sun = true;
    if (o) body.move = orbitMove(x, y, o, still);
    return body;
  });
  const [tl, tx, ty, tr, to] = sp.t;
  const target = { id: tl, name: LOOKS[tl][0], x: tx, y: ty, r: tr, mu: 180 * tr * tr, zone: targetZone(tr) };
  if (LOOKS[tl][1] === 'star') target.sun = true;
  if (to) target.move = orbitMove(tx, ty, to, still);
  const lv = { id: 'custom', name: sp.n, par: sp.par, start: { x: sp.s[0], y: sp.s[1] }, bodies, target, fact: '' };
  if (sp.f) lv.fuel = { x: sp.f[0], y: sp.f[1], r: 14 };
  if (sp.k) lv.pickup = { x: sp.k[0], y: sp.k[1], r: 15 };
  return lv;
}
// the maker's winning shot: launch angle and power, their gravity and throw settings, and the fuel tap if they used one
function cleanSol(s) {
  if (!s || typeof s !== 'object') throw new Error('No winning shot');
  const out = { a: numIn(s.a, -10, 10, 'angle'), p: numIn(s.p, 0.01, 1, 'power'), g: numIn(s.g, 0.5, 1.6, 'gravity'), w: numIn(s.w, 0.6, 1.6, 'throw'), n: 0 };
  if (Array.isArray(s.n)) out.n = [Math.round(numIn(s.n[0], 0, MAX_FLIGHT / DT, 'tap time')), numIn(s.n[1], -2000, 2000, 'tap'), numIn(s.n[2], -2000, 2000, 'tap')];
  return out;
}
// fly the saved shot exactly the way the game does; returns how it ends
function runShot(lv, sol, onStep) {
  const tn = { gravity: sol.g, power: sol.w }, v = launchVel(sol.a, sol.p, tn);
  const p = { x: lv.start.x, y: lv.start.y, vx: v.vx, vy: v.vy, t: 0 };
  let fuel = 0, steps = 0, ev = null;
  while (!ev && steps < MAX_FLIGHT / DT + 10) {
    if (sol.n && fuel === 1 && steps === sol.n[0]) { nudge(p, sol.n[1], sol.n[2]); fuel = 2; }
    ev = stepProbe(p, lv, tn); steps++;
    if (fuel === 0 && touchesFuel(p, lv)) fuel = 1;
    if (onStep) onStep(p);
  }
  return ev || 'lost';
}
/*CUSTOM END*/
export { WORLD, DT, MAX_FLIGHT, launchVel, stepProbe, touchesFuel, nudge, touchesPickup, LOOKS, MAX_BODIES, NAME_MAX, cleanName, cleanBy, cleanSpec, buildLevel, cleanSol, runShot };
