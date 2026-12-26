# Projet : firmware OpenGP5 perso pour Valeton GP-5 (groupe InRed)

Réponds en français.

## Identité et dépôt

- Pseudo pour ce projet : **gtirard-inred**
- Compte GitHub **personnel** `gtirard-inred`,
- Auteur des commits : gtirard-inred / guillaume@inred-music.com (vérifier
  `git config user.name` / `user.email` dans ce dépôt avant de committer).
- Ce dépôt est un fork perso de **OpenGP5** (MIT, alpha).

## Périmètre

Un firmware OpenGP5 **pour la future pédale GP-5 de Guillaume**, à la
**basse**. Le périmètre n'est PAS limité au Seeker : c'est une base à
laquelle on ajoutera des effets au fil du temps.

- On commence par le **Seeker** (détail ci-dessous).
- Ensuite, peut-être un **preset fuzz + gate**.
- Plus tard, d'autres effets (ex. octaver), soit trouvés sur GitHub, soit
  faits avec Claude Code.

Chaque effet reste un **dossier autonome** (voir « Comment intégrer »), ce
qui permet d'en empiler plusieurs sans se gêner et de garder les fusions
amont propres.

## Cible matérielle

- **Valeton GP-5** uniquement. PAS la GP-50 : OpenGP5 ne la gère pas.
- Deux processeurs : le **son** tourne sur un DSP **ARM Cortex-M4F**
  (~192 MHz, float matériel) ; l'écran et les contrôles sur un **NDS32**.
- Blocs de 64 échantillons (`GP5_BLOCK`), 44,1 ou
  48 kHz (`GP5_SAMPLE_RATE`). Échantillons en `int32_t`, pleine échelle
  ±2^31 (`GP5_FULL_SCALE`).
- Budget : ~4 300 cycles/échantillon à 44,1 kHz ; 19 712 octets de
  variables ordinaires ; bloc de 122 Ko pour les gros tampons (`GP5_LARGE`).

## Premier effet : le Seeker

Filtre résonant à pas séquencés, synchronisé au tempo (esprit Z.Vex
Seek-Wah / HX « Seeker »). Le filtre saute entre 2 et 8 fréquences de
coupure, un pas par subdivision, ce qui hache une note tenue en motif
rythmique.

- Code source de référence : `seeker/Seeker.h` (+ `README.md`,
  `example.cpp`). **Float, mono, sur place, sans allocation, sans
  dépendance.** Expose `Init(sampleRate)` et `Process(float* buf, size_t n)`.
- Portage en C : `firmwares/seeker/`. La chaîne (`dsp/seeker_fx.h`) est
  entrée → fuzz (`dsp/fuzz.h`) → Seeker (`dsp/seeker.h`) → limiteur. La fuzz
  vient du plugin « Fuzz Seeker » de Guillaume, sans son split graves/aigus.
- **Pied** : appui court = effet on/off (au relâchement, motif calé sur
  l'appui) ; maintenu 0,6 s = tap tempo, jusqu'à 2 s sans appui. Le calcul est
  dans `nds32/tap.h`, avec un double en JavaScript dans `docs/seeker/tap.js`
  (un test vérifie qu'ils donnent le même résultat). Accordeur : maintenir PARA.
- **Plugin Audio Unit** pour Logic : `plugin/` (`plugin/build.sh`). Il
  compile le même code son et lit le même `params.h` que la pédale.
- **Télécommande Bluetooth** pour téléphone : `docs/seeker/`, même interface
  que le plugin. Elle importe `docs/remote/` sans le modifier. Un réglage
  ajouté dans `params.h` doit aussi l'être dans `docs/seeker/layout.js`,
  `docs/seeker/simulate.js`, `plugin/src/editor.h` et `nds32/firmware.c`.
- Coût : un filtre à variable d'état par échantillon ; recalcul des
  coefficients (`tanf`/`expf`) un échantillon sur huit. L'original fait
  aussi deux `logf` par échantillon ; le portage les fait seulement quand
  un réglage change.
- Réglages + valeurs par défaut (chanson à 94 BPM) : steps 7, bpm 94,
  subdivision triolet, résonance (q) 0,87, minHz 155, maxHz 4600, mix 1,
  niveau −12 dB. Internes fixes : glissement 5 ms, mode passe-bas.

## Comment intégrer un effet (règle d'or : ne jamais modifier le cœur d'OpenGP5)

Un effet OpenGP5 est un **dossier autonome**. On copie `firmwares/passthrough`
vers un nouveau dossier et on ne touche à rien d'autre : c'est ce qui garde
les fusions amont propres et permet d'empiler nos effets.

Fichiers du dossier d'effet :
- `firmware.json` — description
- `params.h` — réglages, macro `GP5_PARAMS` (`GP5_P_DSP` envoie au DSP,
  `GP5_P_SAVE` conserve à l'extinction)
- `dsp/firmware.h` — le son : `fw_init`, `fw_process(in, out_left,
  out_right)`, `fw_param(id, value)`, `fw_command`
- `nds32/firmware.c` — contrôles et écran : `fw_para_turn`, `fw_para_click`,
  `fw_foot_down`, `fw_param_changed`, `fw_draw`

Le `fw_process` convertit l'entrée `int32_t` en float (÷ `GP5_FULL_SCALE`),
lance l'effet, puis réécrit le résultat sur les deux sorties. Détail du
wrapper du Seeker dans `docs/seeker-plan.md`.

## Langage et coût de calcul

1. **Nos effets s'écrivent en C (C99), pas en C++.** `dsp/firmware.h` est
   inclus dans un fichier C (`platform/dsp/responder.c`), et la FAQ
   d'OpenGP5 le confirme. Pas de bibliothèque C standard : les maths
   viennent de `gp5_math.h`. Modèle à suivre : `firmwares/tremolo`.
2. **Les cycles se mesurent sur la pédale** (`GP5_CYCLES_WORST`,
   `gp5_link.py status`). Sans pédale, on peut seulement estimer : nombre
   d'instructions × 4 à 5 cycles (`docs/platform/performance.md`).

## Outils (tout testable sans la pédale)

- `platform/build_firmware.sh <nom>` — construit un firmware
- `tools/run_effect.py` — fait tourner l'effet sur un WAV (écoute du résultat)
- `tools/simulate.py` — simule son, écran et contrôles
- `tools/dsp_emu_check.py` — démarre le firmware DSP dans un émulateur et
  vérifie qu'il sort du son (ne mesure **pas** les cycles)

Plan de départ : écrire le portage du Seeker → compiler → tester sur WAV →
passer l'émulateur. Les trois feux verts avant d'acheter la GP-5.

## Suivre les mises à jour d'OpenGP5

Fork + merge. Nos effets restent dans leurs dossiers. On ne dépend que des
signatures `fw_*` et des macros `GP5_*`. Ne pas suivre chaque commit :
fusionner quand une nouveauté amont nous intéresse, puis recompiler /
retester.

## Références

- Plan détaillé du Seeker : `docs/seeker-plan.md`
- OpenGP5 : https://github.com/OpenGP5/OpenGP5
- Guide « premier effet » : `docs/platform/first-effect.md` (dans le dépôt)
