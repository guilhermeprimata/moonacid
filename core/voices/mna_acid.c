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
    mna_onepole_init(&v->pre_hp);
    mna_onepole_set(&v->pre_hp, 42.0f, v->sample_rate);
    mna_onepole_init(&v->dc_block);
    mna_onepole_set(&v->dc_block, 20.0f, v->sample_rate);

    v->curr_midi = 36.0f;
    v->target_midi = 36.0f;
    /* ~60 ms RC slide time constant */
    v->slide_coeff = 1.0f - expf(-1.0f / (0.060f * v->sample_rate));
    v->accent_sweep_decay = expf(-1.0f / (0.180f * v->sample_rate));
    /* ~10 ms RC "wow" slew on accent sweep capacitor */
    v->accent_wow = 0.0f;
    v->accent_wow_coeff = 1.0f - expf(-1.0f / (0.010f * v->sample_rate));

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
        /* Classic acid accent: snaps MEG decay short (~175 ms) and charges the sweep capacitor */
        float meg_decay = v->params.decay_ms;
        if (accent) {
            meg_decay = (meg_decay < 175.0f) ? meg_decay : 175.0f;
            float add = 0.65f + 0.35f * v->params.accent_amt;
            /* Accumulate energy across consecutive accented steps */
            v->accent_sweep_cap = mna_clampf(v->accent_sweep_cap * 0.55f + add, 0.0f, 1.85f);
            v->accent_vca_boost = 1.0f + 0.55f * v->params.accent_amt;
        } else {
            v->accent_vca_boost = 1.0f;
        }

        float atk = v->params.extended_mode ? v->params.soft_attack_ms : 1.5f;
        /* Rubbery staccato VCA decay on normal steps; full sustain hold on slide steps */
        float vca_decay = slide ? 750.0f : mna_clampf(140.0f + 0.55f * meg_decay, 165.0f, 420.0f);
        mna_env_set_times(&v->meg_env, 1.2f, meg_decay, v->sample_rate);
        mna_env_set_times(&v->vca_env, atk, vca_decay, v->sample_rate);
        mna_env_trigger(&v->meg_env, 1.0f);
        mna_env_trigger(&v->vca_env, 1.0f);
    }
}

void mna_acid_note_off(mna_acid_voice_t *v)
{
    if (!v) return;
    v->gate_active = false;
    v->sliding = false;
    /* Crisp release tail to prevent clicks while preserving punch */
    mna_env_set_times(&v->vca_env, 1.2f, 24.0f, v->sample_rate);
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
    /* 1. RC Pitch Slide (~60 ms) */
    if (v->sliding) {
        v->curr_midi += (v->target_midi - v->curr_midi) * v->slide_coeff;
    } else {
        v->curr_midi = v->target_midi;
    }

    if (update) {
        float freq=mna_midi_to_hz(v->curr_midi+v->params.tuning_semi);
        mna_osc_set_freq(&v->osc,freq,v->sample_rate);
    }

    /* 2. Oscillator: bandlimited PolyBLEP saw or hollow woody asymmetric (~44% duty) acid square */
    float osc_out;
    if (v->params.waveform == MNA_ACID_WAVE_SQUARE) {
        float p  = v->osc.phase;
        float dt = v->osc.phase_inc;
        const float duty = 0.44f;
        float sq = (p < duty) ? 1.0f : -1.0f;
        sq += mna_poly_blep(p, dt);
        float p2 = p + (1.0f - duty);
        if (p2 >= 1.0f) p2 -= 1.0f;
        sq -= mna_poly_blep(p2, dt);
        p += dt;
        if (p >= 1.0f) p -= 1.0f;
        v->osc.phase = p;
        /* Pre-filter AC coupling gives the woody, hollow square tilt */
        osc_out = mna_onepole_hp(&v->pre_hp, sq * 0.92f);
    } else {
        float raw_saw = mna_osc_tick(&v->osc, MNA_WAVE_SAW);
        /* Pre-filter AC coupling gives crisp analog saw droop & punch */
        osc_out = mna_onepole_hp(&v->pre_hp, raw_saw * 1.05f);
    }

    /* 3. Envelopes + Accent "Wow" Sweep Capacitor */
    float meg = mna_env_tick(&v->meg_env);
    float amp = mna_env_tick(&v->vca_env);
    v->accent_sweep_cap = mna_flush_denormal(v->accent_sweep_cap * v->accent_sweep_decay);
    /* ~10 ms RC bloom creates the iconic liquid "wow" chirp on accented notes */
    v->accent_wow = mna_flush_denormal(v->accent_wow + (v->accent_sweep_cap - v->accent_wow) * v->accent_wow_coeff);

    float base_cut = mna_smooth_tick(&v->sm_cutoff);
    float reso     = mna_smooth_tick(&v->sm_reso);
    float env_mod  = mna_smooth_tick(&v->sm_env_mod);
    float drive    = mna_smooth_tick(&v->sm_drive);

    if (update) {
        if (v->params.extended_mode && v->params.filter_tracking > 0.0f) {
            float track_ratio = mna_fast_exp2f(((v->curr_midi - 36.0f) * (1.0f / 12.0f)) * v->params.filter_tracking);
            base_cut *= track_ratio;
        }

        /* Classic bipolar env-mod floor pull-down + exponential sweep + accent wow bloom */
        float floor_oct = -0.70f * env_mod;
        float mod_oct = floor_oct + (meg * env_mod * 5.0f) + (v->accent_wow * v->params.accent_amt * 2.6f);
        float eff_cutoff = mna_clampf(base_cut * mna_fast_exp2f(mod_oct), 35.0f, v->sample_rate * 0.42f);

        /* 4. Coupled 4-stage ZDF Diode Ladder Filter with feedback HPF */
        v->filter.drive = 1.0f + reso * 0.25f;
        mna_diode_set(&v->filter, eff_cutoff, reso, v->sample_rate);
    }
    float filt_out = mna_diode_tick(&v->filter, osc_out * 0.88f);

    /* 5. VCA + Clean-to-Screaming 2x Oversampled Overdrive + DC Block */
    float vca_out = filt_out * amp * v->accent_vca_boost;
    float out;
    if (drive < 0.02f) {
        out = vca_out * 1.15f;
    } else {
        float od_gain = 1.0f + drive * 6.5f;
        out = mna_os2x_process(&v->os2x, vca_out, acid_overdrive_nl, od_gain, NULL) * 1.10f;
    }
    out = mna_onepole_hp(&v->dc_block, out);
    return mna_clampf(out * 0.85f, -1.5f, 1.5f);
}
