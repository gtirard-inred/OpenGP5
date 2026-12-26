/* Fuzz pour basse : traduction en C de BassFuzz.h (plugin « Fuzz Seeker »).
 *
 * Sous 150 Hz, le son reste propre à l'intérieur même de la fuzz ; seul le reste est saturé. La saturation
 * limite le repliement par antidérivée (ADAA), sans suréchantillonnage. Réglages fixes : asymétrie 0,2, grave à 0 dB. */
#ifndef FUZZ_H
#define FUZZ_H
#include "gp5_math.h"

#define FUZZ_BIAS    0.2f
#define FUZZ_LOW_HZ  150.0f

typedef struct { float ic1, ic2, k, a1, a2, a3; } svf_t;     /* filtre à variable d'état TPT (Zavalishin) */

static void svf_set(svf_t *f, float fc, float q, float sr)
{
    float nyq = 0.49f * sr;
    if (fc > nyq) fc = nyq;
    if (fc < 10.0f) fc = 10.0f;
    float g = tanf(GP5_PI * fc / sr);
    f->k = 1.0f / q;
    f->a1 = 1.0f / (1.0f + g * (g + f->k));
    f->a2 = g * f->a1;
    f->a3 = g * f->a2;
}

static inline float svf_low(svf_t *f, float x, float *high)  /* rend le passe-bas, et le passe-haut dans *high */
{
    float v3 = x - f->ic2;
    float v1 = f->a1 * f->ic1 + f->a2 * v3;
    float v2 = f->ic2 + f->a2 * f->ic1 + f->a3 * v3;
    f->ic1 = 2.0f * v1 - f->ic1;
    f->ic2 = 2.0f * v2 - f->ic2;
    *high = x - f->k * v1 - v2;
    return v2;
}

typedef struct {
    svf_t split, tone, tone2;
    float gain, mix, level, dc_r;
    float x_prev, f_prev, dc_x, dc_y;
} fuzz_t;

/* saturation douce x - x^3/3, plafonnée à 2/3, et son antidérivée */
static inline float fuzz_shape(float x)
{
    if (x > 1.0f) return 2.0f / 3.0f;
    if (x < -1.0f) return -2.0f / 3.0f;
    return x - x * x * x / 3.0f;
}
static inline float fuzz_integral(float x)
{
    float a = fabsf(x), x2 = x * x;
    if (a > 1.0f) return (2.0f / 3.0f) * a - 0.25f;
    return 0.5f * x2 - x2 * x2 / 12.0f;
}

static void fuzz_set(fuzz_t *f, float sr, float gain_db, float tone_hz, float mix, float level_db)
{
    svf_set(&f->tone, tone_hz, 0.7071f, sr);
    svf_set(&f->tone2, tone_hz * 1.5f, 0.7071f, sr);
    f->gain = gp5_db_to_gain(gain_db);
    f->mix = mix;
    f->level = gp5_db_to_gain(level_db);
}

/* une fois, avec f remis à zéro */
static void fuzz_start(fuzz_t *f, float sr)
{
    svf_set(&f->split, FUZZ_LOW_HZ, 0.7071f, sr);
    f->dc_r = 1.0f - 2.0f * GP5_PI * 20.0f / sr;
}

static inline float fuzz_tick(fuzz_t *f, float x)
{
    float high, unused;
    float low = svf_low(&f->split, x, &high);

    float d = high * f->gain + FUZZ_BIAS, dx = d - f->x_prev, fd = fuzz_integral(d);
    float y = fabsf(dx) > 1e-4f ? (fd - f->f_prev) / dx : fuzz_shape(0.5f * (d + f->x_prev));
    f->x_prev = d;
    f->f_prev = fd;

    float dc = y - f->dc_x + f->dc_r * f->dc_y;              /* retire le continu créé par l'asymétrie */
    f->dc_x = y;
    f->dc_y = dc;

    y = svf_low(&f->tone2, svf_low(&f->tone, dc, &unused), &unused);
    return low + (1.0f - f->mix) * high + f->mix * y * f->level;
}
#endif
