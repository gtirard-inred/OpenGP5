/* Réglages de la pédale (docs/platform/params.md). Valeurs par défaut : la chanson à 94 BPM.
 * Noms courts et tous différents : l'écran tronque les longs, et la sauvegarde s'en sert (ne plus les changer ensuite).
 * La télécommande (docs/seeker/app.js) les retrouve aussi par ces noms.
 * ON (le pied) n'est pas conservé : l'effet est toujours actif à l'allumage.
 * SYNC est caché : il recale le motif, comme s'il était parti au premier pas il y a (valeur % 1000) ms. Les milliers ne
 * servent qu'à changer la valeur à chaque envoi. Le plugin ne montre ni ON ni SYNC : ils restent les deux derniers. */
#define GP5_PARAMS(P, C)                                                                              \
    C(FUZZ,   "Fuzz",   "Fuzz",   2, "Off|On", 1,                    GP5_P_DSP | GP5_P_SAVE)          \
    P(FGAIN,  "Gain",   "Fuzz",   0, 50, 50,          GP5_U_NONE,    GP5_P_DSP | GP5_P_SAVE)  /* dB */ \
    P(FTONE,  "Ton",    "Fuzz",   800, 10000, 6300,   GP5_U_HZ,      GP5_P_DSP | GP5_P_SAVE)          \
    P(FMIX,   "F mix",  "Fuzz",   0, 100, 100,        GP5_U_PERCENT, GP5_P_DSP | GP5_P_SAVE)          \
    P(FLEVEL, "F niv",  "Fuzz",   -300, 60, -120,     GP5_U_DB10,    GP5_P_DSP | GP5_P_SAVE)          \
    C(SEEKER, "Seeker", "Seeker", 2, "Off|On", 1,                    GP5_P_DSP | GP5_P_SAVE)          \
    P(STEPS,  "Pas",    "Seeker", 2, 8, 7,            GP5_U_NONE,    GP5_P_DSP | GP5_P_SAVE)          \
    P(BPM,    "Tempo",  "Seeker", 50, 240, 94,        GP5_U_NONE,    GP5_P_DSP | GP5_P_SAVE)          \
    C(SUBDIV, "Rythme", "Seeker", 4, "Noire|Croche|Triolet|Double", 2, GP5_P_DSP | GP5_P_SAVE)        \
    P(RESO,   "Reso",   "Seeker", 0, 100, 87,         GP5_U_PERCENT, GP5_P_DSP | GP5_P_SAVE)          \
    P(MINHZ,  "Min",    "Seeker", 40, 2000, 155,      GP5_U_HZ,      GP5_P_DSP | GP5_P_SAVE)          \
    P(MAXHZ,  "Max",    "Seeker", 500, 8000, 4600,    GP5_U_HZ,      GP5_P_DSP | GP5_P_SAVE)          \
    P(MIX,    "Mix",    "Seeker", 0, 100, 100,        GP5_U_PERCENT, GP5_P_DSP | GP5_P_SAVE)          \
    P(LEVEL,  "Niveau", "Seeker", -240, 240, -120,    GP5_U_DB10,    GP5_P_DSP | GP5_P_SAVE)          \
    C(ON,     "Effet",  "Pied",   2, "Off|On", 1,                    GP5_P_DSP)                       \
    P(SYNC,   "Sync",   "Pied",   0, 31999, 0,        GP5_U_NONE,    GP5_P_DSP | GP5_P_HIDDEN)
