// E30 SI – service worker: paziņojumi (temperatūras trauksme, kad lietotne ir fonā) un atvēršana bez interneta (garāžā).
// Vienmēr vispirms ņem jaunāko no interneta; saglabāto kopiju lieto tikai tad, ja interneta nav vai tas neatbild 4 s.
const CACHE = 'e30si-1';
const CORE = ['./', 'manifest.webmanifest', 'icons/icon-192.png'];
self.addEventListener('install', e => { self.skipWaiting(); e.waitUntil(caches.open(CACHE).then(c => Promise.allSettled(CORE.map(u => c.add(new Request(u, { cache:'reload' })))))); });
self.addEventListener('activate', e => e.waitUntil(caches.keys().then(ks => Promise.all(ks.filter(k => k.startsWith('e30si-') && k !== CACHE).map(k => caches.delete(k)))).then(() => self.clients.claim())));
self.addEventListener('fetch', e => {
  const r = e.request, u = new URL(r.url);
  if (r.method !== 'GET') return;
  if (u.origin === location.origin && u.pathname.startsWith(new URL('./', location.href).pathname)) e.respondWith(fresh(e, r));
  else if (u.hostname === 'fonts.googleapis.com' || u.hostname === 'fonts.gstatic.com') e.respondWith(saved(r));
});
async function fresh(e, r) {
  const c = await caches.open(CACHE), key = r.mode === 'navigate' ? './' : r;
  const net = fetch(r).then(async res => { if (res.ok) await c.put(key, res.clone()); return res; });
  e.waitUntil(net.catch(() => {}));
  const old = await c.match(key);
  if (!old) return net;
  return Promise.race([net.catch(() => old), new Promise(f => setTimeout(() => f(old), 4000))]);
}
async function saved(r) {
  const c = await caches.open(CACHE), old = await c.match(r);
  if (old) return old;
  const res = await fetch(r);
  if (res.ok || res.type === 'opaque') c.put(r, res.clone());
  return res;
}
self.addEventListener('notificationclick', e => {
  e.notification.close();
  e.waitUntil(self.clients.matchAll({ type:'window', includeUncontrolled:true }).then(cs => cs.length ? cs[0].focus() : self.clients.openWindow('./')));
});
