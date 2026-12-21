const $=s=>document.querySelector(s);let entries=[],heroItems=[],heroIndex=0,heroTimer=null,refreshing=false,lastCatalogSignature="";
const esc=s=>String(s||"").replace(/[&<>"']/g,c=>({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[c]));
async function get(u){const r=await fetch(u);const d=await r.json();if(!r.ok)throw Error(d.error||"Erreur");return d}
function mediaName(x){const raw=x.type==="shows"?(x.item.relativePath.includes("/")?x.item.relativePath.split("/")[0]:x.item.name):x.item.name;return cleanTitle(raw)}
function yearOf(n){const m=String(n||"").match(/(?:^|[ ._(])((?:19|20)\d{2})(?:[ ._) ]|$)/);return m?m[1]:""}
function cleanDisplayName(value){
 return String(value||"").replace(/\.[^.]+$/,"").replace(/[._]+/g," ")
 .replace(/\b(?:19|20)\d{2}\b/g," ")
 .replace(/\b(?:S\d{1,2}E\d{1,3}|\d{1,2}x\d{1,3})\b/ig," ")
.replace(/\b(?:1080p|720p|2160p|4320p|4k|8k|uhd|fhd|hd|bluray|blu[ ._-]?ray|b[dr][ ._-]?rip|br[ ._-]?rip|hd[ ._-]?rip|hdrip|webrip|web[ ._-]?dl|hdtv|pdtv|dvdrip|remux|hdcam|camrip|telesync|tsrip|screener|dvdscr|x264|x265|h264|h265|hevc|avc|hdr10?|dolby[ ._-]?vision|dts(?:-hd)?|aac|ac3|eac3|ddp?\d(?:\.\d)?|proper|repack|limited|extended|unrated|readnfo|yts(?:\.mx)?|yify|rarbg|eztv|ettv|torrentgalaxy)\b/ig," ")
 .replace(/[()[\]{}]/g," ").replace(/\s+/g," ").trim();
}
function cleanTitle(n){return cleanDisplayName(n)}
function seriesDetailUrl(x){return "/series-detail.html?"+(x.meta?.id?"id="+encodeURIComponent(x.meta.id)+"&":"title="+encodeURIComponent(mediaName(x))+"&")+"library="+encodeURIComponent(x.library.id)}function card(x){const a=document.createElement("a");a.className="stream-card";a.href=x.type==="shows"?seriesDetailUrl(x):"/movie.html?library="+encodeURIComponent(x.library.id)+"&file="+encodeURIComponent(x.item.relativePath);const artwork=x.meta?.backdrop||x.meta?.poster;a.innerHTML='<div class="stream-card-art">'+(artwork?'<img src="'+esc(artwork)+'" alt="" loading="lazy">':'<span>'+(x.type==="shows"?"S":"A")+'</span><small>'+(x.type==="shows"?"SÉRIE":"FILM")+'</small>')+'</div><img class="aurel-media-watermark" src="/assets/aurel-mark.svg" alt="AUREL"> <b>'+esc(x.meta?.title||mediaName(x))+'</b><small>'+esc(x.meta?.year?.slice(0,4)||yearOf(mediaName(x))||x.library.name)+'</small>';return a}
function groupSeries(items){const map=new Map();for(const x of items){const name=mediaName(x);if(!map.has(x.library.id+"|"+name))map.set(x.library.id+"|"+name,{...x,item:{...x.item,name},episodes:[]});map.get(x.library.id+"|"+name).episodes.push(x)}return [...map.values()].map(g=>({...g,item:g.episodes[0].item,episode:g.episodes[0].item}))}
async function enrich(items,limit=5){let next=0;const workers=Array.from({length:Math.min(limit,items.length)},async()=>{while(next<items.length){const x=items[next++];try{const title=mediaName(x),year=yearOf(x.type==="shows"?(x.item.relativePath.split("/")[0]||title):x.item.name);x.meta=(await get("/api/metadata?type="+(x.type==="shows"?"tv":"movie")+"&title="+encodeURIComponent(title)+"&year="+encodeURIComponent(year))).metadata}catch(e){console.warn("TMDB accueil:",e.message)}}});await Promise.all(workers)}
function showHero(){if(!heroItems.length)return;const x=heroItems[heroIndex],m=x.meta||{},title=m.title||mediaName(x),backdrop=m.backdrop||m.poster;$("#hero-tag").textContent=(x.type==="shows"?"SÉRIE":"FILM")+" · À LA UNE";const titleNode=$("#hero-title");titleNode.replaceChildren();titleNode.classList.toggle("has-logo",!!m.logo);if(m.logo){const logo=document.createElement("img");logo.className="featured-title-logo";logo.src=m.logo;logo.alt=title;logo.loading="eager";titleNode.append(logo)}else{titleNode.textContent=title;const length=title.length;titleNode.style.fontSize=(length>34?"clamp(28px,4.2vw,54px)":length>23?"clamp(34px,5.2vw,66px)":"clamp(42px,6.3vw,78px)");titleNode.style.letterSpacing=length>23?"-1.5px":"-3px"}$("#hero-overview").textContent=m.overview||"Retrouvez ce titre dans votre collection AUREL.";$("#hero-backdrop").style.backgroundImage=backdrop?'url("'+backdrop+'")':"none";$("#hero-visual").innerHTML=m.poster?'<img class="hero-poster-image" src="'+esc(m.poster)+'" alt="'+esc(title)+'">':'<div class="featured-poster"><b>A</b><small>AUREL MEDIA</small></div>';$("#hero-counter").textContent=(heroIndex+1)+" / "+heroItems.length+" · VOTRE COLLECTION";$("#hero-info").href=x.type==="shows"?seriesDetailUrl(x):"/movie.html?library="+encodeURIComponent(x.library.id)+"&file="+encodeURIComponent(x.item.relativePath);$("#hero-play").disabled=false;$("#hero-play").onclick=()=>playHero(x);const dots=$("#hero-dots");dots.replaceChildren();heroItems.forEach((_,i)=>{const b=document.createElement("button");b.type="button";b.className="hero-dot"+(i===heroIndex?" active":"");b.setAttribute("aria-label","Afficher le titre "+(i+1));b.onclick=()=>{heroIndex=i;showHero();restartHero()};dots.append(b)})}
function restartHero(){clearInterval(heroTimer);if(heroItems.length>1)heroTimer=setInterval(()=>{if(document.hidden||$("#home-featured").matches(":hover"))return;heroIndex=(heroIndex+1)%heroItems.length;showHero()},5000)}
function playHero(x){const chosen=x.type==="shows"?(x.episodes?.[0]||x):x;$("#home-player-title").textContent=x.meta?.title||mediaName(x);const v=$("#home-video");v.src="/api/stream?library="+encodeURIComponent(chosen.library.id)+"&file="+encodeURIComponent(chosen.item.relativePath);$("#home-player").hidden=false;v.load();v.play().catch(()=>{})}
function isChristmas(x){const text=[x.meta?.title,x.meta?.overview,mediaName(x)].join(" ").toLocaleLowerCase("fr");return /no[eë]l|christmas|santa claus|p[eè]re no[eë]l|réveillon|holiday movie/.test(text)}
function searchKey(value){return String(value||"").normalize("NFD").replace(/[\u0300-\u036f]/g,"").toLocaleLowerCase("fr")}
function renderHomeRows(){
 const q=$("#home-search").value.trim(),needle=searchKey(q);
 const matches=entries.filter(x=>!needle||[x.meta?.title,mediaName(x),x.item.name,x.item.relativePath].some(v=>searchKey(v).includes(needle)));
 let rows;
 if(needle){
  rows=matches.length?[{title:"Résultats de recherche",eyebrow:matches.length+" RÉSULTAT(S)",items:matches.slice(0,100)}]:[];
 }else{
  rows=[
   {title:"Ajouts récents",eyebrow:"FRAÎCHEMENT AJOUTÉS",items:matches.slice().sort((a,b)=>new Date(b.item.modifiedAt)-new Date(a.item.modifiedAt)).slice(0,30)},
   {title:"Tous les films",eyebrow:"VOTRE CINÉMA",items:matches.filter(x=>x.type==="movies").slice(0,80)},
   {title:"Vos séries",eyebrow:"À SUIVRE",items:matches.filter(x=>x.type==="shows").slice(0,80)},
   {title:"Films de Noël",eyebrow:"🎄 SAISON DES FÊTES",items:matches.filter(isChristmas).slice(0,60)}
  ];
  const genres=[...new Set(matches.flatMap(x=>x.meta?.genres||[]))].sort((a,b)=>a.localeCompare(b,"fr"));
  for(const genre of genres)rows.push({title:genre,eyebrow:"EXPLORER PAR GENRE",items:matches.filter(x=>(x.meta?.genres||[]).includes(genre)).slice(0,60)});
 }
 const visible=rows.filter(row=>row.items.length>0),host=$("#home-rows");host.replaceChildren();
 for(const row of visible){
  const section=document.createElement("section");section.className="stream-row home-shelf";
  const head=document.createElement("div");head.className="stream-row-head";
  const heading=document.createElement("div"),eyebrow=document.createElement("span"),title=document.createElement("h2");
  eyebrow.className="stream-eyebrow";eyebrow.textContent=row.eyebrow;title.textContent=row.title;heading.append(eyebrow,title);
  const count=document.createElement("span");count.className="stream-muted";count.textContent=row.items.length+" titre(s)";
  head.append(heading,count);
  const wrap=document.createElement("div");wrap.className="home-rail-wrap";
  const rail=document.createElement("div");rail.className="home-rail";
  rail.append(...row.items.map(card));
  const prev=document.createElement("button"),next=document.createElement("button");
  prev.type=next.type="button";prev.className="home-rail-arrow home-rail-prev";next.className="home-rail-arrow home-rail-next";
  prev.textContent="‹";next.textContent="›";prev.setAttribute("aria-label","Faire défiler vers la gauche");next.setAttribute("aria-label","Faire défiler vers la droite");
  const updateArrows=()=>{const max=rail.scrollWidth-rail.clientWidth;prev.disabled=rail.scrollLeft<=2;next.disabled=max<=2||rail.scrollLeft>=max-2};
  prev.onclick=()=>rail.scrollBy({left:-Math.max(240,rail.clientWidth*.78),behavior:"smooth"});
  next.onclick=()=>rail.scrollBy({left:Math.max(240,rail.clientWidth*.78),behavior:"smooth"});
  rail.addEventListener("scroll",updateArrows,{passive:true});
  wrap.append(prev,rail,next);section.append(head,wrap);host.append(section);
  requestAnimationFrame(updateArrows);
 }
 $("#home-count").textContent=needle?matches.length+" résultat(s) de recherche · "+entries.length+" média(s) indexé(s)":entries.length+" média(s) dans votre collection";
 $("#home-empty").hidden=visible.length>0;
 $("#home-empty").textContent=needle?"Aucun film ou série ne correspond à « "+q+" ». Essayez un autre titre.":entries.length?"Aucun média à afficher pour le moment.":"Votre accueil se remplira dès que vous aurez ajouté des bibliothèques Films ou Séries depuis l'administration.";
}
async function init(){if(refreshing)return;refreshing=true;try{const {libraries}=await get("/api/libraries");const media=[];for(const l of libraries.filter(x=>["movies","shows"].includes(x.type))){const d=await get("/api/items?library="+encodeURIComponent(l.id));for(const item of d.items)media.push({item,library:l,type:l.type,meta:null})}media.sort((a,b)=>new Date(b.item.modifiedAt)-new Date(a.item.modifiedAt));const signature=media.map(x=>x.library.id+":"+x.item.relativePath+"@"+x.item.modifiedAt).join("|");if(signature===lastCatalogSignature)return;lastCatalogSignature=signature;const movies=media.filter(x=>x.type==="movies"),series=groupSeries(media.filter(x=>x.type==="shows"));entries=[...movies,...series].sort((a,b)=>new Date(b.item.modifiedAt)-new Date(a.item.modifiedAt));renderHomeRows();const recent=entries.slice(0,60);$("#home-count").textContent=entries.length+" média(s) · récupération des informations TMDB…";await enrich(recent,6);renderHomeRows();heroItems=recent.filter(x=>x.meta&&(x.meta.backdrop||x.meta.poster)).slice(0,12);if(!heroItems.length)heroItems=recent.filter(x=>x.meta?.title).slice(0,8);if(heroItems.length){const previous=localStorage.getItem("aurel-last-hero");const key=x=>x.library.id+"|"+x.item.relativePath;let choices=heroItems.map((x,i)=>({x,i})).filter(v=>key(v.x)!==previous);if(!choices.length)choices=heroItems.map((x,i)=>({x,i}));const chosen=choices[Math.floor(Math.random()*choices.length)];heroIndex=chosen.i;localStorage.setItem("aurel-last-hero",key(chosen.x));showHero();restartHero()}else{$("#hero-title").textContent="Votre collection";$("#hero-overview").textContent="Aucune correspondance TMDB trouvée pour les médias récents. Vérifiez les noms des fichiers et dossiers."}}catch(e){$("#home-count").textContent="Serveur indisponible";$("#home-empty").hidden=false;$("#hero-overview").textContent="Impossible de charger les médias du serveur."}finally{refreshing=false}}
$("#home-search").addEventListener("input",renderHomeRows);$("#home-search").addEventListener("keydown",e=>{if(e.key==="Escape"){e.currentTarget.value="";renderHomeRows()}});$("#home-featured").addEventListener("touchstart",e=>{window.__aurelTouchX=e.changedTouches[0].clientX},{passive:true});$("#home-featured").addEventListener("touchend",e=>{if(window.__aurelTouchX==null)return;const dx=e.changedTouches[0].clientX-window.__aurelTouchX;window.__aurelTouchX=null;if(Math.abs(dx)>55&&heroItems.length>1){heroIndex=(heroIndex+(dx<0?1:-1)+heroItems.length)%heroItems.length;showHero();restartHero()}},{passive:true});$("#hero-prev").onclick=()=>{if(!heroItems.length)return;heroIndex=(heroIndex-1+heroItems.length)%heroItems.length;showHero();restartHero()};$("#hero-next").onclick=()=>{if(!heroItems.length)return;heroIndex=(heroIndex+1)%heroItems.length;showHero();restartHero()};$("#home-player-close").onclick=()=>{$("#home-video").pause();$("#home-video").removeAttribute("src");$("#home-player").hidden=true};$("#home-player").onclick=e=>{if(e.target.id==="home-player")$("#home-player-close").click()};document.addEventListener("visibilitychange",restartHero);init();setInterval(()=>{if(!document.hidden)init()},30000);
