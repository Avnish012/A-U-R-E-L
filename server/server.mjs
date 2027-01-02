import http from "node:http";import fs from "node:fs/promises";import path from "node:path";import {createReadStream,constants as fsConstants} from "node:fs";import {fileURLToPath} from "node:url";import os from "node:os";import crypto from "node:crypto";import {createAurelId} from "./aurel-id.mjs";import {execFile} from "node:child_process";import {promisify} from "node:util";
const ROOT=path.resolve(path.dirname(fileURLToPath(import.meta.url)),".."),WEB=path.join(ROOT,"web"),DEFAULT_DATA_ROOT=process.platform==="win32"?path.join(process.env.LOCALAPPDATA||path.join(os.homedir(),"AppData","Local"),"AUREL Media"):path.join(process.env.XDG_DATA_HOME||path.join(os.homedir(),".local","share"),"aurel-media"),DATA=path.resolve(process.env.AUREL_DATA_DIR||path.join(DEFAULT_DATA_ROOT,"data")),LEGACY_DATA=path.join(ROOT,"data"),DB=path.join(DATA,"libraries.json"),TMDB_DB=path.join(DATA,"tmdb.json"),HOST=process.env.AUREL_HOST||"0.0.0.0",PORT=Number(process.env.PORT||process.env.AUREL_PORT||8096);
const TYPES={movies:[".mp4",".m4v",".mkv",".avi",".mov",".webm",".mpg",".mpeg"],shows:[".mp4",".m4v",".mkv",".avi",".mov",".webm",".mpg",".mpeg"],music:[".mp3",".m4a",".aac",".flac",".ogg",".opus",".wav"],photos:[".jpg",".jpeg",".png",".webp",".gif",".avif",".bmp"],other:[".mp4",".m4v",".mkv",".avi",".mov",".webm",".mp3",".m4a",".flac",".ogg",".jpg",".jpeg",".png",".webp"]};
const MIME={".html":"text/html; charset=utf-8",".css":"text/css; charset=utf-8",".js":"text/javascript; charset=utf-8",".json":"application/json; charset=utf-8",".mp4":"video/mp4",".m4v":"video/mp4",".mkv":"video/x-matroska",".avi":"video/x-msvideo",".mov":"video/quicktime",".webm":"video/webm",".mp3":"audio/mpeg",".m4a":"audio/mp4",".aac":"audio/aac",".flac":"audio/flac",".ogg":"audio/ogg",".opus":"audio/ogg",".wav":"audio/wav",".jpg":"image/jpeg",".jpeg":"image/jpeg",".png":"image/png",".webp":"image/webp",".gif":"image/gif",".avif":"image/avif",".bmp":"image/bmp",".svg":"image/svg+xml"};
async function copyMissing(source,target){let stat;try{stat=await fs.lstat(source)}catch(error){if(error.code==="ENOENT")return;if(error.code==="ELOOP")return;throw error}if(stat.isSymbolicLink())return;if(stat.isDirectory()){await fs.mkdir(target,{recursive:true});for(const name of await fs.readdir(source))await copyMissing(path.join(source,name),path.join(target,name));return}if(stat.isFile()){await fs.mkdir(path.dirname(target),{recursive:true});try{await fs.copyFile(source,target,fsConstants.COPYFILE_EXCL)}catch(error){if(error.code!=="EEXIST")throw error}}}
async function migrateLegacyData(){if(path.resolve(LEGACY_DATA)===path.resolve(DATA))return;const marker=path.join(DATA,".legacy-migration-complete");try{await fs.access(marker);return}catch{}try{await fs.access(LEGACY_DATA);await copyMissing(LEGACY_DATA,DATA);console.log("AUREL : migration des anciennes données terminée vers",DATA)}catch(error){if(error.code!=="ENOENT")throw error}await fs.writeFile(marker,new Date().toISOString()+"\n")}
async function ensure(){await fs.mkdir(DATA,{recursive:true});await migrateLegacyData();try{await fs.access(DB)}catch{await fs.writeFile(DB,"[]\n")}}
async function readTmdb(){try{return JSON.parse(await fs.readFile(TMDB_DB,"utf8"))}catch{return {token:""}}}
function localAdmin(req){const ip=req.socket.remoteAddress||"";return ["127.0.0.1","::1","::ffff:127.0.0.1"].includes(ip)}
const aurelId=createAurelId(DATA,localAdmin);
async function libs(){await ensure();return JSON.parse(await fs.readFile(DB,"utf8"))}
async function save(x){await fs.writeFile(DB,JSON.stringify(x,null,2)+"\n")}
function json(res,s,obj){res.writeHead(s,{"Content-Type":"application/json; charset=utf-8","Cache-Control":"no-store","X-Content-Type-Options":"nosniff"});res.end(JSON.stringify(obj))}
async function body(req){let s="";for await(const c of req){s+=c;if(s.length>32000)throw Error("Requête trop volumineuse.")}return s?JSON.parse(s):{}}
const LIBRARY_SCAN_CACHE=new Map(),LIBRARY_SCAN_TTL=15000,LIBRARY_SCAN_MAX=40;
async function scan(root,type){
 const key=path.resolve(root)+"|"+type,now=Date.now(),cached=LIBRARY_SCAN_CACHE.get(key);
 if(cached?.items&&cached.expiresAt>now)return cached.items;
 if(cached?.pending)return cached.pending;
 const entry=cached||{};const pending=(async()=>{
  const ok=new Set(TYPES[type]||TYPES.other),q=[root],out=[];
  while(q.length&&out.length<3000){
   const dir=q.shift();let es=[];
   try{es=await fs.readdir(dir,{withFileTypes:true})}catch{}
   for(const e of es){
    if(e.name.startsWith(".")||["$RECYCLE.BIN","System Volume Information"].includes(e.name)||e.isSymbolicLink())continue;
    const f=path.join(dir,e.name);
    if(e.isDirectory()){q.push(f);continue}
    if(!e.isFile()||!ok.has(path.extname(e.name).toLowerCase()))continue;
    try{const st=await fs.stat(f),rel=path.relative(root,f).split(path.sep).join("/");out.push({id:rel,name:path.basename(e.name,path.extname(e.name)),fileName:e.name,relativePath:rel,extension:path.extname(e.name).toLowerCase(),size:st.size,modifiedAt:st.mtime.toISOString()})}catch{}
    if(out.length>=3000)break
   }
  }
  return out.sort((a,b)=>a.name.localeCompare(b.name,"fr",{sensitivity:"base"}))
 })();
 entry.pending=pending;LIBRARY_SCAN_CACHE.set(key,entry);
 try{
  const items=await pending;entry.items=items;entry.expiresAt=Date.now()+LIBRARY_SCAN_TTL;return items
 }finally{
  delete entry.pending;
  while(LIBRARY_SCAN_CACHE.size>LIBRARY_SCAN_MAX)LIBRARY_SCAN_CACHE.delete(LIBRARY_SCAN_CACHE.keys().next().value)
 }
}
async function stream(req,res,lib,relative){const root=path.resolve(lib.path),file=path.resolve(root,relative);if(file!==root&&!file.startsWith(root+path.sep))return json(res,403,{error:"Chemin interdit."});let st;try{st=await fs.stat(file)}catch{return json(res,404,{error:"Fichier introuvable."})}if(!st.isFile())return json(res,404,{error:"Fichier introuvable."});const h={"Content-Type":MIME[path.extname(file).toLowerCase()]||"application/octet-stream","Accept-Ranges":"bytes","Cache-Control":"no-store"};if(req.headers.range){const m=/^bytes=(\d*)-(\d*)$/.exec(req.headers.range);if(!m)return res.writeHead(416).end();let a=m[1]?+m[1]:0,b=m[2]?+m[2]:st.size-1;if(!m[1]&&m[2])a=Math.max(0,st.size-(+m[2]));b=Math.min(b,st.size-1);if(a>b||a>=st.size){res.writeHead(416,{"Content-Range":`bytes */${st.size}`});return res.end()}res.writeHead(206,{...h,"Content-Length":b-a+1,"Content-Range":`bytes ${a}-${b}/${st.size}`});return createReadStream(file,{start:a,end:b}).pipe(res)}res.writeHead(200,{...h,"Content-Length":st.size});createReadStream(file).pipe(res)}

function chooseTrailer(videos){const trailers=(videos||[]).filter(x=>x.site==="YouTube"&&x.type==="Trailer"&&x.key);const preferred=trailers.find(x=>x.iso_639_1==="fr")||trailers.find(x=>x.iso_639_1==="en")||trailers.find(x=>!x.iso_639_1);return (preferred||trailers[0])?.key||""}

async function tmdbMetadata(type,title,year){
 const cfg=await readTmdb();if(!cfg.token)throw Error("TMDB n'est pas configuré. Ouvrez Administration.");
 const cacheFile=path.join(DATA,"tmdb-cache.json");let cache={};try{cache=JSON.parse(await fs.readFile(cacheFile,"utf8"))}catch{}
 const key=[type,title.toLocaleLowerCase("fr"),year||""].join("|");if(cache[key]&&cache[key].imageStrategyVersion===3&&Object.hasOwn(cache[key],"posterCandidates")&&Object.hasOwn(cache[key],"backdropCandidates")&&cache[key].castDetails&&cache[key].directors&&cache[key].recommendations&&Object.hasOwn(cache[key],"trailer"))return cache[key];
 const endpoint=type==="tv"?"tv":"movie",params=new URLSearchParams({query:title,language:"fr-FR",include_adult:"false"});if(year)params.set(type==="tv"?"first_air_date_year":"year",year);
 const headers={Authorization:"Bearer "+cfg.token,Accept:"application/json"};
 async function request(url){const r=await fetch(url,{headers,signal:AbortSignal.timeout(15000)});if(!r.ok)throw Error("TMDB a répondu "+r.status);return r.json()}
 let results=(await request("https://api.themoviedb.org/3/search/"+endpoint+"?"+params)).results||[];
 if(!results.length){params.delete(type==="tv"?"first_air_date_year":"year");results=(await request("https://api.themoviedb.org/3/search/"+endpoint+"?"+params)).results||[]}
 if(!results.length)return null;
 const normalize=v=>String(v||"").normalize("NFD").replace(/[\u0300-\u036f]/g,"").toLocaleLowerCase("fr").replace(/[^a-z0-9]+/g," ").trim(),wanted=normalize(title),nameOf=x=>type==="tv"?(x.name||x.original_name):(x.title||x.original_title);
 results.sort((a,b)=>{const score=x=>{const n=normalize(nameOf(x)),date=type==="tv"?x.first_air_date:x.release_date,yr=String(date||"").slice(0,4);return (n===wanted?100:n.startsWith(wanted)||wanted.startsWith(n)?55:n.includes(wanted)||wanted.includes(n)?30:0)+(year&&yr===year?18:0)+(x.poster_path?3:0)+(x.backdrop_path?2:0)};return score(b)-score(a)});
 const chosen=results[0],id=chosen.id,detailParams=new URLSearchParams({language:"fr-FR",append_to_response:"credits,recommendations,images,videos",include_image_language:"fr,en,null",include_video_language:"fr,en,null"}),details=await request("https://api.themoviedb.org/3/"+endpoint+"/"+id+"?"+detailParams.toString());
 const languageRank=x=>x.iso_639_1==="fr"?0:x.iso_639_1==="en"?1:!x.iso_639_1?2:3;
 const imagePaths=(list,primary)=>[...new Set([primary,...(list||[]).slice().sort((a,b)=>languageRank(a)-languageRank(b)||(Number(b.vote_average)||0)-(Number(a.vote_average)||0)||(Number(b.vote_count)||0)-(Number(a.vote_count)||0)).map(x=>x.file_path)].filter(Boolean))];
 const posterCandidates=imagePaths(details.images?.posters,details.poster_path).map(p=>"https://image.tmdb.org/t/p/w500"+p),backdropCandidates=imagePaths(details.images?.backdrops,details.backdrop_path).map(p=>"https://image.tmdb.org/t/p/w1280"+p);
 if(!posterCandidates.length&&chosen.poster_path)posterCandidates.push("https://image.tmdb.org/t/p/w500"+chosen.poster_path);
 if(!backdropCandidates.length&&chosen.backdrop_path)backdropCandidates.push("https://image.tmdb.org/t/p/w1280"+chosen.backdrop_path);
 const logos=details.images?.logos||[],logo=(logos.find(x=>x.iso_639_1==="fr")||logos.find(x=>x.iso_639_1==="en")||logos.find(x=>!x.iso_639_1)||logos[0]);const result={id,type,logo:logo?.file_path?"https://image.tmdb.org/t/p/w500"+logo.file_path:"",title:type==="tv"?(details.name||chosen.name):(details.title||chosen.title),originalTitle:type==="tv"?details.original_name:details.original_title,year:(type==="tv"?details.first_air_date:details.release_date)||"",overview:details.overview||"",poster:posterCandidates[0]||"",backdrop:backdropCandidates[0]||posterCandidates[0]||"",posterCandidates,backdropCandidates,rating:details.vote_average||0,genres:(details.genres||[]).map(x=>x.name),runtime:details.runtime||null,seasons:details.number_of_seasons||null,episodes:details.number_of_episodes||null,cast:(details.credits?.cast||[]).slice(0,8).map(x=>x.name),castDetails:(details.credits?.cast||[]).slice(0,12).map(x=>({id:x.id,name:x.name,character:x.character||"",profile:x.profile_path?"https://image.tmdb.org/t/p/w185"+x.profile_path:""})),directors:(details.credits?.crew||[]).filter(x=>x.job==="Director").slice(0,8).map(x=>({id:x.id,name:x.name,profile:x.profile_path?"https://image.tmdb.org/t/p/w185"+x.profile_path:""})),recommendations:(details.recommendations?.results||[]).slice(0,12).map(x=>({id:x.id,title:type==="tv"?(x.name||""):(x.title||""),year:(type==="tv"?x.first_air_date:x.release_date)||"",poster:x.poster_path?"https://image.tmdb.org/t/p/w342"+x.poster_path:""})),trailer:chooseTrailer(details.videos?.results||[]),imageStrategyVersion:3,tagline:details.tagline||"",runtime:details.runtime||null,budget:details.budget||0,revenue:details.revenue||0,originalLanguage:details.original_language||"",countries:(details.production_countries||[]).map(x=>x.name),companies:(details.production_companies||[]).slice(0,5).map(x=>x.name),releaseDate:details.release_date||"",status:details.status||""};
 cache[key]=result;await fs.writeFile(cacheFile,JSON.stringify(cache,null,2)+"\n",{mode:0o600});return result
}

async function tmdbDetail(type,id,season,episode){
 const cfg=await readTmdb();if(!cfg.token)throw Error("TMDB n'est pas configuré.");
 const headers={Authorization:"Bearer "+cfg.token,Accept:"application/json"};
 async function request(url){const r=await fetch(url,{headers,signal:AbortSignal.timeout(15000)});if(!r.ok)throw Error("TMDB a répondu "+r.status);return r.json()}
 const base="https://api.themoviedb.org/3/tv/"+id;
 if(type==="season"){const d=await request(base+"/season/"+season+"?language=fr-FR");return {name:d.name,number:d.season_number,overview:d.overview||"",airDate:d.air_date||"",poster:d.poster_path?"https://image.tmdb.org/t/p/w780"+d.poster_path:"",episodeCount:d.episodes?.length||0,episodes:(d.episodes||[]).map(e=>({id:e.id,number:e.episode_number,name:e.name,overview:e.overview||"",still:e.still_path?"https://image.tmdb.org/t/p/w780"+e.still_path:"",airDate:e.air_date||"",runtime:e.runtime||null,guestStars:(e.guest_stars||[]).slice(0,3).map(g=>g.name)}))}}
 if(type==="episode"){const d=await request(base+"/season/"+season+"/episode/"+episode+"?language=fr-FR&append_to_response=credits");return {name:d.name,overview:d.overview||"",still:d.still_path?"https://image.tmdb.org/t/p/w780"+d.still_path:"",airDate:d.air_date||"",runtime:d.runtime||null,directors:(d.crew||[]).filter(x=>x.job==="Director").map(x=>x.name),guestStars:(d.guest_stars||[]).slice(0,10).map(x=>({id:x.id,name:x.name,profile:x.profile_path?"https://image.tmdb.org/t/p/w185"+x.profile_path:""}))}}
 const detailParams=new URLSearchParams({language:"fr-FR",append_to_response:"credits,recommendations,videos",include_video_language:"fr,en,null"});const d=await request(base+"?"+detailParams.toString());
 return {id:d.id,title:d.name,year:d.first_air_date||"",lastAirDate:d.last_air_date||"",overview:d.overview||"",tagline:d.tagline||"",episodeRuntime:(d.episode_run_time||[]).filter(Boolean),originalLanguage:d.original_language||"",countries:(d.production_countries||[]).map(x=>x.name),networks:(d.networks||[]).map(x=>x.name),poster:d.poster_path?"https://image.tmdb.org/t/p/w500"+d.poster_path:"",backdrop:d.backdrop_path?"https://image.tmdb.org/t/p/w1280"+d.backdrop_path:"",rating:d.vote_average||0,genres:(d.genres||[]).map(x=>x.name),status:d.status||"",seasons:(d.seasons||[]).map(x=>({number:x.season_number,name:x.name,overview:x.overview||"",poster:x.poster_path?"https://image.tmdb.org/t/p/w342"+x.poster_path:"",count:x.episode_count})),cast:(d.credits?.cast||[]).slice(0,16).map(x=>({id:x.id,name:x.name,role:x.character||"",profile:x.profile_path?"https://image.tmdb.org/t/p/w185"+x.profile_path:""})),creators:(d.created_by||[]).map(x=>({id:x.id,name:x.name,profile:x.profile_path?"https://image.tmdb.org/t/p/w185"+x.profile_path:""})),recommendations:(d.recommendations?.results||[]).slice(0,12).map(x=>({id:x.id,title:x.name||x.title,year:x.first_air_date||x.release_date||"",poster:x.poster_path?"https://image.tmdb.org/t/p/w342"+x.poster_path:""})),trailer:chooseTrailer(d.videos?.results||[])}
}
async function tmdbPerson(id){
 const cfg=await readTmdb();if(!cfg.token)throw Error("TMDB non configuré.");
 const cacheFile=path.join(DATA,"tmdb-cache.json");let cache={};try{cache=JSON.parse(await fs.readFile(cacheFile,"utf8"))}catch{}
 const key="person|"+id;if(cache[key])return cache[key];
 const headers={Authorization:"Bearer "+cfg.token,Accept:"application/json"};
 async function request(url){const r=await fetch(url,{headers,signal:AbortSignal.timeout(15000)});if(!r.ok)throw Error("TMDB a répondu "+r.status);return r.json()}
 const d=await request("https://api.themoviedb.org/3/person/"+encodeURIComponent(id)+"?language=fr-FR&append_to_response=combined_credits");
 const credits=(d.combined_credits?.cast||[]).filter(x=>x.poster_path||x.title||x.name).sort((a,b)=>(b.popularity||0)-(a.popularity||0)).slice(0,80).map(x=>({id:x.id,type:x.media_type,title:x.title||x.name,year:(x.release_date||x.first_air_date||"").slice(0,4),character:x.character||"",poster:x.poster_path?"https://image.tmdb.org/t/p/w342"+x.poster_path:"",overview:x.overview||""}));
 const result={id:d.id,name:d.name,biography:d.biography||"",birthday:d.birthday||"",place:d.place_of_birth||"",knownFor:d.known_for_department||"",profile:d.profile_path?"https://image.tmdb.org/t/p/w500"+d.profile_path:"",credits};
 cache[key]=result;await fs.writeFile(cacheFile,JSON.stringify(cache,null,2)+"\n",{mode:0o600});return result
}


const execFileAsync=promisify(execFile);
function nativeInspectorPath(){
 const candidates=[process.env.AUREL_MEDIA_INSPECTOR,
  path.join(ROOT,"native-media","build","Release","aurel-media-inspect.exe"),
  path.join(ROOT,"native-media","build","aurel-media-inspect.exe"),
  path.join(ROOT,"native-media","build","Release","aurel-media-inspect"),
  path.join(ROOT,"native-media","build","aurel-media-inspect"),
  path.join(ROOT,"native-media","aurel-media-inspect.exe"),
  path.join(ROOT,"native-media","aurel-media-inspect")].filter(Boolean);
 return candidates.find(p=>{try{return requireAccessSync(p)}catch{return false}})||"";
}
import {accessSync as requireAccessSync} from "node:fs";
async function inspectWithNativeEngine(file){
 const executable=nativeInspectorPath();
 if(!executable)throw Object.assign(new Error("Le binaire AUREL Native Media Engine est introuvable. La compilation native doit être incluse dans cette installation."),{code:"ENGINE_MISSING"});
 const {stdout}=await execFileAsync(executable,["--json",file],{timeout:30000,maxBuffer:2*1024*1024,windowsHide:true});
 const result=JSON.parse(stdout);
 if(!result||typeof result!=="object"||!Array.isArray(result.tracks))throw Error("Réponse JSON invalide du moteur natif AUREL.");
 return result;
}
\nconst PROGRESS_DB=path.join(DATA,"playback.json");
const PREVIEW_CACHE=new Map();
const PREVIEW_MAX_ACTIVE=2,PREVIEW_TIMEOUT_MS=15000,PREVIEW_MAX_BYTES=2*1024*1024;
let previewActive=0;
async function readProgress(){try{return JSON.parse(await fs.readFile(PROGRESS_DB,"utf8"))}catch{return {}}}
async function mediaPath(u){const l=(await libs()).find(x=>x.id===u.searchParams.get("library"));if(!l)throw Error("Bibliothèque introuvable.");const rel=u.searchParams.get("file")||"",root=path.resolve(l.path),file=path.resolve(root,rel);if(!rel||rel.includes("\0")||(file!==root&&!file.startsWith(root+path.sep)))throw Error("Chemin de fichier invalide.");const st=await fs.stat(file);if(!st.isFile())throw Error("Fichier introuvable.");return {library:l,file,relative:rel}}
function subtitleVtt(s){if(/^WEBVTT/m.test(s))return s;return "WEBVTT\n\n"+s.replace(/\r/g,"").replace(/(\d{2}:\d{2}:\d{2}),(\d{3})/g,"$1.$2").replace(/^\d+\s*$/gm,"").trim()+"\n"}

async function api(req,res,u){if(u.pathname.startsWith("/api/auth/"))return aurelId.route(req,res,u);if(req.method==="GET"&&u.pathname==="/api/health")return json(res,200,{ok:true,name:"AUREL Media",version:"1.4.1"});
if(!localAdmin(req)){const identity=await aurelId.authenticate(req);if(!identity)return json(res,401,{error:"Connexion AUREL ID requise pour accéder à la médiathèque."})}
if(u.pathname==="/api/tmdb"&&req.method==="GET"){const cfg=await readTmdb();return json(res,200,{configured:!!cfg.token,masked:cfg.token?"••••••••"+cfg.token.slice(-6):""})}
if(u.pathname==="/api/tmdb"&&req.method==="POST"){if(!localAdmin(req))return json(res,403,{error:"Pour protéger la configuration, ouvrez l’administration sur le PC serveur avec http://localhost:8096/admin.html."});const b=await body(req),token=String(b.token||"").trim();if(token.length<40||token.length>1000)return json(res,400,{error:"Collez le Read Access Token TMDB (v4), pas la clé API v3."});let check;try{check=await fetch("https://api.themoviedb.org/3/configuration",{headers:{Authorization:"Bearer "+token,Accept:"application/json"},signal:AbortSignal.timeout(12000)})}catch{return json(res,502,{error:"Impossible de joindre TMDB. Vérifiez la connexion Internet du PC."})}if(!check.ok)return json(res,400,{error:"TMDB a refusé ce token. Vérifiez le Read Access Token v4."});await fs.writeFile(TMDB_DB,JSON.stringify({token,savedAt:new Date().toISOString()},null,2)+"\n",{mode:0o600});return json(res,200,{ok:true,configured:true,masked:"••••••••"+token.slice(-6),message:"Connexion TMDB vérifiée et token enregistré sur ce PC."})}
if(u.pathname==="/api/tmdb"&&req.method==="DELETE"){if(!localAdmin(req))return json(res,403,{error:"Ouvrez l’administration sur le PC serveur pour modifier cette configuration."});try{await fs.unlink(TMDB_DB)}catch{}return json(res,200,{ok:true,configured:false})}
if(req.method==="GET"&&u.pathname==="/api/tmdb-detail"){const type=u.searchParams.get("type")||"tv",id=Number(u.searchParams.get("id")),season=Number(u.searchParams.get("season")||0),episode=Number(u.searchParams.get("episode")||0);if(!Number.isInteger(id)||id<1||!["tv","season","episode"].includes(type)||(type!=="tv"&&season<0)||(type==="episode"&&episode<1))return json(res,400,{error:"Paramètres invalides."});try{return json(res,200,{detail:await tmdbDetail(type,id,season,episode)})}catch(e){return json(res,502,{error:e.message})}}
if(req.method==="GET"&&u.pathname==="/api/person"){const id=Number(u.searchParams.get("id"));if(!Number.isInteger(id)||id<1)return json(res,400,{error:"Identifiant acteur invalide."});try{return json(res,200,{person:await tmdbPerson(id)})}catch(e){return json(res,502,{error:e.message||"Fiche acteur indisponible."})}}
if(req.method==="GET"&&u.pathname==="/api/metadata"){
 const type=u.searchParams.get("type")==="tv"?"tv":"movie",title=(u.searchParams.get("title")||"").trim(),year=(u.searchParams.get("year")||"").trim();
 if(!title||title.length>180)return json(res,400,{error:"Titre invalide."});
 try{const metadata=await tmdbMetadata(type,title,year);return json(res,200,{metadata})}
 catch(e){return json(res,502,{error:e.message||"Recherche TMDB impossible."})}
}

if(req.method==="GET"&&u.pathname==="/api/playback/list"){try{const all=await readProgress();return json(res,200,{progress:Object.values(all).filter(x=>x&&typeof x.library==="string"&&typeof x.file==="string"&&!x.completed)})}catch(e){return json(res,500,{error:"Historique de lecture indisponible."})}}
if(req.method==="GET"&&u.pathname==="/api/playback"){try{const {library,relative}=await mediaPath(u),key=crypto.createHash("sha256").update(library.id+"|"+relative).digest("hex"),all=await readProgress();return json(res,200,{progress:all[key]||null})}catch(e){return json(res,404,{error:e.message})}}
if(req.method==="POST"&&u.pathname==="/api/playback"){try{const b=await body(req),id=String(b.library||""),relative=String(b.file||""),position=Number(b.position),duration=Number(b.duration);const l=(await libs()).find(x=>x.id===id);if(!l||!relative||!Number.isFinite(position)||!Number.isFinite(duration)||position<0||duration<0)return json(res,400,{error:"Progression invalide."});const root=path.resolve(l.path),file=path.resolve(root,relative);if(file!==root&&!file.startsWith(root+path.sep))return json(res,403,{error:"Chemin interdit."});const st=await fs.stat(file);if(!st.isFile())return json(res,404,{error:"Fichier introuvable."});const key=crypto.createHash("sha256").update(id+"|"+relative).digest("hex"),all=await readProgress();all[key]={library:id,file:relative,position,duration,updatedAt:new Date().toISOString(),completed:duration>0&&position/duration>.95};await fs.writeFile(PROGRESS_DB,JSON.stringify(all,null,2)+"\n",{mode:0o600});return json(res,200,{ok:true})}catch(e){return json(res,400,{error:e.message})}}
if(req.method==="GET"&&u.pathname==="/api/preview-frame"){return json(res,503,{error:"Les aperçus vidéo seront disponibles lorsque AUREL Native Media Engine intégrera le décodage vidéo."})}if(req.method==="GET"&&u.pathname==="/api/media-info"){try{const media=await mediaPath(u);const info=await inspectWithNativeEngine(media.file);const tracks=info.tracks.map(t=>({...t,channelLayout:t.channels===6?"5.1":t.channels===8?"7.1":t.channels===2?"Stereo":t.channels===1?"Mono":""}));return json(res,200,{...info,available:true,tracks,audioTracks:tracks.filter(t=>t.kind==="audio").length,audioDefault:tracks.find(t=>t.kind==="audio"&&t.default)?.index??tracks.find(t=>t.kind==="audio")?.index??null})}catch(e){const missing=e.code==="ENGINE_MISSING";return json(res,missing?503:422,{available:false,engine:"AUREL Native Media Engine",tracks:[],audioTracks:0,audioDefault:null,error:e.message||"Analyse native impossible.",message:missing?"Le moteur natif doit être compilé et inclus dans cette installation.":"Le moteur AUREL n’a pas pu analyser ce fichier."})}}
if(req.method==="GET"&&u.pathname==="/api/subtitles"){try{const {file}=await mediaPath(u),base=file.slice(0,file.lastIndexOf(".")),sidecar=u.searchParams.get("sidecar"),track=u.searchParams.get("track");if(sidecar){if(!["vtt","srt"].includes(sidecar))return json(res,400,{error:"Format de sous-titres invalide."});const raw=await fs.readFile(base+"."+sidecar,"utf8");res.writeHead(200,{"Content-Type":"text/vtt; charset=utf-8","Cache-Control":"no-store"});return res.end(subtitleVtt(raw))}if(track!==null)return json(res,503,{error:"Les sous-titres intégrés seront disponibles après le développement du démultiplexeur natif AUREL."});const found=[];for(const ext of [".vtt",".srt"]){try{const p=base+ext,st=await fs.stat(p);if(st.isFile())found.push({label:path.basename(p),url:"/api/subtitles?library="+encodeURIComponent(u.searchParams.get("library"))+"&file="+encodeURIComponent(u.searchParams.get("file"))+"&sidecar="+ext.slice(1)})}catch{}}return json(res,200,{sidecars:found,embedded:[],engineAvailable:false,message:"Seuls les sous-titres externes sont disponibles pour le moment."})}catch(e){return json(res,404,{error:e.message})}}
if(req.method==="GET"&&u.pathname==="/api/transcode-check")return json(res,200,{available:false,engine:"AUREL Native Media Engine",message:"Le moteur natif est en cours de développement. Aucun moteur multimédia externe n’est utilisé."});
if(req.method==="GET"&&u.pathname==="/api/transcode"){return json(res,503,{error:"Le transcodage sera disponible lorsque les décodeurs et encodeurs natifs AUREL seront développés."})}

if(req.method==="GET"&&u.pathname==="/api/libraries")return json(res,200,{libraries:await libs()});
if(req.method==="GET"&&u.pathname==="/api/items"){const l=(await libs()).find(x=>x.id===u.searchParams.get("library"));if(!l)return json(res,404,{error:"Bibliothèque introuvable."});const items=await scan(l.path,l.type);return json(res,200,{library:{id:l.id,name:l.name,type:l.type},items,total:items.length,limit:3000})}
if(req.method==="GET"&&u.pathname==="/api/stream"){const l=(await libs()).find(x=>x.id===u.searchParams.get("library"));if(!l)return json(res,404,{error:"Bibliothèque introuvable."});const f=u.searchParams.get("file")||"";if(!f||f.includes("\0"))return json(res,400,{error:"Fichier invalide."});return stream(req,res,l,f)}
if(req.method==="POST"&&u.pathname==="/api/libraries"){if(!localAdmin(req))return json(res,403,{error:"Pour protéger les bibliothèques, ouvrez l’administration sur le PC serveur avec http://localhost:8096/admin.html."});const b=await body(req),name=String(b.name||"").trim(),type=String(b.type||"").trim().toLowerCase(),p=String(b.path||"").trim();if(!name||name.length>60)return json(res,400,{error:"Le nom est obligatoire (60 caractères maximum)."});if(!TYPES[type])return json(res,400,{error:"Type de bibliothèque invalide."});let real;try{real=await fs.realpath(path.resolve(p));if(!(await fs.stat(real)).isDirectory())return json(res,400,{error:"Le chemin n'est pas un dossier."})}catch{return json(res,400,{error:"Dossier introuvable sur le PC serveur."})}const all=await libs();if(all.some(x=>x.path.toLowerCase()===real.toLowerCase()))return json(res,409,{error:"Ce dossier est déjà associé."});const item={id:crypto.randomUUID(),name,type,path:real,createdAt:new Date().toISOString()};all.push(item);await save(all);return json(res,201,{library:item})}
if(req.method==="DELETE"&&u.pathname.startsWith("/api/libraries/")){if(!localAdmin(req))return json(res,403,{error:"Pour protéger les bibliothèques, ouvrez l’administration sur le PC serveur avec http://localhost:8096/admin.html."});const id=decodeURIComponent(u.pathname.slice(15)),all=await libs(),next=all.filter(x=>x.id!==id);if(next.length===all.length)return json(res,404,{error:"Bibliothèque introuvable."});await save(next);return json(res,200,{ok:true})}return json(res,404,{error:"Route API introuvable."})}
async function staticFile(req,res,u){let p;try{p=decodeURIComponent(u.pathname)}catch{return res.writeHead(400).end()}if(p==="/")p="/home.html";if(p.toLowerCase().endsWith(".html")&&p.toLowerCase()!=="/account.html"){const identity=await aurelId.authenticate(req);if(!identity){res.writeHead(302,{Location:"/account.html","Cache-Control":"no-store"});return res.end()}}const f=path.resolve(WEB,"."+p);if(!f.startsWith(WEB+path.sep))return res.writeHead(403).end();try{const d=await fs.readFile(f);res.writeHead(200,{"Content-Type":MIME[path.extname(f).toLowerCase()]||"application/octet-stream"});res.end(d)}catch{res.writeHead(404).end("Page introuvable")}}
const server=http.createServer(async(req,res)=>{try{const u=new URL(req.url,`http://${req.headers.host||"localhost"}`);if(u.pathname.startsWith("/api/"))await api(req,res,u);else await staticFile(req,res,u)}catch(e){console.error(e);if(!res.headersSent)json(res,500,{error:"Erreur interne du serveur."});else res.end()}});await ensure();await aurelId.load();server.listen(PORT,HOST,()=>console.log(`AUREL Media 1.4.1 prêt : http://localhost:${PORT}\nArrêt : Ctrl+C`));