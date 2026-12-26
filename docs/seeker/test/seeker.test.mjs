// node --test docs/seeker/test/seeker.test.mjs
import test from "node:test";
import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { mkdtempSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath } from "node:url";
import { connectPedal } from "../../remote/webble.js";
import { Remote } from "../../remote/remote.js";
import { BLOCS, PIED, SYNC, position, valeur } from "../layout.js";
import { Tap } from "../tap.js";
import { FUZZ_SEEKER, pedaleSimulee } from "../simulate.js";

const racine = fileURLToPath(new URL("../../../", import.meta.url));

test("la pédale simulée a les réglages de params.h", () => {
  const d = mkdtempSync(join(tmpdir(), "seeker-")), c = join(d, "p.c"), exe = join(d, "p");
  writeFileSync(c, `#include <stdio.h>
#include "gp5_params.h"
int main(void) { for (int i = 0; i < GP5_NPARAMS; i++) { const gp5_param_desc_t *p = &gp5_param_table[i];
  printf("%s;%s;%d;%d;%d;%d;%d;%s\\n", p->name, p->group, p->min, p->max, p->def, p->unit, p->flags, p->choices ? p->choices : ""); } }`);
  execFileSync("cc", ["-DGP5_HAS_PARAMS", `-I${racine}platform/dsp`, `-I${racine}firmwares/seeker`, c, "-o", exe]);
  const vrais = execFileSync(exe, { encoding: "utf8" }).trim().split("\n");
  assert.deepEqual(FUZZ_SEEKER.params.map((p) => [p.name, p.group, p.min, p.max, p.def, p.unit, p.flags, p.choices].join(";")), vrais);
});

test("tous les réglages de la pédale sont sur la page, une seule fois", () => {
  const page = [PIED, SYNC, ...BLOCS.flatMap((b) => [b.actif, ...b.groupes.flat().map((r) => r.nom)])];
  assert.deepEqual(page.sort(), FUZZ_SEEKER.params.map((p) => p.name).sort());
});

test("bouton : position et valeur se correspondent", () => {
  for (const d of FUZZ_SEEKER.params) for (const v of [d.min, d.def, d.max]) assert.equal(valeur(d, position(d, v)), v, `${d.name} ${v}`);
});

test("tap tempo : le même tempo sur la pédale et sur la page", () => {
  const suites = [[0, 638, 1277, 1915, 2553, 3191], [0, 500, 1010, 1495, 2000, 2500, 3000], [0, 638, 1276, 1776, 2276, 2776],
                  [0, 50, 500, 1000], [0, 600, 3000, 3400, 3800], [0, 1200, 2400], [100, 350, 600, 850]];
  const d = mkdtempSync(join(tmpdir(), "tap-")), c = join(d, "t.c"), exe = join(d, "t");
  writeFileSync(c, `#include <stdio.h>
#include "tap.h"
int main(void) { ${suites.map((s) => `{ tap_t k = {{0}, 0}; ${s.map((t) => `printf("%d ", (int)tap_add(&k, ${t}u));`).join(" ")} printf("\\n"); }`).join("\n")} }`);
  execFileSync("cc", [`-I${racine}firmwares/seeker/nds32`, c, "-o", exe]);
  const pedale = execFileSync(exe, { encoding: "utf8" }).trim().split("\n").map((l) => l.trim().split(" ").map(Number));
  const page = suites.map((s) => { const k = new Tap(); return s.map((t) => k.add(t)?.bpm ?? 0); });
  assert.deepEqual(page, pedale);
  assert.deepEqual(page.map((l) => l.at(-1)), [94, 121, 112, 120, 150, 50, 240]);
});

test("lire puis régler la pédale simulée", async () => {
  const p = pedaleSimulee(), c = await connectPedal({ bluetooth: p.bluetooth() }), r = new Remote(c.link);
  await r.load();
  assert.equal(r.fw.name, "seeker");
  const id = r.desc.find((d) => d.name === "F niv").id;
  r.set(id, -55);
  assert.equal(await r.sending, true);
  assert.equal(p.vals[id], -55);
  await c.disconnect();
});
