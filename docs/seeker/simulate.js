// Une pédale simulée avec les réglages de firmwares/seeker/params.h (test/seeker.test.mjs vérifie qu'ils sont à jour).
import { FakeBlePedal } from "../remote/fakeble.js";

const C = (name, group, choices, def, flags) => ({ name, group, min: 0, max: choices.split("|").length - 1, def, unit: 0, flags: flags | 0x80, choices });
const P = (name, group, min, max, def, unit) => ({ name, group, min, max, def, unit, flags: 5, choices: "" });
const AUCUNE = 0, POURCENT = 1, DB10 = 2, HZ = 4;
export const FUZZ_SEEKER = {
  meta: { id: "seeker", name: "Seeker", version: "0.3.0", author: "gtirard-inred" },
  params: [
    C("Fuzz", "Fuzz", "Off|On", 1, 5), P("Gain", "Fuzz", 0, 50, 50, AUCUNE), P("Ton", "Fuzz", 800, 10000, 6300, HZ),
    P("F mix", "Fuzz", 0, 100, 100, POURCENT), P("F niv", "Fuzz", -300, 60, -120, DB10),
    C("Seeker", "Seeker", "Off|On", 1, 5), P("Pas", "Seeker", 2, 8, 7, AUCUNE), P("Tempo", "Seeker", 50, 240, 94, AUCUNE),
    C("Rythme", "Seeker", "Noire|Croche|Triolet|Double", 2, 5), P("Reso", "Seeker", 0, 100, 87, POURCENT),
    P("Min", "Seeker", 40, 2000, 155, HZ), P("Max", "Seeker", 500, 8000, 4600, HZ),
    P("Mix", "Seeker", 0, 100, 100, POURCENT), P("Niveau", "Seeker", -240, 240, -120, DB10),
    C("Effet", "Pied", "Off|On", 1, 1), { ...P("Sync", "Pied", 0, 31999, 0, AUCUNE), flags: 17 },
  ],
};
export const pedaleSimulee = () => new FakeBlePedal(FUZZ_SEEKER, { latency: 40 });
