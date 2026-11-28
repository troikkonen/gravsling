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
