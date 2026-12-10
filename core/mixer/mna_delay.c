#include "mna/mixer.h"
#include "mna_dsp_math.h"
#include <string.h>

void mna_delay_init(mna_delay_t *d, float sample_rate)
{
    if (!d) return;
    memset(d, 0, sizeof(*d));
    d->sample_rate = (sample_rate > 0.0f) ? sample_rate : 44118.0f;
    d->mode = MNA_DELAY_PING_PONG;
    d->div = MNA_DIV_3_16;
    d->feedback = 0.42f;
    d->tone_lp = 0.55f;
    d->return_level = 0.45f;
    mna_delay_set_bpm(d, 132.0f, d->div);
}

void mna_delay_set_bpm(mna_delay_t *d, float bpm, mna_delay_div_t div)
{
    if (!d) return;
    d->div = div;
    float b = mna_clampf(bpm, 40.0f, 240.0f);
    float sec_per_16th = 15.0f / b;
    float mult = 3.0f;
    switch (div) {
    case MNA_DIV_1_16: mult = 1.0f; break;
    case MNA_DIV_1_8D: mult = 3.0f; break; /* dotted 8th = 3 x 16th */
    case MNA_DIV_1_8:  mult = 2.0f; break;
    case MNA_DIV_3_16: mult = 3.0f; break;
    case MNA_DIV_1_4:  mult = 4.0f; break;
    }
    uint32_t smp = (uint32_t)(sec_per_16th * mult * d->sample_rate);
    if (smp < 64u) smp = 64u;
    if (smp >= MNA_DELAY_MAX_SAMPLES) smp = MNA_DELAY_MAX_SAMPLES - 1u;
    d->delay_samples = smp;
}

void mna_delay_process(mna_delay_t *d, float in_l, float in_r, float *out_l, float *out_r)
{
    if (!d || !out_l || !out_r) return;

    uint32_t read_idx = (d->write_idx + MNA_DELAY_MAX_SAMPLES - d->delay_samples) % MNA_DELAY_MAX_SAMPLES;
    float dl = (float)d->buf_l[read_idx] * (1.0f / 16384.0f);
    float dr = (float)d->buf_r[read_idx] * (1.0f / 16384.0f);

    float fb = mna_clampf(d->feedback, 0.0f, 0.92f);
    float lp = mna_clampf(d->tone_lp, 0.1f, 0.95f);

    d->lp_state_l = mna_flush_denormal(d->lp_state_l + (dl - d->lp_state_l) * lp);
    d->lp_state_r = mna_flush_denormal(d->lp_state_r + (dr - d->lp_state_r) * lp);

    float next_l, next_r;
    if (d->mode == MNA_DELAY_PING_PONG) {
        next_l = mna_fast_tanhf(in_l + d->lp_state_r * fb);
        next_r = mna_fast_tanhf(in_r + d->lp_state_l * fb);
    } else {
        next_l = mna_fast_tanhf(in_l + d->lp_state_l * fb);
        next_r = mna_fast_tanhf(in_r + d->lp_state_r * fb);
    }

    d->buf_l[d->write_idx] = (int16_t)(mna_clampf(next_l, -1.9f, 1.9f) * 16384.0f);
    d->buf_r[d->write_idx] = (int16_t)(mna_clampf(next_r, -1.9f, 1.9f) * 16384.0f);
    d->write_idx = (d->write_idx + 1u) % MNA_DELAY_MAX_SAMPLES;

    *out_l = dl * d->return_level;
    *out_r = dr * d->return_level;
}
