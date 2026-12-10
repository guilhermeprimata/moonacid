#include "mna/drums.h"
#include "mna_dsp_math.h"
#include <math.h>
#include <string.h>

/* Classic 6 inharmonic square oscillator frequencies (Hz) */
static const float k_hat_freqs_808[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f };
static const float k_hat_freqs_909[6] = { 317.0f, 468.0f, 611.0f, 793.0f, 941.0f, 1187.0f };

void mna_hihats_init(mna_hihats_t *h, float sample_rate)
{
    if (!h) return;
    memset(h, 0, sizeof(*h));
    h->sample_rate = (sample_rate > 0.0f) ? sample_rate : 44118.0f;
    h->params.style = MNA_STYLE_808;
    h->params.tune = 1.0f;
    h->params.closed_decay_ms = 55.0f;
    h->params.open_decay_ms = 420.0f;
    h->params.tone = 0.55f;
    h->open_choke_gain = 1.0f;
    /* ~3 ms smooth choke ramp to avoid clicks */
    h->choke_step = 1.0f / (0.003f * h->sample_rate);
    h->closed_acc = 1.0f;
    h->open_acc = 1.0f;

    mna_noise_init(&h->noise, 0x8A750003u);
    mna_svf_init(&h->bp_filt);
    mna_svf_init(&h->hp_filt);
    mna_env_init(&h->closed_env);
    mna_env_init(&h->open_env);
}

void mna_hihats_set_params(mna_hihats_t *h, const mna_hihats_params_t *p)
{
    if (!h || !p) return;
    h->params = *p;
    h->params.tune = mna_clampf(p->tune, 0.5f, 1.8f);
    h->params.closed_decay_ms = mna_clampf(p->closed_decay_ms, 15.0f, 200.0f);
    h->params.open_decay_ms = mna_clampf(p->open_decay_ms, 100.0f, 1200.0f);
    h->params.tone = mna_clampf(p->tone, 0.0f, 1.0f);
}

void mna_hihats_trigger(mna_hihats_t *h, bool open_hat, bool accent)
{
    if (!h) return;
    float bp_fc = (h->params.style == MNA_STYLE_808)
                  ? (6500.0f + h->params.tone * 2000.0f)
                  : (7800.0f + h->params.tone * 2600.0f);
    float hp_fc = (h->params.style == MNA_STYLE_808) ? 9200.0f : 10200.0f;
    mna_svf_set(&h->bp_filt, bp_fc, 1.2f, h->sample_rate);
    mna_svf_set(&h->hp_filt, hp_fc, 0.8f, h->sample_rate);

    if (open_hat) {
        h->open_acc = accent ? 1.25f : 1.0f;
        h->open_choke_gain = 1.0f;
        h->choking = false;
        mna_env_set_times(&h->open_env, 0.6f, h->params.open_decay_ms, h->sample_rate);
        mna_env_trigger(&h->open_env, 1.0f);
    } else {
        h->closed_acc = accent ? 1.25f : 1.0f;
        mna_env_set_times(&h->closed_env, 0.4f, h->params.closed_decay_ms, h->sample_rate);
        mna_env_trigger(&h->closed_env, 1.0f);
        /* Mutual choke: smoothly mute open hat if currently ringing */
        if (h->open_env.stage != MNA_ENV_IDLE) {
            h->choking = true;
        }
    }
}

float mna_hihats_tick(mna_hihats_t *h)
{
    if (!h) return 0.0f;
    if (h->closed_env.stage == MNA_ENV_IDLE && h->open_env.stage == MNA_ENV_IDLE) {
        return 0.0f;
    }

    const float *freqs = (h->params.style == MNA_STYLE_808) ? k_hat_freqs_808 : k_hat_freqs_909;
    float metal = 0.0f;
    for (int i = 0; i < 6; ++i) {
        float inc = (freqs[i] * h->params.tune) / h->sample_rate;
        h->osc_phase[i] += inc;
        if (h->osc_phase[i] >= 1.0f) h->osc_phase[i] -= 1.0f;
        metal += (h->osc_phase[i] < 0.5f) ? 0.166f : -0.166f;
    }

    if (h->params.style == MNA_STYLE_909) {
        /* 909-style synthesized metallic grain: inharmonic bank + high-band noise blend */
        float n = mna_noise_white(&h->noise);
        metal = metal * 0.65f + n * 0.55f;
    }

    float lp, bp, hp, lp2, bp2, hp2;
    mna_svf_tick(&h->bp_filt, metal, &lp, &bp, &hp);
    mna_svf_tick(&h->hp_filt, bp + metal * 0.35f, &lp2, &bp2, &hp2);

    float ce = mna_env_tick(&h->closed_env) * h->closed_acc;
    float oe = mna_env_tick(&h->open_env) * h->open_acc;

    if (h->choking) {
        h->open_choke_gain -= h->choke_step;
        if (h->open_choke_gain <= 0.0f) {
            h->open_choke_gain = 0.0f;
            h->choking = false;
            h->open_env.stage = MNA_ENV_IDLE;
            h->open_env.value = 0.0f;
        }
    }

    float amp = ce + oe * h->open_choke_gain;
    return mna_clampf(hp2 * amp * 0.9f, -1.2f, 1.2f);
}
