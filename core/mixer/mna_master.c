#include "mna/mixer.h"
#include "mna_dsp_math.h"
#include <math.h>
#include <string.h>

void mna_master_init(mna_master_t *m, float sample_rate)
{
    if (!m) return;
    memset(m, 0, sizeof(*m));
    m->sample_rate = (sample_rate > 0.0f) ? sample_rate : 44118.0f;
    m->last_dj = -1.0f;
    m->dj_filter = 0.5f; /* bypass */
    m->dj_reso = 1.2f;
    mna_svf_init(&m->svf_l);
    mna_svf_init(&m->svf_r);

    m->crush_mix = 0.0f;
    m->crush_bits = 8u;
    m->crush_hold = 1u;

    mna_comp_init(&m->comp, m->sample_rate);
    mna_comp_set(&m->comp, 0.55f, 3.0f, 5.0f, 120.0f, 1.1f, 0.35f, m->sample_rate);
    m->limiter_env = 0.0f;
    m->master_gain = 1.0f;
}

void mna_master_process(mna_master_t *m, float *l, float *r)
{
    if (!m || !l || !r) return;

    float xl = *l;
    float xr = *r;

    /* 1. Bipolar DJ Filter (0.5 = bypass, <0.5 = LP, >0.5 = HP) */
    float dj = mna_clampf(m->dj_filter, 0.0f, 1.0f);
    bool update = dj!=m->last_dj || m->dj_reso!=m->last_dj_reso;
    m->last_dj=dj; m->last_dj_reso=m->dj_reso;
    if (fabsf(dj - 0.5f) > 0.02f) {
        float fc;
        if (dj < 0.5f) {
            if(update) {
            float t = dj / 0.48f; /* 0..1 */
            fc = 80.0f * mna_fast_powf(200.0f, t);
            mna_svf_set(&m->svf_l, fc, m->dj_reso, m->sample_rate);
            mna_svf_set(&m->svf_r, fc, m->dj_reso, m->sample_rate);
            }
            float lp, bp, hp;
            mna_svf_tick(&m->svf_l, xl, &lp, &bp, &hp);
            xl = lp;
            mna_svf_tick(&m->svf_r, xr, &lp, &bp, &hp);
            xr = lp;
        } else {
            if(update) {
            float t = (dj - 0.52f) / 0.48f; /* 0..1 */
            fc = 40.0f * mna_fast_powf(220.0f, t);
            mna_svf_set(&m->svf_l, fc, m->dj_reso, m->sample_rate);
            mna_svf_set(&m->svf_r, fc, m->dj_reso, m->sample_rate);
            }
            float lp, bp, hp;
            mna_svf_tick(&m->svf_l, xl, &lp, &bp, &hp);
            xl = hp;
            mna_svf_tick(&m->svf_r, xr, &lp, &bp, &hp);
            xr = hp;
        }
    }

    /* 2. Bitcrusher / Decimator */
    if (m->crush_mix > 0.001f) {
        uint8_t hold = (m->crush_hold >= 1u) ? m->crush_hold : 1u;
        if (m->hold_cnt == 0u) {
            uint8_t bits = m->crush_bits < 2u ? 2u : (m->crush_bits > 16u ? 16u : m->crush_bits);
            float steps = (float)(1u << (bits - 1u));
            m->hold_l = floorf(xl * steps + 0.5f) / steps;
            m->hold_r = floorf(xr * steps + 0.5f) / steps;
        }
        m->hold_cnt = (uint8_t)((m->hold_cnt + 1u) % hold);
        xl = mna_lerpf(xl, m->hold_l, m->crush_mix);
        xr = mna_lerpf(xr, m->hold_r, m->crush_mix);
    }

    /* 3. Master Compressor */
    float key = 0.5f * (fabsf(xl) + fabsf(xr));
    mna_comp_process_stereo(&m->comp, &xl, &xr, key);

    xl *= m->master_gain;
    xr *= m->master_gain;

    /* 4. Always-active Protection Limiter + soft-knee ceiling (<= -0.13 dBFS / 0.985f) */
    float pk = fmaxf(fabsf(xl), fabsf(xr));
    float lim_coeff = (pk > m->limiter_env) ? 0.65f : 0.002f;
    m->limiter_env = mna_flush_denormal(m->limiter_env + (pk - m->limiter_env) * lim_coeff);
    if (m->limiter_env > 0.92f) {
        float g = 0.92f / m->limiter_env;
        xl *= g;
        xr *= g;
    }
    /* Smooth rational soft-clipper above 0.90f prevents harsh digital hard-clipping transients */
    if (fabsf(xl) > 0.90f) {
        float sgn = (xl >= 0.0f) ? 1.0f : -1.0f;
        float d = fabsf(xl) - 0.90f;
        xl = sgn * (0.90f + (0.085f * d) / (0.085f + d));
    }
    if (fabsf(xr) > 0.90f) {
        float sgn = (xr >= 0.0f) ? 1.0f : -1.0f;
        float d = fabsf(xr) - 0.90f;
        xr = sgn * (0.90f + (0.085f * d) / (0.085f + d));
    }

    *l = mna_clampf(xl, -0.985f, 0.985f);
    *r = mna_clampf(xr, -0.985f, 0.985f);
}
