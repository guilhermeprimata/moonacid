#include "mna/model.h"
#include <string.h>

_Static_assert(sizeof(mna_project_t) <= 64u * 1024u, "mna_project_t must fit in 64 KB");

int mna_track_to_channel(int track_idx)
{
    static const int map[MNA_NUM_TRACKS] = {
        MNA_CH_KICK,
        MNA_CH_RIDE,
        MNA_CH_CLAP,
        MNA_CH_HIHATS,
        MNA_CH_ACID_A,
        MNA_CH_ACID_B
    };
    if (track_idx < 0 || track_idx >= (int)MNA_NUM_TRACKS) return -1;
    return map[track_idx];
}

int mna_channel_to_track(mna_channel_id_t ch)
{
    switch (ch) {
    case MNA_CH_KICK:   return 0;
    case MNA_CH_RIDE:   return 1;
    case MNA_CH_CLAP:   return 2;
    case MNA_CH_HIHATS: return 3;
    case MNA_CH_ACID_A: return 4;
    case MNA_CH_ACID_B: return 5;
    default:            return -1;
    }
}

void mna_project_init_defaults(mna_project_t *proj)
{
    if (!proj) return;
    memset(proj, 0, sizeof(*proj));
    proj->live_groups = MNA_LIVE_DEFAULT_GROUPS;

    proj->magic = 0x43414E4Du; /* 'MNAC' */
    proj->format_version = 1u;
    proj->bpm = 132.0f;
    proj->global_swing = 8u;
    proj->active_bank = 0u;
    proj->active_pattern = 0u;
    proj->song_mode = 0u;
    proj->song_len = 2u;
    proj->midi_clock_mode = 1u; /* internal + clock out */

    /* Default ACID A & B — tuned right in the classic diode-ladder squelch sweet spot */
    for (int i = 0; i < 2; ++i) {
        proj->acid_params[i].waveform = (i == 0) ? MNA_ACID_WAVE_SAW : MNA_ACID_WAVE_SQUARE;
        proj->acid_params[i].cutoff_hz = (i == 0) ? 290.0f : 360.0f;
        proj->acid_params[i].resonance = (i == 0) ? 0.78f : 0.72f;
        proj->acid_params[i].env_mod = (i == 0) ? 0.72f : 0.65f;
        proj->acid_params[i].decay_ms = (i == 0) ? 230.0f : 210.0f;
        proj->acid_params[i].accent_amt = (i == 0) ? 0.85f : 0.80f;
        proj->acid_params[i].overdrive = (i == 0) ? 0.12f : 0.10f;
        proj->acid_params[i].filter_18db = true;
        proj->acid_params[i].accent_decay_ms = 180.0f;
        proj->acid_params[i].soft_attack_ms = 1.5f;
    }

    /* Default Drum Params */
    proj->kick_params.style = MNA_STYLE_909;
    proj->kick_params.tune_hz = 50.0f;
    proj->kick_params.decay_ms = 380.0f;
    proj->kick_params.tone = 0.55f;
    proj->kick_params.drive = 0.25f;

    proj->ride_params.style = MNA_STYLE_909;
    proj->ride_params.tune = 1.0f;
    proj->ride_params.decay_ms = 850.0f;
    proj->ride_params.tone = 0.55f;

    proj->clap_params.style = MNA_STYLE_808;
    proj->clap_params.tone = 0.50f;
    proj->clap_params.decay_ms = 220.0f;
    proj->clap_params.spread_ms = 10.0f;

    proj->hihats_params.style = MNA_STYLE_808;
    proj->hihats_params.tune = 1.0f;
    proj->hihats_params.closed_decay_ms = 55.0f;
    proj->hihats_params.open_decay_ms = 420.0f;
    proj->hihats_params.tone = 0.55f;

    /* Default 8-channel mixer strips */
    for (int i = 0; i < MNA_CH_COUNT; ++i) {
        proj->mixer_strips[i].volume = 0.85f;
        proj->mixer_strips[i].pan = 0.0f;
    }
    proj->mixer_strips[MNA_CH_CLAP].send_reverb = 0.25f;
    proj->mixer_strips[MNA_CH_HIHATS].send_delay = 0.15f;
    proj->mixer_strips[MNA_CH_ACID_A].send_delay = 0.30f;
    proj->mixer_strips[MNA_CH_ACID_A].send_reverb = 0.15f;
    proj->mixer_strips[MNA_CH_ACID_B].send_delay = 0.20f;
    proj->mixer_strips[MNA_CH_ACID_B].send_reverb = 0.20f;

    proj->sc_to_elsekick = 0.65f;
    proj->sc_to_acid_a = 0.55f;
    proj->sc_to_acid_b = 0.55f;
    proj->delay_feedback = 0.42f;
    proj->delay_mode = MNA_DELAY_PING_PONG;
    proj->delay_div = MNA_DIV_3_16;
    proj->delay_return = 0.45f;
    proj->reverb_decay = 0.65f;
    proj->reverb_return = 0.35f;
    proj->dj_filter = 0.5f;
    proj->crush_mix = 0.0f;
    proj->crush_bits = 8u;
    proj->crush_hold = 1u;

    /* Initialize all pattern track lengths and probabilities */
    for (uint32_t b = 0; b < MNA_MAX_BANKS; ++b) {
        for (uint32_t p = 0; p < MNA_PATTERNS_PER_BANK; ++p) {
            for (uint32_t t = 0; t < MNA_NUM_TRACKS; ++t) {
                mna_track_t *trk = &proj->banks[b][p].tracks[t];
                trk->length = 16u;
                trk->swing_override = -1;
                for (uint32_t s = 0; s < MNA_MAX_STEPS; ++s) {
                    trk->steps[s].note = 36u;
                    trk->steps[s].probability = 100u;
                    trk->steps[s].condition = MNA_COND_ALWAYS;
                }
            }
        }
    }

    /* Default Pattern 0 groove (4-on-the-floor kick + offbeat hats + acid line) */
    mna_pattern_t *pat = &proj->banks[0][0];
    for (uint32_t s = 0; s < 16u; ++s) {
        if ((s % 4u) == 0u) pat->tracks[0].steps[s].active = 1u; /* Kick */
        if (s == 4u || s == 12u) pat->tracks[2].steps[s].active = 1u; /* Clap */
        if ((s % 2u) == 1u) {
            pat->tracks[3].steps[s].active = 1u;
            pat->tracks[3].steps[s].hat_open = (s == 2u || s == 10u) ? 1u : 0u;
        }
    }
    static const uint8_t a_notes[16] = { 36,36,48,36, 39,36,43,36, 36,48,36,46, 39,43,36,48 };
    static const uint8_t a_acc[16]   = {  1, 0, 1, 0,  0, 0, 1, 0,  1, 0, 0, 1,  0, 1, 0, 1 };
    static const uint8_t a_sld[16]   = {  0, 1, 0, 0,  1, 0, 0, 0,  0, 1, 0, 1,  0, 0, 1, 0 };
    for (uint32_t s = 0; s < 16u; ++s) {
        pat->tracks[4].steps[s].active = (s % 5u != 4u) ? 1u : 0u;
        pat->tracks[4].steps[s].note = a_notes[s];
        pat->tracks[4].steps[s].accent = a_acc[s];
        pat->tracks[4].steps[s].slide = a_sld[s];
    }

    proj->song[0].bank = 0u; proj->song[0].pattern = 0u; proj->song[0].repeats = 2u;
    proj->song[1].bank = 0u; proj->song[1].pattern = 1u; proj->song[1].repeats = 2u;
}
