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
