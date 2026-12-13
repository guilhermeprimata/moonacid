#include "mna/drums.h"
#include "mna_dsp_math.h"
#include <math.h>
#include <string.h>

void mna_clap_init(mna_clap_t *c, float sample_rate)
{
    if (!c) return;
    memset(c, 0, sizeof(*c));
    c->sample_rate = (sample_rate > 0.0f) ? sample_rate : 44118.0f;
    c->params.style = MNA_STYLE_808;
    c->params.tone = 0.5f;
    c->params.decay_ms = 220.0f;
    c->params.spread_ms = 10.0f;
    c->accent_gain = 1.0f;

    mna_noise_init(&c->noise, 0xC1A90002u);
    mna_svf_init(&c->bp_filt);
    mna_svf_init(&c->hp_filt);
    mna_env_init(&c->tail_env);
}

void mna_clap_set_params(mna_clap_t *c, const mna_clap_params_t *p)
{
    if (!c || !p) return;
    c->params = *p;
    c->params.tone = mna_clampf(p->tone, 0.0f, 1.0f);
    c->params.decay_ms = mna_clampf(p->decay_ms, 50.0f, 700.0f);
    c->params.spread_ms = mna_clampf(p->spread_ms, 4.0f, 20.0f);
}

void mna_clap_trigger(mna_clap_t *c, bool accent)
{
    if (!c) return;
    c->sample_pos = 0u;
    c->burst_samples = (uint32_t)(c->params.spread_ms * 0.001f * c->sample_rate);
    if (c->burst_samples < 32u) c->burst_samples = 32u;
    c->active = true;
    c->accent_gain = accent ? 1.25f : 1.0f;

    float bp_freq = (c->params.style == MNA_STYLE_808)
                    ? (950.0f + c->params.tone * 550.0f)
                    : (1350.0f + c->params.tone * 900.0f);
    float tail_dec = (c->params.style == MNA_STYLE_808)
                     ? c->params.decay_ms
                     : (c->params.decay_ms * 0.72f);

    mna_svf_set(&c->bp_filt, bp_freq, 1.6f, c->sample_rate);
    mna_svf_set(&c->hp_filt, 450.0f, 0.707f, c->sample_rate);
    mna_env_set_times(&c->tail_env, 1.0f, tail_dec, c->sample_rate);
    mna_env_trigger(&c->tail_env, 1.0f);
}

float mna_clap_tick(mna_clap_t *c)
{
    if (!c || !c->active) return 0.0f;

    float tail = mna_env_tick(&c->tail_env);
    uint32_t b = c->burst_samples;
    float burst_env = 0.0f;

    /* 4 rapid clap bursts spaced by ~spread_ms */
    if (c->sample_pos < 4u * b) {
        uint32_t local = c->sample_pos % b;
        float t = (float)local / (float)b;
        burst_env = mna_fast_expf(-t * 5.0f);
    } else {
        burst_env = 0.55f * tail;
    }

    c->sample_pos++;
    if (c->sample_pos >= 4u * b && c->tail_env.stage == MNA_ENV_IDLE) {
        c->active = false;
    }

    float n = mna_noise_white(&c->noise);
    float lp, bp, hp, lp2, bp2, hp2;
    mna_svf_tick(&c->bp_filt, n, &lp, &bp, &hp);
    mna_svf_tick(&c->hp_filt, bp, &lp2, &bp2, &hp2);

    float out = hp2 * burst_env * c->accent_gain * 1.4f;
    return mna_clampf(mna_fast_tanhf(out), -1.2f, 1.2f);
}
