/* Toute la chaîne : entrée -> fuzz -> Seeker -> limiteur -> sortie, avec les réglages (../params.h) et les fondus.
 * Partagée par la pédale (firmware.h) et le plugin Audio Unit (plugin/), pour un son identique.
 * p : les valeurs des réglages, dans l'ordre de params.h. */
#ifndef SEEKER_FX_H
#define SEEKER_FX_H
#include "gp5_params.h"
#include "fuzz.h"
#include "seeker.h"

typedef struct {
    fuzz_t fuzz;
    seeker_t s;
    int32_t fuzz_on, seeker_on, on;              /* les deux blocs, et le pied */
    float fuzz_wet, seeker_wet, wet;             /* 0 = coupé, 1 = actif ; fondus de 5 ms, sans clic */
    float fade;
} seeker_fx_t;

static void seeker_fx_apply(seeker_fx_t *fx, const int32_t *p)
{
    fuzz_set(&fx->fuzz, fx->s.sr, (float)p[GP5_P_FGAIN], (float)p[GP5_P_FTONE], (float)p[GP5_P_FMIX] / 100.0f,
             (float)p[GP5_P_FLEVEL] / 10.0f);
    seeker_set_time(&fx->s, p[GP5_P_STEPS], (uint32_t)p[GP5_P_BPM], (uint32_t)p[GP5_P_SUBDIV] + 1u);
    seeker_set_filter(&fx->s, (float)p[GP5_P_RESO] / 100.0f, (float)p[GP5_P_MINHZ], (float)p[GP5_P_MAXHZ]);
    seeker_set_output(&fx->s, (float)p[GP5_P_MIX] / 100.0f, (float)p[GP5_P_LEVEL] / 10.0f);
}

/* le motif part au premier pas au moment où le Seeker se fait entendre */
static void seeker_fx_switches(seeker_fx_t *fx, const int32_t *p)
{
    int32_t heard = fx->on && fx->seeker_on;
    fx->fuzz_on = p[GP5_P_FUZZ];
    fx->seeker_on = p[GP5_P_SEEKER];
    fx->on = p[GP5_P_ON];
    if (fx->on && fx->seeker_on && !heard) seeker_restart(&fx->s);
}

static void seeker_fx_init(seeker_fx_t *fx, float sample_rate, const int32_t *p)
{
    static const seeker_fx_t zero;
    *fx = zero;
    fx->s.sr = sample_rate;
    fx->fade = 1.0f / (0.005f * sample_rate);
    fuzz_start(&fx->fuzz, sample_rate);
    seeker_fx_apply(fx, p);
    seeker_start(&fx->s);
    seeker_fx_switches(fx, p);
    fx->fuzz_wet = fx->fuzz_on ? 1.0f : 0.0f;
    fx->seeker_wet = fx->seeker_on ? 1.0f : 0.0f;
    fx->wet = fx->on ? 1.0f : 0.0f;
}

/* le réglage id vient de changer (p contient déjà la nouvelle valeur) */
static void seeker_fx_param(seeker_fx_t *fx, uint32_t id, const int32_t *p)
{
    if (id == GP5_P_ON || id == GP5_P_FUZZ || id == GP5_P_SEEKER) seeker_fx_switches(fx, p);
    else if (id == GP5_P_SYNC) seeker_sync(&fx->s, (uint32_t)p[id] % 1000u);
    else seeker_fx_apply(fx, p);
}

/* intact jusqu'à 0,8, puis arrondi en douceur sans jamais dépasser 1 (pics de résonance, niveau élevé) */
static inline float seeker_soft_limit(float x)
{
    float a = fabsf(x);
    if (a <= 0.8f) return x;
    float t = (a - 0.8f) * 5.0f;
    a = 0.8f + 0.2f * t / (1.0f + t);
    return x < 0.0f ? -a : a;
}

static inline float seeker_fade(float wet, int32_t on, float step)
{
    if (on) return wet + step < 1.0f ? wet + step : 1.0f;
    return wet - step > 0.0f ? wet - step : 0.0f;
}

static inline float seeker_fx_tick(seeker_fx_t *fx, float x)
{
    fx->fuzz_wet = seeker_fade(fx->fuzz_wet, fx->fuzz_on, fx->fade);
    fx->seeker_wet = seeker_fade(fx->seeker_wet, fx->seeker_on, fx->fade);
    fx->wet = seeker_fade(fx->wet, fx->on, fx->fade);

    /* les blocs tournent aussi quand ils sont coupés : reprise sans à-coup */
    float y = x + fx->fuzz_wet * (fuzz_tick(&fx->fuzz, x) - x);
    y += fx->seeker_wet * (seeker_tick(&fx->s, y) - y);
    return x + fx->wet * (seeker_soft_limit(y) - x);
}
#endif
