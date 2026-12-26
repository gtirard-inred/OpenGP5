# Intégrer le Seeker dans un firmware OpenGP5

*25 décembre 2026 · gtirard-inred (projet perso, groupe InRed)*

Le Seeker est le **premier effet** d'un firmware OpenGP5 perso pour la
future pédale GP-5 de Guillaume, à la basse. D'autres suivront (fuzz + gate,
octaver…) sur le même principe. Ce document détaille le portage du Seeker ;
la méthode vaut pour les effets suivants.

## En bref

Le Seeker se branche dans un firmware OpenGP5 sans toucher au cœur du
projet : un effet OpenGP5 est un dossier autonome, donc nos ajouts restent
faciles à reporter quand leur code évolue. Le travail d'intégration est
court — surtout une passerelle entre leur boucle audio et notre `Process` —
et deux points ont été examinés : l'effet doit être écrit en C (pas en C++), et
le coût des fonctions mathématiques reste à mesurer sur la pédale.

## Comment OpenGP5 ajoute un effet

Chaque effet est un dossier autonome. On copie `firmwares/passthrough` vers
un nouveau dossier, qui contient quatre fichiers : `firmware.json` (la
description), `params.h` (les réglages), `dsp/firmware.h` (le son) et
`nds32/firmware.c` (les contrôles et l'écran).

Le point important : notre effet vit entièrement dans ce dossier. On ne
modifie pas le cœur d'OpenGP5. C'est ce qui rend les fusions propres quand
leur projet évolue.

Les fonctions côté son, dans `dsp/firmware.h` :

| Fonction | Rôle |
| --- | --- |
| `fw_init(void)` | Une fois, au démarrage |
| `fw_process(const int32_t *in, int32_t *out_left, int32_t *out_right)` | À chaque bloc audio, toutes les 1,45 ms |
| `fw_param(uint32_t id, int32_t value)` | Un réglage a changé |
| `fw_command(uint32_t cmd, const uint8_t *payload, uint32_t n)` | Nos commandes personnalisées |

Les contrôles et l'écran sont dans `nds32/firmware.c` (hooks optionnels) :
`fw_para_turn`, `fw_para_click`, `fw_foot_down`, `fw_param_changed` et
`fw_draw`. Le bouton de volume règle le niveau de sortie par défaut.

Pour construire un effet, on lance `platform/build_firmware.sh <nom>`.

## Brancher le Seeker

Notre Seeker travaille déjà par blocs, sur des `float`, en mono et sur
place. Sa classe expose `Init(sampleRate)` et `Process(float* buf, size_t
n)`. La passerelle vers OpenGP5 est courte.

Leur boucle donne un bloc de 64 échantillons (`GP5_BLOCK`), en entiers 32
bits, pleine échelle à ±2^31. On convertit vers `float` en divisant par
`GP5_FULL_SCALE`, on lance notre `Process`, puis on réécrit le résultat
(converti à l'inverse) sur les deux sorties, gauche et droite. Il faut
utiliser `GP5_SAMPLE_RATE` dans nos calculs, car le code doit tourner à
44,1 kHz comme à 48 kHz.

Le code est dans `firmwares/seeker/dsp/` : `seeker.h` contient l'effet
traduit en C, `firmware.h` la passerelle. En plus de l'original, la
passerelle limite la sortie en douceur au-dessus de 0,8 (la résonance peut
amplifier d'environ 20 dB) et fait un fondu de 5 ms au pied.

Depuis, une fuzz est placée avant le Seeker (`fuzz.h`), et la chaîne complète
est dans `seeker_fx.h`, partagée avec le plugin Audio Unit (`plugin/`).

## Les paramètres du Seeker

Chaque réglage se déclare une fois dans `params.h` avec la macro
`GP5_PARAMS`. Deux marqueurs comptent : `GP5_P_DSP` envoie la valeur au DSP,
et `GP5_P_SAVE` la conserve à l'extinction. Côté son, `fw_param(id, value)`
reçoit les changements et recalcule les valeurs internes du Seeker.

| Paramètre | Membre de `Seeker.h` | Plage | Défaut |
| --- | --- | --- | --- |
| Nombre de pas | `steps` | 2 – 8 | 7 |
| Tempo | `bpm` | 50 – 240 | 94 |
| Subdivision | `subdiv` | Noire, Croche, Triolet, Double-croche | Triolet |
| Résonance | `q` | 0 – 1 | 0,87 |
| Fréq. basse | `minHz` | 40 – 2000 | 155 |
| Fréq. haute | `maxHz` | 500 – 8000 | 4600 |
| Mix | `mix` | 0 – 1 | 1 |
| Niveau | `levelDb` | −24 – +24 | −12 |

Deux réglages restent internes, en valeur fixe, comme sur le plugin : le
glissement entre pas (`glideMs`, 5 ms) et le mode (passe-bas). Les valeurs
entières arrivent en `int32_t` : un réglage en float, comme la résonance, se
transmet multiplié (par 100 par exemple) puis redivisé côté DSP.

## Les deux points examinés

**1. C contre C++ : c'est du C.** `platform/dsp/responder.c` inclut
`dsp/firmware.h`, et `platform/dsp/build.py` compile le tout avec
`arm-none-eabi-gcc`. La FAQ d'OpenGP5 indique C99, sans bibliothèque C
standard. `seeker/Seeker.h` reste la référence pour comparer le son. Le
portage s'en écarte volontairement sur un point : la position dans le pas
est un entier 32 bits, car en `float` le motif pouvait dériver de 40 ms en
4 minutes.

**2. Le coût sur le DSP.** Le son tourne sur un ARM Cortex-M4F, avec un
budget d'environ 4 300 cycles par échantillon à 44,1 kHz. `tanf` et `expf`
sont appelés un échantillon sur huit. L'original appelle aussi `logf` deux
fois par échantillon ; le portage ne le fait que lorsqu'un réglage change.
`dsp_emu_check.py` ne mesure pas les cycles : la vraie mesure se fera sur la
pédale.

Côté mémoire, aucune inquiétude : les variables ordinaires disposent de
19 712 octets et le Seeker tient dans quelques dizaines d'octets.

## Suivre les mises à jour d'OpenGP5

OpenGP5 est en alpha : le projet prévient que ses interfaces peuvent
changer. Notre effet étant un dossier autonome, on est aussi bien protégé
que possible, mais ce n'est pas une mise à jour automatique — à chaque
nouvelle version, il y a un petit cycle à refaire.

Le principe : on fait un fork de leur dépôt, on y ajoute notre dossier
d'effet, et Git sait fusionner leurs futurs changements dans notre copie.
Pour que ça reste simple, la règle d'or est de ne jamais modifier leur code :
tout ce qui est à nous vit dans notre dossier.

Deux cas se présentent quand ils publient une version :

1. **De nouveaux effets ou fonctions de leur côté** (meilleur NAM loader,
   Bluetooth amélioré) : facile à récupérer, ça s'ajoute à côté de notre
   effet.
2. **Des changements dans le cœur du firmware** (les signatures `fw_*`, les
   macros `GP5_*`, la structure mémoire) : c'est là qu'on doit adapter notre
   dossier avant de profiter du reste.

Concrètement, une mise à jour veut dire : récupérer leur version, fusionner,
recompiler, reflasher, et retester que tout marche. Tant que le projet est
en alpha, le plus prudent est de ne pas suivre chaque commit, mais de
fusionner quand une de leurs nouveautés nous intéresse vraiment.

Les seules choses dont notre effet dépend sont les signatures des fonctions
(`fw_init`, `fw_process`, `fw_param`) et quelques macros (`GP5_BLOCK`,
`GP5_FULL_SCALE`, `GP5_SAMPLE_RATE`, `GP5_PARAMS`). Si l'une d'elles change,
l'adaptation se limite à notre dossier.

## Sources

- [OpenGP5 — dépôt principal](https://github.com/OpenGP5/OpenGP5) :
  plateforme de firmware ouverte pour la Valeton GP-5, licence MIT.
- [Guide « premier effet »](https://github.com/OpenGP5/OpenGP5/blob/main/docs/platform/first-effect.md) :
  fichiers d'un effet, signatures `fw_*`, format des échantillons,
  déclaration des paramètres, budget mémoire et cycles.
- [Organisation OpenGP5](https://github.com/OpenGP5) : dépôts Launchpad
  (appli desktop), NAM-Loader, Dreamcatcher.

*Consulté le 25 décembre 2026. OpenGP5 ne prend en charge que la GP-5, pas
la GP-50.*
