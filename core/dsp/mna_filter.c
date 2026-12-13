#include "mna_filter.h"
#include "mna_dsp_math.h"
#include <math.h>

void mna_svf_init(mna_svf_t *f)
{
    if (!f) return;
    f->ic1eq = 0.0f;
    f->ic2eq = 0.0f;
    f->g = 0.1f;
    f->k = 1.0f;
    f->a1 = 1.0f;
    f->a2 = 0.0f;
    f->a3 = 0.0f;
}

void mna_svf_set(mna_svf_t *f, float cutoff_hz, float q, float sample_rate)
{
    if (!f || sample_rate <= 0.0f) return;
    float fc = mna_clampf(cutoff_hz, 10.0f, sample_rate * 0.45f);
    float q_clamped = mna_clampf(q, 0.5f, 20.0f);
    f->g = mna_fast_tanf(MNA_PI * fc / sample_rate);
    f->k = 1.0f / q_clamped;
    f->a1 = 1.0f / (1.0f + f->g * (f->g + f->k));
    f->a2 = f->g * f->a1;
    f->a3 = f->g * f->a2;
}

void mna_svf_tick(mna_svf_t *f, float in, float *out_lp, float *out_bp, float *out_hp)
{
    float v3 = in - f->ic2eq;
    float v1 = f->a1 * f->ic1eq + f->a2 * v3;
    float v2 = f->ic2eq + f->a2 * f->ic1eq + f->a3 * v3;
    f->ic1eq = mna_flush_denormal(2.0f * v1 - f->ic1eq);
    f->ic2eq = mna_flush_denormal(2.0f * v2 - f->ic2eq);

    if (out_lp) *out_lp = v2;
    if (out_bp) *out_bp = v1;
    if (out_hp) *out_hp = in - f->k * v1 - v2;
}

void mna_onepole_init(mna_onepole_t *f)
{
    if (!f) return;
    f->z1 = 0.0f;
    f->g = 0.1f;
}

void mna_onepole_set(mna_onepole_t *f, float cutoff_hz, float sample_rate)
{
    if (!f || sample_rate <= 0.0f) return;
    float fc = mna_clampf(cutoff_hz, 5.0f, sample_rate * 0.45f);
    float wd = mna_fast_tanf(MNA_PI * fc / sample_rate);
    f->g = wd / (1.0f + wd);
}

float mna_onepole_lp(mna_onepole_t *f, float in)
{
    float v = (in - f->z1) * f->g;
    float y = v + f->z1;
    f->z1 = mna_flush_denormal(y + v);
    return y;
}

float mna_onepole_hp(mna_onepole_t *f, float in)
{
    return in - mna_onepole_lp(f, in);
}

void mna_diode_init(mna_diode_ladder_t *f)
{
    if (!f) return;
    for (int i = 0; i < 4; ++i) f->s[i] = 0.0f;
    f->g = 0.1f;
    f->k = 0.0f;
    f->drive = 1.0f;
    f->mode_18db = 1; /* classic 18 dB/oct default */
}

void mna_diode_set(mna_diode_ladder_t *f, float cutoff_hz, float reso_0_1, float sample_rate)
{
    if (!f || sample_rate <= 0.0f) return;
    float fc = mna_clampf(cutoff_hz, 15.0f, sample_rate * 0.42f);
    float r = mna_clampf(reso_0_1, 0.0f, 1.0f);
    float wd = mna_fast_tanf(MNA_PI * fc / sample_rate);
    f->g = wd / (1.0f + wd);
    /* Self-oscillation threshold ~17 in diode ladder; keep <= 16.5 for musical control */
    f->k = r * (f->mode_18db ? 14.5f : 16.0f);
}

float mna_diode_tick(mna_diode_ladder_t *f, float in)
{
    float g = f->g;
    float g2 = g * g;
    float g3 = g2 * g;
    float g4 = g3 * g;

    /* Zero-delay feedback solution for 4 cascaded TPT 1-pole stages */
    float G = g4;
    float S = g3 * f->s[0] + g2 * f->s[1] + g * f->s[2] + f->s[3];

    /* Slight asymmetric feedback shaping characteristic of diode ladder */
    float x = mna_fast_tanhf(in * f->drive);
    float u = mna_fast_tanhf(((x - f->k * S) / (1.0f + f->k * G)) * 0.5f) * 2.0f;

    /* 4 cascaded TPT stages with gentle inter-stage diode nonlinearity */
    float v0 = (u - f->s[0]) * g;
    float y0 = mna_fast_tanhf((v0 + f->s[0]) * 0.5f) * 2.0f;
    f->s[0] = mna_flush_denormal(y0 + v0);

    float v1 = (y0 - f->s[1]) * g;
    float y1 = mna_fast_tanhf((v1 + f->s[1]) * 0.5f) * 2.0f;
    f->s[1] = mna_flush_denormal(y1 + v1);

    float v2 = (y1 - f->s[2]) * g;
    float y2 = mna_fast_tanhf((v2 + f->s[2]) * 0.5f) * 2.0f;
    f->s[2] = mna_flush_denormal(y2 + v2);

    float v3 = (y2 - f->s[3]) * g;
    float y3 = mna_fast_tanhf((v3 + f->s[3]) * 0.5f) * 2.0f;
    f->s[3] = mna_flush_denormal(y3 + v3);

    if (f->mode_18db) {
        /* 3-pole / asymmetric blend gives 18 dB/oct rolloff character */
        return 0.65f * y2 + 0.35f * y3;
    }
    return y3;
}
