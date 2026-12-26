/* Le moteur du plugin : le code son de la pédale (firmwares/seeker/dsp), une instance par piste. */
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct engine engine_t;
engine_t *engine_new(void);
void engine_free(engine_t *e);
void engine_init(engine_t *e, float sample_rate, const int32_t *values);   /* values : ordre de params.h */
void engine_param(engine_t *e, uint32_t id, int32_t value);
void engine_restart(engine_t *e);                                          /* motif au premier pas */
void engine_process(engine_t *e, float *mono, int n);                      /* sur place */
#ifdef __cplusplus
}
#endif
