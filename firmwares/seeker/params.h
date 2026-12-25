/* Réglages du Seeker (docs/platform/params.md). Valeurs par défaut : la chanson à 94 BPM.
 * Noms courts : l'écran les tronque sinon pendant le réglage. Ne plus les changer ensuite, la sauvegarde s'en sert.
 * ON n'est pas conservé : l'effet est toujours actif à l'allumage. */
#define GP5_PARAMS(P, C)                                                                              \
    P(STEPS,  "Pas",        "Motif",  2, 8, 7,         GP5_U_NONE,    GP5_P_DSP | GP5_P_SAVE)         \
    P(BPM,    "Tempo",      "Motif",  50, 240, 94,     GP5_U_NONE,    GP5_P_DSP | GP5_P_SAVE)         \
    C(SUBDIV, "Rythme",     "Motif",  4, "Noire|Croche|Triolet|Double", 2, GP5_P_DSP | GP5_P_SAVE)    \
    P(RESO,   "Reso",       "Filtre", 0, 100, 87,      GP5_U_PERCENT, GP5_P_DSP | GP5_P_SAVE)         \
    P(MINHZ,  "Min",        "Filtre", 40, 2000, 155,   GP5_U_HZ,      GP5_P_DSP | GP5_P_SAVE)         \
    P(MAXHZ,  "Max",        "Filtre", 500, 8000, 4600, GP5_U_HZ,      GP5_P_DSP | GP5_P_SAVE)         \
    P(MIX,    "Mix",        "Sortie", 0, 100, 100,     GP5_U_PERCENT, GP5_P_DSP | GP5_P_SAVE)         \
    P(LEVEL,  "Niveau",     "Sortie", -240, 240, 0,    GP5_U_DB10,    GP5_P_DSP | GP5_P_SAVE)         \
    C(ON,     "Effet",      "Sortie", 2, "Off|On", 1,  GP5_P_DSP)
