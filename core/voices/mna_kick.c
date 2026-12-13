#include "mna/drums.h"
#include "mna_dsp_math.h"
#include <math.h>
#include <string.h>

void mna_kick_init(mna_kick_t *k, float sample_rate)
{
    if (!k) return;
    memset(k, 0, sizeof(*k));
    k->sample_rate = (sample_rate > 0.0f) ? sample_rate : 44118.0f;
    k->params.style = MNA_STYLE_909;
    k->params.tune_hz = 50.0f;
    k->params.decay_ms = 380.0f;
    k->params.tone = 0.55f;
    k->params.drive = 0.25f;
    k->accent_gain = 1.0f;

    mna_env_init(&k->amp_env);
    mna_env_init(&k->pitch_env);
    mna_env_init(&k->click_env);
    mna_noise_init(&k->noise, 0xA11CE001u);
    mna_svf_init(&k->click_filt);
    mna_svf_set(&k->click_filt, 2200.0f, 1.2f, k->sample_rate);
}

void mna_kick_set_params(mna_kick_t *k, const mna_kick_params_t *p)
{
    if (!k || !p) return;
    k->params = *p;
    k->params.tune_hz = mna_clampf(p->tune_hz, 32.0f, 95.0f);
    k->params.decay_ms = mna_clampf(p->decay_ms, 50.0f, 1200.0f);
    k->params.tone = mna_clampf(p->tone, 0.0f, 1.0f);
    k->params.drive = mna_clampf(p->drive, 0.0f, 1.0f);
}

void mna_kick_trigger(mna_kick_t *k, bool accent)
{
    if (!k) return;
    k->phase = 0.0f;
    k->accent_gain = accent ? 1.25f : 1.0f;

    if (k->params.style == MNA_STYLE_808) {
        /* 808-style bridged-T resonator: long pure sine tail, subtle fast pitch drop, micro-click */
        mna_env_set_times(&k->amp_env, 0.5f, k->params.decay_ms * 1.25f, k->sample_rate);
        mna_env_set_times(&k->pitch_env, 0.2f, 28.0f, k->sample_rate);
        mna_env_set_times(&k->click_env, 0.1f, 3.5f, k->sample_rate);
        mna_svf_set(&k->click_filt, 1600.0f + k->params.tone * 1400.0f, 1.0f, k->sample_rate);
    } else {
        /* 909-style punchy kick: aggressive pitch sweep + transient click */
        mna_env_set_times(&k->amp_env, 0.4f, k->params.decay_ms * 0.85f, k->sample_rate);
        mna_env_set_times(&k->pitch_env, 0.2f, 45.0f, k->sample_rate);
        mna_env_set_times(&k->click_env, 0.1f, 7.0f, k->sample_rate);
        mna_svf_set(&k->click_filt, 2400.0f + k->params.tone * 2200.0f, 1.4f, k->sample_rate);
    }

    mna_env_trigger(&k->amp_env, 1.0f);
    mna_env_trigger(&k->pitch_env, 1.0f);
    mna_env_trigger(&k->click_env, 1.0f);
}

float mna_kick_tick(mna_kick_t *k)
{
    if (!k || k->amp_env.stage == MNA_ENV_IDLE) return 0.0f;

    float amp = mna_env_tick(&k->amp_env);
    float pe  = mna_env_tick(&k->pitch_env);
    float ce  = mna_env_tick(&k->click_env);

    float sweep = (k->params.style == MNA_STYLE_808)
                  ? (k->params.tune_hz * (1.0f + pe * 1.1f))
                  : (k->params.tune_hz + pe * (135.0f + k->params.tone * 45.0f));

    k->phase += sweep / k->sample_rate;
    if (k->phase >= 1.0f) k->phase -= 1.0f;

    float body = mna_fast_sin_phase(k->phase);
    if (k->params.style == MNA_STYLE_909) {
        /* Slight triangle-like odd harmonic warmth on 909 body */
        body = mna_fast_tanhf(body * (1.15f + k->params.drive * 0.8f));
    }

    float click_src = mna_noise_white(&k->noise) * 0.5f + 0.5f;
    float clp, cbp, chp;
    mna_svf_tick(&k->click_filt, click_src, &clp, &cbp, &chp);
    float click = cbp * ce * (0.18f + k->params.tone * 0.55f);

    float raw = (body * amp + click) * k->accent_gain;
    float drv = 1.0f + k->params.drive * 2.5f;
    return mna_clampf(mna_fast_tanhf(raw * drv) * 0.85f, -1.2f, 1.2f);
}

void mna_drums_init(mna_drums_kit_t *kit, float sample_rate)
{
    if (!kit) return;
    mna_kick_init(&kit->kick, sample_rate);
    mna_ride_init(&kit->ride, sample_rate);
    mna_clap_init(&kit->clap, sample_rate);
    mna_hihats_init(&kit->hihats, sample_rate);
}
