# Seeker GP5, plugin Audio Unit

La fuzz et le Seeker de la pédale, à essayer dans Logic. Le plugin compile le même code son (`firmwares/seeker/dsp/`) et lit
les mêmes réglages (`firmwares/seeker/params.h`) : modifier l'un modifie l'autre.

- Compiler et installer : `plugin/build.sh` (outils en ligne de commande d'Apple et CMake ; télécharge JUCE 9.0.7).
- Valider : `auval -v aufx SkG5 InRd`
- Comparer au firmware : `python3 plugin/test/compare.py basse.wav` (WAV à 44,1 kHz)
- Changer l'aspect : couleurs et disposition dans `src/editor.h`, potentiomètre dans `docs/seeker/potentiometre.svg`
  (partagé avec la télécommande).

Différences avec la pédale :

- le motif repart au premier pas au démarrage de la lecture, comme un appui sur le pied à cet instant ;
- le pied de la pédale est le bouton marche/arrêt du plugin dans Logic ;
- une piste stéréo est ramenée en mono, car la pédale a une entrée mono ;
- le plugin suit la fréquence du projet, le firmware tourne à 44,1 kHz.

JUCE est sous licence AGPLv3 ou commerciale : à regarder avant de distribuer le plugin.
