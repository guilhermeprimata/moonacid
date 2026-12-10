#include "mna_osc.h"
#include "mna_dsp_math.h"
#include <math.h>

void mna_osc_init(mna_osc_t *o)
{
    if (!o) return;
    o->phase = 0.0f;
    o->phase_inc = 0.0f;
    o->tri_state = 0.0f;
}

void mna_osc_set_freq(mna_osc_t *o, float freq_hz, float sample_rate)
{
    if (!o || sample_rate <= 0.0f) return;
    float f = mna_clampf(freq_hz, 0.1f, sample_rate * 0.45f);
    o->phase_inc = f / sample_rate;
}

float mna_poly_blep(float t, float dt)
{
    if (dt <= 0.0f) return 0.0f;
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0f;
    } else if (t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

float mna_osc_tick(mna_osc_t *o, mna_wave_t wave)
{
    float p = o->phase;
    float dt = o->phase_inc;
    float out = 0.0f;

    switch (wave) {
    case MNA_WAVE_SAW: {
        out = (2.0f * p - 1.0f) - mna_poly_blep(p, dt);
        break;
    }
    case MNA_WAVE_SQUARE: {
        out = (p < 0.5f) ? 1.0f : -1.0f;
        out += mna_poly_blep(p, dt);
        float p2 = p + 0.5f;
        if (p2 >= 1.0f) p2 -= 1.0f;
        out -= mna_poly_blep(p2, dt);
        break;
    }
    case MNA_WAVE_SINE: {
        out = sinf(MNA_TWO_PI * p);
        break;
    }
    case MNA_WAVE_TRI: {
        float sq = (p < 0.5f) ? 1.0f : -1.0f;
        sq += mna_poly_blep(p, dt);
        float p2 = p + 0.5f;
        if (p2 >= 1.0f) p2 -= 1.0f;
        sq -= mna_poly_blep(p2, dt);
        /* Leaky integration of PolyBLEP square -> bandlimited triangle */
        o->tri_state = mna_flush_denormal(dt * sq * 4.0f + (1.0f - dt * 0.1f) * o->tri_state);
        out = mna_clampf(o->tri_state, -1.2f, 1.2f);
        break;
    }
    }

    p += dt;
    if (p >= 1.0f) p -= 1.0f;
    o->phase = p;
    return out;
}

float mna_osc_tick_naive_saw(mna_osc_t *o)
{
    float out = 2.0f * o->phase - 1.0f;
    o->phase += o->phase_inc;
    if (o->phase >= 1.0f) o->phase -= 1.0f;
    return out;
}
