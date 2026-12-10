#include "mna_env.h"
#include "mna_dsp_math.h"
#include <math.h>

void mna_env_init(mna_env_t *e)
{
    if (!e) return;
    e->stage = MNA_ENV_IDLE;
    e->value = 0.0f;
    e->attack_coeff = 0.1f;
    e->decay_coeff = 0.999f;
    e->level = 1.0f;
}

void mna_env_set_times(mna_env_t *e, float attack_ms, float decay_ms, float sample_rate)
{
    if (!e || sample_rate <= 0.0f) return;
    if (attack_ms <= 0.05f) {
        e->attack_coeff = 1.0f;
    } else {
        float sa = (attack_ms * 0.001f) * sample_rate;
        e->attack_coeff = 1.0f - expf(-1.0f / sa);
    }

    float sd = (decay_ms > 0.5f ? decay_ms : 0.5f) * 0.001f * sample_rate;
    e->decay_coeff = expf(-1.0f / sd);
}

void mna_env_trigger(mna_env_t *e, float level)
{
    if (!e) return;
    e->value = 0.0f;
    e->level = mna_clampf(level, 0.0f, 4.0f);
    e->stage = MNA_ENV_ATTACK;
}

void mna_env_retrigger(mna_env_t *e, float level)
{
    if (!e) return;
    e->level = mna_clampf(level, 0.0f, 4.0f);
    e->stage = MNA_ENV_ATTACK;
}

float mna_env_tick(mna_env_t *e)
{
    if (!e) return 0.0f;
    if (e->stage == MNA_ENV_ATTACK) {
        /* Target slightly above peak for crisp exponential attack */
        float target = e->level * 1.05f;
        e->value += (target - e->value) * e->attack_coeff;
        if (e->value >= e->level) {
            e->value = e->level;
            e->stage = MNA_ENV_DECAY;
        }
    } else if (e->stage == MNA_ENV_DECAY) {
        e->value = mna_flush_denormal(e->value * e->decay_coeff);
        if (e->value < 1e-5f) {
            e->value = 0.0f;
            e->stage = MNA_ENV_IDLE;
        }
    }
    return e->value;
}
