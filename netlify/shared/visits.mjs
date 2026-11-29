// Visit counts, kept in the Netlify Blobs store called "visits": one small record per day.
//   day/2026-11-29  ->  { "gravsling.stooplight.com": { v: 12, n: 9 }, "gravsling.netlify.app": { v: 3, n: 3 } }
//   v = visits (one per browser session), n = how many of those were a device's first time at that address
// Nothing about the visitor is kept: no IP address, no cookie, no ID.
import { randomUUID } from 'node:crypto';

// the web addresses the game lives at; anything else (previews, embeds) is counted together as "other"
export const HOSTS = ['gravsling.stooplight.com', 'gravsling.netlify.app'];
const ZONE = 'America/Denver'; // a day runs midnight to midnight, Mountain time
const DAY_FMT = new Intl.DateTimeFormat('en-CA', { timeZone: ZONE, year: 'numeric', month: '2-digit', day: '2-digit' });
export const dayKey = (d = new Date()) => DAY_FMT.format(d); // 2026-11-29
export function whichHost(h) {
  h = String(h || '').toLowerCase().replace(/\.$/, '');
  return HOSTS.includes(h) ? h : 'other';
}
const sleep = ms => new Promise(r => setTimeout(r, ms));

// add one visit to today's record. Two visits can land at the same instant, so each write only goes through
// if the record has not changed since it was read; otherwise read again and retry.
export async function countVisit(store, host, isNew, day = dayKey()) {
  const key = 'day/' + day;
  for (let i = 0; i < 6; i++) {
    const cur = await store.getWithMetadata(key, { type: 'json' });
    const data = cur && cur.data && typeof cur.data === 'object' ? cur.data : {};
    const c = data[host] && typeof data[host] === 'object' ? data[host] : (data[host] = { v: 0, n: 0 });
    c.v = (+c.v || 0) + 1; if (isNew) c.n = (+c.n || 0) + 1;
    const { modified } = await store.setJSON(key, data, cur ? { onlyIfMatch: cur.etag } : { onlyIfNew: true });
    if (modified) return 'counted';
    await sleep(15 + Math.random() * 40 * (i + 1));
  }
  // still colliding after six tries: park this visit in its own record so it is not lost. readVisits adds these in.
  await store.setJSON('extra/' + day + '/' + randomUUID(), { h: host, n: isNew ? 1 : 0 });
  return 'parked';
}

// every day on record, newest first: [{ day, hosts: { host: { v, n } } }]
export async function readVisits(store) {
  const { blobs } = await store.list();
  const days = {};
  const add = (day, host, v, n) => {
    if (!/^\d{4}-\d{2}-\d{2}$/.test(day)) return;
    const d = days[day] || (days[day] = {}), c = d[host] || (d[host] = { v: 0, n: 0 });
    c.v += +v || 0; c.n += +n || 0;
  };
  await Promise.all(blobs.map(async b => {
    const rec = await store.get(b.key, { type: 'json' });
    if (!rec || typeof rec !== 'object') return;
    if (b.key.startsWith('day/')) { for (const h of Object.keys(rec)) add(b.key.slice(4), whichHost(h), rec[h] && rec[h].v, rec[h] && rec[h].n); }
    else if (b.key.startsWith('extra/')) add(b.key.split('/')[1], whichHost(rec.h), 1, rec.n ? 1 : 0);
  }));
  return Object.keys(days).sort().reverse().map(day => ({ day, hosts: days[day] }));
}
