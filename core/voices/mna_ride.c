#include "mna/drums.h"
#include "mna_dsp_math.h"
#include <math.h>
#include <string.h>

static const float k_ride_freqs_909[6] = { 342.0f, 518.0f, 761.0f, 1089.0f, 1523.0f, 2117.0f };
static const float k_ride_freqs_808[6] = { 212.0f, 319.0f, 417.0f, 563.0f, 711.0f, 987.0f };

void mna_ride_init(mna_ride_t *r, float sample_rate)
{
    if (!r) return;
    memset(r, 0, sizeof(*r));
    r->sample_rate = (sample_rate > 0.0f) ? sample_rate : 44118.0f;
    r->params.style = MNA_STYLE_909; /* 909-style default for ride */
    r->params.tune = 1.0f;
    r->params.decay_ms = 850.0f;
    r->params.tone = 0.55f;
    r->accent_gain = 1.0f;

    mna_noise_init(&r->noise, 0x41DE0004u);
    mna_svf_init(&r->bp_filt);
    mna_svf_init(&r->hp_filt);
    mna_env_init(&r->amp_env);
}

void mna_ride_set_params(mna_ride_t *r, const mna_ride_params_t *p)
{
    if (!r || !p) return;
    r->params = *p;
    r->params.tune = mna_clampf(p->tune, 0.6f, 1.6f);
    r->params.decay_ms = mna_clampf(p->decay_ms, 200.0f, 2200.0f);
    r->params.tone = mna_clampf(p->tone, 0.0f, 1.0f);
}

void mna_ride_trigger(mna_ride_t *r, bool accent)
{
    if (!r) return;
    r->accent_gain = accent ? 1.25f : 1.0f;
    float bright = accent ? 0.15f : 0.0f;
    float bp_fc = (r->params.style == MNA_STYLE_909)
                  ? (5200.0f + (r->params.tone + bright) * 2400.0f)
                  : (4400.0f + (r->params.tone + bright) * 1800.0f);

    mna_svf_set(&r->bp_filt, bp_fc, 1.4f, r->sample_rate);
    mna_svf_set(&r->hp_filt, 3800.0f, 0.8f, r->sample_rate);
    mna_env_set_times(&r->amp_env, 1.0f, r->params.decay_ms, r->sample_rate);
    mna_env_trigger(&r->amp_env, 1.0f);
}

float mna_ride_tick(mna_ride_t *r)
{
    if (!r || r->amp_env.stage == MNA_ENV_IDLE) return 0.0f;

    const float *freqs = (r->params.style == MNA_STYLE_909) ? k_ride_freqs_909 : k_ride_freqs_808;
    float env = mna_env_tick(&r->amp_env);

    /* Subtle FM shimmer on 909 ride */
    r->fm_phase += (470.0f * r->params.tune) / r->sample_rate;
    if (r->fm_phase >= 1.0f) r->fm_phase -= 1.0f;
    float fm = (r->params.style == MNA_STYLE_909) ? mna_fast_sin_phase(r->fm_phase) * 0.18f : 0.0f;

    float metal = 0.0f;
    for (int i = 0; i < 6; ++i) {
        float inc = (freqs[i] * r->params.tune) / r->sample_rate;
        r->osc_phase[i] += inc;
        if (r->osc_phase[i] >= 1.0f) r->osc_phase[i] -= 1.0f;
        float ph = r->osc_phase[i] + fm;
        ph -= floorf(ph);
        metal += (ph < 0.5f) ? 0.166f : -0.166f;
    }

    if (r->params.style == MNA_STYLE_909) {
        metal = metal * 0.80f + mna_noise_white(&r->noise) * 0.20f;
    }

    float lp, bp, hp, lp2, bp2, hp2;
    mna_svf_tick(&r->bp_filt, metal, &lp, &bp, &hp);
    mna_svf_tick(&r->hp_filt, bp * 0.8f + metal * 0.25f, &lp2, &bp2, &hp2);

    return mna_clampf(hp2 * env * r->accent_gain * 0.7f, -1.2f, 1.2f);
}
