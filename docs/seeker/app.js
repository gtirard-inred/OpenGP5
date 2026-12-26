// Télécommande de la pédale, avec l'interface du plugin. Bluetooth et protocole : les modules d'OpenGP5 (../remote/),
// utilisés tels quels. index.html?simulate : une pédale simulée, pour essayer la page sans rien brancher.
import { connectPedal, bluetoothSupport } from "../remote/webble.js";
import { Remote } from "../remote/remote.js";
import { BLOCS, PIED, TEMPO, SYNC, ANGLE, position, valeur } from "./layout.js";
import { Tap } from "./tap.js";

const $ = (id) => document.getElementById(id);
const simule = new URLSearchParams(location.search).has("simulate");
let bluetooth = navigator.bluetooth, conn = null, remote = null, minuteur = null, tourne = null, occupe = false, dernierTap = -1e9;
const vues = [];                                           // { d, montre(v) } : un par réglage affiché

const etat = (t) => { $("etat").textContent = t; };
const erreur = (t) => { $("erreur").textContent = t || ""; $("erreur").hidden = !t; };
const val = (d) => remote.vals[d.id];
const montre = (id) => { for (const v of vues) if (id === undefined || v.d.id === id) v.montre(val(v.d)); };

function change(d, v) {
  if (!remote?.set(d.id, v)) return;
  montre(d.id);
  remote.sending?.then((ok) => { erreur(ok ? null : "La pédale a refusé un réglage."); if (remote) montre(); })
    .catch(() => erreur("La pédale ne répond pas. Rapproche-toi et réessaie."));
}

function el(balise, classe, texte) {
  const e = document.createElement(balise);
  if (classe) e.className = classe;
  if (texte) e.textContent = texte;
  return e;
}

// Un potentiomètre : glisser vers le haut ou le bas, flèches du clavier, double-tape pour la valeur par défaut
function potentiometre(r, d) {
  const boite = el("div", "reglage"), b = el("div", "bouton"), img = el("img"), sortie = el("span", "valeur");
  img.src = "potentiometre.svg"; img.alt = "";
  b.append(img);
  b.tabIndex = 0;
  for (const [k, v] of Object.entries({ role: "slider", "aria-label": r.titre, "aria-valuemin": d.min, "aria-valuemax": d.max })) b.setAttribute(k, v);
  let y = 0, p = 0, avant = 0;
  b.addEventListener("pointerdown", (e) => {
    if (e.button !== 0 || tourne) return;
    e.preventDefault(); b.focus({ preventScroll: true }); b.setPointerCapture(e.pointerId);
    if (e.timeStamp - avant < 300) { avant = 0; change(d, d.def); return; }
    avant = e.timeStamp; tourne = e.pointerId; y = e.clientY; p = position(d, val(d));
  });
  b.addEventListener("pointermove", (e) => {
    if (e.pointerId !== tourne || !b.hasPointerCapture(e.pointerId)) return;
    if (Math.abs(e.clientY - y) > 4) avant = 0;            // un glissement n'est pas une tape
    change(d, valeur(d, p + (y - e.clientY) / 200));
  });
  b.addEventListener("lostpointercapture", (e) => { if (e.pointerId === tourne) tourne = null; });
  b.addEventListener("keydown", (e) => {
    const grand = Math.max(1, Math.round((d.max - d.min) / 10));
    const v = { ArrowUp: val(d) + 1, ArrowRight: val(d) + 1, ArrowDown: val(d) - 1, ArrowLeft: val(d) - 1,
                PageUp: val(d) + grand, PageDown: val(d) - grand, Home: d.min, End: d.max }[e.key];
    if (v !== undefined) { e.preventDefault(); change(d, v); }
  });
  vues.push({ d, montre(v) {
    img.style.transform = `rotate(${(2 * position(d, v) - 1) * ANGLE}deg)`;
    sortie.textContent = r.texte(v);
    b.setAttribute("aria-valuenow", v); b.setAttribute("aria-valuetext", r.texte(v));
  } });
  boite.append(el("span", "", r.titre), b, sortie);
  return boite;
}

// Tap tempo : chaque appui recale aussi le motif au premier pas (params.h, SYNC)
function boutonTap(tempo, sync) {
  const b = el("button", "tap", "Tap"), tap = new Tap();
  b.type = "button"; b.setAttribute("aria-label", "Tap tempo");
  const appui = (e) => {
    const r = tap.add(e.timeStamp);
    if (!r) return;
    dernierTap = performance.now();
    if (r.bpm) change(tempo, r.bpm);
    const tour = (Math.floor(val(sync) / 1000) + 1) % 32, retard = Math.max(0, Math.min(999, Math.round(performance.now() - e.timeStamp)));
    change(sync, tour * 1000 + retard);
    b.classList.add("appui"); setTimeout(() => b.classList.remove("appui"), 90);
  };
  b.addEventListener("pointerdown", (e) => { if (e.button === 0) appui(e); });
  b.addEventListener("keydown", (e) => { if ((e.key === " " || e.key === "Enter") && !e.repeat) { e.preventDefault(); appui(e); } });
  return b;
}

function dessine() {
  const parNom = new Map(remote.desc.map((d) => [d.name, d])), trouve = (nom) => {
    const d = parNom.get(nom);
    if (!d) throw new Error(`Réglage « ${nom} » absent : la pédale et cette page n'ont pas la même version.`);
    return d;
  };
  vues.length = 0;
  const panneau = el("div", "panneau");
  for (const bloc of BLOCS) {
    const s = el("section", `bloc ${bloc.classe}`), t = el("div", "titre"), led = el("button", "voyant"), d = trouve(bloc.actif);
    led.type = "button"; led.setAttribute("role", "switch"); led.setAttribute("aria-label", `${bloc.titre} actif`);
    led.onclick = () => change(d, val(d) ? 0 : 1);
    vues.push({ d, montre: (v) => led.setAttribute("aria-checked", !!v) });
    t.append(el("h2", "", bloc.titre), led);
    s.append(t);
    for (const g of bloc.groupes) {
      const boite = el("div", "groupe");
      boite.append(...g.map((r) => potentiometre(r, trouve(r.nom))));
      s.append(boite);
    }
    panneau.append(s);
  }
  const pied = el("button", "pied"), d = trouve(PIED);
  pied.type = "button";
  pied.onclick = () => change(d, val(d) ? 0 : 1);
  vues.push({ d, montre: (v) => { pied.setAttribute("aria-pressed", !!v); pied.textContent = v ? "Effet actif" : "Effet coupé"; } });
  const commandes = el("div", "commandes");
  commandes.append(boutonTap(trouve(TEMPO), trouve(SYNC)), pied);
  $("pedale").replaceChildren(panneau, commandes);
  montre();
}

function ferme(message) {
  clearInterval(minuteur);
  conn = remote = tourne = null;
  $("pedale").hidden = true; $("accueil").hidden = false; $("couper").hidden = true;
  etat("Non connecté"); erreur(message);
}

async function releve() {                                  // la pédale a pu changer : son bouton, son pied
  if (occupe || !remote || tourne !== null || document.hidden || performance.now() - dernierTap < 2500) return;   // ne pas retarder un tap
  occupe = true;
  try { if (await remote.poll() && remote && tourne === null) montre(); } catch { /* la coupure est signalée par onGone */ }
  finally { occupe = false; }
}

async function connecte() {
  erreur(null); $("connecter").disabled = true;
  try {
    etat("Choisis la pédale…");
    conn = await connectPedal({ bluetooth, onGone: () => ferme("La pédale s'est déconnectée. Reconnecte-la pour continuer.") });
    etat("Lecture des réglages…");
    remote = new Remote(conn.link);
    await remote.load();
    if (remote.fw.name !== "seeker") throw new Error(`La pédale utilise ${remote.fw.title || "un autre firmware"}. Cette page ne règle que Fuzz Seeker.`);
    if (!remote.vals) throw new Error("La pédale n'a pas envoyé ses réglages. Réessaie.");
    dessine();
    $("accueil").hidden = true; $("pedale").hidden = false; $("couper").hidden = false;
    etat(`Connecté, version ${remote.fw.version || "inconnue"}`);
    minuteur = setInterval(releve, 1500);
  } catch (e) {
    const c = conn;
    ferme(e?.name === "NotFoundError" ? null                 // la liste a été fermée
      : e?.name === "NetworkError" ? "Connexion impossible. Rapproche-toi et vérifie qu'aucun autre appareil n'est connecté à la pédale."
      : String(e?.message || e));
    await c?.disconnect().catch(() => {});
  } finally { $("connecter").disabled = false; }
}

$("connecter").onclick = connecte;
$("couper").onclick = async () => { const c = conn; ferme(null); await c?.disconnect().catch(() => {}); };

if (simule) {
  const { pedaleSimulee } = await import("./simulate.js");
  window.pedale = pedaleSimulee();
  bluetooth = window.pedale.bluetooth();
  await connecte();
  etat("Pédale simulée");
} else {
  const manque = bluetoothSupport();
  if (manque) {
    $("connecter").disabled = true;
    erreur(manque.platform === "ios" ? "Safari ne gère pas le Bluetooth. Ouvre cette page dans Bluefy (gratuit sur l'App Store)."
      : isSecureContext ? "Ce navigateur ne gère pas le Bluetooth. Ouvre cette page dans Chrome." : "Le Bluetooth demande une adresse en https://.");
  }
}
