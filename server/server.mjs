import http from 'node:http';
import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import { fileURLToPath } from 'node:url';

const PORT = Number(process.env.MEDIA_SERVER_PORT || 8096);
const HOST = process.env.MEDIA_SERVER_HOST || '0.0.0.0';
const ROOT = path.resolve(process.env.MEDIA_LIBRARY_PATH || '');
const WEB_ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../web');
const TOKEN = process.env.MEDIA_SERVER_TOKEN || '';
const VIDEO_EXT = new Set(['.mp4','.mkv','.avi','.mov','.m4v','.webm','.mpeg','.mpg','.ts']);
const sessions = new Map();

if (!process.env.MEDIA_LIBRARY_PATH || !fs.existsSync(ROOT) || !fs.statSync(ROOT).isDirectory()) {
  console.error('Configure MEDIA_LIBRARY_PATH avec le chemin du dossier contenant tes films.');
  process.exit(1);
}
if (TOKEN.length < 24) { console.error('MEDIA_SERVER_TOKEN doit contenir au moins 24 caractères.'); process.exit(1); }

let library = [];
function classify(file) {
  const rel = path.relative(ROOT, file);
  return /season|saison|s\\d{1,2}e\\d{1,2}|series|série/i.test(rel) ? 'episode' : 'movie';
}
function scan(dir, found = []) {
  for (const entry of fs.readdirSync(dir, {withFileTypes:true})) {
    const full = path.join(dir, entry.name);
    if (entry.isSymbolicLink()) continue;
    if (entry.isDirectory()) scan(full, found);
    else if (entry.isFile() && VIDEO_EXT.has(path.extname(entry.name).toLowerCase())) {
      const stat = fs.statSync(full);
      const relative = path.relative(ROOT, full).split(path.sep).join('/');
      found.push({id: Buffer.from(relative).toString('base64url'), title: path.basename(entry.name, path.extname(entry.name)).replace(/[._]/g,' '), type: classify(full), extension: path.extname(entry.name).slice(1), size: stat.size, file: full});
    }
  }
  return found;
}
function refresh() { library = scan(ROOT).sort((a,b) => a.title.localeCompare(b.title)); }
function send(res, status, body, headers = {}) {
  res.writeHead(status, {'Content-Type':'application/json; charset=utf-8','Cache-Control':'no-store',...headers});
  res.end(JSON.stringify(body));
}
function cookieSession(req) {
  const raw = req.headers.cookie || '';
  const match = /(?:^|;\\s*)aurel_session=([^;]+)/.exec(raw);
  if (!match) return false;
  const session = sessions.get(match[1]);
  if (!session || session.expires < Date.now()) { sessions.delete(match[1]); return false; }
  session.expires = Date.now() + 7 * 24 * 60 * 60 * 1000;
  return true;
}
function authorized(req) {
  const value = req.headers.authorization || '';
  const supplied = value.startsWith('Bearer ') ? value.slice(7) : '';
  if (supplied) {
    const a = Buffer.from(supplied), b = Buffer.from(TOKEN);
    if (a.length === b.length && crypto.timingSafeEqual(a,b)) return true;
  }
  return cookieSession(req);
}
function readBody(req) {
  return new Promise((resolve, reject) => {
    let data = '';
    req.on('data', chunk => { data += chunk; if (data.length > 4096) reject(new Error('Requête trop volumineuse')); });
    req.on('end', () => resolve(data));
    req.on('error', reject);
  });
}
const mime = {'.html':'text/html; charset=utf-8','.css':'text/css; charset=utf-8','.js':'text/javascript; charset=utf-8','.svg':'image/svg+xml','.ico':'image/x-icon'};
function staticFile(req, res, pathname) {
  const requested = pathname === '/' ? 'index.html' : pathname.slice(1);
  const target = path.resolve(WEB_ROOT, requested);
  if (!target.startsWith(WEB_ROOT + path.sep) || !fs.existsSync(target) || !fs.statSync(target).isFile()) return false;
  res.writeHead(200, {'Content-Type':mime[path.extname(target)] || 'application/octet-stream','Cache-Control':'no-cache','X-Content-Type-Options':'nosniff','X-Frame-Options':'DENY','Referrer-Policy':'same-origin'});
  fs.createReadStream(target).pipe(res);
  return true;
}
const server = http.createServer(async (req,res) => {
  const url = new URL(req.url || '/', 'http://localhost');
  if (url.pathname === '/health') return send(res,200,{status:'ok',name:'AUREL Media Server'});
  if (req.method === 'GET' && !url.pathname.startsWith('/api/')) {
    if (staticFile(req,res,url.pathname)) return;
    return send(res,404,{error:'Page introuvable'});
  }
  if (req.method === 'POST' && url.pathname === '/api/login') {
    try {
      const body = JSON.parse(await readBody(req));
      const supplied = String(body.token || '');
      const a = Buffer.from(supplied), b = Buffer.from(TOKEN);
      if (a.length !== b.length || !crypto.timingSafeEqual(a,b)) return send(res,401,{error:'Clé incorrecte'});
      const id = crypto.randomBytes(32).toString('base64url');
      sessions.set(id,{expires:Date.now() + 7 * 24 * 60 * 60 * 1000});
      const secure = req.headers['x-forwarded-proto'] === 'https' || req.socket.encrypted;
      return send(res,200,{ok:true},{'Set-Cookie':`aurel_session=${id}; HttpOnly; SameSite=Strict; Path=/; Max-Age=604800${secure ? '; Secure' : ''}`});
    } catch { return send(res,400,{error:'Requête invalide'}); }
  }
  if (req.method === 'POST' && url.pathname === '/api/logout') {
    const raw = req.headers.cookie || '';
    const match = /(?:^|;\\s*)aurel_session=([^;]+)/.exec(raw);
    if (match) sessions.delete(match[1]);
    return send(res,200,{ok:true},{'Set-Cookie':'aurel_session=; HttpOnly; SameSite=Strict; Path=/; Max-Age=0'});
  }
  if (!authorized(req)) return send(res,401,{error:'Accès refusé'});
  if (req.method === 'GET' && url.pathname === '/api/library') {
    refresh();
    return send(res,200,{items:library.map(({file,...item})=>item),count:library.length});
  }
  if (req.method === 'POST' && url.pathname === '/api/admin/scan') {
    refresh();
    return send(res,200,{ok:true,count:library.length});
  }
  if (req.method === 'GET' && url.pathname.startsWith('/api/stream/')) {
    let id;
    try { id = decodeURIComponent(url.pathname.slice('/api/stream/'.length)); } catch { return send(res,400,{error:'Identifiant invalide'}); }
    const item = library.find(x => x.id === id);
    if (!item || !fs.existsSync(item.file)) { refresh(); return send(res,404,{error:'Vidéo introuvable'}); }
    const stat = fs.statSync(item.file);
    const ext = path.extname(item.file).toLowerCase();
    const types = {'.mp4':'video/mp4','.m4v':'video/mp4','.mkv':'video/x-matroska','.webm':'video/webm','.mov':'video/quicktime','.avi':'video/x-msvideo','.ts':'video/mp2t','.mpeg':'video/mpeg','.mpg':'video/mpeg'};
    const range = req.headers.range;
    const headers = {'Content-Type':types[ext] || 'application/octet-stream','Accept-Ranges':'bytes','Cache-Control':'no-store','X-Content-Type-Options':'nosniff'};
    if (range) {
      const match = /^bytes=(\\d*)-(\\d*)$/.exec(range);
      if (!match) { res.writeHead(416,{'Content-Range':`bytes */${stat.size}`}); return res.end(); }
      const start = match[1] ? Number(match[1]) : 0;
      const end = match[2] ? Math.min(Number(match[2]),stat.size-1) : stat.size-1;
      if (start > end || start >= stat.size) { res.writeHead(416,{'Content-Range':`bytes */${stat.size}`}); return res.end(); }
      res.writeHead(206,{...headers,'Content-Length':end-start+1,'Content-Range':`bytes ${start}-${end}/${stat.size}`});
      fs.createReadStream(item.file,{start,end}).pipe(res);
    } else {
      res.writeHead(200,{...headers,'Content-Length':stat.size});
      fs.createReadStream(item.file).pipe(res);
    }
    return;
  }
  send(res,404,{error:'Route inconnue'});
});
refresh();
server.listen(PORT,HOST,() => {
  console.log('\\nAUREL MEDIA SERVER est démarré.');
  console.log(`Bibliothèque : ${ROOT}`);
  console.log(`Vidéos trouvées : ${library.length}`);
  console.log(`Interface : http://ADRESSE-IP-DE-CE-PC:${PORT}`);
  console.log('Clé d’accès : ' + TOKEN);
  console.log('Garde cette clé privée. Ctrl+C pour arrêter le serveur.\\n');
});
