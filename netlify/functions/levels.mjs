// Player-made levels.
//   POST /api/levels        { spec, sol }  ->  { code }   (only after the saved winning shot is replayed and wins)
//   GET  /api/levels/K7Q2                  ->  { code, spec, sol }
import { getStore } from '@netlify/blobs';
import { createHash, randomInt } from 'node:crypto';
import { cleanSpec, cleanSol, buildLevel, runShot } from '../shared/game.mjs';

const ALPHA = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789'; // no I, O, 0 or 1, so codes are easy to read out
const CODE_RE = /^[A-HJ-NP-Z2-9]{4}$/;
const MAX_BODY = 16000;
const json = (body, status = 200, extra = {}) => new Response(JSON.stringify(body), {
  status, headers: { 'content-type': 'application/json; charset=utf-8', 'access-control-allow-origin': '*', ...extra },
});
const newCode = () => Array.from({ length: 4 }, () => ALPHA[randomInt(ALPHA.length)]).join('');
const levels = () => getStore({ name: 'levels', consistency: 'strong' });

export default async (req, context) => {
  if (req.method === 'OPTIONS') return new Response(null, { status: 204, headers: {
    'access-control-allow-origin': '*', 'access-control-allow-methods': 'GET, POST, OPTIONS', 'access-control-allow-headers': 'content-type' } });
  const store = levels();

  if (req.method === 'GET') {
    const code = String(context.params.code || '').toUpperCase();
    if (!CODE_RE.test(code)) return json({ error: 'Codes are 4 letters and numbers, like K7Q2' }, 400);
    const rec = await store.get('l/' + code, { type: 'json' });
    if (!rec) return json({ error: 'No level has the code ' + code }, 404);
    if (rec.hidden) return json({ error: 'The level ' + code + ' was taken down' }, 404);
    return json({ code, spec: rec.spec, sol: rec.sol }, 200, { 'cache-control': 'public, max-age=30' });
  }

  if (req.method !== 'POST') return json({ error: 'Not allowed' }, 405);
  const text = await req.text();
  if (text.length > MAX_BODY) return json({ error: 'That level is too big' }, 413);
  let spec, sol;
  try {
    const body = JSON.parse(text);
    spec = cleanSpec(body.spec); sol = cleanSol(body.sol);
  } catch (e) { return json({ error: (e && e.message) || 'That level could not be read' }, 400); }

  // the level must be beatable: fly the maker's saved shot exactly as the game does
  const end = runShot(buildLevel(spec), sol);
  if (end !== 'win') return json({ error: 'The saved winning shot didn’t win on the server. Beat it again and try once more.' }, 422);

  // the same level shared twice gets the same code
  const hash = createHash('sha256').update(JSON.stringify([spec, sol])).digest('hex').slice(0, 32);
  const seen = await store.get('h/' + hash, { type: 'text' });
  if (seen && CODE_RE.test(seen)) {
    const rec = await store.get('l/' + seen, { type: 'json' });
    if (rec && rec.hidden) return json({ error: 'This level was taken down, so it can’t be shared again' }, 403);
    if (rec) return json({ code: seen });
  }

  const created = new Date().toISOString();
  for (let i = 0; i < 12; i++) {
    const code = newCode();
    const { modified } = await store.setJSON('l/' + code, { spec, sol, created, hidden: false },
      { onlyIfNew: true, metadata: { name: spec.n, by: spec.a || '', created, hidden: false } });
    if (modified) { await store.set('h/' + hash, code); return json({ code }, 201); }
  }
  return json({ error: 'The level library is busy. Try again in a moment.' }, 503);
};

export const config = {
  path: ['/api/levels', '/api/levels/:code'],
  rateLimit: { windowLimit: 60, windowSize: 60, aggregateBy: ['ip', 'domain'] },
};
