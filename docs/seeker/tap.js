// Tap tempo : une suite d'appuis (en ms) -> un tempo. Même calcul que firmwares/seeker/nds32/tap.h.
export class Tap {
  constructor() { this.t = []; }
  /** un appui à l'instant ms. Rend { bpm } (0 s'il en faut encore un), ou null pour un rebond */
  add(ms) {
    let t = this.t;
    if (t.length) {
      const d = ms - t.at(-1), moyenne = (t.at(-1) - t[0]) / (t.length - 1);
      if (d < 200) return null;
      if (d > 2000) t = [];                                           // une pause : on recommence
      else if (t.length >= 2 && (d < moyenne * 0.75 || d > moyenne * 1.25)) t = [t.at(-1)];   // un autre tempo
    }
    this.t = [...t, ms].slice(-5);                                    // les 4 derniers intervalles au plus
    return { bpm: this.t.length < 2 ? 0 : Math.round((60000 * (this.t.length - 1)) / (ms - this.t[0])) };
  }
}
