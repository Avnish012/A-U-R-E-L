const $=s=>document.querySelector(s),p=new URLSearchParams(location.search),library=p.get("library"),file=p.get("file");
async function api(u){const r=await fetch(u);const d=await r.json();if(!r.ok)throw Error(d.error||"Erreur");return d}
const esc=s=>String(s||"").replace(/[&<>"']/g,c=>({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[c]));
function cleanDisplayName(value){
 return String(value||"").replace(/\.[^.]+$/,"").replace(/[._]+/g," ")
 .replace(/\b(?:19|20)\d{2}\b/g," ")
 .replace(/\b(?:S\d{1,2}E\d{1,3}|\d{1,2}x\d{1,3})\b/ig," ")
.replace(/\b(?:1080p|720p|2160p|4320p|4k|8k|uhd|fhd|hd|bluray|blu[ ._-]?ray|b[dr][ ._-]?rip|br[ ._-]?rip|hd[ ._-]?rip|hdrip|webrip|web[ ._-]?dl|hdtv|pdtv|dvdrip|remux|hdcam|camrip|telesync|tsrip|screener|dvdscr|x264|x265|h264|h265|hevc|avc|hdr10?|dolby[ ._-]?vision|dts(?:-hd)?|aac|ac3|eac3|ddp?\d(?:\.\d)?|proper|repack|limited|extended|unrated|readnfo|yts(?:\.mx)?|yify|rarbg|eztv|ettv|torrentgalaxy)\b/ig," ")
 .replace(/[()[\]{}]/g," ").replace(/\s+/g," ").trim();
}
function clean(n){return cleanDisplayName(n)}
function year(n){return (n.match(/\b(?:19|20)\d{2}\b/)||[])[0]||""}
async function init(){
 if(!library||!file)throw Error("Fiche de film invalide.");
 $("#detail-root").innerHTML='<div class="aurel-detail-loading">Chargement du film et de sa fiche…</div>';
 const d=await api("/api/items?library="+encodeURIComponent(library)),i=d.items.find(x=>x.relativePath===file);
 if(!i)throw Error("Film introuvable dans la bibliothèque.");
 const title=clean(i.name);let m=null,problem="";
 try{m=(await api("/api/metadata?type=movie&title="+encodeURIComponent(title)+"&year="+encodeURIComponent(year(i.name)))).metadata}catch(e){problem=e.message}
 const display=m?.title||title,backdrop=m?.backdrop||m?.poster||"",poster=m?.poster||backdrop;
 document.title="AUREL · "+display;
 $("#detail-root").innerHTML=`
 <section class="aurel-movie-hero" style="${backdrop?'--movie-backdrop:url(&quot;'+esc(backdrop)+'&quot;)':''}">
  <div class="aurel-movie-hero-shade"></div>
  <div class="aurel-movie-hero-content">
   <a class="aurel-detail-back" href="/movies.html">← Retour aux films</a>
   <span class="aurel-detail-kicker">VOTRE COLLECTION · AUREL ORIGINAL INTERFACE</span>
   <h1>${esc(display)}</h1>
   <div class="aurel-detail-meta"><span>${esc(m?.year?.slice(0,4)||year(i.name)||"Année inconnue")}</span>${m?.rating?'<span>★ '+m.rating.toFixed(1)+'/10</span>':""}${(m?.genres||[]).map(x=>'<span>'+esc(x)+'</span>').join("")}<span>${esc(i.extension.replace(".","").toUpperCase())}</span></div>
   <p class="aurel-detail-overview">${esc(m?.overview||(problem?"Métadonnées indisponibles : "+problem:"Aucun résultat TMDB trouvé pour ce fichier."))}</p>
   <div class="aurel-detail-actions"><button id="detail-play" class="aurel-primary-action">▶ &nbsp; Lecture</button>${m?.trailer?'<a class="aurel-secondary-action" target="_blank" rel="noopener" href="https://www.youtube.com/watch?v='+encodeURIComponent(m.trailer)+'">▶ Bande-annonce</a>':""}<button id="detail-scroll" class="aurel-secondary-action">Plus d'informations</button></div>
  </div>
  ${poster?'<div class="aurel-movie-poster"><img src="'+esc(poster)+'" alt="Affiche de '+esc(display)+'"></div>':""}
 </section>
 <section class="aurel-detail-body"><div class="aurel-detail-section-head"><div><span class="aurel-detail-kicker">DÉTAILS DU FILM</span><h2>${esc(display)}</h2></div><span class="aurel-file-type">FICHIER LOCAL · ${esc(i.extension.toUpperCase())}</span></div>
 <p class="aurel-detail-description">${esc(m?.overview||"Les informations détaillées de ce film ne sont pas disponibles.")}</p><section class="aurel-info-section"><h2>Informations détaillées</h2><div class="aurel-info-grid">${[["Date de sortie",m?.releaseDate||m?.year],["Durée",m?.runtime?m.runtime+" min":""],["Langue originale",m?.originalLanguage?.toUpperCase()],["Pays",m?.countries?.join(", ")],["Statut",m?.status],["Studio",m?.companies?.join(", ")],["Budget",m?.budget?m.budget+" USD":""],["Recettes",m?.revenue?m.revenue+" USD":""]].filter(x=>x[1]).map(x=>'<div class="aurel-info-cell"><small>'+esc(x[0])+'</small><b>'+esc(x[1])+'</b></div>').join("")}</div></section>
 <div class="aurel-file-info"><b>${esc(display)}</b></div>
 ${m?.castDetails?.length?'<section class="cast-section"><h2>Distribution</h2><div class="cast-list">'+m.castDetails.map(a=>'<a class="cast-person" href="/actor.html?id='+encodeURIComponent(a.id)+'"><span class="cast-avatar">'+(a.profile?'<img src="'+esc(a.profile)+'" alt="'+esc(a.name)+'">':'<b>'+esc(a.name.slice(0,1))+'</b>')+'</span><strong>'+esc(a.name)+'</strong><small>'+esc(a.character)+'</small></a>').join("")+'</div></section>':""}
 </section>`;
 const extras=document.createElement("div");extras.className="aurel-detail-extras";
 if(m?.directors?.length){const sec=document.createElement("section");sec.className="cast-section";sec.innerHTML="<h2>Réalisation</h2>";const row=document.createElement("div");row.className="cast-list";for(const a of m.directors){const link=document.createElement("a");link.className="cast-person";link.href="/actor.html?id="+a.id;link.innerHTML='<span class="cast-avatar">'+(a.profile?'<img src="'+esc(a.profile)+'" alt="">':'<b>'+esc(a.name.slice(0,1))+'</b>')+'</span><strong>'+esc(a.name)+'</strong><small>Réalisateur</small>';row.append(link)}sec.append(row);extras.append(sec)}
 if(m?.recommendations?.length){const sec=document.createElement("section");sec.className="related-section";sec.innerHTML="<h2>Films similaires</h2>";const grid=document.createElement("div");grid.className="related-grid";for(const r of m.recommendations){const card=document.createElement("a");card.className="related-card";card.href="https://www.themoviedb.org/movie/"+encodeURIComponent(r.id);card.target="_blank";card.rel="noopener";card.innerHTML=(r.poster?'<img src="'+esc(r.poster)+'" alt="">':'<div class="related-placeholder">A</div>')+'<b>'+esc(r.title)+'</b><small>'+esc((r.year||"").slice(0,4))+'</small>';grid.append(card)}sec.append(grid);extras.append(sec)}
 $("#detail-root").append(extras);
 $("#detail-play").onclick=()=>{location.href="/player.html?library="+encodeURIComponent(library)+"&file="+encodeURIComponent(i.relativePath)};
 $("#detail-scroll").onclick=()=>document.querySelector(".aurel-detail-body").scrollIntoView({behavior:"smooth"});
}
init().catch(e=>{$("#detail-root").innerHTML='<div class="aurel-detail-loading">'+esc(e.message)+'<p><a href="/movies.html">Retour aux films</a></p></div>'});
