// Troy's admin page talks to this. Every call needs the admin key in the x-admin-key header.
//   GET  /api/admin                                   -> { levels: [{ code, name, created, hidden }] }
//   GET  /api/admin?view=visits                       -> { hosts, today, days: [{ day, hosts: { host: { v, n } } }] }
//   POST /api/admin  { code, action: 'hide' | 'show' | 'rename', name }
import { getStore } from '@netlify/blobs';
import { createHash, timingSafeEqual } from 'node:crypto';
import { cleanName } from '../shared/game.mjs';
import { HOSTS, dayKey, readVisits } from '../shared/visits.mjs';

const CODE_RE = /^[A-HJ-NP-Z2-9]{4}$/;
const json = (body, status = 200) => new Response(JSON.stringify(body), {
  status, headers: { 'content-type': 'application/json; charset=utf-8', 'cache-control': 'no-store' } });
const digest = s => createHash('sha256').update(String(s)).digest();
function allowed(req) {
  const key = process.env.GRAVSLING_ADMIN_KEY;
  if (!key || key.length < 16) return null; // not set up yet
  return timingSafeEqual(digest(req.headers.get('x-admin-key') || ''), digest(key));
}

export default async (req) => {
  const ok = allowed(req);
  if (ok === null) return json({ error: 'The admin key is not set up on the site yet' }, 503);
  if (!ok) return json({ error: 'Wrong admin key' }, 401);
  if (req.method === 'GET' && new URL(req.url).searchParams.get('view') === 'visits') {
    return json({ hosts: HOSTS, today: dayKey(), days: await readVisits(getStore({ name: 'visits', consistency: 'strong' })) });
  }
  const store = getStore({ name: 'levels', consistency: 'strong' });

  if (req.method === 'GET') {
    const { blobs } = await store.list({ prefix: 'l/' });
    const out = await Promise.all(blobs.map(async b => {
      const m = await store.getMetadata(b.key);
      const md = (m && m.metadata) || {};
      return { code: b.key.slice(2), name: md.name || '', by: md.by || '', created: md.created || '', hidden: !!md.hidden };
    }));
    out.sort((a, b) => (b.created || '').localeCompare(a.created || ''));
    return json({ levels: out });
  }
  if (req.method !== 'POST') return json({ error: 'Not allowed' }, 405);

  let body; try { body = JSON.parse(await req.text()); } catch (e) { return json({ error: 'Bad request' }, 400); }
  const code = String(body.code || '').toUpperCase();
  if (!CODE_RE.test(code)) return json({ error: 'Bad code' }, 400);
  const rec = await store.get('l/' + code, { type: 'json' });
  if (!rec) return json({ error: 'No level has that code' }, 404);
  if (body.action === 'hide') rec.hidden = true;
  else if (body.action === 'show') rec.hidden = false;
  else if (body.action === 'rename') rec.spec.n = cleanName(body.name);
  else return json({ error: 'Unknown action' }, 400);
  await store.setJSON('l/' + code, rec, { metadata: { name: rec.spec.n, by: rec.spec.a || '', created: rec.created, hidden: !!rec.hidden } });
  return json({ code, name: rec.spec.n, by: rec.spec.a || '', created: rec.created, hidden: !!rec.hidden });
};

export const config = {
  path: '/api/admin',
  rateLimit: { windowLimit: 30, windowSize: 60, aggregateBy: ['ip', 'domain'] },
};
