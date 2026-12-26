/* ERemote central server.
 *
 * One process runs everything:
 *   - an embedded MQTT broker (aedes) on MQTT_PORT for the devices,
 *     authenticating straight against the device DB (no password files);
 *   - an Express app on PORT: the claim endpoint, and the per-device
 *     customer control pages at /r/<code> with state/cmd/SSE APIs.
 *
 * In production, Caddy sits in front of the Express port for HTTPS.
 * See deploy.md. Protocol contract: ../ERemote/PROTOCOL.md.
 *
 * Env:
 *   PORT             HTTP port                   (default 8080)
 *   MQTT_PORT        MQTT listener port          (default 1883)
 *   BASE_URL         public base for links, e.g. https://er.example.com
 *                    (default http://localhost:<PORT>)
 *   MQTT_PUBLIC_HOST hostname devices should connect to
 *                    (default: hostname of BASE_URL)
 *   DATA_FILE        JSON database path           (default ./data.json)
 */
'use strict';

const express = require('express');
const net     = require('net');
const fs      = require('fs');
const path    = require('path');
const crypto  = require('crypto');

let aedes;                                 // MQTT broker, created in startBroker()

const PORT       = +(process.env.PORT || 8080);
const MQTT_PORT  = +(process.env.MQTT_PORT || 1883);
const BASE_URL   = (process.env.BASE_URL || `http://localhost:${PORT}`).replace(/\/+$/, '');
const MQTT_HOST  = process.env.MQTT_PUBLIC_HOST || new URL(BASE_URL).hostname;
const DATA_FILE  = process.env.DATA_FILE || path.join(__dirname, 'data.json');

/* ------------------------------- device DB ------------------------------- */
// { devices: { id: { secret, code, createdAt, domain?, name?, profile?, linkPin? } },
//   codes:   { CODE: id },
//   domains: { name: { pin, createdAt, library: { profile: {on,off,eco} } } } }
// domain/name/profile/linkPin and the whole domains map are OPTIONAL: devices
// claimed before these features simply lack them and behave exactly as before.
let db = { devices: {}, codes: {}, domains: {} };
try { db = JSON.parse(fs.readFileSync(DATA_FILE, 'utf8')); } catch (e) {
  // Only a missing file is a first run. Starting empty over a damaged one would
  // erase every customer at the next save, so stop and let a human restore it.
  if (e.code !== 'ENOENT') {
    console.error(`[db] cannot read ${DATA_FILE}: ${e.message}. Restore a backup, see deploy.md.`);
    process.exit(1);
  }
}
if (!db.devices) db.devices = {};
if (!db.codes) db.codes = {};
if (!db.domains) db.domains = {};

function saveDb() {
  const tmp = DATA_FILE + '.tmp';
  fs.writeFileSync(tmp, JSON.stringify(db, null, 1), { flush: true });
  fs.renameSync(tmp, DATA_FILE);
}

// 6-char code, unambiguous alphabet (no 0/O/1/I/L). See PROTOCOL.md.
const ALPHABET = '23456789ABCDEFGHJKMNPQRSTUVWXYZ';
function genCode() {
  for (;;) {
    let c = '';
    for (let i = 0; i < 6; i++) c += ALPHABET[crypto.randomInt(ALPHABET.length)];
    if (!db.codes[c]) return c;
  }
}

const ID_RE     = /^d[0-9a-f]{1,8}$/;
const SECRET_RE = /^[0-9a-f]{32}$/;
const BTNS      = ['on', 'off', 'eco'];
const DOMAIN_RE = /^[a-z0-9][a-z0-9-]{1,23}$/;   // 2-24 chars, lowercased
const PIN_RE    = /^[0-9]{4}$/;
const PROFILE_RE = /^[A-Za-z0-9][A-Za-z0-9 _-]{0,23}$/;

/* ----------------------------- live state cache --------------------------- */
const states = new Map();      // id -> { state: {...}, lastSeen: ms }
const sseClients = new Map();  // id -> Set(res)

const ONLINE_MS = 90000;       // devices report at least every 60 s
function isOnline(id) {
  const e = states.get(id);
  return !!e && !!e.state && e.state.online === true && Date.now() - e.lastSeen < ONLINE_MS;
}
function snapshot(id) {
  const e = states.get(id);
  if (!e) return { online: false, lastSeen: 0 };
  return { ...e.state, online: isOnline(id), lastSeen: e.lastSeen };
}

function pushState(id) {
  const set = sseClients.get(id);
  if (!set) return;
  const data = `data: ${JSON.stringify(snapshot(id))}\n\n`;
  for (const res of set) res.write(data);
}

/* ------------------------------ MQTT broker ------------------------------- */
async function startBroker() {
  const { Aedes } = await import('aedes');
  aedes = await Aedes.createBroker();

  // The client id must be the device id too: the broker drops an older
  // connection with the same client id, so a stranger could kick a device off.
  aedes.authenticate = (client, username, password, cb) => {
    const dev = db.devices[username || ''];
    const ok = !!dev && !!password && password.toString() === dev.secret && client.id === username;
    if (ok) client.deviceId = username;
    cb(null, ok);
  };

  // Each device may only touch er/<its-own-id>/...
  aedes.authorizePublish = (client, packet, cb) => {
    if (!client) return cb(null);                          // internal publishes
    if (packet.topic.startsWith(`er/${client.deviceId}/`)) return cb(null);
    cb(new Error('forbidden'));
  };
  aedes.authorizeSubscribe = (client, sub, cb) => {
    if (sub.topic.startsWith(`er/${client.deviceId}/`)) return cb(null, sub);
    cb(new Error('forbidden'));
  };

  // Cache every state publish (device publishes AND broker-delivered wills).
  aedes.on('publish', (packet) => {
    const m = /^er\/([^/]+)\/state$/.exec(packet.topic);
    if (!m) return;
    try {
      const state = JSON.parse(packet.payload.toString());
      states.set(m[1], { state, lastSeen: Date.now() });
      pushState(m[1]);
    } catch (e) { /* ignore malformed */ }
  });

  net.createServer(aedes.handle).listen(MQTT_PORT, () =>
    console.log(`[mqtt] listening on :${MQTT_PORT}`));
}
function pubCmd(id, msg) {
  aedes.publish({ topic: `er/${id}/cmd`, payload: JSON.stringify(msg),
                  qos: 0, retain: false }, () => {});
}

/* -------------------------------- HTTP app -------------------------------- */
const app = express();
app.disable('x-powered-by');
app.set('trust proxy', 'loopback');        // Caddy runs on the same box
app.use(express.json({ limit: '16kb' }));   // IR raw arrays travel through here

// One counter for every limit below: hit() adds one, hitCount() only looks.
const hits = new Map();                    // key -> { n, resetAt }
function hitCount(key) {
  const a = hits.get(key);
  return a && Date.now() <= a.resetAt ? a.n : 0;
}
function hit(key, ms) {
  if (!hitCount(key)) hits.set(key, { n: 0, resetAt: Date.now() + ms });
  return ++hits.get(key).n;
}
setInterval(() => {                        // don't let the map grow forever
  const now = Date.now();
  for (const [k, a] of hits) if (now > a.resetAt) hits.delete(k);
}, 300000).unref();
const MINUTE = 60000, HOUR = 60 * MINUTE, DAY = 24 * HOUR;

// :code -> req.devId. Only WRONG codes count against the caller's address (30 a
// minute makes guessing 31^6 codes hopeless): mobile networks put many customers
// behind one address, so counting normal use would lock them out together.
function findDevice(req, res, next) {
  const wrong = `code@${req.ip}`;
  if (hitCount(wrong) >= 30) return res.status(429).send('Too many requests');
  const id = db.codes[String(req.params.code || '').toUpperCase()];
  if (!id) {
    hit(wrong, MINUTE);
    return setTimeout(() => res.status(404).send('Not found'), 500);
  }
  if (hit(`dev:${id}`, MINUTE) > 120) return res.status(429).send('Too many requests');
  req.devId = id;
  next();
}

// Fleet PIN check, shared by claim and console so neither is a way round the
// other's limit. Only wrong PINs count: 20 a day per address, 100 a day per fleet.
function fleetPinError(dom, pin, ip) {     // -> null, 'domain-pin' or 'locked'
  const mine = `fleet@${ip}`, all = `fleet:${dom}`;
  if (hitCount(mine) >= 20 || hitCount(all) >= 100) return 'locked';
  const d = db.domains[dom];
  if (d && d.pin === pin) return null;
  hit(mine, DAY);
  if (d) hit(all, DAY);
  return 'domain-pin';
}
// Anyone may register, so cap how fast one address can fill the database.
const tooManyNew = (ip) => hit(`new@${ip}`, HOUR) > 100;

/* ---- device claim ---- */
app.post('/api/claim', (req, res) => {
  const { id, secret } = req.body || {};
  if (!ID_RE.test(id || '') || !SECRET_RE.test(secret || ''))
    return res.status(400).json({ ok: false, error: 'bad-request' });

  const linkPin = req.body.linkPin === undefined ? null : String(req.body.linkPin || '');
  if (linkPin && !PIN_RE.test(linkPin))
    return res.status(400).json({ ok: false, error: 'bad-linkpin' });

  let dev = db.devices[id];
  if (dev && dev.secret !== secret) {
    console.log(`[claim] REJECT ${id}: secret mismatch`);
    return res.status(403).json({ ok: false, error: 'secret-mismatch' });
  }
  let dirty = false;
  if (!dev) {
    if (tooManyNew(req.ip)) return res.status(429).json({ ok: false, error: 'rate' });
    dev = { secret, code: genCode(), createdAt: Date.now() };
    db.devices[id] = dev;
    db.codes[dev.code] = id;
    dirty = true;
    console.log(`[claim] NEW ${id} -> code ${dev.code}`);
  }

  // Fleet membership. Firmware that supports it always sends the field ("" = in
  // no fleet, e.g. after a factory reset); older firmware omits it -> no-op. A
  // refusal is reported but never stops the claim: the link PIN below must
  // still be stored.
  let domainError;
  if (typeof req.body.domain === 'string') {
    const dom = req.body.domain.toLowerCase();
    const pin = String(req.body.pin || '');
    if (!dom && dev.domain) {
      console.log(`[domain] ${id} left ${dev.domain}`);
      delete dev.domain; delete dev.name; delete dev.profile;
      dirty = true;
    } else if (dom && dom !== dev.domain) {
      if (!DOMAIN_RE.test(dom) || !PIN_RE.test(pin)) domainError = 'bad-domain';
      else if (db.domains[dom]) domainError = fleetPinError(dom, pin, req.ip);
      else if (tooManyNew(req.ip)) domainError = 'locked';
      else {
        db.domains[dom] = { pin, createdAt: Date.now(), library: {} };
        console.log(`[domain] NEW ${dom}`);
      }
      if (!domainError) { dev.domain = dom; dirty = true; console.log(`[domain] ${id} -> ${dom}`); }
    }
  }

  // Optional link PIN, gating the personal /r/CODE page against an
  // accidentally-shared code. Firmware that supports it always sends the
  // field (possibly ""); firmware that doesn't omits it entirely -> no-op.
  if (linkPin !== null && (dev.linkPin || '') !== linkPin) {
    dev.linkPin = linkPin;
    dirty = true;
    // A new PIN must also shut out browsers that unlocked with the old one.
    for (const [t, s] of pinSessions) if (s.id === id) pinSessions.delete(t);
    for (const r of sseClients.get(id) || []) r.end();
    console.log(`[linkpin] ${id} ${linkPin ? 'set' : 'cleared'}`);
  }
  if (dirty) saveDb();
  // Always hand back an https link on the public domain. Prefer the Host the
  // device actually reached us on (er.my.to via Caddy); fall back to BASE_URL.
  // This avoids ever returning a raw http://IP link.
  const host = String(req.headers.host || '').split(':')[0];
  const base = host ? `https://${host}` : BASE_URL.replace(/^http:/, 'https:');
  res.json({
    ok: true,
    code: dev.code,
    link: `${base}/r/${dev.code}`,
    mqtt: { host: MQTT_HOST, port: MQTT_PORT },
    ...(domainError && { domainError }),
  });
});

/* ---- customer control page + APIs ---- */

// Optional link-PIN gate: protects a device's personal page/API if its code
// was ever shared by mistake. The device's identity (and code) survives a
// factory reset by design, so resetting doesn't help there -- a PIN set from
// the portal or wizard is the remedy, and it lives server-side so a browser
// that never entered it can't read state or send commands even knowing the
// code. No PIN set (the default) means the page behaves exactly as before.
function parseCookies(req) {
  const out = {};
  const h = req.headers.cookie;
  if (!h) return out;
  for (const part of h.split(';')) {
    const i = part.indexOf('=');
    if (i < 0) continue;
    out[part.slice(0, i).trim()] = decodeURIComponent(part.slice(i + 1).trim());
  }
  return out;
}
const pinSessions = new Map();   // token -> { id, expires }
const PIN_SESSION_MS = 30 * 24 * 3600000;   // 30 days
setInterval(() => {
  const now = Date.now();
  for (const [t, s] of pinSessions) if (now > s.expires) pinSessions.delete(t);
}, 3600000).unref();

// Wrong link PINs are counted per CODE (not IP) since the code itself is what's
// protected: 8 per 15 minutes, whoever is trying.
const PIN_TRIES = 8;

// Gate for state/cmd/events (after findDevice): 401 if the device has a link PIN
// this browser hasn't unlocked.
function requireUnlocked(req, res, next) {
  const id = req.devId, dev = db.devices[id];
  if (!dev.linkPin) return next();
  const token = parseCookies(req)['erpin_' + dev.code];
  const sess = token && pinSessions.get(token);
  if (sess && sess.id === id && Date.now() < sess.expires) return next();
  res.status(401).json({ ok: false, error: 'pin-required' });
}

app.get('/r/:code', findDevice, (req, res) =>
  res.sendFile(path.join(__dirname, 'public', 'remote.html')));

// Submit the link PIN; on success sets a cookie this browser reuses for 30
// days. A no-op success if the device has no PIN set.
app.post('/api/r/:code/unlock', findDevice, (req, res) => {
  const id = req.devId, dev = db.devices[id], tries = `pin:${dev.code}`;
  if (!dev.linkPin) return res.json({ ok: true });
  if (hitCount(tries) >= PIN_TRIES) return res.status(429).json({ ok: false, error: 'locked' });
  const pin = String((req.body || {}).pin || '');
  if (pin !== dev.linkPin) {
    hit(tries, 15 * MINUTE);
    return setTimeout(() => res.status(403).json({ ok: false, error: 'bad-pin' }), 400);
  }
  hits.delete(tries);
  const token = crypto.randomBytes(24).toString('base64url');
  pinSessions.set(token, { id, expires: Date.now() + PIN_SESSION_MS });
  const secure = req.secure || req.headers['x-forwarded-proto'] === 'https';
  res.setHeader('Set-Cookie', `erpin_${dev.code}=${token}; Path=/; HttpOnly; ` +
    `SameSite=Lax; Max-Age=${PIN_SESSION_MS / 1000}${secure ? '; Secure' : ''}`);
  res.json({ ok: true });
});

app.get('/api/r/:code/state', findDevice, requireUnlocked, (req, res) => {
  res.json(snapshot(req.devId));
});

// Relay a command to the device. Accepts either {btn} (simple send) or a
// full action {a:...} mirroring the device API (send/genset/time/sched_add/
// sched_del) so the personal link has portal parity. Wi-Fi is intentionally
// not relayable (see firmware note). The device validates everything.
// The firmware refuses more than MAX_SCHED schedules; say so instead of "saved".
const MAX_SCHED = 20;
const schedFull = (id) => (states.get(id).state.schedules || []).length >= MAX_SCHED;
const ACTIONS = ['send', 'genset', 'time', 'sched_add', 'sched_del', 'led'];
app.post('/api/r/:code/cmd', findDevice, requireUnlocked, (req, res) => {
  const body = req.body || {};
  let msg = null;
  if (typeof body.a === 'string' && ACTIONS.includes(body.a)) msg = body;
  else if (BTNS.includes(body.btn)) msg = { a: 'send', btn: body.btn };
  if (!msg) return res.status(400).json({ ok: false });
  // Commands are not queued: one sent to an offline device is simply gone.
  if (!isOnline(req.devId)) return res.status(409).json({ ok: false, error: 'offline' });
  if (msg.a === 'sched_add' && schedFull(req.devId)) return res.status(409).json({ ok: false, error: 'full' });
  pubCmd(req.devId, msg);
  res.json({ ok: true });
});

app.get('/api/r/:code/events', findDevice, requireUnlocked, (req, res) => {
  const id = req.devId;
  res.writeHead(200, {
    'Content-Type': 'text/event-stream',
    'Cache-Control': 'no-cache',
    Connection: 'keep-alive',
  });
  res.write(`data: ${JSON.stringify(snapshot(id))}\n\n`);
  if (!sseClients.has(id)) sseClients.set(id, new Set());
  sseClients.get(id).add(res);
  const hb = setInterval(() => res.write(': hb\n\n'), 25000);
  req.on('close', () => { clearInterval(hb); sseClients.get(id).delete(res); });
});

/* =============================== fleet console ============================ */
// Validate {domain,pin} in the body; on success call cb(domainName, domainObj).
function authDomain(req, res, cb) {
  const dom = String((req.body || {}).domain || '').toLowerCase();
  const pin = String((req.body || {}).pin || '');
  const err = fleetPinError(dom, pin, req.ip);
  if (err === 'locked') return res.status(429).json({ ok: false, error: 'rate' });
  if (err) return setTimeout(() => res.status(403).json({ ok: false, error: 'auth' }), 500);
  cb(dom, db.domains[dom]);
}
// Codes in `list` that belong to this domain -> device ids.
function domainDeviceIds(dom, list) {
  const out = [];
  for (const c of (Array.isArray(list) ? list : [])) {
    const id = db.codes[String(c).toUpperCase()];
    if (id && db.devices[id] && db.devices[id].domain === dom) out.push(id);
  }
  return out;
}
app.get('/console', (req, res) =>
  res.sendFile(path.join(__dirname, 'public', 'console.html')));

// List the domain's devices + profiles.
app.post('/api/console/list', (req, res) => authDomain(req, res, (dom, d) => {
  const devices = [];
  for (const [id, dev] of Object.entries(db.devices)) {
    if (dev.domain !== dom) continue;
    const e = states.get(id);
    devices.push({
      code: dev.code, name: dev.name || '', profile: dev.profile || '',
      lastAction: (e && e.state && e.state.lastAction) || 'unknown',
      online: isOnline(id), lastSeen: e ? e.lastSeen : 0,
    });
  }
  devices.sort((a, b) => (a.name || a.code).localeCompare(b.name || b.code));
  res.json({ ok: true, devices, profiles: Object.keys(d.library || {}).sort() });
}));

// Rename / renumber a device (room label).
app.post('/api/console/name', (req, res) => authDomain(req, res, (dom) => {
  const ids = domainDeviceIds(dom, [req.body.code]);
  if (!ids.length) return res.status(404).json({ ok: false });
  db.devices[ids[0]].name = String(req.body.name || '').slice(0, 32);
  saveDb();
  res.json({ ok: true });
}));

// Batch command: fan out a=send to the selected devices.
app.post('/api/console/cmd', (req, res) => authDomain(req, res, (dom) => {
  const btn = String(req.body.btn || '');
  if (!BTNS.includes(btn)) return res.status(400).json({ ok: false });
  const ids = domainDeviceIds(dom, req.body.codes).filter(isOnline);
  for (const id of ids) pubCmd(id, { a: 'send', btn });
  res.json({ ok: true, sent: ids.length });
}));

// Batch schedule: fan out a=sched_add to the selected devices.
app.post('/api/console/schedule', (req, res) => authDomain(req, res, (dom) => {
  const action = String(req.body.action || '');
  if (!BTNS.includes(action)) return res.status(400).json({ ok: false });
  const days = (Array.isArray(req.body.days) ? req.body.days : [])
    .map(Number).filter((n) => n >= 0 && n <= 6);
  if (!days.length) return res.status(400).json({ ok: false, error: 'days' });
  const msg = { a: 'sched_add', action, hour: (req.body.hour | 0),
                min: (req.body.min | 0), days };
  const ids = domainDeviceIds(dom, req.body.codes).filter((id) => isOnline(id) && !schedFull(id));
  for (const id of ids) pubCmd(id, msg);
  res.json({ ok: true, sent: ids.length });
}));

// Assign a stored profile to devices: they fetch the codes over HTTP.
app.post('/api/console/assign', (req, res) => authDomain(req, res, (dom, d) => {
  const profile = String(req.body.profile || '');
  if (!(d.library && d.library[profile])) return res.status(404).json({ ok: false });
  const ids = domainDeviceIds(dom, req.body.codes).filter(isOnline);
  for (const id of ids) { db.devices[id].profile = profile; pubCmd(id, { a: 'profile', name: profile }); }
  saveDb();
  res.json({ ok: true, sent: ids.length });
}));

// Ask one device to (re)record a button into a profile.
app.post('/api/console/record', (req, res) => authDomain(req, res, (dom, d) => {
  const profile = String(req.body.profile || '');
  const btn = String(req.body.btn || '');
  if (!PROFILE_RE.test(profile) || !BTNS.includes(btn)) return res.status(400).json({ ok: false });
  const ids = domainDeviceIds(dom, [req.body.code]);
  if (!ids.length) return res.status(404).json({ ok: false });
  if (!isOnline(ids[0])) return res.status(409).json({ ok: false, error: 'offline' });
  if (!d.library[profile]) { d.library[profile] = {}; saveDb(); }   // reserve the name
  pubCmd(ids[0], { a: 'record', profile, btn });
  res.json({ ok: true });
}));

// Delete a stored profile from the domain library.
app.post('/api/console/profile_del', (req, res) => authDomain(req, res, (dom, d) => {
  const profile = String(req.body.profile || '');
  if (d.library && d.library[profile]) { delete d.library[profile]; saveDb(); }
  res.json({ ok: true });
}));

/* ------- device-facing IR library (auth by id+secret, like /api/claim) ---- */
function authDevice(req) {
  const id = String((req.body && req.body.id) || req.query.id || '');
  const secret = String((req.body && req.body.secret) || req.query.secret || '');
  const dev = db.devices[id];
  if (!dev || dev.secret !== secret || !dev.domain) return null;
  return { id, dev };
}

// A device uploads one recorded button into its domain's profile library.
app.post('/api/ir/upload', (req, res) => {
  const a = authDevice(req);
  if (!a) return res.status(403).json({ ok: false });
  const profile = String(req.body.profile || '');
  const btn = String(req.body.btn || '');
  const raw = req.body.raw;
  if (!PROFILE_RE.test(profile) || !BTNS.includes(btn) ||
      !Array.isArray(raw) || raw.length < 4 || raw.length > 1024)
    return res.status(400).json({ ok: false, error: 'bad-ir' });
  const lib = db.domains[a.dev.domain].library;
  if (!lib[profile]) lib[profile] = {};
  lib[profile][btn] = { raw: raw.map((n) => n | 0), freq: (req.body.freq | 0) || 38 };
  saveDb();
  console.log(`[ir] ${a.id} uploaded ${profile}/${btn} (${raw.length})`);
  res.json({ ok: true });
});

// A device fetches its assigned profile's codes to adopt them.
app.get('/api/ir/profile', (req, res) => {
  const a = authDevice(req);
  if (!a) return res.status(403).json({ ok: false });
  const profile = String(req.query.profile || '');
  const lib = db.domains[a.dev.domain].library;
  if (!lib[profile]) return res.status(404).json({ ok: false });
  res.json({ ok: true, profile, codes: lib[profile] });
});

app.get('/healthz', (req, res) => res.send('ok'));
app.get('/', (req, res) =>
  res.sendFile(path.join(__dirname, 'public', 'index.html')));

startBroker().then(() =>
  app.listen(PORT, () => console.log(`[http] listening on :${PORT}  base ${BASE_URL}`)));
