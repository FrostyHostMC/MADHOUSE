// MADHOUSE: hands what the page inside asks for to the page around it, which holds the connection to the PS5
self.addEventListener('install', function (e) { e.waitUntil(self.skipWaiting()) });
self.addEventListener('activate', function (e) { e.waitUntil(self.clients.claim()) });
var BASE = new URL('./', self.location).pathname;
self.addEventListener('fetch', function (e) {
  var u = new URL(e.request.url); if (u.origin !== self.location.origin) return;
  var inner = u.pathname.indexOf(BASE + 'app/') === 0; if (u.pathname.indexOf(BASE) === 0 && !inner) return;
  var path = (inner ? '/' + u.pathname.slice(BASE.length + 4) : u.pathname) + u.search;
  e.respondWith(self.clients.matchAll({ type: 'window', includeUncontrolled: true }).then(function (l) {
    l = l.filter(function (c) { return new URL(c.url).pathname.replace(/index\.html$/, '') === BASE });
    if (!l.length) return new Response('Open your link again.', { status: 503 });
    return new Promise(function (ok) { var done = 0; l.forEach(function (c) { var ch = new MessageChannel(); ch.port1.onmessage = function (m) { if (done || !m.data) return; done = 1; ok(new Response(m.data.body, { status: m.data.status, headers: { 'Content-Type': m.data.type, 'Cache-Control': /^(image|font|audio)/.test(m.data.type) ? 'max-age=3600' : 'no-store' } })) }; c.postMessage({ get: path }, [ch.port2]) }); setTimeout(function () { if (!done) { done = 1; ok(new Response('', { status: 504 })) } }, 60000) })
  }))
});
