#include "mna/mixer.h"
#include "mna_dsp_math.h"
#include <string.h>

void mna_reverb_init(mna_reverb_t *r)
{
    if (!r) return;
    memset(r, 0, sizeof(*r));
    r->decay = 0.65f;
    r->damping = 0.45f;
    r->return_level = 0.35f;
}

void mna_reverb_process(mna_reverb_t *r, float in_l, float in_r, float *out_l, float *out_r)
{
    if (!r || !out_l || !out_r) return;

    static const uint32_t lens[4] = { MNA_REV_LEN0, MNA_REV_LEN1, MNA_REV_LEN2, MNA_REV_LEN3 };
    int16_t *bufs[4] = { r->d0, r->d1, r->d2, r->d3 };

    float t[4];
    for (int i = 0; i < 4; ++i) {
        float s = (float)bufs[i][r->idx[i]] * (1.0f / 16384.0f);
        r->lp[i] = mna_flush_denormal(r->lp[i] + (s - r->lp[i]) * (1.0f - mna_clampf(r->damping, 0.05f, 0.9f)));
        t[i] = r->lp[i];
    }

    /* 4x4 Householder feedback matrix */
    float sum = 0.5f * (t[0] + t[1] + t[2] + t[3]);
    float g = mna_clampf(r->decay, 0.1f, 0.88f);
    float mono = (in_l + in_r) * 0.5f;

    float w[4];
    w[0] = (t[0] - sum) * g + mono * 0.5f;
    w[1] = (t[1] - sum) * g + in_l * 0.5f;
    w[2] = (t[2] - sum) * g - mono * 0.5f;
    w[3] = (t[3] - sum) * g + in_r * 0.5f;

    for (int i = 0; i < 4; ++i) {
        bufs[i][r->idx[i]] = (int16_t)(mna_clampf(w[i], -1.9f, 1.9f) * 16384.0f);
        r->idx[i] = (r->idx[i] + 1u) % lens[i];
    }

    *out_l = (t[0] + t[1] - t[2]) * 0.5f * r->return_level;
    *out_r = (t[0] - t[1] + t[3]) * 0.5f * r->return_level;
}
