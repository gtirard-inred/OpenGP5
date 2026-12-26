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
import { BLOCS, PIED, position, valeur } from "../layout.js";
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
  const page = [PIED, ...BLOCS.flatMap((b) => [b.actif, ...b.groupes.flat().map((r) => r.nom)])];
  assert.deepEqual(page.sort(), FUZZ_SEEKER.params.map((p) => p.name).sort());
});

test("bouton : position et valeur se correspondent", () => {
  for (const d of FUZZ_SEEKER.params) for (const v of [d.min, d.def, d.max]) assert.equal(valeur(d, position(d, v)), v, `${d.name} ${v}`);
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
