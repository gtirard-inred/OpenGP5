// La disposition et les textes, les mêmes que dans le plugin (plugin/src/editor.h). `nom` est le nom du réglage dans
// firmwares/seeker/params.h : c'est par lui que la page le retrouve sur la pédale.
export const hertz = (v) => (v >= 1000 ? `${(v / 1000).toFixed(1)} kHz` : `${v} Hz`);
export const decibels = (v) => `${v % 10 ? (v / 10).toFixed(1) : v / 10} dB`;
const unite = (u) => (v) => `${v} ${u}`;
const RYTHMES = ["Noires", "Croches", "Triolets", "Doubles-croches"];

export const PIED = "Effet", TEMPO = "Tempo", SYNC = "Sync";
export const BLOCS = [
  { titre: "Fuzz", classe: "fuzz", actif: "Fuzz", groupes: [
    [{ nom: "Gain", titre: "Gain", texte: unite("dB") }, { nom: "Ton", titre: "Tonalité", texte: hertz }],
    [{ nom: "F mix", titre: "Blend", texte: unite("%") }, { nom: "F niv", titre: "Niveau", texte: decibels }],
  ] },
  { titre: "Seeker", classe: "seeker", actif: "Seeker", groupes: [
    [{ nom: "Pas", titre: "Nombre de pas", texte: String }, { nom: "Reso", titre: "Résonance", texte: unite("%") },
     { nom: "Tempo", titre: "Tempo", texte: unite("BPM") }, { nom: "Min", titre: "Fréq. basse", texte: hertz },
     { nom: "Rythme", titre: "Subdivision", texte: (v) => RYTHMES[v] }, { nom: "Max", titre: "Fréq. haute", texte: hertz }],
    [{ nom: "Mix", titre: "Blend", texte: unite("%") }, { nom: "Niveau", titre: "Niveau", texte: decibels }],
  ] },
];

// Position du bouton (0..1) <-> valeur. Les fréquences sont étirées dans le grave, comme dans le plugin (processor.cpp).
const HZ = 4;
const courbe = (d) => (d.unit === HZ ? Math.log(0.5) / Math.log((Math.sqrt(d.min * d.max) - d.min) / (d.max - d.min)) : 1);
export const position = (d, v) => ((v - d.min) / (d.max - d.min)) ** courbe(d);
export const valeur = (d, p) => Math.round(d.min + (d.max - d.min) * Math.min(1, Math.max(0, p)) ** (1 / courbe(d)));
export const ANGLE = (2.5 * 180) / Math.PI;               // de -143° à +143°, comme dans le plugin
