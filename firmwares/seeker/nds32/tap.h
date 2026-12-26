/* Tap tempo : une suite d'appuis (en ms) -> un tempo. Même calcul que docs/seeker/tap.js. */
#ifndef TAP_H
#define TAP_H
#include <stdint.h>

#define TAP_MAX 5u                       /* moyenne sur les 4 derniers intervalles au plus */
typedef struct { uint32_t t[TAP_MAX]; unsigned n; } tap_t;

/* un appui à l'instant now. Rend le tempo, ou 0 s'il en faut encore un */
static int32_t tap_add(tap_t *k, uint32_t now)
{
    if (k->n) {
        uint32_t d = now - k->t[k->n - 1];
        if (d < 200u) return 0;                                      /* rebond : ignoré */
        if (d > 2000u) k->n = 0;                                     /* une pause : on recommence */
        else if (k->n >= 2u) {                                       /* un autre tempo : on repart du dernier appui */
            uint32_t mean = (k->t[k->n - 1] - k->t[0]) / (k->n - 1);
            if (d * 4u < mean * 3u || d * 4u > mean * 5u) { k->t[0] = k->t[k->n - 1]; k->n = 1; }
        }
    }
    if (k->n == TAP_MAX) {
        for (unsigned i = 1; i < TAP_MAX; i++) k->t[i - 1] = k->t[i];
        k->n--;
    }
    k->t[k->n++] = now;
    if (k->n < 2u) return 0;
    uint32_t span = k->t[k->n - 1] - k->t[0];
    return (int32_t)((60000u * (k->n - 1) + span / 2u) / span);
}
#endif
