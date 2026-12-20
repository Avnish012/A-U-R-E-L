const grid = document.querySelector("#library-grid");
const empty = document.querySelector("#empty-state");
const modal = document.querySelector("#modal");
const form = document.querySelector("#library-form");
const errorBox = document.querySelector("#form-error");
const statusText = document.querySelector("#server-status");
const labels = { movies: "Films", shows: "Séries", music: "Musique", photos: "Photos", other: "Autre" };
const icons = { movies: "▣", shows: "▤", music: "♫", photos: "▧", other: "▦" };

function openModal() { errorBox.textContent = ""; modal.hidden = false; document.querySelector("#library-name").focus(); }
function closeModal() { modal.hidden = true; form.reset(); errorBox.textContent = ""; }
document.querySelector("#open-modal").addEventListener("click", openModal);
document.querySelector("#empty-create").addEventListener("click", openModal);
document.querySelector("#close-modal").addEventListener("click", closeModal);
modal.addEventListener("click", event => { if (event.target === modal) closeModal(); });
document.addEventListener("keydown", event => { if (event.key === "Escape") closeModal(); });

async function request(url, options = {}) {
  const response = await fetch(url, { ...options, headers: { "Content-Type": "application/json", ...(options.headers || {}) } });
  const data = await response.json();
  if (!response.ok) throw new Error(data.error || "Une erreur est survenue.");
  return data;
}

function renderLibraries(libraries) {
  grid.replaceChildren();
  empty.hidden = libraries.length > 0;
  grid.hidden = libraries.length === 0;
  for (const library of libraries) {
    const card = document.createElement("article");
    card.className = "library-card";
    const icon = document.createElement("div"); icon.className = "library-icon"; icon.textContent = icons[library.type] || "▦";
    const title = document.createElement("h3"); title.textContent = library.name;
    const folder = document.createElement("p"); folder.textContent = library.path;
    const actions = document.createElement("div"); actions.className = "card-actions";
    const type = document.createElement("span"); type.className = "type-label"; type.textContent = labels[library.type] || "Autre";
    const remove = document.createElement("button"); remove.className = "remove-button"; remove.textContent = "Retirer";
    remove.addEventListener("click", async () => {
      if (!confirm(`Retirer « ${library.name} » ? Les fichiers du dossier resteront intacts.`)) return;
      try { await request(`/api/libraries/${encodeURIComponent(library.id)}`, { method: "DELETE" }); await loadLibraries(); }
      catch (error) { alert(error.message); }
    });
    actions.append(type, remove); card.append(icon, title, folder, actions); grid.append(card);
  }
}

async function loadLibraries() {
  const data = await request("/api/libraries");
  renderLibraries(data.libraries);
}

form.addEventListener("submit", async event => {
  event.preventDefault(); errorBox.textContent = "";
  const payload = Object.fromEntries(new FormData(form).entries());
  const submit = form.querySelector("button[type=submit]");
  submit.disabled = true; submit.textContent = "Création…";
  try {
    await request("/api/libraries", { method: "POST", body: JSON.stringify(payload) });
    closeModal(); await loadLibraries();
  } catch (error) { errorBox.textContent = error.message; }
  finally { submit.disabled = false; submit.innerHTML = 'Créer la bibliothèque <span>→</span>'; }
});

request("/api/health").then(() => { statusText.textContent = "Serveur connecté"; return loadLibraries(); })
  .catch(error => { statusText.textContent = "Serveur indisponible"; console.error(error); });
