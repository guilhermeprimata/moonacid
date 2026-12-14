#include "mna/engine.h"
#include <math.h>
#include <string.h>

#ifndef MNA_TWO_PI
#define MNA_TWO_PI 6.28318530717958647692f
#endif

void mna_engine_sync_params(mna_engine_t *eng)
{
    if (!eng) return;
    mna_project_t *p = &eng->project;

    mna_seq_set_bpm(&eng->seq, p->bpm);
    mna_mixer_set_bpm(&eng->mixer, p->bpm);

    mna_acid_set_params(&eng->acid[0], &p->acid_params[0]);
    mna_acid_set_params(&eng->acid[1], &p->acid_params[1]);
    mna_kick_set_params(&eng->drums.kick, &p->kick_params);
    mna_ride_set_params(&eng->drums.ride, &p->ride_params);
    mna_clap_set_params(&eng->drums.clap, &p->clap_params);
    mna_hihats_set_params(&eng->drums.hihats, &p->hihats_params);

    for (int i = 0; i < MNA_CH_COUNT; ++i) {
        eng->mixer.strips[i] = p->mixer_strips[i];
    }
    eng->mixer.sc_to_elsekick = p->sc_to_elsekick;
    eng->mixer.sc_to_acid_a = p->sc_to_acid_a;
    eng->mixer.sc_to_acid_b = p->sc_to_acid_b;
    eng->mixer.delay.feedback = p->delay_feedback;
    eng->mixer.delay.mode = (mna_delay_mode_t)p->delay_mode;
    mna_delay_set_bpm(&eng->mixer.delay, p->bpm, (mna_delay_div_t)p->delay_div);
    eng->mixer.delay.return_level = p->delay_return;
    eng->mixer.reverb.decay = p->reverb_decay;
    eng->mixer.reverb.return_level = p->reverb_return;
    eng->mixer.master.dj_filter = p->dj_filter;
    eng->mixer.master.crush_mix = p->crush_mix;
    eng->mixer.master.crush_bits = p->crush_bits;
    eng->mixer.master.crush_hold = p->crush_hold;
}

void mna_engine_init(mna_engine_t *eng, uint32_t sample_rate)
{
    if (!eng) return;
    memset(eng, 0, sizeof(*eng));
    eng->sample_rate = (sample_rate > 0u) ? sample_rate : MNA_DEFAULT_SAMPLE_RATE;
    eng->test_phase = 0.0f;
    eng->test_freq_hz = 220.0f;
    eng->test_gain = 0.25f;
    eng->test_tone_enabled = true;

    mna_project_init_defaults(&eng->project);
    mna_seq_init(&eng->seq, (float)eng->sample_rate, eng->project.bpm);
    mna_acid_init(&eng->acid[0], (float)eng->sample_rate);
    mna_acid_init(&eng->acid[1], (float)eng->sample_rate);
    mna_drums_init(&eng->drums, (float)eng->sample_rate);
    mna_mixer_init(&eng->mixer, (float)eng->sample_rate);
    mna_engine_sync_params(eng);

    mna_spsc_init(&eng->cmd_queue, eng->cmd_storage,
                  (uint32_t)sizeof(mna_cmd_t), MNA_CMD_QUEUE_CAP);
}

bool mna_engine_post_cmd(mna_engine_t *eng, const mna_cmd_t *cmd)
{
    if (!eng || !cmd) return false;
    return mna_spsc_push(&eng->cmd_queue, cmd);
}

static void mna_engine_apply_cmd(mna_engine_t *eng, const mna_cmd_t *cmd)
{
    switch (cmd->type) {
    case MNA_CMD_SET_TEST_TONE:
        eng->test_tone_enabled = (cmd->uval != 0u);
        break;
    case MNA_CMD_SET_TEST_FREQ:
        if (cmd->fval >= 20.0f && cmd->fval <= 18000.0f) {
            eng->test_freq_hz = cmd->fval;
        }
        break;
    case MNA_CMD_SEQ_START:
        eng->test_tone_enabled = false;
        mna_seq_start(&eng->seq, &eng->project);
        break;
    case MNA_CMD_SEQ_STOP:
        mna_seq_stop(&eng->seq);
        mna_acid_note_off(&eng->acid[0]);
        mna_acid_note_off(&eng->acid[1]);
        break;
    case MNA_CMD_PERFORMANCE:
        mna_perf_apply(&eng->mixer.performance,cmd->uval,(float)eng->sample_rate);
        break;
    case MNA_CMD_SYNC_PROJECT:
        mna_engine_sync_params(eng);
        break;
    default:
        break;
    }
}

static void apply_plocks(mna_engine_t *eng, int track_idx, const mna_step_t *st)
{
    for (uint32_t i = 0; i < MNA_MAX_PLOCKS; ++i) {
        uint8_t pid = st->plocks[i].param_id;
        if (pid == MNA_PLOCK_NONE) continue;
        float norm = (float)st->plocks[i].value / 255.0f;
        if (track_idx == 4 || track_idx == 5) {
            int ai = track_idx - 4;
            if (pid == MNA_PLOCK_CUTOFF) {
                float hz = 40.0f * powf(250.0f, norm);
                mna_smooth_set_target(&eng->acid[ai].sm_cutoff, hz);
            } else if (pid == MNA_PLOCK_RESO) {
                mna_smooth_set_target(&eng->acid[ai].sm_reso, norm);
            } else if (pid == MNA_PLOCK_DRIVE) {
                mna_smooth_set_target(&eng->acid[ai].sm_drive, norm);
            }
        }
    }
}

static void on_seq_step(int track_idx, const mna_step_t *st, bool gate_on, void *user)
{
    mna_engine_t *eng = (mna_engine_t *)user;
    if (gate_on) {
        apply_plocks(eng, track_idx, st);
    }
    switch (track_idx) {
    case 0:
        if (gate_on) mna_kick_trigger(&eng->drums.kick, st->accent != 0u);
        break;
    case 1:
        if (gate_on) mna_ride_trigger(&eng->drums.ride, st->accent != 0u);
        break;
    case 2:
        if (gate_on) mna_clap_trigger(&eng->drums.clap, st->accent != 0u);
        break;
    case 3:
        if (gate_on) mna_hihats_trigger(&eng->drums.hihats, st->hat_open != 0u, st->accent != 0u);
        break;
    case 4:
        if (gate_on) mna_acid_note_on(&eng->acid[0], st->note, st->accent != 0u, st->slide != 0u);
        else if (!st->tie) mna_acid_note_off(&eng->acid[0]);
        break;
    case 5:
        if (gate_on) mna_acid_note_on(&eng->acid[1], st->note, st->accent != 0u, st->slide != 0u);
        else if (!st->tie) mna_acid_note_off(&eng->acid[1]);
        break;
    default:
        break;
    }
}

void mna_engine_process(mna_engine_t *eng, float *out_lr, uint32_t frames)
{
    if (!eng || !out_lr || frames == 0u) return;

    mna_cmd_t cmd;
    while (mna_spsc_pop(&eng->cmd_queue, &cmd)) {
        mna_engine_apply_cmd(eng, &cmd);
    }

    if (eng->test_tone_enabled && !eng->seq.playing) {
        const float phase_inc = (MNA_TWO_PI * eng->test_freq_hz) / (float)eng->sample_rate;
        float ph = eng->test_phase;
        for (uint32_t i = 0; i < frames; ++i) {
            float s = sinf(ph) * eng->test_gain;
            out_lr[2u * i]      = s;
            out_lr[2u * i + 1u] = s;
            if ((i & 3u) == 0u) {
                eng->scope_buf[eng->scope_pos] = s;
                eng->scope_pos = (eng->scope_pos + 1u) & (MNA_SCOPE_LEN - 1u);
            }
            ph += phase_inc;
            if (ph >= MNA_TWO_PI) ph -= MNA_TWO_PI;
        }
        eng->test_phase = ph;
        return;
    }

    /* Sample-accurate sequencer + full 6-voice + 8-channel mixer render */
    for (uint32_t i = 0; i < frames; ++i) {
        mna_seq_advance(&eng->seq, &eng->project, 1u, on_seq_step, eng);

        float k = mna_kick_tick(&eng->drums.kick);
        float r = mna_ride_tick(&eng->drums.ride);
        float c = mna_clap_tick(&eng->drums.clap);
        float h = mna_hihats_tick(&eng->drums.hihats);
        float a = mna_acid_tick(&eng->acid[0]);
        float b = mna_acid_tick(&eng->acid[1]);

        mna_mixer_process_frame(&eng->mixer, k, r, c, h, a, b,
                                &out_lr[2u * i], &out_lr[2u * i + 1u]);
        if ((i & 3u) == 0u) {
            eng->scope_buf[eng->scope_pos] = 0.5f * (out_lr[2u * i] + out_lr[2u * i + 1u]);
            eng->scope_pos = (eng->scope_pos + 1u) & (MNA_SCOPE_LEN - 1u);
        }
    }
}
