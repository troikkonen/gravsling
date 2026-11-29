// The game pings this once per browser session, so the admin page can show how many people come in
// through each web address (gravsling.stooplight.com or gravsling.netlify.app).
//   POST /api/visit  { n: 1 }   n is 1 when this device has not been counted at this address before
//   POST /api/visit  { t: 1 }   health check: counts into a separate test record and returns it; real totals are untouched
// Nothing about the visitor is stored. See netlify/shared/visits.mjs.
import { getStore } from '@netlify/blobs';
import { whichHost, countVisit } from '../shared/visits.mjs';

const CORS = { 'access-control-allow-origin': '*', 'cache-control': 'no-store' };

export default async (req) => {
  if (req.method === 'OPTIONS') return new Response(null, { status: 204, headers: {
    ...CORS, 'access-control-allow-methods': 'POST, OPTIONS', 'access-control-allow-headers': 'content-type' } });
  if (req.method !== 'POST') return new Response(null, { status: 405, headers: CORS });

  let body = {};
  try { const t = await req.text(); if (t && t.length < 200) body = JSON.parse(t) || {}; } catch (e) {}
  // which address the page was opened on: the browser's own Origin header, or else the address this request came to
  let host = '';
  try { host = new URL(req.headers.get('origin') || req.url).hostname; } catch (e) {}
  if (host === 'localhost' || /^127\./.test(host)) return new Response(null, { status: 204, headers: CORS });

  // a failed count must never get in the way of the game: 204 = counted, 202 = took the ping but could not count it
  const store = getStore({ name: 'visits', consistency: 'strong' });
  const test = body.t === 1; // health check: counts into a record the totals never read, and answers with it
  let status = 204;
  try { await countVisit(store, whichHost(host), body.n === 1, test ? 'test' : undefined); }
  catch (e) { status = 202; console.error('visit not counted:', e && e.message); }
  if (test) {
    let rec = null; try { rec = await store.get('day/test', { type: 'json' }); } catch (e) {}
    return new Response(JSON.stringify({ counted: status === 204, host: whichHost(host), test: rec }), { status: 200, headers: { ...CORS, 'content-type': 'application/json' } });
  }
  return new Response(null, { status, headers: CORS });
};

export const config = {
  path: '/api/visit',
  rateLimit: { windowLimit: 12, windowSize: 60, aggregateBy: ['ip', 'domain'] },
};
