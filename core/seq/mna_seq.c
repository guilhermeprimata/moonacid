#include "mna/seq.h"
#include "mna_dsp_math.h"
#include <string.h>

static uint32_t seq_rand(mna_seq_t *seq)
{
    uint32_t x = seq->rng_state ? seq->rng_state : 0xACE1337u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    seq->rng_state = x;
    return x;
}

void mna_seq_init(mna_seq_t *seq, float sample_rate, float bpm)
{
    if (!seq) return;
    memset(seq, 0, sizeof(*seq));
    seq->sample_rate = (sample_rate > 0.0f) ? sample_rate : 44118.0f;
    seq->rng_state = 0x5EED1234u;
    mna_seq_set_bpm(seq, bpm);
}

void mna_seq_set_bpm(mna_seq_t *seq, float bpm)
{
    if (!seq) return;
    float b = mna_clampf(bpm, 40.0f, 240.0f);
    /* 16th note duration in samples = sample_rate * 15 / bpm */
    float exact = (seq->sample_rate * 15.0f) / b;
    seq->samples_per_16th = (uint32_t)exact;
    if (seq->samples_per_16th < 64u) seq->samples_per_16th = 64u;
    seq->sub_den = 1000u;
    seq->sub_rem = (uint32_t)((exact - (float)seq->samples_per_16th) * 1000.0f);
}

void mna_seq_start(mna_seq_t *seq, mna_project_t *proj)
{
    if (!seq || !proj) return;
    seq->playing = true;
    seq->sample_in_step = seq->samples_per_16th; /* fire step 0 immediately on first advance */
    seq->global_step = 0u;
    for (uint32_t t = 0; t < MNA_NUM_TRACKS; ++t) {
        seq->step_idx[t] = 0u;
        seq->loop_count[t] = 0u;
        seq->prev_fired[t] = false;
    }
    if (proj->song_mode && proj->song_len > 0u) {
        seq->song_pos = 0u;
        proj->active_bank = proj->song[0].bank % MNA_MAX_BANKS;
        proj->active_pattern = proj->song[0].pattern % MNA_PATTERNS_PER_BANK;
        seq->song_rep_left = proj->song[0].repeats ? proj->song[0].repeats : 1u;
    }
}

void mna_seq_stop(mna_seq_t *seq)
{
    if (!seq) return;
    seq->playing = false;
}

static bool eval_condition(const mna_seq_t *seq, int t, const mna_step_t *st)
{
    uint32_t lc = seq->loop_count[t];
    switch ((mna_step_cond_t)st->condition) {
    case MNA_COND_ALWAYS:  return true;
    case MNA_COND_1_2:     return (lc % 2u) == 0u;
    case MNA_COND_2_2:     return (lc % 2u) == 1u;
    case MNA_COND_1_3:     return (lc % 3u) == 0u;
    case MNA_COND_2_3:     return (lc % 3u) == 1u;
    case MNA_COND_3_3:     return (lc % 3u) == 2u;
    case MNA_COND_1_4:     return (lc % 4u) == 0u;
    case MNA_COND_2_4:     return (lc % 4u) == 1u;
    case MNA_COND_3_4:     return (lc % 4u) == 2u;
    case MNA_COND_4_4:     return (lc % 4u) == 3u;
    case MNA_COND_FILL:    return seq->fill_active;
    case MNA_COND_PRE:     return seq->prev_fired[t];
    case MNA_COND_NOT_PRE: return !seq->prev_fired[t];
    case MNA_COND_FIRST:   return lc == 0u;
    default:               return true;
    }
}

static void fire_current_steps(mna_seq_t *seq, mna_project_t *proj,
                               mna_seq_trigger_cb_t cb, void *user)
{
    uint8_t b = proj->active_bank % MNA_MAX_BANKS;
    uint8_t p = proj->active_pattern % MNA_PATTERNS_PER_BANK;
    mna_pattern_t *pat = &proj->banks[b][p];

    for (int t = 0; t < (int)MNA_NUM_TRACKS; ++t) {
        mna_track_t *trk = &pat->tracks[t];
        uint8_t len = (trk->length >= 1u && trk->length <= MNA_MAX_STEPS) ? trk->length : 16u;
        uint8_t s = seq->step_idx[t] % len;
        const mna_step_t *st = &trk->steps[s];

        bool fire = (st->active != 0u);
        if (fire && st->probability < 100u) {
            uint32_t r = seq_rand(seq) % 100u;
            if (r >= st->probability) fire = false;
        }
        if (fire) {
            fire = eval_condition(seq, t, st);
        }

        seq->prev_fired[t] = fire;
        if (cb) {
            cb(t, st, fire, user);
        }

        uint8_t next_s = (uint8_t)(s + 1u);
        if (next_s >= len) {
            next_s = 0u;
            seq->loop_count[t]++;
        }
        seq->step_idx[t] = next_s;
    }

    seq->global_step++;
    if (proj->song_mode && proj->song_len > 0u && (seq->global_step % 16u) == 0u) {
        if (seq->song_rep_left > 1u) {
            seq->song_rep_left--;
        } else {
            seq->song_pos = (uint8_t)((seq->song_pos + 1u) % proj->song_len);
            proj->active_bank = proj->song[seq->song_pos].bank % MNA_MAX_BANKS;
            proj->active_pattern = proj->song[seq->song_pos].pattern % MNA_PATTERNS_PER_BANK;
            seq->song_rep_left = proj->song[seq->song_pos].repeats ? proj->song[seq->song_pos].repeats : 1u;
        }
    }
}

void mna_seq_advance(mna_seq_t *seq, mna_project_t *proj, uint32_t frames,
                     mna_seq_trigger_cb_t cb, void *user)
{
    if (!seq || !proj || !seq->playing || frames == 0u) return;

    uint32_t remaining = frames;
    while (remaining > 0u) {
        uint32_t step_len = seq->samples_per_16th;
        /* Long/short pair: swing redistributes time, never slows the BPM. */
        if (proj->global_swing > 0u) {
            uint32_t sw = proj->global_swing > 75u ? 75u : proj->global_swing;
            uint32_t swing_add = (step_len * sw) / 200u;
            if (seq->global_step & 1u) step_len += swing_add;
            else step_len -= swing_add;
        }

        if (seq->sample_in_step >= step_len) {
            seq->sample_in_step = 0u;
            fire_current_steps(seq, proj, cb, user);
        }

        uint32_t until_next = step_len - seq->sample_in_step;
        uint32_t chunk = (remaining < until_next) ? remaining : until_next;
        seq->sample_in_step += chunk;
        remaining -= chunk;

        if (seq->sample_in_step >= step_len) {
            seq->sample_in_step = 0u;
            fire_current_steps(seq, proj, cb, user);
        }
    }
}
