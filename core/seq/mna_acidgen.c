#include "mna/seq.h"

static uint32_t xorshift32(uint32_t *state)
{
    uint32_t x = *state ? *state : 0xACE1u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static const uint8_t k_scales[MNA_SCALE_COUNT][8] = {
    { 7, 0, 2, 3, 5, 7, 8, 10 }, /* Minor */
    { 7, 0, 1, 3, 5, 7, 8, 10 }, /* Phrygian */
    { 7, 0, 2, 3, 5, 7, 9, 10 }, /* Dorian */
    { 7, 0, 2, 4, 5, 7, 9, 11 }, /* Major */
    { 5, 0, 3, 5, 7, 10, 0, 0 }, /* Minor Pentatonic */
    { 12, 0, 1, 2, 3, 4, 5, 6 }  /* Chromatic subset */
};

static uint8_t pick_scale_note(const mna_acidgen_cfg_t *cfg, uint32_t *rng, bool favor_root)
{
    if (favor_root && (xorshift32(rng) % 100u) < 55u) {
        return cfg->root_note;
    }
    uint32_t sc = (uint32_t)cfg->scale % MNA_SCALE_COUNT;
    uint8_t n_deg = k_scales[sc][0];
    uint32_t deg = (sc == MNA_SCALE_CHROMATIC) ? (xorshift32(rng) % 12u) : k_scales[sc][1u + (xorshift32(rng) % n_deg)];
    uint32_t oct = (cfg->octave_span > 0u) ? (xorshift32(rng) % cfg->octave_span) : 0u;
    uint32_t note = (uint32_t)cfg->root_note + deg + oct * 12u;
    if (note > 96u) note = 96u;
    return (uint8_t)note;
}

void mna_acidgen_generate(mna_track_t *trk, const mna_acidgen_cfg_t *cfg)
{
    if (!trk || !cfg) return;
    uint32_t rng = cfg->seed ? cfg->seed : 0x30313033u;
    uint8_t len = (trk->length >= 1u && trk->length <= MNA_MAX_STEPS) ? trk->length : 16u;

    for (uint8_t i = 0; i < len; ++i) {
        mna_step_t *st = &trk->steps[i];
        bool is_downbeat = ((i % 4u) == 0u);
        uint8_t active = ((xorshift32(&rng) % 100u) < cfg->density_pct) ? 1u : 0u;
        st->active = active;
        st->note = pick_scale_note(cfg, &rng, is_downbeat);
        st->accent = (active && (xorshift32(&rng) % 100u) < cfg->accent_pct) ? 1u : 0u;
        st->slide  = (active && (xorshift32(&rng) % 100u) < cfg->slide_pct) ? 1u : 0u;
        st->tie    = (!active && cfg->tie_pct > 0u && i > 0u && trk->steps[i - 1u].active &&
                      (xorshift32(&rng) % 100u) < cfg->tie_pct) ? 1u : 0u;
        st->probability = 100u;
        st->condition = MNA_COND_ALWAYS;
    }
}

void mna_acidgen_mutate(mna_track_t *trk, const mna_acidgen_cfg_t *cfg, uint8_t amount_pct)
{
    if (!trk || !cfg) return;
    uint32_t rng = cfg->seed ? cfg->seed : 0x99887766u;
    uint8_t len = (trk->length >= 1u && trk->length <= MNA_MAX_STEPS) ? trk->length : 16u;

    for (uint8_t i = 0; i < len; ++i) {
        if ((xorshift32(&rng) % 100u) < amount_pct) {
            mna_step_t *st = &trk->steps[i];
            uint32_t op = xorshift32(&rng) % 4u;
            if (op == 0u) {
                st->note = pick_scale_note(cfg, &rng, (i % 4u) == 0u);
            } else if (op == 1u) {
                st->accent = (st->active && (xorshift32(&rng) % 100u) < cfg->accent_pct) ? 1u : 0u;
            } else if (op == 2u) {
                st->slide = (st->active && (xorshift32(&rng) % 100u) < cfg->slide_pct) ? 1u : 0u;
            } else {
                st->active = ((xorshift32(&rng) % 100u) < cfg->density_pct) ? 1u : 0u;
            }
        }
    }
}

void mna_drumgen_generate(mna_track_t *trk, uint8_t drum_track_idx,
                          uint8_t density_pct, uint8_t accent_pct, uint32_t seed)
{
    if (!trk) return;
    uint32_t rng = seed ? seed : 0xD00D1909u;
    uint8_t len = (trk->length >= 1u && trk->length <= MNA_MAX_STEPS) ? trk->length : 16u;
    uint8_t dens = (density_pct < 10u) ? 10u : (density_pct > 100u ? 100u : density_pct);
    uint8_t acc  = (accent_pct > 100u) ? 100u : accent_pct;
    bool ride_offbeat = (xorshift32(&rng) & 1u) != 0u;
    uint8_t active_count = 0u;

    for (uint8_t i = 0u; i < len; ++i) {
        mna_step_t *st = &trk->steps[i];
        uint32_t prob = 0u;
        uint8_t open_hat = 0u;

        if (drum_track_idx == 0u) { /* Kick: downbeat-weighted + syncopation */
            uint8_t sub = (uint8_t)(i & 3u);
            if (sub == 0u) {
                prob = (uint32_t)dens + 22u;
                if (prob > 98u) prob = 98u;
            } else if (sub == 2u) {
                prob = ((uint32_t)dens * 32u) / 100u;
            } else if (sub == 3u) {
                prob = ((uint32_t)dens * 24u) / 100u;
            } else {
                prob = ((uint32_t)dens * 10u) / 100u;
            }
        } else if (drum_track_idx == 1u) { /* Ride: rhythmic 8ths/offbeats */
            uint8_t sub = (uint8_t)(i & 3u);
            if ((!ride_offbeat && (sub == 0u || sub == 2u)) || (ride_offbeat && sub == 2u)) {
                prob = ((uint32_t)dens * 88u) / 100u;
            } else if (sub == 1u || sub == 3u) {
                prob = ((uint32_t)dens * 28u) / 100u;
            } else {
                prob = ((uint32_t)dens * 35u) / 100u;
            }
        } else if (drum_track_idx == 2u) { /* Clap: backbeat-weighted (steps 4, 12, ...) */
            uint8_t sub8 = (uint8_t)(i & 7u);
            if (sub8 == 4u) {
                prob = (uint32_t)dens + 25u;
                if (prob > 96u) prob = 96u;
            } else if (sub8 == 7u || sub8 == 6u) {
                prob = ((uint32_t)dens * 22u) / 100u;
            } else if (sub8 == 2u) {
                prob = ((uint32_t)dens * 14u) / 100u;
            } else {
                prob = ((uint32_t)dens * 6u) / 100u;
            }
        } else { /* Hihats: offbeat open hats + choked 16ths */
            uint8_t sub = (uint8_t)(i & 3u);
            if (sub == 2u) {
                prob = (uint32_t)dens + 20u;
                if (prob > 96u) prob = 96u;
                uint32_t open_p = 40u + ((uint32_t)acc / 3u);
                if (open_p > 85u) open_p = 85u;
                open_hat = ((xorshift32(&rng) % 100u) < open_p) ? 1u : 0u;
            } else if (sub == 1u || sub == 3u) {
                prob = ((uint32_t)dens * 68u) / 100u;
                open_hat = ((xorshift32(&rng) % 100u) < 8u) ? 1u : 0u;
            } else {
                prob = ((uint32_t)dens * 48u) / 100u;
                open_hat = 0u; /* closed on downbeat chokes open hat */
            }
        }

        uint8_t act = ((xorshift32(&rng) % 100u) < prob) ? 1u : 0u;
        st->active = act;
        st->note = 36u;
        st->accent = (act && (xorshift32(&rng) % 100u) < acc) ? 1u : 0u;
        st->slide = 0u;
        st->tie = 0u;
        st->hat_open = act ? open_hat : 0u;
        st->probability = 100u;
        st->condition = MNA_COND_ALWAYS;
        for (uint32_t k = 0u; k < MNA_MAX_PLOCKS; ++k) {
            st->plocks[k].param_id = MNA_PLOCK_NONE;
            st->plocks[k].value = 0u;
        }
        if (act) active_count++;
    }

    if (active_count == 0u && len > 0u) {
        uint8_t anchor = (drum_track_idx == 2u && len > 4u) ? 4u
                       : ((drum_track_idx == 3u && len > 2u) ? 2u : 0u);
        trk->steps[anchor].active = 1u;
        trk->steps[anchor].accent = 1u;
        trk->steps[anchor].probability = 100u;
    }
}

void mna_pattern_vary(mna_pattern_t *pat, const mna_acidgen_cfg_t *cfg,
                      uint8_t amount_pct, uint32_t seed)
{
    if (!pat || !cfg) return;
    uint32_t rng = seed ? seed : 0x56415259u;
    uint8_t amt = (amount_pct < 5u) ? 5u : (amount_pct > 100u ? 100u : amount_pct);
    uint32_t total_mutated = 0u;

    for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
        mna_track_t *trk = &pat->tracks[t];
        uint8_t len = (trk->length >= 1u && trk->length <= MNA_MAX_STEPS) ? trk->length : 16u;

        for (uint8_t s = 0u; s < len; ++s) {
            if ((xorshift32(&rng) % 100u) >= amt) continue;
            mna_step_t *st = &trk->steps[s];
            total_mutated++;

            if (t >= 4u) { /* ACID A / ACID B */
                uint32_t op = xorshift32(&rng) % 100u;
                if (op < 35u) {
                    uint8_t prev_note = st->note;
                    uint8_t n = pick_scale_note(cfg, &rng, (s & 3u) == 0u);
                    if (n == prev_note) {
                        n = pick_scale_note(cfg, &rng, false);
                    }
                    st->note = n;
                } else if (op < 60u) {
                    if (st->active) {
                        st->accent ^= 1u;
                    } else {
                        st->active = 1u;
                        st->note = pick_scale_note(cfg, &rng, (s & 3u) == 0u);
                        st->probability = 100u;
                    }
                } else if (op < 80u) {
                    if (st->active) {
                        st->slide ^= 1u;
                    } else {
                        st->active = 1u;
                        st->note = pick_scale_note(cfg, &rng, false);
                        st->probability = 100u;
                    }
                } else {
                    st->active ^= 1u;
                    if (st->active) {
                        st->note = pick_scale_note(cfg, &rng, (s & 3u) == 0u);
                        st->probability = 100u;
                    } else {
                        st->accent = 0u;
                        st->slide = 0u;
                    }
                }
            } else { /* Drum tracks: Kick=0, Ride=1, Clap=2, Hats=3 */
                bool anchor = (t == 0u && s == 0u) || (t == 2u && (s == 4u || s == 12u));
                if (anchor && st->active) {
                    st->accent ^= 1u;
                } else if (t == 3u && st->active) {
                    uint32_t op = xorshift32(&rng) % 4u;
                    if (op < 2u) st->hat_open ^= 1u;
                    else if (op == 2u) st->accent ^= 1u;
                    else { st->active = 0u; st->hat_open = 0u; st->accent = 0u; }
                } else if (st->active) {
                    if (xorshift32(&rng) & 1u) {
                        st->accent ^= 1u;
                    } else {
                        st->active = 0u;
                        st->accent = 0u;
                    }
                } else {
                    st->active = 1u;
                    st->probability = 100u;
                    st->accent = ((xorshift32(&rng) % 100u) < cfg->accent_pct) ? 1u : 0u;
                    if (t == 3u) {
                        st->hat_open = ((xorshift32(&rng) % 100u) < 25u) ? 1u : 0u;
                    }
                }
            }
        }
    }

    if (total_mutated == 0u) {
        mna_track_t *trk = &pat->tracks[4];
        uint8_t len = (trk->length >= 1u && trk->length <= MNA_MAX_STEPS) ? trk->length : 16u;
        uint8_t idx = (uint8_t)(xorshift32(&rng) % len);
        trk->steps[idx].accent ^= 1u;
        trk->steps[idx].note = pick_scale_note(cfg, &rng, false);
    }
}

static float rand_f01(uint32_t *rng)
{
    return (float)(xorshift32(rng) & 0xFFFFu) / 65535.0f;
}

static float blend_f(float old_v, float target_v, float t)
{
    return old_v + (target_v - old_v) * t;
}

void mna_randmix_apply(mna_project_t *proj, const uint8_t ch_pct[MNA_CH_COUNT], uint32_t seed)
{
    if (!proj || !ch_pct) return;
    uint32_t rng = seed ? seed : 0xCAFEBABEu;
    uint8_t b = proj->active_bank % MNA_MAX_BANKS;
    uint8_t p = proj->active_pattern % MNA_PATTERNS_PER_BANK;
    mna_pattern_t *pat = &proj->banks[b][p];

    /* Group channels 1:Drums (0) and 3:Elsekick (2) -> drive & sidechain blend */
    if (ch_pct[MNA_CH_DRUMS_GROUP] > 0u) {
        float t = (float)ch_pct[MNA_CH_DRUMS_GROUP] / 100.0f;
        proj->mixer_strips[MNA_CH_DRUMS_GROUP].drive = blend_f(
            proj->mixer_strips[MNA_CH_DRUMS_GROUP].drive, rand_f01(&rng) * 0.45f, t);
    }
    if (ch_pct[MNA_CH_ELSEKICK_GROUP] > 0u) {
        float t = (float)ch_pct[MNA_CH_ELSEKICK_GROUP] / 100.0f;
        proj->sc_to_elsekick = blend_f(proj->sc_to_elsekick, 0.2f + rand_f01(&rng) * 0.75f, t);
    }

    /* Drum source tracks (Kick=0, Ride=1, Clap=2, Hihats=3) */
    for (int trk_idx = 0; trk_idx < 4; ++trk_idx) {
        int ch = mna_track_to_channel(trk_idx);
        uint8_t pct = (ch >= 0) ? ch_pct[ch] : 0u;
        if (pct == 0u) continue;
        float t = (float)pct / 100.0f;
        mna_track_t *trk = &pat->tracks[trk_idx];
        uint8_t len = (trk->length >= 1u && trk->length <= MNA_MAX_STEPS) ? trk->length : 16u;

        for (uint8_t s = 0; s < len; ++s) {
            if ((xorshift32(&rng) % 100u) < pct) {
                uint8_t dens = (trk_idx == 0) ? 35u : ((trk_idx == 3) ? 60u : 25u);
                trk->steps[s].active = ((xorshift32(&rng) % 100u) < dens) ? 1u : 0u;
                trk->steps[s].accent = (trk->steps[s].active && (xorshift32(&rng) % 100u) < 30u) ? 1u : 0u;
                if (trk_idx == 3) {
                    trk->steps[s].hat_open = ((xorshift32(&rng) % 100u) < 25u) ? 1u : 0u;
                }
            }
        }

        if (trk_idx == 0) {
            if ((xorshift32(&rng) % 100u) < pct) proj->kick_params.style = (xorshift32(&rng) & 1u) ? MNA_STYLE_909 : MNA_STYLE_808;
            proj->kick_params.tune_hz  = blend_f(proj->kick_params.tune_hz, 40.0f + rand_f01(&rng) * 30.0f, t);
            proj->kick_params.decay_ms = blend_f(proj->kick_params.decay_ms, 140.0f + rand_f01(&rng) * 520.0f, t);
            proj->kick_params.tone     = blend_f(proj->kick_params.tone, rand_f01(&rng), t);
            proj->kick_params.drive    = blend_f(proj->kick_params.drive, rand_f01(&rng) * 0.7f, t);
        } else if (trk_idx == 1) {
            if ((xorshift32(&rng) % 100u) < pct) proj->ride_params.style = (xorshift32(&rng) & 1u) ? MNA_STYLE_909 : MNA_STYLE_808;
            proj->ride_params.tune     = blend_f(proj->ride_params.tune, 0.7f + rand_f01(&rng) * 0.7f, t);
            proj->ride_params.decay_ms = blend_f(proj->ride_params.decay_ms, 300.0f + rand_f01(&rng) * 1000.0f, t);
            proj->ride_params.tone     = blend_f(proj->ride_params.tone, rand_f01(&rng), t);
        } else if (trk_idx == 2) {
            if ((xorshift32(&rng) % 100u) < pct) proj->clap_params.style = (xorshift32(&rng) & 1u) ? MNA_STYLE_909 : MNA_STYLE_808;
            proj->clap_params.tone     = blend_f(proj->clap_params.tone, rand_f01(&rng), t);
            proj->clap_params.decay_ms = blend_f(proj->clap_params.decay_ms, 100.0f + rand_f01(&rng) * 320.0f, t);
        } else if (trk_idx == 3) {
            if ((xorshift32(&rng) % 100u) < pct) proj->hihats_params.style = (xorshift32(&rng) & 1u) ? MNA_STYLE_909 : MNA_STYLE_808;
            proj->hihats_params.tune            = blend_f(proj->hihats_params.tune, 0.7f + rand_f01(&rng) * 0.8f, t);
            proj->hihats_params.closed_decay_ms = blend_f(proj->hihats_params.closed_decay_ms, 25.0f + rand_f01(&rng) * 90.0f, t);
            proj->hihats_params.open_decay_ms   = blend_f(proj->hihats_params.open_decay_ms, 180.0f + rand_f01(&rng) * 550.0f, t);
        }
    }

    /* ACID A (track 4 / ch 6) & ACID B (track 5 / ch 7) */
    for (int ai = 0; ai < 2; ++ai) {
        int ch = (ai == 0) ? MNA_CH_ACID_A : MNA_CH_ACID_B;
        uint8_t pct = ch_pct[ch];
        if (pct == 0u) continue;
        float t = (float)pct / 100.0f;

        mna_acidgen_cfg_t cfg = {
            .scale = (mna_scale_t)(xorshift32(&rng) % MNA_SCALE_COUNT),
            .root_note = (uint8_t)(33u + (xorshift32(&rng) % 12u)),
            .density_pct = 75u,
            .accent_pct = 35u,
            .slide_pct = 25u,
            .tie_pct = 15u,
            .octave_span = 2u,
            .seed = xorshift32(&rng)
        };
        if (pct >= 100u) {
            mna_acidgen_generate(&pat->tracks[4 + ai], &cfg);
        } else {
            mna_acidgen_mutate(&pat->tracks[4 + ai], &cfg, pct);
        }

        if ((xorshift32(&rng) % 100u) < pct) {
            proj->acid_params[ai].waveform = (xorshift32(&rng) & 1u) ? MNA_ACID_WAVE_SQUARE : MNA_ACID_WAVE_SAW;
        }
        proj->acid_params[ai].cutoff_hz = blend_f(proj->acid_params[ai].cutoff_hz, 180.0f + rand_f01(&rng) * 1600.0f, t);
        proj->acid_params[ai].resonance = blend_f(proj->acid_params[ai].resonance, 0.35f + rand_f01(&rng) * 0.60f, t);
        proj->acid_params[ai].env_mod   = blend_f(proj->acid_params[ai].env_mod, 0.30f + rand_f01(&rng) * 0.68f, t);
        proj->acid_params[ai].decay_ms  = blend_f(proj->acid_params[ai].decay_ms, 120.0f + rand_f01(&rng) * 650.0f, t);
        proj->acid_params[ai].overdrive = blend_f(proj->acid_params[ai].overdrive, rand_f01(&rng) * 0.85f, t);
    }
}
