/* Seeker, côté son sur la pédale : relie l'effet (seeker_fx.h) aux blocs audio d'OpenGP5. */
#include "seeker_fx.h"

static seeker_fx_t fx;

static void fw_init(void) { seeker_fx_init(&fx, (float)GP5_SAMPLE_RATE, gp5_param_values); }

static void fw_param(uint32_t id, int32_t value) { (void)value; seeker_fx_param(&fx, id, gp5_param_values); }

static inline int32_t to_sample(float x)
{
    if (x >= 1.0f) return INT32_MAX;
    if (x <= -1.0f) return INT32_MIN;
    return (int32_t)(x * GP5_FULL_SCALE);
}

static void fw_process(const int32_t *in, int32_t *out_left, int32_t *out_right)
{
    for (uint32_t i = 0; i < GP5_BLOCK; i++) {
        float y = seeker_fx_tick(&fx, (float)in[i] / GP5_FULL_SCALE);
        int32_t out = fx.wet == 0.0f ? in[i] : to_sample(y);         /* coupé : le son d'entrée, bit pour bit */
        out_left[i] = out;
        out_right[i] = out;
    }
}

static int fw_command(uint32_t cmd, const uint8_t *p, uint32_t n) { (void)cmd; (void)p; (void)n; return 0; }
