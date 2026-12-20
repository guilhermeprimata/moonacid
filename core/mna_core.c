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
    mna_spsc_init(&eng->midi_tx_queue, eng->midi_tx_storage,
                  1u, MNA_MIDI_TX_QUEUE_CAP);
    eng->midi_rx.active_note[0] = 0xFFu;
    eng->midi_rx.active_note[1] = 0xFFu;
}

static void midi_tx_push_byte(mna_engine_t *eng, uint8_t b)
{
    if (!mna_spsc_push(&eng->midi_tx_queue, &b)) {
        eng->midi_tx_drops++;
    } else {
        eng->midi_tx_bytes++;
    }
}

bool mna_engine_post_cmd(mna_engine_t *eng, const mna_cmd_t *cmd)
{
    if (!eng || !cmd) return false;
    if (!mna_spsc_push(&eng->cmd_queue, cmd)) {
        eng->cmd_drops++;
        return false;
    }
    return true;
}

bool mna_engine_post_midi_byte(mna_engine_t *eng, uint8_t byte)
{
    mna_cmd_t cmd = { .type = MNA_CMD_MIDI_BYTE, .fval = 0.0f, .uval = (uint32_t)byte };
    return mna_engine_post_cmd(eng, &cmd);
}

bool mna_engine_post_midi_panic(mna_engine_t *eng)
{
    mna_cmd_t cmd = { .type = MNA_CMD_MIDI_PANIC, .fval = 0.0f, .uval = 0u };
    return mna_engine_post_cmd(eng, &cmd);
}

size_t mna_engine_pop_midi_tx(mna_engine_t *eng, uint8_t *dst, size_t max_len)
{
    if (!eng || !dst || max_len == 0u) return 0u;
    size_t n = 0u;
    while (n < max_len && mna_spsc_pop(&eng->midi_tx_queue, &dst[n])) {
        n++;
    }
    return n;
}

void mna_engine_midi_panic(mna_engine_t *eng)
{
    if (!eng) return;
    mna_acid_note_off(&eng->acid[0]);
    mna_acid_note_off(&eng->acid[1]);
    eng->midi_rx.active_note[0] = 0xFFu;
    eng->midi_rx.active_note[1] = 0xFFu;
}

static void on_seq_step(int track_idx, const mna_step_t *st, bool gate_on, void *user);

static void handle_midi_channel_msg(mna_engine_t *eng, uint8_t status, uint8_t d0, uint8_t d1)
{
    uint8_t type = (uint8_t)(status & 0xF0u);
    uint8_t ch   = (uint8_t)(status & 0x0Fu);
    eng->midi_rx.rx_msgs++;

    if (type == 0x90u && d1 == 0u) {
        type = 0x80u; /* MIDI Note On with velocity 0 == Note Off */
    }

    if (type == 0x90u) {
        eng->test_tone_enabled = false;
        bool accent = (d1 >= 100u);
        if (ch == 0u || ch == 1u) {
            bool slide = (eng->midi_rx.active_note[ch] != 0xFFu);
            eng->midi_rx.active_note[ch] = d0;
            mna_acid_note_on(&eng->acid[ch], d0, accent, slide);
        } else if (ch == 9u) { /* GM drum channel 10 */
            if (d0 == 35u || d0 == 36u) mna_kick_trigger(&eng->drums.kick, accent);
            else if (d0 == 38u || d0 == 39u || d0 == 40u) mna_clap_trigger(&eng->drums.clap, accent);
            else if (d0 == 42u || d0 == 44u) mna_hihats_trigger(&eng->drums.hihats, false, accent);
            else if (d0 == 46u) mna_hihats_trigger(&eng->drums.hihats, true, accent);
            else if (d0 == 51u || d0 == 53u || d0 == 49u) mna_ride_trigger(&eng->drums.ride, accent);
        }
    } else if (type == 0x80u) {
        if (ch == 0u || ch == 1u) {
            if (eng->midi_rx.active_note[ch] == d0 || eng->midi_rx.active_note[ch] == 0xFFu) {
                eng->midi_rx.active_note[ch] = 0xFFu;
                mna_acid_note_off(&eng->acid[ch]);
            }
        }
    } else if (type == 0xB0u) {
        if (d0 == 120u || d0 == 123u) {
            /* CC 120 All Sound Off / CC 123 All Notes Off */
            mna_engine_midi_panic(eng);
        } else if ((ch == 0u || ch == 1u) && (d0 == 1u || d0 == 74u)) {
            float norm = (float)d1 / 127.0f;
            float hz = 40.0f * powf(300.0f, norm);
            eng->project.acid_params[ch].cutoff_hz = hz;
            mna_smooth_set_target(&eng->acid[ch].sm_cutoff, hz);
        } else if ((ch == 0u || ch == 1u) && d0 == 71u) {
            float norm = (float)d1 / 127.0f;
            eng->project.acid_params[ch].resonance = norm;
            mna_smooth_set_target(&eng->acid[ch].sm_reso, norm);
        }
    }
}

void mna_engine_handle_midi_byte(mna_engine_t *eng, uint8_t byte)
{
    if (!eng) return;
    mna_midi_rx_t *rx = &eng->midi_rx;
    rx->rx_bytes++;

    /* System Realtime (0xF8..0xFF) can be interleaved anywhere without altering running status */
    if (byte >= 0xF8u) {
        if (byte == 0xFAu) { /* Start */
            eng->test_tone_enabled = false;
            mna_seq_start(&eng->seq, &eng->project);
            eng->seq.ext_tick_counter = 0u;
            eng->midi_clk_phase = 0u;
            rx->rx_msgs++;
        } else if (byte == 0xFBu) { /* Continue */
            eng->test_tone_enabled = false;
            eng->seq.playing = true;
            rx->rx_msgs++;
        } else if (byte == 0xFCu) { /* Stop */
            mna_seq_stop(&eng->seq);
            mna_engine_midi_panic(eng);
            rx->rx_msgs++;
        } else if (byte == 0xF8u) { /* Clock (24 PPQN = 6 ticks per 16th) */
            eng->seq.ext_tick_counter++;
            rx->rx_msgs++;
            if (eng->project.midi_clock_mode >= 2u && eng->seq.playing) {
                if ((eng->seq.ext_tick_counter % 6u) == 1u) {
                    eng->seq.sample_in_step = eng->seq.samples_per_16th;
                    mna_seq_advance(&eng->seq, &eng->project, 1u, on_seq_step, eng);
                }
            }
        }
        return;
    }

    if (byte == 0xF0u) {
        if (rx->in_sysex) rx->sysex_aborts++;
        rx->in_sysex = true;
        rx->running_status = 0u;
        rx->data_len = 0u;
        rx->expected_len = 0u;
        return;
    }
    if (byte == 0xF7u) {
        rx->in_sysex = false;
        rx->data_len = 0u;
        return;
    }

    if (byte & 0x80u) {
        /* Any non-realtime status byte aborts a truncated SysEx cleanly */
        if (rx->in_sysex) {
            rx->in_sysex = false;
            rx->sysex_aborts++;
        }
        if (byte < 0xF0u) {
            rx->running_status = byte;
            uint8_t hi = (uint8_t)(byte & 0xF0u);
            rx->expected_len = (hi == 0xC0u || hi == 0xD0u) ? 1u : 2u;
            rx->data_len = 0u;
        } else {
            /* System common 0xF1..0xF6 clears running status */
            rx->running_status = 0u;
            rx->expected_len = (byte == 0xF2u) ? 2u : ((byte == 0xF1u || byte == 0xF3u) ? 1u : 0u);
            rx->data_len = 0u;
        }
        return;
    }

    /* Data byte (0x00..0x7F) */
    if (rx->in_sysex) return;
    if (rx->running_status == 0u || rx->expected_len == 0u) return;

    rx->data[rx->data_len++] = byte;
    if (rx->data_len >= rx->expected_len) {
        uint8_t d0 = rx->data[0];
        uint8_t d1 = (rx->expected_len >= 2u) ? rx->data[1] : 0u;
        rx->data_len = 0u;
        handle_midi_channel_msg(eng, rx->running_status, d0, d1);
    }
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
        eng->midi_clk_phase = 0u;
        if (eng->project.midi_clock_mode == 1u) {
            midi_tx_push_byte(eng, 0xFAu);
            midi_tx_push_byte(eng, 0xF8u);
            eng->seq.midi_ticks_sent = 1u;
        }
        break;
    case MNA_CMD_SEQ_STOP:
        mna_seq_stop(&eng->seq);
        mna_engine_midi_panic(eng);
        if (eng->project.midi_clock_mode == 1u) {
            midi_tx_push_byte(eng, 0xFCu);
        }
        break;
    case MNA_CMD_SYNC_PROJECT:
        mna_engine_sync_params(eng);
        break;
    case MNA_CMD_MIDI_BYTE:
        mna_engine_handle_midi_byte(eng, (uint8_t)(cmd->uval & 0xFFu));
        break;
    case MNA_CMD_MIDI_PANIC:
        mna_engine_midi_panic(eng);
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
    uint32_t bpm_q8 = (uint32_t)(eng->project.bpm * 256.0f + 0.5f);
    if (bpm_q8 < 40u * 256u) bpm_q8 = 40u * 256u;
    /* 24 PPQN: 24 ticks per beat = (bpm / 60) * 24 ticks/sec = (bpm * 2) / 5 ticks/sec.
     * In fixed-point Q8: threshold = sample_rate * 5 * 256; increment per frame = bpm_q8 * 2. */
    const uint32_t clk_thresh = eng->sample_rate * 1280u;
    const uint32_t clk_inc    = bpm_q8 * 2u;

    for (uint32_t i = 0; i < frames; ++i) {
        if (eng->project.midi_clock_mode < 2u) {
            mna_seq_advance(&eng->seq, &eng->project, 1u, on_seq_step, eng);
        }
        if (eng->seq.playing && eng->project.midi_clock_mode == 1u) {
            eng->midi_clk_phase += clk_inc;
            while (eng->midi_clk_phase >= clk_thresh) {
                eng->midi_clk_phase -= clk_thresh;
                midi_tx_push_byte(eng, 0xF8u);
                eng->seq.midi_ticks_sent++;
            }
        }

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
