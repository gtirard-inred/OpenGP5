/* Compile le code son de la pédale tel quel, avec les maths de la pédale. Celles-ci portent les noms du C standard :
 * on les renomme ici pour ne pas remplacer celles du reste du plugin. */
#define sinf gp5m_sinf
#define cosf gp5m_cosf
#define tanf gp5m_tanf
#define expf gp5m_expf
#define exp2f gp5m_exp2f
#define logf gp5m_logf
#define log2f gp5m_log2f
#define log10f gp5m_log10f
#define powf gp5m_powf
#define tanhf gp5m_tanhf
#define floorf gp5m_floorf
#define fmodf gp5m_fmodf
#include "gp5_math.c"
#include "seeker_fx.h"
#include "engine.h"
#include <stdlib.h>
#include <string.h>

struct engine { seeker_fx_t fx; int32_t p[GP5_NPARAMS]; };

engine_t *engine_new(void) { return calloc(1, sizeof(engine_t)); }
void engine_free(engine_t *e) { free(e); }

void engine_init(engine_t *e, float sample_rate, const int32_t *values)
{
    memcpy(e->p, values, sizeof e->p);
    seeker_fx_init(&e->fx, sample_rate, e->p);
}

void engine_param(engine_t *e, uint32_t id, int32_t value)
{
    e->p[id] = value;
    seeker_fx_param(&e->fx, id, e->p);
}

void engine_restart(engine_t *e) { seeker_restart(&e->fx.s); }

void engine_process(engine_t *e, float *mono, int n)
{
    for (int i = 0; i < n; i++) {
        float x = mono[i], y = seeker_fx_tick(&e->fx, x);
        mono[i] = e->fx.wet == 0.0f ? x : y;
    }
}
