#include "mna/acid.h"
#include "mna_dsp_math.h"
#include <math.h>
#include <string.h>

static float acid_overdrive_nl(float x, float drive, void *ctx)
{
    (void)ctx;
    return mna_sat_asym_diode(x, drive);
}

void mna_acid_init(mna_acid_voice_t *v, float sample_rate)
{
    if (!v) return;
    memset(v, 0, sizeof(*v));
    v->sample_rate = (sample_rate > 0.0f) ? sample_rate : 44118.0f;

    v->params.waveform = MNA_ACID_WAVE_SAW;
    v->params.tuning_semi = 0.0f;
    v->params.cutoff_hz = 600.0f;
    v->params.resonance = 0.55f;
    v->params.env_mod = 0.65f;
    v->params.decay_ms = 320.0f;
    v->params.accent_amt = 0.75f;
    v->params.overdrive = 0.15f;
    v->params.filter_18db = true;
    v->params.extended_mode = false;
    v->params.accent_decay_ms = 180.0f;
    v->params.filter_tracking = 0.0f;
    v->params.soft_attack_ms = 1.5f;

    mna_osc_init(&v->osc);
    mna_diode_init(&v->filter);
    mna_env_init(&v->meg_env);
    mna_env_init(&v->vca_env);
    mna_os2x_init(&v->os2x);
    mna_onepole_init(&v->dc_block);
    mna_onepole_set(&v->dc_block, 18.0f, v->sample_rate);

    v->curr_midi = 36.0f;
    v->target_midi = 36.0f;
    /* ~60 ms RC slide time constant */
    v->slide_coeff = 1.0f - expf(-1.0f / (0.060f * v->sample_rate));
    v->accent_sweep_decay = expf(-1.0f / (0.180f * v->sample_rate));

    mna_smooth_init(&v->sm_cutoff, v->params.cutoff_hz, 4.0f, v->sample_rate);
    mna_smooth_init(&v->sm_reso, v->params.resonance, 4.0f, v->sample_rate);
    mna_smooth_init(&v->sm_env_mod, v->params.env_mod, 4.0f, v->sample_rate);
    mna_smooth_init(&v->sm_drive, v->params.overdrive, 4.0f, v->sample_rate);
}

void mna_acid_set_params(mna_acid_voice_t *v, const mna_acid_params_t *p)
{
    if (!v || !p) return;
    v->params = *p;
    v->control_div=0u;
    v->params.cutoff_hz = mna_clampf(p->cutoff_hz, 30.0f, 16000.0f);
    v->params.resonance = mna_clampf(p->resonance, 0.0f, 1.0f);
    v->params.env_mod = mna_clampf(p->env_mod, 0.0f, 1.0f);
    float max_dec = p->extended_mode ? 3000.0f : 1200.0f;
    v->params.decay_ms = mna_clampf(p->decay_ms, 50.0f, max_dec);
    v->params.accent_amt = mna_clampf(p->accent_amt, 0.0f, 1.0f);
    v->params.overdrive = mna_clampf(p->overdrive, 0.0f, 1.0f);
    v->params.accent_decay_ms = mna_clampf(p->accent_decay_ms, 40.0f, 900.0f);
    v->params.filter_tracking = mna_clampf(p->filter_tracking, 0.0f, 1.0f);
    v->params.soft_attack_ms = mna_clampf(p->soft_attack_ms, 1.0f, 50.0f);

    v->filter.mode_18db = v->params.filter_18db ? 1 : 0;
    v->accent_sweep_decay = expf(-1.0f / ((v->params.accent_decay_ms * 0.001f) * v->sample_rate));

    mna_smooth_set_target(&v->sm_cutoff, v->params.cutoff_hz);
    mna_smooth_set_target(&v->sm_reso, v->params.resonance);
    mna_smooth_set_target(&v->sm_env_mod, v->params.env_mod);
    mna_smooth_set_target(&v->sm_drive, v->params.overdrive);
}

void mna_acid_note_on(mna_acid_voice_t *v, uint8_t midi_note, bool accent, bool slide)
{
    if (!v) return;
    bool was_sliding = v->sliding && v->gate_active;
    v->target_midi = (float)midi_note;
    v->control_div=0u;
    if (!was_sliding) {
        v->curr_midi = v->target_midi;
    }
    v->sliding = slide;
    v->gate_active = true;

    if (!was_sliding) {
        /* Classic accent shortens effective MEG decay and charges the sweep capacitor */
        float meg_decay = v->params.decay_ms;
        if (accent) {
            meg_decay = (meg_decay < 200.0f) ? meg_decay : 200.0f;
            float add = 0.65f + 0.35f * v->params.accent_amt;
            /* Accumulate energy across consecutive accented steps */
            v->accent_sweep_cap = mna_clampf(v->accent_sweep_cap * 0.55f + add, 0.0f, 1.85f);
            v->accent_vca_boost = 1.0f + 0.45f * v->params.accent_amt;
        } else {
            v->accent_vca_boost = 1.0f;
        }

        float atk = v->params.extended_mode ? v->params.soft_attack_ms : 1.5f;
        mna_env_set_times(&v->meg_env, 1.5f, meg_decay, v->sample_rate);
        mna_env_set_times(&v->vca_env, atk, meg_decay * 1.15f + 60.0f, v->sample_rate);
        mna_env_trigger(&v->meg_env, 1.0f);
        mna_env_trigger(&v->vca_env, 1.0f);
    }
}

void mna_acid_note_off(mna_acid_voice_t *v)
{
    if (!v) return;
    v->gate_active = false;
    v->sliding = false;
    /* Short release tail to prevent clicks */
    mna_env_set_times(&v->vca_env, 1.5f, 35.0f, v->sample_rate);
    v->vca_env.stage = MNA_ENV_DECAY;
}

float mna_acid_tick(mna_acid_voice_t *v)
{
    if (!v) return 0.0f;

    if (v->vca_env.stage==MNA_ENV_IDLE && v->meg_env.stage==MNA_ENV_IDLE && !v->gate_active) {
        v->control_div=0u;
        return 0.0f;
    }
    bool update=(v->control_div++ & 7u)==0u;
    /* 1. RC Pitch Slide */
    if (v->sliding) {
        v->curr_midi += (v->target_midi - v->curr_midi) * v->slide_coeff;
    } else {
        v->curr_midi = v->target_midi;
    }

    if (update) {
        float freq=mna_midi_to_hz(v->curr_midi+v->params.tuning_semi);
        mna_osc_set_freq(&v->osc,freq,v->sample_rate);
    }

    /* 2. Oscillator: warm 303-style saw or asymmetric comparator square derived from saw */
    float raw_saw = mna_osc_tick(&v->osc, MNA_WAVE_SAW);
    float osc_out;
    if (v->params.waveform == MNA_ACID_WAVE_SQUARE) {
        /* 303-style square: asymmetrical saturation of the saw core (~42% pulse width, warm even harmonics) */
        osc_out = mna_fast_tanhf((raw_saw - 0.16f) * 4.2f) + 0.12f;
    } else {
        /* Slight analog saw curvature */
        osc_out = mna_fast_tanhf(raw_saw * 1.18f);
    }

    /* 3. Envelopes + Accent Sweep Capacitor */
    float meg = mna_env_tick(&v->meg_env);
    float amp = mna_env_tick(&v->vca_env);
    v->accent_sweep_cap = mna_flush_denormal(v->accent_sweep_cap * v->accent_sweep_decay);

    float base_cut = mna_smooth_tick(&v->sm_cutoff);
    float reso     = mna_smooth_tick(&v->sm_reso);
    float env_mod  = mna_smooth_tick(&v->sm_env_mod);
    float drive    = mna_smooth_tick(&v->sm_drive);

    if (update) {
    if (v->params.extended_mode && v->params.filter_tracking > 0.0f) {
        float track_ratio = mna_fast_exp2f(((v->curr_midi - 36.0f) * (1.0f / 12.0f)) * v->params.filter_tracking);
        base_cut *= track_ratio;
    }

    float mod_oct = (meg * env_mod * 4.8f) + (v->accent_sweep_cap * v->params.accent_amt * 2.4f);
    float eff_cutoff = mna_clampf(base_cut * mna_fast_exp2f(mod_oct), 30.0f, v->sample_rate * 0.42f);

    /* 4. Diode Ladder Filter with resonance low-end body compensation & warm drive */
    v->filter.drive = 1.25f + reso * 0.65f;
    mna_diode_set(&v->filter, eff_cutoff, reso, v->sample_rate);
    }
    float filt_in = osc_out * (0.85f + reso * 0.35f);
    float filt_out = mna_diode_tick(&v->filter, filt_in);

    /* 5. VCA + Warm 2x Oversampled Analog Overdrive + DC Block */
    float vca_out = filt_out * amp * v->accent_vca_boost;
    float od_gain = 1.35f + drive * 7.5f;
    float out = mna_os2x_process(&v->os2x, vca_out, acid_overdrive_nl, od_gain, NULL);
    out = mna_onepole_hp(&v->dc_block, out);
    return mna_clampf(out * 0.78f, -1.5f, 1.5f);
}
