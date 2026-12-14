#include "mna/mixer.h"
#include "mna_dsp_math.h"
#include <math.h>
#include <string.h>

void mna_comp_init(mna_comp_t *c, float sample_rate)
{
    if (!c) return;
    memset(c, 0, sizeof(*c));
    mna_comp_set(c, 0.35f, 4.0f, 3.0f, 110.0f, 1.0f, 0.0f, sample_rate);
}

void mna_comp_set(mna_comp_t *c, float threshold, float ratio,
                  float atk_ms, float rel_ms, float makeup, float amount, float sr)
{
    if (!c || sr <= 0.0f) return;
    c->threshold = mna_clampf(threshold, 0.05f, 1.0f);
    c->ratio = mna_clampf(ratio, 1.0f, 16.0f);
    c->makeup = mna_clampf(makeup, 0.5f, 4.0f);
    c->amount = mna_clampf(amount, 0.0f, 1.0f);
    c->gain_tick=0u; c->cached_gain=1.0f;

    float sa = (atk_ms > 0.1f ? atk_ms : 0.1f) * 0.001f * sr;
    float srel = (rel_ms > 5.0f ? rel_ms : 5.0f) * 0.001f * sr;
    c->atk_coeff = 1.0f - expf(-1.0f / sa);
    c->rel_coeff = 1.0f - expf(-1.0f / srel);
}

void mna_comp_process_stereo(mna_comp_t *c, float *l, float *r, float sc_key)
{
    if (!c || !l || !r || c->amount <= 0.001f) return;

    float abs_key = fabsf(sc_key);
    float coeff = (abs_key > c->env) ? c->atk_coeff : c->rel_coeff;
    c->env = mna_flush_denormal(c->env + (abs_key - c->env) * coeff);

    if ((c->gain_tick++ & 7u)==0u) {
    float gain = 1.0f;
    if (c->env > c->threshold) {
        float over = c->env / c->threshold;
        float target = mna_fast_powf(over, (1.0f / c->ratio) - 1.0f);
        gain = target;
    }

    c->cached_gain=gain;
    }
    float eff_gain = mna_lerpf(1.0f, c->cached_gain * c->makeup, c->amount);
    *l *= eff_gain;
    *r *= eff_gain;
}
