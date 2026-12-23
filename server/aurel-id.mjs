import fs from "node:fs/promises";
import path from "node:path";
import crypto from "node:crypto";
import { promisify } from "node:util";

const scrypt = promisify(crypto.scrypt);
const TOKEN_TTL = 30 * 24 * 60 * 60 * 1000;
const PAIR_TTL = 5 * 60 * 1000;
const MAX_ATTEMPTS = 8;
const WINDOW = 15 * 60 * 1000;

export function createAurelId(dataDir, isLocalAdmin) {
  const file = path.join(dataDir, "aurel-id.json");
  const attempts = new Map();
  let db = { account: null, sessions: [], pairings: [] };
  let writeQueue = Promise.resolve();
  let setupInProgress = false;

  async function load() {
    try {
      const parsed = JSON.parse(await fs.readFile(file, "utf8"));
      db = { account: parsed.account || null, sessions: Array.isArray(parsed.sessions) ? parsed.sessions : [], pairings: Array.isArray(parsed.pairings) ? parsed.pairings : [] };
    } catch (error) {
      if (error.code !== "ENOENT") throw error;
      await persist();
    }
    await prune();
  }
  async function persist() {
    const snapshot = JSON.stringify(db, null, 2) + "\n";
    writeQueue = writeQueue.catch(() => {}).then(async () => {
      const tmp = file + ".tmp";
      await fs.writeFile(tmp, snapshot, { mode: 0o600 });
      await fs.rename(tmp, file);
    });
    return writeQueue;
  }
  async function prune() {
    const now = Date.now();
    db.sessions = db.sessions.filter(x => x.expiresAt > now);
    db.pairings = db.pairings.filter(x => x.expiresAt > now && !x.used);
    await persist();
  }
  function rateLimit(req, key) {
    const ip = req.socket.remoteAddress || "unknown";
    const id = ip + "|" + key;
    const now = Date.now();
    const item = attempts.get(id) || { count: 0, since: now };
    if (now - item.since > WINDOW) { item.count = 0; item.since = now; }
    item.count++;
    attempts.set(id, item);
    return item.count <= MAX_ATTEMPTS;
  }
  function tokenHash(token) { return crypto.createHash("sha256").update(token).digest("hex"); }
  function publicAccount() { return db.account ? { username: db.account.username, createdAt: db.account.createdAt } : null; }
  function issueSession(deviceName, deviceType) {
    const token = crypto.randomBytes(32).toString("base64url");
    const now = Date.now();
    const deviceId = crypto.randomUUID();
    db.sessions.push({ id: crypto.randomUUID(), deviceId, deviceName: String(deviceName || "Appareil AUREL").slice(0, 80), deviceType: String(deviceType || "unknown").slice(0, 30), tokenHash: tokenHash(token), createdAt: now, lastSeenAt: now, expiresAt: now + TOKEN_TTL });
    return { token, deviceId, expiresAt: new Date(now + TOKEN_TTL).toISOString() };
  }
  async function authenticate(req) {
    const bearer = /^Bearer\s+([A-Za-z0-9_-]{30,})$/i.exec(req.headers.authorization || "");
    const cookie = /(?:^|;\s*)aurel_session=([A-Za-z0-9_-]{30,})(?:;|$)/.exec(req.headers.cookie || "");
    const token = bearer?.[1] || cookie?.[1];
    if (!token) return null;
    const hash = tokenHash(token);
    const session = db.sessions.find(x => x.tokenHash === hash && x.expiresAt > Date.now());
    if (!session) return null;
    session.lastSeenAt = Date.now();
    return { username: db.account?.username, deviceId: session.deviceId, sessionId: session.id };
  }
  async function route(req, res, url) {
    const send = (status, value) => { res.writeHead(status, { "Content-Type": "application/json; charset=utf-8", "Cache-Control": "no-store", "X-Content-Type-Options": "nosniff" }); res.end(JSON.stringify(value)); };
    const readBody = async () => {
      let raw = "";
      for await (const chunk of req) { raw += chunk; if (raw.length > 8192) throw Error("Requête trop volumineuse."); }
      return raw ? JSON.parse(raw) : {};
    };
    const method = req.method, route = url.pathname;
    if (method === "GET" && route === "/api/auth/status") return send(200, { configured: !!db.account, account: publicAccount() });
    if (method === "POST" && route === "/api/auth/setup") {
      if (!isLocalAdmin(req)) return send(403, { error: "La création initiale doit être faite sur le PC serveur." });
      if (db.account || setupInProgress) return send(409, { error: "AUREL ID est déjà configuré ou en cours de configuration." });
      setupInProgress = true;
      try {
        const b = await readBody(), username = String(b.username || "").trim(), password = String(b.password || "");
        if (!/^[a-zA-Z0-9_.-]{3,32}$/.test(username)) return send(400, { error: "Identifiant invalide (3 à 32 caractères)." });
        if (password.length < 12 || password.length > 200) return send(400, { error: "Le mot de passe doit contenir au moins 12 caractères." });
        const salt = crypto.randomBytes(16).toString("hex");
        const hash = await scrypt(password, Buffer.from(salt, "hex"), 64);
        db.account = { username, salt, passwordHash: hash.toString("hex"), createdAt: new Date().toISOString() };
        const session = issueSession("PC serveur", "server");
        await persist();
        res.setHeader?.("Set-Cookie", `aurel_session=${session.token}; Path=/; HttpOnly; SameSite=Lax; Max-Age=${Math.floor(TOKEN_TTL / 1000)}`);
        return send(201, { ok: true, account: publicAccount(), ...session });
      } finally {
        setupInProgress = false;
      }
    }
    if (method === "POST" && route === "/api/auth/login") {
      if (!rateLimit(req, "login")) return send(429, { error: "Trop de tentatives. Réessayez dans 15 minutes." });
      const b = await readBody(), username = String(b.username || "").trim(), password = String(b.password || "");
      if (!db.account || username.toLowerCase() !== db.account.username.toLowerCase()) return send(401, { error: "Identifiant ou mot de passe incorrect." });
      const hash = await scrypt(password, Buffer.from(db.account.salt, "hex"), 64);
      const expected = Buffer.from(db.account.passwordHash, "hex");
      if (hash.length !== expected.length || !crypto.timingSafeEqual(hash, expected)) return send(401, { error: "Identifiant ou mot de passe incorrect." });
      const session = issueSession(b.deviceName, b.deviceType);
      await persist();
      if (b.deviceType === "web" || b.deviceType === "browser") res.setHeader?.("Set-Cookie", `aurel_session=${session.token}; Path=/; HttpOnly; SameSite=Lax; Max-Age=${Math.floor(TOKEN_TTL / 1000)}`);
      return send(200, { ok: true, account: publicAccount(), ...session });
    }
    if (method === "POST" && route === "/api/auth/pair/claim") {
      if (!rateLimit(req, "pair")) return send(429, { error: "Trop de tentatives de jumelage. Réessayez plus tard." });
      const b = await readBody(), code = String(b.code || "").replace(/\D/g, "");
      const pairing = db.pairings.find(x => x.codeHash === tokenHash(code) && x.expiresAt > Date.now() && !x.used);
      if (!pairing) return send(401, { error: "Code invalide ou expiré. Générez un nouveau code depuis un appareil connecté." });
      pairing.used = true;
      const session = issueSession(b.deviceName || "Téléviseur AUREL", b.deviceType || "android-tv");
      await persist();
      return send(200, { ok: true, account: publicAccount(), ...session });
    }
    const user = await authenticate(req);
    if (method === "GET" && route === "/api/auth/me") return user ? send(200, { account: publicAccount(), deviceId: user.deviceId }) : send(401, { error: "Connexion requise." });
    if (!user) return send(401, { error: "Connexion AUREL ID requise." });
    if (method === "POST" && route === "/api/auth/logout") {
      db.sessions = db.sessions.filter(x => x.id !== user.sessionId);
      await persist(); res.setHeader?.("Set-Cookie", "aurel_session=; Path=/; HttpOnly; SameSite=Lax; Max-Age=0"); return send(200, { ok: true });
    }
    if (method === "POST" && route === "/api/auth/pair/create") {
      const code = String(crypto.randomInt(0, 1000000)).padStart(6, "0");
      const expiresAt = Date.now() + PAIR_TTL;
      db.pairings.push({ codeHash: tokenHash(code), createdBy: user.deviceId, createdAt: Date.now(), expiresAt, used: false });
      await persist();
      return send(201, { code, expiresAt: new Date(expiresAt).toISOString(), expiresInSeconds: 300 });
    }
    if (method === "GET" && route === "/api/auth/devices") {
      return send(200, { devices: db.sessions.map(x => ({ deviceId: x.deviceId, name: x.deviceName, type: x.deviceType, createdAt: new Date(x.createdAt).toISOString(), lastSeenAt: new Date(x.lastSeenAt).toISOString(), current: x.id === user.sessionId })) });
    }
    if (method === "DELETE" && route.startsWith("/api/auth/devices/")) {
      const id = decodeURIComponent(route.slice("/api/auth/devices/".length));
      const before = db.sessions.length;
      db.sessions = db.sessions.filter(x => x.deviceId !== id);
      if (before === db.sessions.length) return send(404, { error: "Appareil introuvable." });
      await persist(); return send(200, { ok: true });
    }
    return send(404, { error: "Route AUREL ID introuvable." });
  }
  return { load, route, authenticate, isConfigured: () => !!db.account };
}
