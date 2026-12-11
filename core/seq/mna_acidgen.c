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
