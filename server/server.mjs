import http from "node:http";
import fs from "node:fs/promises";
import path from "node:path";
import { fileURLToPath } from "node:url";
import crypto from "node:crypto";

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const WEB_ROOT = path.join(ROOT, "web");
const DATA_ROOT = path.join(ROOT, "data");
const LIBRARIES_FILE = path.join(DATA_ROOT, "libraries.json");
const HOST = process.env.AUREL_HOST || "0.0.0.0";
const PORT = Number(process.env.PORT || process.env.AUREL_PORT || 8096);

const MIME = {
  ".html": "text/html; charset=utf-8",
  ".css": "text/css; charset=utf-8",
  ".js": "text/javascript; charset=utf-8",
  ".json": "application/json; charset=utf-8",
  ".svg": "image/svg+xml"
};

async function ensureData() {
  await fs.mkdir(DATA_ROOT, { recursive: true });
  try { await fs.access(LIBRARIES_FILE); }
  catch { await fs.writeFile(LIBRARIES_FILE, "[]\n", "utf8"); }
}

async function readLibraries() {
  await ensureData();
  return JSON.parse(await fs.readFile(LIBRARIES_FILE, "utf8"));
}

async function writeLibraries(items) {
  await fs.writeFile(LIBRARIES_FILE, JSON.stringify(items, null, 2) + "\n", "utf8");
}

function send(res, status, data) {
  res.writeHead(status, {
    "Content-Type": "application/json; charset=utf-8",
    "Cache-Control": "no-store",
    "X-Content-Type-Options": "nosniff"
  });
  res.end(JSON.stringify(data));
}

async function readBody(req) {
  let raw = "";
  for await (const chunk of req) {
    raw += chunk;
    if (raw.length > 32_000) throw new Error("Requête trop volumineuse.");
  }
  return raw ? JSON.parse(raw) : {};
}

async function handleApi(req, res, url) {
  if (req.method === "GET" && url.pathname === "/api/health") {
    return send(res, 200, { ok: true, name: "AUREL Media", version: "0.1.0" });
  }

  if (req.method === "GET" && url.pathname === "/api/libraries") {
    return send(res, 200, { libraries: await readLibraries() });
  }

  if (req.method === "POST" && url.pathname === "/api/libraries") {
    const body = await readBody(req);
    const name = String(body.name || "").trim();
    const type = String(body.type || "").trim().toLowerCase();
    const folderPath = String(body.path || "").trim();

    if (!name || name.length > 60) return send(res, 400, { error: "Le nom est obligatoire (60 caractères maximum)." });
    if (!["movies", "shows", "music", "photos", "other"].includes(type)) return send(res, 400, { error: "Type de bibliothèque invalide." });
    if (!folderPath) return send(res, 400, { error: "Indique le chemin du dossier sur cet ordinateur." });

    let resolved;
    try {
      resolved = path.resolve(folderPath);
      const stat = await fs.stat(resolved);
      if (!stat.isDirectory()) return send(res, 400, { error: "Le chemin indiqué n'est pas un dossier." });
    } catch {
      return send(res, 400, { error: "Dossier introuvable. Vérifie le chemin sur le PC qui héberge AUREL." });
    }

    const libraries = await readLibraries();
    if (libraries.some(item => item.path.toLowerCase() === resolved.toLowerCase())) {
      return send(res, 409, { error: "Ce dossier est déjà associé à une bibliothèque." });
    }

    const library = {
      id: crypto.randomUUID(),
      name,
      type,
      path: resolved,
      createdAt: new Date().toISOString()
    };
    libraries.push(library);
    await writeLibraries(libraries);
    return send(res, 201, { library });
  }

  if (req.method === "DELETE" && url.pathname.startsWith("/api/libraries/")) {
    const id = decodeURIComponent(url.pathname.slice("/api/libraries/".length));
    const libraries = await readLibraries();
    const next = libraries.filter(item => item.id !== id);
    if (next.length === libraries.length) return send(res, 404, { error: "Bibliothèque introuvable." });
    await writeLibraries(next);
    return send(res, 200, { ok: true, message: "Bibliothèque retirée. Les fichiers du dossier n'ont pas été supprimés." });
  }

  return send(res, 404, { error: "Route API introuvable." });
}

async function serveStatic(req, res, url) {
  let pathname = decodeURIComponent(url.pathname);
  if (pathname === "/") pathname = "/index.html";
  const filePath = path.resolve(WEB_ROOT, "." + pathname);
  if (!filePath.startsWith(WEB_ROOT + path.sep) && filePath !== path.join(WEB_ROOT, "index.html")) {
    res.writeHead(403); return res.end("Forbidden");
  }
  try {
    const content = await fs.readFile(filePath);
    res.writeHead(200, {
      "Content-Type": MIME[path.extname(filePath).toLowerCase()] || "application/octet-stream",
      "X-Content-Type-Options": "nosniff"
    });
    res.end(content);
  } catch {
    res.writeHead(404, { "Content-Type": "text/plain; charset=utf-8" });
    res.end("Page introuvable");
  }
}

const server = http.createServer(async (req, res) => {
  try {
    const url = new URL(req.url, `http://${req.headers.host || "localhost"}`);
    if (url.pathname.startsWith("/api/")) await handleApi(req, res, url);
    else await serveStatic(req, res, url);
  } catch (error) {
    console.error(error);
    if (!res.headersSent) send(res, 500, { error: "Erreur interne du serveur." });
    else res.end();
  }
});

await ensureData();
server.listen(PORT, HOST, () => {
  console.log("");
  console.log("  AUREL Media est démarré.");
  console.log(`  Sur ce PC : http://localhost:${PORT}`);
  console.log(`  Réseau local : http://ADRESSE-IP-DU-PC:${PORT}`);
  console.log("  Arrêt : Ctrl + C");
  console.log("");
});
