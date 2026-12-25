/* Seeker, côté son : relie l'effet (seeker.h) aux réglages (../params.h) et aux blocs audio d'OpenGP5. */
#include "seeker.h"

static seeker_t seeker;
static int32_t was_on;
static float wet;                                /* 0 = son direct, 1 = effet ; fondu au pied, sans clic */
#define FADE_STEP (1.0f / (0.005f * (float)GP5_SAMPLE_RATE))              /* 5 ms */

static void apply_params(void)
{
    seeker_set_time(&seeker, gp5_param(GP5_P_STEPS), (uint32_t)gp5_param(GP5_P_BPM),
                    (uint32_t)gp5_param(GP5_P_SUBDIV) + 1u);
    seeker_set_filter(&seeker, (float)gp5_param(GP5_P_RESO) / 100.0f, (float)gp5_param(GP5_P_MINHZ),
                      (float)gp5_param(GP5_P_MAXHZ));
    seeker_set_output(&seeker, (float)gp5_param(GP5_P_MIX) / 100.0f, (float)gp5_param(GP5_P_LEVEL) / 10.0f);
}

static void fw_init(void)
{
    seeker.sr = (float)GP5_SAMPLE_RATE;
    apply_params();
    seeker_start(&seeker);
    was_on = gp5_param(GP5_P_ON);
    wet = was_on ? 1.0f : 0.0f;
}

static void fw_param(uint32_t id, int32_t value)
{
    if (id == GP5_P_ON) {
        if (value && !was_on) seeker_restart(&seeker);       /* le motif part au moment de l'appui */
        was_on = value;
    } else apply_params();
}

/* intact jusqu'à 0,8, puis arrondi en douceur sans jamais dépasser 1 (pics de résonance, niveau élevé) */
static inline float soft_limit(float x)
{
    float a = fabsf(x);
    if (a <= 0.8f) return x;
    float t = (a - 0.8f) * 5.0f;
    a = 0.8f + 0.2f * t / (1.0f + t);
    return x < 0.0f ? -a : a;
}

static inline int32_t to_sample(float x)
{
    if (x >= 1.0f) return INT32_MAX;
    if (x <= -1.0f) return INT32_MIN;
    return (int32_t)(x * GP5_FULL_SCALE);
}

static void fw_process(const int32_t *in, int32_t *out_left, int32_t *out_right)
{
    float target = gp5_param(GP5_P_ON) ? 1.0f : 0.0f;
    for (uint32_t i = 0; i < GP5_BLOCK; i++) {
        float x = (float)in[i] / GP5_FULL_SCALE;
        float y = soft_limit(seeker_tick(&seeker, x));       /* tourne aussi à l'arrêt : reprise sans à-coup */
        if (wet < target) { wet += FADE_STEP; if (wet > 1.0f) wet = 1.0f; }
        else if (wet > target) { wet -= FADE_STEP; if (wet < 0.0f) wet = 0.0f; }
        int32_t out = wet == 0.0f ? in[i] : to_sample(x + wet * (y - x));
        out_left[i] = out;
        out_right[i] = out;
    }
}

static int fw_command(uint32_t cmd, const uint8_t *p, uint32_t n) { (void)cmd; (void)p; (void)n; return 0; }
