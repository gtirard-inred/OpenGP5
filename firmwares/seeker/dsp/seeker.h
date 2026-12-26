/* Seeker : filtre résonant à pas séquencés, au tempo. Traduction en C de seeker/Seeker.h (la référence).
 *
 * Deux différences voulues avec l'original :
 *   - la position dans le pas est un entier 32 bits (un pas = 2^32) : en float, le motif pouvait dériver de
 *     40 ms en 4 minutes ;
 *   - la fréquence de chaque pas (logf) est calculée quand un réglage change, pas à chaque échantillon. */
#ifndef SEEKER_H
#define SEEKER_H
#include <stdint.h>
#include "gp5_math.h"

#define SEEKER_MAX_STEPS 8
#define SEEKER_GLIDE_MS  5.0f                    /* glissement entre deux pas, évite les clics */

/* hauteur de chaque pas entre la fréquence basse (0) et haute (1), échelle logarithmique */
static const float seeker_pattern[SEEKER_MAX_STEPS] = { 0.15f, 0.85f, 0.45f, 1.0f, 0.3f, 0.7f, 0.55f, 0.9f };

typedef struct {
    /* calculés à partir des réglages */
    float sr, glide, k, gain, mix;
    float target[SEEKER_MAX_STEPS];              /* log de la fréquence de chaque pas */
    uint32_t inc;                                /* avance par échantillon, un pas = 2^32 */
    int steps;
    /* état */
    float ic1, ic2, a1, a2, a3;                  /* filtre à variable d'état TPT (Zavalishin) */
    float cur;                                   /* log de la fréquence actuelle */
    uint32_t phase, count;
    int step;
} seeker_t;

static void seeker_update_filter(seeker_t *s)
{
    /* (fminf / fmaxf de gp5_math.h ne se lient pas sur le DSP : comparaisons simples) */
    float fc = expf(s->cur), nyq = 0.49f * s->sr;
    if (fc > nyq) fc = nyq;
    if (fc < 10.0f) fc = 10.0f;
    float g = tanf(GP5_PI * fc / s->sr);
    s->a1 = 1.0f / (1.0f + g * (g + s->k));
    s->a2 = g * s->a1;
    s->a3 = g * s->a2;
}

/* steps_per_beat : 1 noire, 2 croche, 3 triolet, 4 double-croche */
static void seeker_set_time(seeker_t *s, int steps, uint32_t bpm, uint32_t steps_per_beat)
{
    s->steps = steps < 2 ? 2 : steps > SEEKER_MAX_STEPS ? SEEKER_MAX_STEPS : steps;
    s->inc = (uint32_t)(((uint64_t)(bpm * steps_per_beat) << 32) / (60u * (uint32_t)s->sr));
}

static void seeker_set_filter(seeker_t *s, float reso, float min_hz, float max_hz)
{
    float lo = logf(min_hz), hi = logf(max_hz);
    for (int i = 0; i < SEEKER_MAX_STEPS; i++) s->target[i] = lo + (hi - lo) * seeker_pattern[i];
    s->k = 1.0f / (0.7f + reso * reso * 12.0f);  /* résonance 0..1 -> Q 0,7..12,7 */
}

static void seeker_set_output(seeker_t *s, float mix, float level_db)
{
    s->mix = mix;
    s->gain = gp5_db_to_gain(level_db);
}

/* recommence le motif au premier pas */
static void seeker_restart(seeker_t *s) { s->phase = 0; s->step = 0; }

/* place le motif comme s'il était parti au premier pas il y a ms millisecondes (0..999) */
static void seeker_sync(seeker_t *s, uint32_t ms)
{
    uint64_t pos = (uint64_t)(ms * (uint32_t)s->sr / 1000u) * s->inc;       /* en pas, 32 bits après la virgule */
    s->phase = (uint32_t)pos;
    s->step = (int)((uint32_t)(pos >> 32) % (uint32_t)s->steps);
}

/* d'abord sr, puis les trois seeker_set_*, puis ceci */
static void seeker_start(seeker_t *s)
{
    s->glide = 1.0f - expf(-1000.0f / (SEEKER_GLIDE_MS * s->sr + 1.0f));
    s->ic1 = s->ic2 = 0.0f;
    s->count = 0;
    s->cur = s->target[0];
    seeker_restart(s);
    seeker_update_filter(s);
}

static inline float seeker_tick(seeker_t *s, float x)
{
    s->phase += s->inc;
    if (s->phase < s->inc) s->step++;            /* l'entier a fait un tour : pas suivant */
    if (s->step >= s->steps) s->step = 0;

    s->cur += (s->target[s->step] - s->cur) * s->glide;
    if ((s->count++ & 7u) == 0) seeker_update_filter(s);

    float v3 = x - s->ic2;
    float v1 = s->a1 * s->ic1 + s->a2 * v3;
    float v2 = s->ic2 + s->a2 * s->ic1 + s->a3 * v3;      /* passe-bas */
    s->ic1 = 2.0f * v1 - s->ic1;
    s->ic2 = 2.0f * v2 - s->ic2;
    return s->gain * (x + s->mix * (v2 - x));
}
#endif
