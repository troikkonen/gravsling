// ---------- player-made levels: playing one ----------
const SITE = 'https://gravsling.stooplight.com'; // the address in share links; gravsling.netlify.app still works too
const API = (/(^|\.)gravsling\.(netlify\.app|stooplight\.com)$|^localhost$|^127\./.test(location.hostname) ? '' : SITE) + '/api/levels';
function customHud() {
  const c = S.custom;
  $('backEd').hidden = !(c && c.test);
  $('levelsBtn').hidden = !!(c && c.test);
  solHud();
}
function solHud() { const c = S.custom; $('solBtn').hidden = !(c && !c.test && c.sol); }
function loadCustom(spec, meta) {
  const lv = buildLevel(spec);
  if (document.body.classList.contains('editing')) { document.body.classList.remove('editing'); ED.ptrs.clear(); resize(); }
  S.custom = Object.assign({ spec }, meta); S.replay = null; S.replayNext = null; S.solHinted = false;
  LV = lv; customHud();
  const by = !meta.test && spec.a ? spec.a : '';
  $('lvname').textContent = (meta.test ? 'Testing · ' : meta.code ? meta.code + ' · ' : by ? '' : 'Shared level · ') + spec.n + (by ? ' · by ' + by : '');
  restart(); clearTimeout(S.noteT);
  toast(by ? spec.n + ', by ' + by : spec.n, 'var(--ink)', meta.test ? 'Beat it to share it' : meta.code ? 'Level ' + meta.code : 'Shared level', by ? 2800 : 0);
}
$('solBtn').onclick = () => {
  const c = S.custom; if (!c || !c.sol || S.replay) return;
  hideSheets(); toast('Watch ' + (c.spec && c.spec.a ? c.spec.a + '’s' : 'the maker’s') + ' winning shot', 'var(--thrust)');
  if (S.mode === 'ready') { S.replay = c.sol; launch({ angle: c.sol.a, power: c.sol.p }); } else S.replayNext = c.sol;
  $('solBtn').hidden = true;
};
// a level packed into a link: works with no server at all
function b64e(str) { const u = new TextEncoder().encode(str); let b = ''; for (const x of u) b += String.fromCharCode(x); return btoa(b).replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/, ''); }
function b64d(s) { s = s.replace(/-/g, '+').replace(/_/g, '/'); const b = atob(s), u = new Uint8Array(b.length); for (let i = 0; i < b.length; i++) u[i] = b.charCodeAt(i); return new TextDecoder().decode(u); }
function levelLink(spec, sol) { return SITE + '/#l=' + b64e(JSON.stringify({ s: spec, w: sol })); }
function openLink(data) {
  try { const o = JSON.parse(b64d(data)); const spec = cleanSpec(o.s); let sol = null; try { sol = cleanSol(o.w); } catch (e) {}
    loadCustom(spec, { sol }); return true;
  } catch (e) { toast('That level link is broken', 'var(--thrust)'); return false; }
}
async function fetchCode(code) {
  const r = await fetch(API + '/' + encodeURIComponent(code), { headers: { accept: 'application/json' } });
  let j = null; try { j = await r.json(); } catch (e) {}
  if (!r.ok) throw new Error((j && j.error) || 'Couldn’t load that code');
  return j;
}
async function playCode(raw) {
  const code = String(raw || '').toUpperCase().replace(/[^A-Z0-9]/g, '');
  if (!/^[A-HJ-NP-Z2-9]{4}$/.test(code)) throw new Error('Codes are 4 letters and numbers, like K7Q2');
  const j = await fetchCode(code);
  const spec = cleanSpec(j.spec); let sol = null; try { sol = cleanSol(j.sol); } catch (e) {}
  hideSheets(); loadCustom(spec, { code, sol });
}
function openFromAddress() {
  try {
    const q = new URLSearchParams(location.search), h = location.hash;
    if (h.startsWith('#l=')) { openLink(h.slice(3)); return; }
    const c = q.get('c') || (h.startsWith('#c=') ? h.slice(3) : '');
    if (c) playCode(c).catch(e => { showCode(); $('codeIn').value = c.toUpperCase().slice(0, 4); codeMsg(e.message, true); });
  } catch (e) {}
}
function codeMsg(t, bad) { $('codeMsg').textContent = t || ''; $('codeMsg').classList.toggle('err', !!bad); }
function showCode() {
  hideSheets(); codeMsg('');
  const mine = store.get('mine', []), box = $('mine'); box.innerHTML = '';
  for (const m of mine.slice(0, 8)) {
    const b = document.createElement('button'); b.className = 'tile'; const t = document.createElement('span'); t.className = 't';
    const k = document.createElement('b'); k.textContent = m.code; const n = document.createElement('small'); n.textContent = m.name;
    t.append(k, n); b.append(t); b.onclick = () => { $('codeIn').value = m.code; goCode(); }; box.append(b);
  }
  $('mineWrap').hidden = !mine.length;
  $('codeSheet').hidden = false;
}
async function goCode() {
  codeMsg('Loading…'); $('codeGo').disabled = true;
  try { await playCode($('codeIn').value); } catch (e) { codeMsg(e.message === 'Failed to fetch' ? 'Couldn’t reach the level library. Check your connection and try again.' : e.message, true); }
  $('codeGo').disabled = false;
}
$('codeBtn').onclick = () => showCode();
$('codeGo').onclick = () => goCode();
$('codeIn').addEventListener('keydown', e => { if (e.key === 'Enter') goCode(); });
$('codeIn').addEventListener('input', () => { const v = $('codeIn').value.toUpperCase().replace(/[^A-Z0-9]/g, ''); if (v !== $('codeIn').value) $('codeIn').value = v; });
$('codeBack').onclick = () => { if (S.custom) hideSheets(); else showLevels(); };
$('backEd').onclick = () => openEditor();

// ---------- the level editor ----------
const ED = { spec: null, sel: null, ptrs: new Map(), drag: null, pinch: null, beaten: null };
const NEW_SPEC = () => ({ v: 1, n: '', par: 3, s: [300, 900], t: ['moon', 300, 150, 26, 0], b: [['earth', 300, 520, 70, 1, 0]], f: 0, k: 0 });
const ADD_SIZE = { planet: 60, moon: 24, star: 50, rock: 22, hole: 16 };
function edLoad() {
  const d = store.get('draft', null);
  try { ED.spec = d ? cleanSpec(d) : NEW_SPEC(); ED.spec.n = (d && typeof d.n === 'string') ? d.n : ''; } catch (e) { ED.spec = NEW_SPEC(); }
}
function edSave() { store.set('draft', ED.spec); }
// what the physics depends on: everything but the name and par
function edKey(spec) { return JSON.stringify([spec.s, spec.t, spec.b, spec.f, spec.k]); }
function edSpec() { return cleanSpec(Object.assign({}, ED.spec, { n: ED.spec.n || 'My level' })); }
function edBuild() { LV = buildLevel(edSpec()); S.probe = { x: LV.start.x, y: LV.start.y, vx: 0, vy: 0, t: 0 }; S.trail = []; S.ghost = []; S.fuel = 0; S.shard = false; }
function openEditor() {
  hideSheets(); if (!ED.spec) edLoad();
  S.custom = null; S.replay = null; S.replayNext = null; customHud(); clearTimeout(S.noteT);
  document.body.classList.add('editing'); resize();
  showHint(false); S.mode = 'edit'; S.particles = []; S.rings = []; ED.sel = null; ED.ptrs.clear(); ED.drag = ED.pinch = null;
  edBuild(); edPanel();
}
function closeEditor() { document.body.classList.remove('editing'); ED.ptrs.clear(); resize(); loadLevel(levelIndex, false); }
const toWorld = e => ({ x: (e.clientX - ox) / scale, y: (e.clientY - oy) / scale });
function edHit(w) {
  const sp = ED.spec, tol = 24 / scale, near = (x, y, r) => Math.hypot(w.x - x, w.y - y) <= Math.max(r, tol);
  if (sp.k && near(sp.k[0], sp.k[1], 15)) return { k: 'k' };
  if (sp.f && near(sp.f[0], sp.f[1], 14)) return { k: 'f' };
  if (near(sp.s[0], sp.s[1], 18)) return { k: 's' };
  let best = null;
  for (let i = 0; i < sp.b.length; i++) { const q = sp.b[i]; if (near(q[1], q[2], q[3]) && (!best || q[3] < best.r)) best = { k: 'b', i, r: q[3] }; }
  if (near(sp.t[1], sp.t[2], targetZone(sp.t[3])) && (!best || sp.t[3] < best.r)) return { k: 't' };
  return best ? { k: 'b', i: best.i } : null;
}
// the selected thing's array: bodies and the target keep [look, x, y, r, ...]; the pad, fuel and shard keep [x, y]
function selArr(sel) { const sp = ED.spec; return sel.k === 'b' ? sp.b[sel.i] : sel.k === 't' ? sp.t : sel.k === 's' ? sp.s : sel.k === 'f' ? sp.f : sp.k; }
function selPos(sel) { const a = selArr(sel); return (sel.k === 'b' || sel.k === 't') ? [a[1], a[2]] : [a[0], a[1]]; }
function setPos(sel, x, y) {
  x = Math.round(clampN(x, 0, WORLD.w)); y = Math.round(clampN(y, 0, WORLD.h));
  const a = selArr(sel); if (sel.k === 'b' || sel.k === 't') { a[1] = x; a[2] = y; } else { a[0] = x; a[1] = y; }
}
const selKind = sel => sel.k === 't' ? 'target' : sel.k === 'b' ? LOOKS[ED.spec.b[sel.i][0]][1] : sel.k;
const sizeRange = sel => sel.k === 't' ? [14, 60] : SIZE[selKind(sel)];
function edDown(e) {
  try { cv.setPointerCapture(e.pointerId); } catch (_) {}
  ED.ptrs.set(e.pointerId, { x: e.clientX, y: e.clientY });
  if (ED.ptrs.size === 2 && ED.sel && (ED.sel.k === 'b' || ED.sel.k === 't')) {
    const [a, b] = [...ED.ptrs.values()]; ED.pinch = { d0: Math.hypot(a.x - b.x, a.y - b.y) || 1, r0: selArr(ED.sel)[3] }; ED.drag = null; return;
  }
  if (ED.ptrs.size > 1) return;
  const w = toWorld(e), h = edHit(w);
  ED.sel = h;
  if (h) { const [px, py] = selPos(h); ED.drag = { dx: px - w.x, dy: py - w.y }; sfx.grab(); }
  edPanel();
}
function edMove(e) {
  if (!ED.ptrs.has(e.pointerId)) return;
  ED.ptrs.set(e.pointerId, { x: e.clientX, y: e.clientY });
  if (ED.pinch && ED.ptrs.size >= 2 && ED.sel) {
    const [a, b] = [...ED.ptrs.values()], d = Math.hypot(a.x - b.x, a.y - b.y), [lo, hi] = sizeRange(ED.sel);
    selArr(ED.sel)[3] = Math.round(clampN(ED.pinch.r0 * d / ED.pinch.d0, lo, hi)); edBuild(); edPanel(); return;
  }
  if (ED.drag && ED.sel) { const w = toWorld(e); setPos(ED.sel, w.x + ED.drag.dx, w.y + ED.drag.dy); edBuild(); }
}
function edUp(e) {
  if (!ED.ptrs.delete(e.pointerId)) return;
  if (ED.ptrs.size < 2) ED.pinch = null;
  if (ED.ptrs.size === 0) { ED.drag = null; edSave(); }
}
function edCount() { $('edCount').textContent = ED.spec.b.length + ' of ' + MAX_BODIES + ' objects'; }
function edPanel() {
  const sel = ED.sel; edCount();
  $('edSel').hidden = !sel; $('edHelp').hidden = !!sel;
  if (!sel) return;
  const k = sel.k, a = selArr(sel), isBody = k === 'b' || k === 't', kind = selKind(sel);
  $('edName').textContent = k === 's' ? 'Launch pad' : k === 'f' ? 'Fuel' : k === 'k' ? 'Star shard' : (k === 't' ? 'Target: ' : '') + cap(LOOKS[a[0]][0]);
  $('edPick').hidden = !isBody || kind === 'hole';
  $('edSizeL').hidden = !isBody;
  if (isBody) { const [lo, hi] = sizeRange(sel); $('edSize').min = lo; $('edSize').max = hi; $('edSize').value = a[3]; }
  $('edPullL').hidden = !(k === 'b' && kind !== 'rock');
  if (k === 'b') $('edPull').value = a[4];
  $('edMoveL').hidden = !isBody;
  if (isBody) {
    const o = k === 'b' ? a[5] : a[4], per = o ? Math.abs(o[1]) : 0;
    for (const btn of $('edMove').children) { const m = btn.dataset.m; btn.classList.toggle('on', m === 'flip' ? !!(o && o[1] < 0) : +m === per); if (m === 'flip') btn.disabled = !o; }
  }
  $('edDelL').hidden = k === 's' || k === 't';
}
function edLookSet(sel) {
  if (sel.k === 't') return LOOK_SETS.planet.concat(LOOK_SETS.moon, LOOK_SETS.star);
  const look = selArr(sel)[0]; for (const n in LOOK_SETS) if (LOOK_SETS[n].includes(look)) return n === 'planet' || n === 'moon' ? LOOK_SETS.planet.concat(LOOK_SETS.moon) : LOOK_SETS[n];
  return [look];
}
function edCycle(d) {
  const sel = ED.sel; if (!sel) return; const a = selArr(sel), set = edLookSet(sel), i = set.indexOf(a[0]);
  a[0] = set[(i + d + set.length) % set.length];
  const [lo, hi] = sizeRange(sel); a[3] = clampN(a[3], lo, hi); edChanged();
}
function edChanged() { edBuild(); edPanel(); edSave(); }
$('edPrev').onclick = () => edCycle(-1);
$('edNext').onclick = () => edCycle(1);
$('edSize').addEventListener('input', () => { if (!ED.sel) return; selArr(ED.sel)[3] = +$('edSize').value; edBuild(); });
$('edSize').addEventListener('change', () => edSave());
$('edPull').addEventListener('input', () => { if (!ED.sel || ED.sel.k !== 'b') return; selArr(ED.sel)[4] = +$('edPull').value; edBuild(); });
$('edPull').addEventListener('change', () => edSave());
// circling: pick the nearest thing that stands still and is not this one
function orbitOf(sel) { const a = selArr(sel); return sel.k === 'b' ? a[5] : a[4]; }
function setOrbit(sel, o) { const a = selArr(sel); if (sel.k === 'b') a[5] = o; else a[4] = o; }
function circledBySomething(i) { const sp = ED.spec; return (sp.t[4] && sp.t[4][0] === i) || sp.b.some(q => q[5] && q[5][0] === i); }
$('edMove').addEventListener('click', e => {
  const btn = e.target.closest('button'); if (!btn || !ED.sel) return; const sel = ED.sel, m = btn.dataset.m, cur = orbitOf(sel);
  if (m === 'flip') { if (cur) setOrbit(sel, [cur[0], -cur[1]]); edChanged(); return; }
  if (+m === 0) { setOrbit(sel, 0); edChanged(); return; }
  if (sel.k === 'b' && circledBySomething(sel.i)) { toast('Something circles this one, so it stays still', 'var(--thrust)'); return; }
  const sp = ED.spec, [x, y] = selPos(sel); let best = -1, bd = Infinity;
  sp.b.forEach((q, i) => { if ((sel.k === 'b' && i === sel.i) || q[5]) return; const d = Math.hypot(q[1] - x, q[2] - y); if (d < bd) { bd = d; best = i; } });
  if (best < 0) { toast('Add a planet for it to circle first', 'var(--thrust)'); return; }
  const c = sp.b[best]; if (bd < c[3] + selArr(sel)[3] + 6) { toast('Move it farther out first, so it can circle ' + LOOKS[c[0]][0], 'var(--thrust)'); return; }
  setOrbit(sel, [best, (cur && cur[1] < 0 ? -1 : 1) * +m]); edChanged();
  toast('Circles ' + LOOKS[c[0]][0], 'var(--orbit)');
});
$('edDel').onclick = () => {
  const sel = ED.sel; if (!sel) return; const sp = ED.spec;
  if (sel.k === 'f') sp.f = 0; else if (sel.k === 'k') sp.k = 0;
  else if (sel.k === 'b') {
    const i = sel.i; sp.b.splice(i, 1);
    const fix = o => !o ? 0 : o[0] === i ? 0 : o[0] > i ? [o[0] - 1, o[1]] : o;
    for (const q of sp.b) q[5] = fix(q[5]); sp.t[4] = fix(sp.t[4]);
  }
  ED.sel = null; edChanged();
};
// a free spot for something new: the grid point farthest from everything
function edSpot(r) {
  const sp = ED.spec, things = sp.b.map(q => [q[1], q[2], q[3]]).concat([[sp.t[1], sp.t[2], targetZone(sp.t[3])], [sp.s[0], sp.s[1], 30]]);
  if (sp.f) things.push([sp.f[0], sp.f[1], 20]); if (sp.k) things.push([sp.k[0], sp.k[1], 20]);
  let best = [300, 500], bs = -Infinity;
  for (let y = 120; y <= 860; y += 40) for (let x = 60; x <= 540; x += 40) {
    let s = Infinity; for (const [tx, ty, tr] of things) s = Math.min(s, Math.hypot(x - tx, y - ty) - tr - r);
    s -= Math.abs(x - 300) * 0.05; if (s > bs) { bs = s; best = [x, y]; }
  }
  return best;
}
function showAdd() {
  const sp = ED.spec, full = sp.b.length >= MAX_BODIES;
  for (const b of $('addGrid').children) { const t = b.dataset.add; b.disabled = t === 'fuel' ? !!sp.f : t === 'shard' ? !!sp.k : full; }
  $('addCount').textContent = sp.b.length + ' of ' + MAX_BODIES;
  hideSheets(); $('addSheet').hidden = false;
}
$('addGrid').addEventListener('click', e => {
  const b = e.target.closest('button'); if (!b || b.disabled) return; const t = b.dataset.add, sp = ED.spec;
  if (t === 'fuel') { sp.f = edSpot(14); ED.sel = { k: 'f' }; }
  else if (t === 'shard') { sp.k = edSpot(15); ED.sel = { k: 'k' }; }
  else { const r = ADD_SIZE[t], [x, y] = edSpot(r); sp.b.push([LOOK_SETS[t][0], x, y, r, 1, 0]); ED.sel = { k: 'b', i: sp.b.length - 1 }; }
  hideSheets(); edChanged(); sfx.ping();
});
$('edAdd').onclick = () => showAdd();
$('addClose').onclick = () => hideSheets();
$('edExit').onclick = () => closeEditor();
$('edNew').onclick = () => {
  if (!confirm('Start a new level? This clears the one you are making.')) return;
  ED.spec = NEW_SPEC(); ED.sel = null; ED.beaten = null; edChanged();
};
$('makeBtn').onclick = () => openEditor();
$('edTest').onclick = () => {
  const spec = edSpec();
  loadCustom(spec, { test: true });
};
function drawEditor() {
  ctx.save(); ctx.strokeStyle = 'rgba(150,175,255,0.28)'; ctx.lineWidth = 1.5; ctx.setLineDash([6, 8]);
  ctx.strokeRect(sx(0), sy(0), WORLD.w * scale, WORLD.h * scale); ctx.restore();
  ctx.save(); ctx.fillStyle = 'rgba(255,181,71,0.9)'; ctx.font = labelFont(); ctx.textAlign = 'center';
  ctx.fillText('START', sx(ED.spec.s[0]), sy(ED.spec.s[1]) + 22 * scale + 14); ctx.restore();
  const sel = ED.sel; if (!sel) return;
  const [x, y] = selPos(sel), a = selArr(sel);
  const r = sel.k === 'b' ? a[3] * ((PAD[a[0]] === 2.35) ? 1.15 : 1) : sel.k === 't' ? targetZone(a[3]) : sel.k === 's' ? 22 : 18;
  ctx.save(); ctx.translate(sx(x), sy(y)); ctx.rotate(S.time * 0.8);
  ctx.strokeStyle = 'rgba(255,181,71,0.95)'; ctx.lineWidth = 2.5; ctx.setLineDash([10, 8]);
  ctx.beginPath(); ctx.arc(0, 0, r * scale + 7, 0, 6.283); ctx.stroke(); ctx.restore();
}

// ---------- sharing a level you beat ----------
let shPar = 3;
function paintPar() { for (const b of $('shPar').children) b.classList.toggle('on', +b.dataset.p === shPar); }
$('shPar').addEventListener('click', e => { const b = e.target.closest('button'); if (b) { shPar = +b.dataset.p; paintPar(); } });
function showShare() {
  hideSheets();
  $('shName').value = ED.spec.n || ''; $('shBy').value = ED.spec.a || store.get('by', ''); shPar = clampN(S.launches || 3, 1, 5); paintPar();
  $('shForm').hidden = false; $('shOut').hidden = true; $('shGetRow').hidden = false; $('shDoneRow').hidden = true;
  $('shMsg').classList.remove('err');
  $('shMsg').textContent = 'Anyone can type the code in to play it. Your winning shot is saved with it, so players can watch it if they get stuck.';
  $('shareSheet').hidden = false;
}
function shareReady() {
  // the saved win must belong to the level exactly as it is now
  const b = ED.beaten; if (!b || b.key !== edKey(edSpec())) return null;
  const name = cleanName($('shName').value); ED.spec.n = name === 'Untitled level' ? '' : name; ED.spec.par = shPar;
  const by = cleanBy($('shBy').value); if (by) ED.spec.a = by; else delete ED.spec.a; store.set('by', by); edSave();
  return { spec: cleanSpec(Object.assign({}, ED.spec, { n: name })), sol: b.sol };
}
async function copyText(t) { try { await navigator.clipboard.writeText(t); return true; } catch (e) { return false; } }
function showCopyBox(t) {
  const m = $('shMsg'); m.textContent = 'Copy this: '; const box = document.createElement('textarea'); box.className = 'copybox'; box.readOnly = true; box.rows = 3; box.value = t;
  m.append(box); box.focus(); box.select();
}
let shLast = null;
$('shGet').onclick = async () => {
  const r = shareReady(); if (!r) { $('shMsg').textContent = 'The level changed since you beat it. Beat it again to share it.'; $('shMsg').classList.add('err'); return; }
  $('shGet').disabled = true; $('shMsg').classList.remove('err'); $('shMsg').textContent = 'Checking your winning shot…';
  try {
    const res = await fetch(API, { method: 'POST', headers: { 'content-type': 'application/json' }, body: JSON.stringify(r) });
    let j = null; try { j = await res.json(); } catch (e) {}
    if (!res.ok || !j || !j.code) throw new Error((j && j.error) || 'The level library didn’t answer');
    shLast = { code: j.code, name: r.spec.n, by: r.spec.a || '' };
    const mine = store.get('mine', []).filter(m => m.code !== j.code); mine.unshift(shLast); store.set('mine', mine.slice(0, 30));
    $('shCode').textContent = j.code; $('shOut').hidden = false; $('shForm').hidden = true; $('shGetRow').hidden = true; $('shDoneRow').hidden = false;
    $('shMsg').textContent = 'Anyone can play it at ' + SITE.replace('https://', '') + ' with this code.';
    sfx.win();
  } catch (e) {
    $('shMsg').textContent = (e.message === 'Failed to fetch' ? 'Couldn’t reach the level library right now.' : e.message) + ' You can still share it with a link.';
    $('shMsg').classList.add('err');
  }
  $('shGet').disabled = false;
};
$('shShare').onclick = async () => {
  if (!shLast) return; const url = SITE + '/?c=' + shLast.code;
  if (navigator.share) { try { await navigator.share({ title: 'Gravsling: ' + shLast.name + (shLast.by ? ' by ' + shLast.by : ''), text: 'Can you beat my Gravsling level? Code ' + shLast.code, url }); return; } catch (e) { if (e && e.name === 'AbortError') return; } }
  if (await copyText(url)) toast('Link copied', 'var(--win)'); else showCopyBox(url);
};
$('shCopy').onclick = async () => { if (shLast && await copyText(shLast.code)) toast('Code copied', 'var(--win)'); else if (shLast) showCopyBox(shLast.code); };
$('shLink').onclick = async () => {
  const r = shareReady(); if (!r) { $('shMsg').textContent = 'The level changed since you beat it. Beat it again to share it.'; $('shMsg').classList.add('err'); return; }
  const url = levelLink(r.spec, r.sol);
  if (await copyText(url)) toast('Link copied', 'var(--win)'); else showCopyBox(url);
};
$('shEdit').onclick = () => openEditor();
