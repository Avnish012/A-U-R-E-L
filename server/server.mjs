import http from 'node:http';
import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';

const PORT = Number(process.env.MEDIA_SERVER_PORT || 8096);
const HOST = process.env.MEDIA_SERVER_HOST || '0.0.0.0';
const ROOT = path.resolve(process.env.MEDIA_LIBRARY_PATH || '');
const TOKEN = process.env.MEDIA_SERVER_TOKEN || '';
const VIDEO_EXT = new Set(['.mp4','.mkv','.avi','.mov','.m4v','.webm','.mpeg','.mpg','.ts']);
if (!process.env.MEDIA_LIBRARY_PATH || !fs.existsSync(ROOT) || !fs.statSync(ROOT).isDirectory()) {
  console.error('Configure MEDIA_LIBRARY_PATH avec le chemin du dossier contenant tes films.');
  process.exit(1);
}
if (TOKEN.length < 24) { console.error('MEDIA_SERVER_TOKEN doit contenir au moins 24 caractères.'); process.exit(1); }

let library = [];
function classify(file) {
  const rel = path.relative(ROOT, file);
  return /season|saison|s\d{1,2}e\d{1,2}|\bseries\b|\bsérie/i.test(rel) ? 'episode' : 'movie';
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
function send(res, status, body) { res.writeHead(status, {'Content-Type':'application/json; charset=utf-8','Cache-Control':'no-store'}); res.end(JSON.stringify(body)); }
function authorized(req) {
  const value = req.headers.authorization || '';
  const supplied = value.startsWith('Bearer ') ? value.slice(7) : '';
  const a = Buffer.from(supplied), b = Buffer.from(TOKEN);
  return a.length === b.length && crypto.timingSafeEqual(a,b);
}
const server = http.createServer((req,res) => {
  if (req.url === '/health') return send(res,200,{status:'ok',name:'AUREL Media Server'});
  if (!authorized(req)) return send(res,401,{error:'Accès refusé'});
  if (req.method === 'GET' && req.url === '/api/library') {
    refresh();
    return send(res,200,{items:library.map(({file,...item})=>item),count:library.length});
  }
  if (req.method === 'GET' && req.url?.startsWith('/api/stream/')) {
    let id;
    try { id = decodeURIComponent(req.url.slice('/api/stream/'.length).split('?')[0]); } catch { return send(res,400,{error:'Identifiant invalide'}); }
    const item = library.find(x => x.id === id);
    if (!item || !fs.existsSync(item.file)) { refresh(); return send(res,404,{error:'Vidéo introuvable'}); }
    const stat = fs.statSync(item.file);
    const ext = path.extname(item.file).toLowerCase();
    const types = {'.mp4':'video/mp4','.m4v':'video/mp4','.mkv':'video/x-matroska','.webm':'video/webm','.mov':'video/quicktime','.avi':'video/x-msvideo','.ts':'video/mp2t','.mpeg':'video/mpeg','.mpg':'video/mpeg'};
    const range = req.headers.range;
    const headers = {'Content-Type':types[ext] || 'application/octet-stream','Accept-Ranges':'bytes','Cache-Control':'no-store'};
    if (range) {
      const match = /^bytes=(\d*)-(\d*)$/.exec(range);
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
  console.log('\nAUREL MEDIA SERVER est démarré.');
  console.log(`Bibliothèque : ${ROOT}`);
  console.log(`Vidéos trouvées : ${library.length}`);
  console.log(`Port : ${PORT}`);
  console.log('Adresse locale : http://ADRESSE-IP-DE-CE-PC:' + PORT);
  console.log('Clé d’accès : ' + TOKEN);
  console.log('Garde cette clé privée. Ctrl+C pour arrêter le serveur.\n');
});
