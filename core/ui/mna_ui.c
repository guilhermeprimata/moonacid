#include "mna/ui.h"
#include "about_links.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

/* Space Retro + Cyberpunk RGB565 Palette */
#define C_BG      0x0822u /* Deep space violet-black (#080410) */
#define C_SCAN    0x1043u /* Subtle scanline / grid */
#define C_PANEL   0x1084u /* Dark HUD panel */
#define C_HDR     0x1886u /* Header background */
#define C_CYAN    0x07BFu /* Laser cyan (#00F6FF) */
#define C_MAGENTA 0xF950u /* Neon magenta (#FF2A85) */
#define C_ACID    0x3FF0u /* Acid green (#39FF7A) */
#define C_PURPLE  0xB21Fu /* Electric purple (#B040FF) */
#define C_AMBER   0xFDE0u /* Synthwave amber */
#define C_TXT     0xF7BEu /* Crisp starlight white */
#define C_MUTED   0x6330u /* Muted space slate */
#define C_DARKPAD 0x18A6u /* Inactive pad fill */

static const char *k_page_names[MNA_PAGE_COUNT] = {
    "SPLASH", "STEPS", "VOICE", "MIXER", "FX", "SONG", "GEN", "RAND", "GLOBAL", "ABOUT", "LIVE", "LENGTH", "SCOPE"
};

static const char *k_scale_names[MNA_SCALE_COUNT] = {
    "MINOR", "PHRYG", "DORIAN", "MAJOR", "PENTA", "CHROM"
};

static const char *k_ch_names[MNA_CH_COUNT] = {
    "1:DRUMS", "2:KICK", "3:ELSEK", "4:RIDE", "5:CLAP", "6:HATS", "7:ACID A", "8:ACID B"
};

static const char *k_trk_names[MNA_NUM_TRACKS] = {
    "1:KICK", "2:RIDE", "3:CLAP", "4:HATS", "5:ACID A", "6:ACID B"
};

static const char *k_trk_short[MNA_NUM_TRACKS] = {
    "KK", "RD", "CP", "HH", "A1", "A2"
};

static const char *k_trk_title[MNA_NUM_TRACKS] = {
    "KICK", "RIDE", "CLAP", "HATS", "ACID A", "ACID B"
};

/* Physical FM-1 27-key chromatic bed (F3=0..G5=26): 16 white step keys + 11 black shortcut keys */
static const uint8_t k_white_keys[16] = {
    0u, 2u, 4u, 6u, 7u, 9u, 11u, 12u, 14u, 16u, 18u, 19u, 21u, 23u, 24u, 26u
};
static const uint8_t k_black_keys[11] = {
    1u, 3u, 5u, 8u, 10u, 13u, 15u, 17u, 20u, 22u, 25u
};

static int find_white_step(uint16_t raw_key)
{
    for (int i = 0; i < 16; ++i) {
        if (k_white_keys[i] == raw_key) return i;
    }
    return -1;
}

static int find_black_key(uint16_t raw_key)
{
    for (int i = 0; i < 11; ++i) {
        if (k_black_keys[i] == raw_key) return i;
    }
    return -1;
}

static void format_note_name(uint8_t midi, char out[5])
{
    static const char *k_pc[12] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    int oct = (int)(midi / 12u) - 1;
    const char *n = k_pc[midi % 12u];
    snprintf(out, 5u, "%s%d", n, oct);
}

static const uint8_t k_len_presets[6] = { 4u, 8u, 12u, 16u, 24u, 32u };

static const uint16_t k_stars[12][3] = {
    {16, 38, C_CYAN}, {52, 48, C_TXT}, {98, 32, C_PURPLE},
    {165, 42, C_CYAN}, {214, 50, C_TXT}, {222, 88, C_MAGENTA},
    {18, 166, C_TXT}, {198, 175, C_CYAN}, {74, 186, C_PURPLE},
    {140, 172, C_TXT}, {215, 152, C_AMBER}, {32, 204, C_CYAN}
};

static void draw_brackets(mna_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t len, uint16_t col)
{
    mna_gfx_fill_rect(g, x, y, len, 2u, col);
    mna_gfx_fill_rect(g, x, y, 2u, len, col);
    mna_gfx_fill_rect(g, (uint16_t)(x + w - len), y, len, 2u, col);
    mna_gfx_fill_rect(g, (uint16_t)(x + w - 2u), y, 2u, len, col);
    mna_gfx_fill_rect(g, x, (uint16_t)(y + h - 2u), len, 2u, col);
    mna_gfx_fill_rect(g, x, (uint16_t)(y + h - len), 2u, len, col);
    mna_gfx_fill_rect(g, (uint16_t)(x + w - len), (uint16_t)(y + h - 2u), len, 2u, col);
    mna_gfx_fill_rect(g, (uint16_t)(x + w - 2u), (uint16_t)(y + h - len), 2u, len, col);
}

static void draw_space_bg(mna_gfx_t *g)
{
    mna_gfx_fill_rect(g, 0u, 0u, MNA_UI_W, MNA_UI_H, C_BG);
    for (uint16_t y = 26u; y < MNA_UI_H; y += 3u) {
        mna_gfx_fill_rect(g, 0u, y, MNA_UI_W, 1u, C_SCAN);
    }
    for (int i = 0; i < 12; ++i) {
        mna_gfx_fill_rect(g, k_stars[i][0], k_stars[i][1], 1u, 1u, k_stars[i][2]);
    }
}

static bool wake_if_screensaver(mna_ui_t *ui)
{
    ui->idle_ms = 0u;
    if (ui->page == MNA_PAGE_SCREENSAVER) {
        ui->page = (ui->prev_page > MNA_PAGE_SPLASH && ui->prev_page <= MNA_PAGE_NAV_END)
                   ? ui->prev_page : MNA_PAGE_STEPS;
        ui->needs_full_redraw = true;
        return true; /* consumed wake touch without mutating state */
    }
    return false;
}

void mna_ui_init(mna_ui_t *ui, uint16_t *fb)
{
    if (!ui) return;
    memset(ui, 0, sizeof(*ui));
    mna_gfx_init(&ui->gfx, fb);
    ui->page = MNA_PAGE_SPLASH;
    ui->prev_page = MNA_PAGE_STEPS;
    ui->selected_track = 4u; /* ACID A */
    ui->length_preset_idx = 3u; /* 16 steps */
    ui->needs_full_redraw = true;
    ui->last_play_step = 255u;
    ui->rand_nonce = 1u;
    ui->acidgen_cfg.scale = MNA_SCALE_MINOR;
    ui->acidgen_cfg.root_note = 36u;
    ui->acidgen_cfg.density_pct = 75u;
    ui->acidgen_cfg.accent_pct = 35u;
    ui->acidgen_cfg.slide_pct = 25u;
    ui->acidgen_cfg.tie_pct = 15u;
    ui->acidgen_cfg.octave_span = 2u;
    ui->acidgen_cfg.seed = 0x303909u;
    for (int i = 0; i < MNA_CH_COUNT; ++i) {
        ui->rand_mix_pct[i] = 50u;
    }
    ui->rand_cursor = 6u; /* ACID A */
}

void mna_ui_set_page(mna_ui_t *ui, mna_ui_page_t page)
{
    if (!ui || page >= MNA_PAGE_COUNT) return;
    ui->idle_ms = 0u;
    if (ui->page != page) {
        ui->page = page;
        ui->needs_full_redraw = true;
    }
}

void mna_ui_toast(mna_ui_t *ui, const char *msg)
{
    if (!ui || !msg) return;
    size_t i = 0u;
    while (msg[i] && i + 1u < sizeof(ui->toast_msg)) {
        ui->toast_msg[i] = msg[i];
        ++i;
    }
    ui->toast_msg[i] = '\0';
    ui->toast_ms = MNA_UI_TOAST_MS;
    ui->needs_full_redraw = true;
}

static void clear_track_steps(mna_track_t *trk)
{
    if (!trk) return;
    uint8_t saved_len = trk->length;
    int8_t  saved_swg = trk->swing_override;
    memset(trk->steps, 0, sizeof(trk->steps));
    for (uint32_t s = 0u; s < MNA_MAX_STEPS; ++s) {
        trk->steps[s].note = 36u;
        trk->steps[s].probability = 100u;
        trk->steps[s].condition = MNA_COND_ALWAYS;
    }
    trk->length = saved_len;
    trk->swing_override = saved_swg;
}

static void clear_pattern_all_tracks(mna_engine_t *eng)
{
    if (!eng) return;
    uint8_t b = eng->project.active_bank % MNA_MAX_BANKS;
    uint8_t p = eng->project.active_pattern % MNA_PATTERNS_PER_BANK;
    mna_pattern_t *pat = &eng->project.banks[b][p];
    for (uint32_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
        clear_track_steps(&pat->tracks[t]);
    }
}

static uint32_t next_ui_seed(mna_ui_t *ui, const mna_engine_t *eng)
{
    ui->rand_nonce++;
    uint32_t s = ui->acidgen_cfg.seed ^ (ui->rand_nonce * 2654435761u);
    s ^= (ui->anim_frame * 2246822519u);
    if (eng) {
        s ^= (eng->seq.global_step * 3266489917u) ^ eng->seq.rng_state;
    }
    s += 0x9E3779B9u;
    s = (s ^ (s >> 16)) * 0x85EBCA6Bu;
    s = (s ^ (s >> 13)) * 0xC2B2AE35u;
    s ^= (s >> 16);
    if (s == 0u) s = 0x30390911u;
    ui->acidgen_cfg.seed = s;
    return s;
}

static void set_track_length_safe(mna_engine_t *eng, mna_track_t *trk, uint8_t trk_idx, uint8_t new_len)
{
    if (!eng || !trk) return;
    if (new_len < 1u) new_len = 1u;
    if (new_len > MNA_MAX_STEPS) new_len = MNA_MAX_STEPS;
    trk->length = new_len;
    if (trk_idx < MNA_NUM_TRACKS && eng->seq.step_idx[trk_idx] >= new_len) {
        eng->seq.step_idx[trk_idx] %= new_len;
    }
}

static void fire_hold_action(mna_ui_t *ui, mna_engine_t *eng)
{
    if (!ui || !eng) return;
    uint8_t b = eng->project.active_bank % MNA_MAX_BANKS;
    uint8_t p = eng->project.active_pattern % MNA_PATTERNS_PER_BANK;
    mna_pattern_t *pat = &eng->project.banks[b][p];
    uint8_t trk_idx = ui->selected_track % MNA_NUM_TRACKS;

    if (ui->hold_btn == 33u) { /* REC hold: clear selected track only */
        clear_track_steps(&pat->tracks[trk_idx]);
        mna_ui_toast(ui, "TRACK CLEARED");
    } else if (ui->hold_btn == 31u) { /* SEQ hold: new random pattern for selected track */
        uint32_t seed = next_ui_seed(ui, eng);
        if (trk_idx >= 4u) {
            mna_acidgen_generate(&pat->tracks[trk_idx], &ui->acidgen_cfg);
        } else {
            mna_drumgen_generate(&pat->tracks[trk_idx], trk_idx,
                                 ui->acidgen_cfg.density_pct,
                                 ui->acidgen_cfg.accent_pct, seed);
        }
        mna_ui_toast(ui, "NEW RANDOM TRACK");
    } else if (ui->hold_btn == 30u) { /* ARP hold: controlled 20-30% variation across all 6 tracks */
        uint32_t seed = next_ui_seed(ui, eng);
        mna_pattern_vary(pat, &ui->acidgen_cfg, 25u, seed);
        mna_ui_toast(ui, "PATTERN VARIATION");
    }
    ui->needs_full_redraw = true;
}

void mna_ui_tick(mna_ui_t *ui, uint32_t dt_ms)
{
    if (!ui) return;
    ui->anim_frame++;
    if ((ui->anim_frame & 1u) == 0u) {
        ui->anim_dirty = true;
    }
    if (ui->toast_ms > 0u) {
        if (dt_ms >= ui->toast_ms) {
            ui->toast_ms = 0u;
            ui->needs_full_redraw = true;
        } else {
            ui->toast_ms -= dt_ms;
        }
    }
    if (ui->hold_active && !ui->hold_fired) {
        ui->idle_ms = 0u;
        ui->hold_ms += dt_ms;
        ui->hold_bar_dirty = true;
    }
    if (ui->oct_plus_down || ui->oct_minus_down || ui->page_mute_held) {
        ui->idle_ms = 0u;
    }
    if (ui->page == MNA_PAGE_SPLASH || ui->page == MNA_PAGE_SCREENSAVER) {
        return;
    }
    if (ui->page == MNA_PAGE_PERF) return; /* live page must stay visible */
    if (ui->hold_active || ui->oct_plus_down || ui->oct_minus_down || ui->page_mute_held) return;
    ui->idle_ms += dt_ms;
    if (ui->idle_ms >= MNA_SCREENSAVER_TIMEOUT_MS) {
        ui->prev_page = ui->page;
        ui->page = MNA_PAGE_SCREENSAVER;
        ui->needs_full_redraw = true;
    }
}

void mna_ui_service(mna_ui_t *ui, mna_engine_t *eng, uint32_t dt_ms)
{
    if (!ui) return;
    mna_ui_tick(ui, dt_ms);
    if (eng && ui->hold_active && !ui->hold_fired && ui->hold_ms >= MNA_UI_HOLD_MS) {
        ui->hold_fired = true;
        ui->hold_bar_dirty = false;
        fire_hold_action(ui, eng);
    }
}

/* Sketch numbering: white keys 1..16 and black keys 17..27, left to right.
 * HAL and simulator use chromatic F3..G5 indices. */
static const uint8_t live_assign_keys[8] = {14,16,18,19,21,23,24,26};
static const uint8_t live_mute_keys[4] = {4,6,7,9};
static const uint8_t live_solo_keys[4] = {3,5,8,10};
static const uint8_t live_channels[6] = {1,3,4,5,6,7};
static const char *live_names[6] = {"K","R","C","H","A","B"};
static const char *live_rows[5] = {"VOL","REV","LPF","SAT","DLY"};

static uint8_t live_mask(const mna_engine_t *eng, unsigned slot)
{
    return (uint8_t)((eng->project.live_groups >> (slot * 8u)) & MNA_LIVE_CHANNEL_MASK);
}
static void live_sync(mna_engine_t *eng)
{
    mna_cmd_t cmd = { .type = MNA_CMD_SYNC_PROJECT, .fval = 0.0f, .uval = 0u };
    mna_engine_post_cmd(eng, &cmd);
}
static void live_routing(mna_ui_t *ui, mna_engine_t *eng)
{
    uint8_t mute = 0u, solo = 0u;
    for (unsigned g = 0; g < 4u; ++g) {
        if (ui->perf_mute & (1u << g)) mute |= live_mask(eng,g);
        if (ui->perf_solo & (1u << g)) solo |= live_mask(eng,g);
    }
    eng->mixer.live_mute_mask = mute;
    eng->mixer.live_solo_mask = solo;
}
uint8_t mna_ui_live_led(const mna_ui_t *ui, unsigned raw_key)
{
    for (unsigned g = 0; g < 4u; ++g) {
        if (raw_key == live_mute_keys[g]) return (ui->perf_mute & (1u << g)) ? 3u : 1u;
        if (raw_key == live_solo_keys[g]) return (ui->perf_solo & (1u << g)) ? 3u : 1u;
    }
    return 0u;
}
static void live_key(mna_ui_t *ui, mna_engine_t *eng, uint16_t key)
{
    if (key == 0u || key == 2u) {
        ui->perf_row = (uint8_t)((ui->perf_row + (key == 0u ? 4u : 1u)) % 5u);
    }
    for (unsigned g = 0; g < 4u; ++g) {
        if (key == live_mute_keys[g]) ui->perf_mute ^= (uint8_t)(1u << g);
        if (key == live_solo_keys[g]) ui->perf_solo ^= (uint8_t)(1u << g);
    }
    for (unsigned t = 0; t < sizeof(live_channels); ++t) {
        if (key == live_assign_keys[t])
            eng->project.live_groups ^= (uint32_t)1u << (ui->perf_slot * 8u + live_channels[t]);
    }
    live_routing(ui,eng);
    ui->needs_full_redraw = true;
}
static float *live_param(mna_engine_t *eng, unsigned ch, unsigned row)
{
    switch (row) {
        case 1: return &eng->project.mixer_strips[ch].send_reverb;
        case 2: return &eng->mixer.live_lpf[ch];
        case 3: return &eng->mixer.live_sat[ch];
        case 4: return &eng->project.mixer_strips[ch].send_delay;
        default: return &eng->project.mixer_strips[ch].volume;
    }
}
static float live_value(const mna_engine_t *eng, unsigned ch, unsigned row)
{
    switch (row) {
        case 1: return eng->project.mixer_strips[ch].send_reverb;
        case 2: return eng->mixer.live_lpf[ch];
        case 3: return eng->mixer.live_sat[ch];
        case 4: return eng->project.mixer_strips[ch].send_delay;
        default: return eng->project.mixer_strips[ch].volume;
    }
}
static void live_gain(mna_ui_t *ui, mna_engine_t *eng, uint16_t slot, int16_t delta)
{
    uint8_t mask = live_mask(eng,slot);
    for (unsigned i = 0; i < MNA_CH_COUNT; ++i) {
        if (mask & (1u << i)) {
            float *param = live_param(eng,i,ui->perf_row);
            float v = *param + (float)delta * 0.025f;
            *param = v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
        }
    }
    if (ui->perf_row == 0u || ui->perf_row == 1u || ui->perf_row == 4u) live_sync(eng);
    ui->needs_full_redraw = true;
}

uint8_t mna_ui_key_led(const mna_ui_t *ui, const mna_engine_t *eng, uint16_t raw_key)
{
    if (!ui || !eng || raw_key >= 27u) return 0u;
    if (ui->page == MNA_PAGE_PERF) return mna_ui_live_led(ui, raw_key);

    if (ui->key_note_mode) {
        int bk = find_black_key(raw_key);
        return (bk >= 0) ? 1u : 2u;
    }

    int bk = find_black_key(raw_key);
    if (bk >= 0) {
        if (bk < (int)MNA_NUM_TRACKS) {
            int ch = mna_track_to_channel(bk);
            bool muted = (ch >= 0) && eng->project.mixer_strips[ch].mute;
            if (ui->page_mute_held) return muted ? 0u : 2u;
            if ((uint8_t)bk == (ui->selected_track % MNA_NUM_TRACKS)) return 3u;
            return muted ? 0u : 1u;
        }
        if (bk == 6) return ui->key_note_mode ? 3u : 1u; /* PIT: live keys */
        if (bk == 7) return 1u;                          /* GLO: wave/style */
        if (bk == 8 || bk == 9) return 1u;               /* MONO/POLY: len */
        if (bk == 10) return (ui->page_mute_held || ui->step_page > 0u) ? 3u : 1u;
        return 0u;
    }

    int w = find_white_step(raw_key);
    if (w >= 0) {
        uint8_t b = eng->project.active_bank % MNA_MAX_BANKS;
        uint8_t p = eng->project.active_pattern % MNA_PATTERNS_PER_BANK;
        uint8_t trk_idx = ui->selected_track % MNA_NUM_TRACKS;
        const mna_track_t *trk = &eng->project.banks[b][p].tracks[trk_idx];
        uint8_t len = (trk->length >= 1u && trk->length <= MNA_MAX_STEPS) ? trk->length : 16u;
        uint8_t step_idx = (uint8_t)(ui->step_page * 16u + (uint8_t)w);
        if (step_idx >= len) return 0u;
        uint8_t cur_step = eng->seq.playing ? (uint8_t)((eng->seq.step_idx[trk_idx] + len - 1u) % len) : 255u;
        if (step_idx == cur_step) return 3u;
        if (trk->steps[step_idx].active) return trk->steps[step_idx].accent ? 2u : 1u;
    }
    return 0u;
}

void mna_ui_on_key(mna_ui_t *ui, mna_engine_t *eng, uint16_t key_id, bool down)
{
    if (!ui || !eng) return;
    if (ui->page == MNA_PAGE_PERF) {
        if (down) { ui->idle_ms = 0u; live_key(ui, eng, key_id); }
        return;
    }
    if (ui->page == MNA_PAGE_RAND) {
        if (down) {
            ui->idle_ms = 0u;
            if (key_id < MNA_CH_COUNT) ui->rand_cursor = (uint8_t)key_id;
            else if (key_id == 8u) mna_ui_on_button(ui, eng, 8u, true);
            ui->needs_full_redraw = true;
        }
        return;
    }
    if (ui->page == MNA_PAGE_MIXER) {
        if (down) {
            ui->idle_ms = 0u;
            if (key_id < MNA_CH_COUNT) {
                ui->mixer_cursor = (uint8_t)key_id;
                ui->needs_full_redraw = true;
            }
        }
        return;
    }
    if (ui->page == MNA_PAGE_LENGTH) {
        if (down) {
            ui->idle_ms = 0u;
            if (key_id < MNA_NUM_TRACKS) {
                ui->selected_track = (uint8_t)key_id;
                ui->needs_full_redraw = true;
            }
        }
        return;
    }

    int bk = find_black_key(key_id);
    if (!down) {
        if (bk == 10 && ui->page_mute_held) {
            bool used = ui->page_mute_combo_used;
            ui->page_mute_held = false;
            ui->page_mute_combo_used = false;
            if (!used) {
                uint8_t b = eng->project.active_bank % MNA_MAX_BANKS;
                uint8_t p = eng->project.active_pattern % MNA_PATTERNS_PER_BANK;
                const mna_track_t *trk = &eng->project.banks[b][p].tracks[ui->selected_track % MNA_NUM_TRACKS];
                if (trk->length > 16u) {
                    ui->step_page ^= 1u;
                    mna_ui_toast(ui, ui->step_page ? "STEPS 17-32" : "STEPS 1-16");
                }
            }
            ui->needs_full_redraw = true;
            return;
        }
        if (ui->key_note_mode && key_id < 27u) {
            int ai = (ui->selected_track == 5u) ? 1 : 0;
            mna_acid_note_off(&eng->acid[ai]);
        }
        return;
    }
    if (wake_if_screensaver(ui)) return;

    if (ui->page == MNA_PAGE_SPLASH) {
        mna_ui_set_page(ui, MNA_PAGE_STEPS);
        return;
    }
    if (ui->key_note_mode && key_id < 27u) {
        /* FM-1 27 keys run F3..G5 -> map to acid bass register F1 (29) .. G3 (55) */
        int ai = (ui->selected_track == 5u) ? 1 : 0;
        eng->test_tone_enabled = false;
        mna_acid_note_on(&eng->acid[ai], (uint8_t)(29u + key_id), false, false);
        if (eng->seq.motion_rec && eng->seq.playing) {
            unsigned t = (unsigned)ai + 4u;
            mna_track_t *trk = &eng->project.banks[eng->project.active_bank % MNA_MAX_BANKS]
                                                   [eng->project.active_pattern % MNA_PATTERNS_PER_BANK].tracks[t];
            unsigned len = trk->length ? trk->length : 16u;
            if (len > MNA_MAX_STEPS) len = MNA_MAX_STEPS;
            unsigned idx = (eng->seq.step_idx[t] + len - 1u) % len;
            trk->steps[idx].active = 1u;
            trk->steps[idx].note = (uint8_t)(29u + key_id);
            trk->steps[idx].probability = 100u;
            ui->needs_full_redraw = true;
        }
        return;
    }

    /* Top 11 black keys: instant track selector, quick wave/style, loop /2 x2, and Page/Mute shift! */
    if (bk >= 0) {
        uint8_t b = eng->project.active_bank % MNA_MAX_BANKS;
        uint8_t p = eng->project.active_pattern % MNA_PATTERNS_PER_BANK;
        if (bk == 10) {
            ui->page_mute_held = true;
            ui->page_mute_combo_used = false;
            ui->needs_full_redraw = true;
            return;
        }
        if (bk < (int)MNA_NUM_TRACKS) {
            if (ui->page_mute_held) {
                ui->page_mute_combo_used = true;
                int ch = mna_track_to_channel(bk);
                if (ch >= 0) {
                    eng->project.mixer_strips[ch].mute = !eng->project.mixer_strips[ch].mute;
                    mna_cmd_t cmd = { .type = MNA_CMD_SYNC_PROJECT, .fval = 0.0f, .uval = 0u };
                    mna_engine_post_cmd(eng, &cmd);
                    char msg[28];
                    snprintf(msg, sizeof(msg), "%s: %s",
                             eng->project.mixer_strips[ch].mute ? "MUTE" : "UNMUTE",
                             k_trk_title[bk]);
                    mna_ui_toast(ui, msg);
                }
            } else {
                ui->selected_track = (uint8_t)bk;
                ui->last_play_step = 255u;
                ui->needs_full_redraw = true;
            }
            return;
        }
        if (bk == 6) { /* PIT: toggle live acid keyboard */
            ui->key_note_mode = !ui->key_note_mode;
            if (ui->key_note_mode && ui->selected_track < 4u) ui->selected_track = 4u;
            mna_ui_toast(ui, ui->key_note_mode ? "LIVE ACID KEYS ON" : "X0X STEP GRID ON");
            return;
        }
        if (bk == 7) { /* GLO: quick SAW/SQR (acid) or 808/909 (drums) */
            mna_ui_on_button(ui, eng, 11u, true);
            if (ui->selected_track >= 4u) {
                int ai = (int)ui->selected_track - 4;
                mna_ui_toast(ui, eng->project.acid_params[ai].waveform == MNA_ACID_WAVE_SQUARE
                             ? "WAVE: SQUARE" : "WAVE: SAWTOOTH");
            } else {
                bool is909 = (ui->selected_track == 0u && eng->project.kick_params.style == MNA_STYLE_909)
                          || (ui->selected_track == 1u && eng->project.ride_params.style == MNA_STYLE_909)
                          || (ui->selected_track == 2u && eng->project.clap_params.style == MNA_STYLE_909)
                          || (ui->selected_track == 3u && eng->project.hihats_params.style == MNA_STYLE_909);
                mna_ui_toast(ui, is909 ? "DRUM: 909-STYLE" : "DRUM: 808-STYLE");
            }
            return;
        }
        if (bk == 8 || bk == 9) { /* MONO: len / 2 (min 4) | POLY: len * 2 (max 32) */
            uint8_t trk_idx = ui->selected_track % MNA_NUM_TRACKS;
            mna_track_t *trk = &eng->project.banks[b][p].tracks[trk_idx];
            uint8_t cur = (trk->length >= 1u && trk->length <= MNA_MAX_STEPS) ? trk->length : 16u;
            uint8_t nlen = (bk == 8) ? (uint8_t)(cur > 4u ? (cur / 2u) : 4u)
                                     : (uint8_t)(cur < 32u ? (cur * 2u) : 32u);
            if (nlen < 4u) nlen = 4u;
            if (nlen > 32u) nlen = 32u;
            if (bk == 9 && nlen > cur) {
                /* Mirror first half into newly extended second half if empty */
                bool empty = true;
                for (uint8_t s = cur; s < nlen; ++s) {
                    if (trk->steps[s].active) { empty = false; break; }
                }
                if (empty) {
                    for (uint8_t s = cur; s < nlen; ++s) {
                        trk->steps[s] = trk->steps[s - cur];
                    }
                }
            }
            set_track_length_safe(eng, trk, trk_idx, nlen);
            if (nlen <= 16u) ui->step_page = 0u;
            char msg[24];
            snprintf(msg, sizeof(msg), "%s LEN: %u", k_trk_short[trk_idx], (unsigned)nlen);
            mna_ui_toast(ui, msg);
            return;
        }
    }

    /* Bottom 16 white keys: direct 16-step X0X toggles */
    int w = find_white_step(key_id);
    if (w >= 0) {
        uint8_t b = eng->project.active_bank % MNA_MAX_BANKS;
        uint8_t p = eng->project.active_pattern % MNA_PATTERNS_PER_BANK;
        uint8_t s = (uint8_t)(ui->step_page * 16u + (uint8_t)w);
        mna_track_t *trk = &eng->project.banks[b][p].tracks[ui->selected_track % MNA_NUM_TRACKS];
        trk->steps[s].active ^= 1u;
        ui->selected_step = s;
        ui->needs_full_redraw = true;
    }
}

void mna_ui_on_button(mna_ui_t *ui, mna_engine_t *eng, uint16_t btn_id, bool down)
{
    if (!ui || !eng) return;

    /* OCT+ (3) and OCT- (9): simultaneous press clears all 6 tracks; short action on release */
    if (btn_id == 3u || btn_id == 9u) {
        if (down) {
            if (wake_if_screensaver(ui)) return;
            if (ui->page == MNA_PAGE_SPLASH) {
                mna_ui_set_page(ui, MNA_PAGE_STEPS);
                return;
            }
            if (btn_id == 3u) ui->oct_plus_down = true;
            else              ui->oct_minus_down = true;
            if (ui->oct_plus_down && ui->oct_minus_down) {
                if (!ui->oct_combo_fired) {
                    ui->oct_combo_fired = true;
                    clear_pattern_all_tracks(eng);
                    mna_ui_toast(ui, "PATTERN CLEARED");
                    ui->needs_full_redraw = true;
                }
            }
            return;
        } else {
            bool was_down = false;
            if (btn_id == 3u) {
                was_down = ui->oct_plus_down;
                ui->oct_plus_down = false;
            } else {
                was_down = ui->oct_minus_down;
                ui->oct_minus_down = false;
            }
            if (ui->oct_combo_fired) {
                if (!ui->oct_plus_down && !ui->oct_minus_down) {
                    ui->oct_combo_fired = false;
                }
                return;
            }
            if (!was_down) return;
            ui->idle_ms = 0u;
            if (ui->page == MNA_PAGE_PERF) {
                ui->perf_slot = (uint8_t)((ui->perf_slot + (btn_id == 3u ? 1u : 3u)) & 3u);
            } else {
                ui->selected_track = (uint8_t)((ui->selected_track + (btn_id == 3u ? 1u : (MNA_NUM_TRACKS - 1u))) % MNA_NUM_TRACKS);
            }
            ui->needs_full_redraw = true;
            return;
        }
    }

    /* Holdable buttons: ARP (30), SEQ (31), REC (33) -> hold fires at 700ms, short runs on release */
    if (btn_id == 30u || btn_id == 31u || btn_id == 33u) {
        if (down) {
            if (wake_if_screensaver(ui)) return;
            if (ui->page == MNA_PAGE_SPLASH) {
                mna_ui_set_page(ui, MNA_PAGE_STEPS);
                return;
            }
            ui->hold_active = true;
            ui->hold_btn = btn_id;
            ui->hold_ms = 0u;
            ui->hold_fired = false;
            ui->hold_bar_dirty = true;
            return;
        } else {
            if (!ui->hold_active || ui->hold_btn != btn_id) return;
            bool fired = ui->hold_fired;
            ui->hold_active = false;
            ui->hold_btn = 0u;
            ui->hold_ms = 0u;
            ui->hold_fired = false;
            ui->hold_bar_dirty = false;
            if (fired) {
                ui->needs_full_redraw = true;
                return;
            }
            ui->idle_ms = 0u;
            if (btn_id == 33u) { /* Short REC: motion-record / note-mode toggle */
                eng->seq.motion_rec = !eng->seq.motion_rec;
                ui->key_note_mode = eng->seq.motion_rec;
                if (eng->seq.motion_rec) {
                    if (ui->selected_track < 4u) ui->selected_track = 4u;
                    mna_ui_set_page(ui, MNA_PAGE_STEPS);
                    if (!eng->seq.playing) {
                        mna_cmd_t c = { .type = MNA_CMD_SEQ_START, .fval = 0.0f, .uval = 0u };
                        mna_engine_post_cmd(eng, &c);
                    }
                }
                ui->needs_full_redraw = true;
            } else if (btn_id == 31u) { /* Short SEQ: STEPS page / toggle step_page 1..16 <-> 17..32 */
                if (ui->page == MNA_PAGE_STEPS) {
                    ui->step_page ^= 1u;
                    ui->needs_full_redraw = true;
                } else {
                    mna_ui_set_page(ui, MNA_PAGE_STEPS);
                }
            } else if (btn_id == 30u) { /* Short ARP: RAND page (or apply rand mix if already on RAND) */
                if (ui->page == MNA_PAGE_RAND) {
                    mna_ui_on_button(ui, eng, 8u, true);
                } else {
                    mna_ui_set_page(ui, MNA_PAGE_RAND);
                }
            }
            return;
        }
    }

    if (!down) return;
    if (wake_if_screensaver(ui)) return;

    if (ui->page == MNA_PAGE_SPLASH) {
        mna_ui_set_page(ui, MNA_PAGE_STEPS);
        return;
    }

    if (btn_id >= 22u && btn_id <= 29u) {
        mna_ui_page_t page = MNA_PAGE_STEPS;
        switch (btn_id) {
        case 22: page = (ui->page == MNA_PAGE_PERF) ? MNA_PAGE_FX : MNA_PAGE_PERF; break;
        case 23: /* SCL / VOICE: first option is LPF (CUT/RES/ENV/DEC), 2nd press toggles TONE */
            if (ui->page == MNA_PAGE_VOICE && ui->selected_track >= 4u) {
                ui->voice_subpage ^= 1u;
                ui->needs_full_redraw = true;
                return;
            }
            ui->voice_subpage = 0u;
            page = MNA_PAGE_VOICE;
            break;
        case 24: page = MNA_PAGE_MIXER; break;
        case 25: page = MNA_PAGE_FX; break;
        case 26: /* EDIT: on bass track (ACID A/B), 1st option is LPF (CUT/RES/ENV/DEC) -> TONE -> GEN */
            if (ui->selected_track >= 4u) {
                if (ui->page != MNA_PAGE_VOICE) {
                    ui->voice_subpage = 0u;
                    page = MNA_PAGE_VOICE;
                } else if (ui->voice_subpage == 0u) {
                    ui->voice_subpage = 1u;
                    ui->needs_full_redraw = true;
                    return;
                } else {
                    page = MNA_PAGE_GEN;
                }
            } else {
                page = MNA_PAGE_GEN;
                if (ui->page == page) { mna_ui_on_button(ui, eng, 4u, true); return; }
            }
            break;
        case 27: page = (ui->page == MNA_PAGE_LENGTH) ? MNA_PAGE_GLOBAL : MNA_PAGE_LENGTH; break;
        case 28: page = MNA_PAGE_MIXER; break; /* HOME -> always global MIXER */
        case 29: page = MNA_PAGE_SONG; break;
        default: break;
        }
        mna_ui_set_page(ui, page);
        ui->needs_full_redraw = true;
        return;
    }
    if (ui->page == MNA_PAGE_PERF && btn_id > 2u) return;
    switch (btn_id) {
    case 0: /* Play / Stop */
        if (eng->seq.playing) {
            mna_cmd_t cmd = { .type = MNA_CMD_SEQ_STOP, .fval = 0.0f, .uval = 0u };
            mna_engine_post_cmd(eng, &cmd);
        } else {
            mna_cmd_t cmd = { .type = MNA_CMD_SEQ_START, .fval = 0.0f, .uval = 0u };
            mna_engine_post_cmd(eng, &cmd);
        }
        ui->needs_full_redraw = true;
        break;
    case 1: /* Next Page */
        {
            int next = (int)ui->page + 1;
            if (next > (int)MNA_PAGE_NAV_END) next = (int)MNA_PAGE_STEPS;
            mna_ui_set_page(ui, (mna_ui_page_t)next);
        }
        break;
    case 2: /* Prev Page */
        if (ui->page <= MNA_PAGE_STEPS) mna_ui_set_page(ui, MNA_PAGE_NAV_END);
        else mna_ui_set_page(ui, (mna_ui_page_t)(ui->page - 1));
        break;
    case 3: /* Next Track */
        ui->selected_track = (uint8_t)((ui->selected_track + 1u) % MNA_NUM_TRACKS);
        ui->needs_full_redraw = true;
        break;
    case 4: /* Mutate Acid */
        {
            uint8_t trk_idx = (ui->selected_track == 5u) ? 5u : 4u;
            uint8_t b = eng->project.active_bank % MNA_MAX_BANKS;
            uint8_t p = eng->project.active_pattern % MNA_PATTERNS_PER_BANK;
            ui->acidgen_cfg.seed += 7919u;
            mna_acidgen_mutate(&eng->project.banks[b][p].tracks[trk_idx], &ui->acidgen_cfg, 35u);
            ui->needs_full_redraw = true;
        }
        break;
    case 5: /* Toggle 808-style / 909-style on drum voice */
        if (ui->selected_track == 0u) eng->project.kick_params.style ^= 1;
        if (ui->selected_track == 1u) eng->project.ride_params.style ^= 1;
        if (ui->selected_track == 2u) eng->project.clap_params.style ^= 1;
        if (ui->selected_track == 3u) eng->project.hihats_params.style ^= 1;
        {
            mna_cmd_t cmd = { .type = MNA_CMD_SYNC_PROJECT, .fval = 0.0f, .uval = 0u };
            mna_engine_post_cmd(eng, &cmd);
        }
        ui->needs_full_redraw = true;
        break;
    case 6: /* Generate fresh controlled Acid pattern */
        {
            uint8_t trk_idx = (ui->selected_track == 5u) ? 5u : 4u;
            uint8_t b = eng->project.active_bank % MNA_MAX_BANKS;
            uint8_t p = eng->project.active_pattern % MNA_PATTERNS_PER_BANK;
            ui->acidgen_cfg.seed += 104729u;
            mna_acidgen_generate(&eng->project.banks[b][p].tracks[trk_idx], &ui->acidgen_cfg);
            ui->needs_full_redraw = true;
        }
        break;
    case 7: /* Toggle ACID waveform SAW <-> SQUARE */
        {
            int ai = (ui->selected_track == 5u) ? 1 : 0;
            eng->project.acid_params[ai].waveform =
                (eng->project.acid_params[ai].waveform == MNA_ACID_WAVE_SAW)
                ? MNA_ACID_WAVE_SQUARE : MNA_ACID_WAVE_SAW;
            mna_cmd_t cmd = { .type = MNA_CMD_SYNC_PROJECT, .fval = 0.0f, .uval = 0u };
            mna_engine_post_cmd(eng, &cmd);
            ui->needs_full_redraw = true;
        }
        break;
    case 8: /* Apply per-channel Randomize Mix (RAND page faders) */
        {
            ui->acidgen_cfg.seed += 31337u;
            mna_randmix_apply(&eng->project, ui->rand_mix_pct, ui->acidgen_cfg.seed);
            mna_cmd_t cmd = { .type = MNA_CMD_SYNC_PROJECT, .fval = 0.0f, .uval = 0u };
            mna_engine_post_cmd(eng, &cmd);
            ui->needs_full_redraw = true;
        }
        break;
    case 9: /* Prev Track */
        ui->selected_track = (uint8_t)((ui->selected_track + MNA_NUM_TRACKS - 1u) % MNA_NUM_TRACKS);
        ui->needs_full_redraw = true;
        break;
    case 10: /* Toggle Steps <-> Live Note Keyboard */
        ui->key_note_mode = !ui->key_note_mode;
        ui->needs_full_redraw = true;
        break;
    case 11: /* Context-aware Wave (ACID) or 808/909 Style (Drums) */
        if (ui->selected_track >= 4u) {
            int ai = ui->selected_track - 4;
            eng->project.acid_params[ai].waveform =
                (eng->project.acid_params[ai].waveform == MNA_ACID_WAVE_SAW)
                ? MNA_ACID_WAVE_SQUARE : MNA_ACID_WAVE_SAW;
        } else {
            if (ui->selected_track == 0u) eng->project.kick_params.style ^= 1;
            if (ui->selected_track == 1u) eng->project.ride_params.style ^= 1;
            if (ui->selected_track == 2u) eng->project.clap_params.style ^= 1;
            if (ui->selected_track == 3u) eng->project.hihats_params.style ^= 1;
        }
        {
            mna_cmd_t cmd = { .type = MNA_CMD_SYNC_PROJECT, .fval = 0.0f, .uval = 0u };
            mna_engine_post_cmd(eng, &cmd);
        }
        ui->needs_full_redraw = true;
        break;
    default:
        break;
    }
}

void mna_ui_on_encoder(mna_ui_t *ui, mna_engine_t *eng, uint16_t enc_id, int16_t delta)
{
    if (!ui || !eng || delta == 0) return;
    if (wake_if_screensaver(ui)) return;

    if (ui->page == MNA_PAGE_PERF && enc_id == 4u) {
        ui->perf_row = (uint8_t)((ui->perf_row + (delta > 0 ? 1u : 4u)) % 5u);
        ui->needs_full_redraw = true;
        return;
    }
    if (ui->page == MNA_PAGE_PERF && enc_id < 4u) {
        live_gain(ui, eng, enc_id, delta);
        return;
    }
    if (enc_id == 4u) {
        int ai = (ui->selected_track == 5u) ? 1 : 0;
        float mult = powf(1.22f, (float)delta);
        float c = eng->project.acid_params[ai].cutoff_hz * mult;
        if (c < 40.0f) c = 40.0f;
        if (c > 12000.0f) c = 12000.0f;
        eng->project.acid_params[ai].cutoff_hz = c;
        mna_cmd_t cmd = { .type = MNA_CMD_SYNC_PROJECT, .fval = 0.0f, .uval = 0u };
        mna_engine_post_cmd(eng, &cmd);
        ui->needs_full_redraw = true;
        return;
    }
    if (enc_id == 5u) {
        float dj = eng->project.dj_filter + (float)delta * 0.065f;
        if (dj < 0.0f) dj = 0.0f;
        if (dj > 1.0f) dj = 1.0f;
        eng->project.dj_filter = dj;
        mna_cmd_t cmd = { .type = MNA_CMD_SYNC_PROJECT, .fval = 0.0f, .uval = 0u };
        mna_engine_post_cmd(eng, &cmd);
        ui->needs_full_redraw = true;
        return;
    }
    if (enc_id == 6u) {
        int np = (int)ui->page + (delta > 0 ? 1 : -1);
        if (np < (int)MNA_PAGE_STEPS) np = (int)MNA_PAGE_NAV_END;
        if (np > (int)MNA_PAGE_NAV_END) np = (int)MNA_PAGE_STEPS;
        mna_ui_set_page(ui, (mna_ui_page_t)np);
        return;
    }

    if (ui->page == MNA_PAGE_STEPS) {
        uint8_t b = eng->project.active_bank % MNA_MAX_BANKS;
        uint8_t p = eng->project.active_pattern % MNA_PATTERNS_PER_BANK;
        mna_track_t *trk = &eng->project.banks[b][p].tracks[ui->selected_track % MNA_NUM_TRACKS];
        mna_step_t *st = &trk->steps[ui->selected_step % MNA_MAX_STEPS];
        if (enc_id == 0u) {
            int n = (int)st->note + (delta > 0 ? 1 : -1);
            st->note = (uint8_t)(n < 24 ? 24 : (n > 84 ? 84 : n));
        } else if (enc_id == 1u) {
            st->accent = (delta > 0) ? 1u : 0u;
        } else if (enc_id == 2u) {
            st->slide = (delta > 0) ? 1u : 0u;
        } else if (enc_id == 3u) {
            float bpm = eng->project.bpm + (float)delta * 2.0f;
            eng->project.bpm = (bpm < 60.0f) ? 60.0f : (bpm > 200.0f ? 200.0f : bpm);
            mna_cmd_t cmd = { .type = MNA_CMD_SYNC_PROJECT, .fval = 0.0f, .uval = 0u };
            mna_engine_post_cmd(eng, &cmd);
        }
        ui->needs_full_redraw = true;
    } else if (ui->page == MNA_PAGE_MIXER) {
        if (enc_id == 0u) {
            int nc = ((int)ui->mixer_cursor + (delta > 0 ? 1 : -1)) % (int)MNA_CH_COUNT;
            if (nc < 0) nc += (int)MNA_CH_COUNT;
            ui->mixer_cursor = (uint8_t)nc;
        } else if (enc_id == 1u) {
            float v = eng->project.mixer_strips[ui->mixer_cursor].volume + (float)delta * 0.06f;
            if (v < 0.0f) v = 0.0f;
            if (v > 1.2f) v = 1.2f;
            eng->project.mixer_strips[ui->mixer_cursor].volume = v;
        } else if (enc_id == 2u) {
            eng->project.mixer_strips[ui->mixer_cursor].mute = (delta > 0);
        } else if (enc_id == 3u) {
            eng->project.mixer_strips[ui->mixer_cursor].solo = (delta > 0);
        }
        mna_cmd_t cmd = { .type = MNA_CMD_SYNC_PROJECT, .fval = 0.0f, .uval = 0u };
        mna_engine_post_cmd(eng, &cmd);
        ui->needs_full_redraw = true;
    } else if (ui->page == MNA_PAGE_LENGTH) {
        uint8_t b = eng->project.active_bank % MNA_MAX_BANKS;
        uint8_t p = eng->project.active_pattern % MNA_PATTERNS_PER_BANK;
        mna_pattern_t *pat = &eng->project.banks[b][p];
        uint8_t trk_idx = ui->selected_track % MNA_NUM_TRACKS;
        mna_track_t *trk = &pat->tracks[trk_idx];
        uint8_t cur_len = (trk->length >= 1u && trk->length <= MNA_MAX_STEPS) ? trk->length : 16u;

        if (enc_id == 0u) {
            int nt = ((int)ui->selected_track + (delta > 0 ? 1 : -1)) % (int)MNA_NUM_TRACKS;
            if (nt < 0) nt += (int)MNA_NUM_TRACKS;
            ui->selected_track = (uint8_t)nt;
        } else if (enc_id == 1u) {
            int steps = (delta > 0) ? (int)delta : (int)(-delta);
            uint8_t len = cur_len;
            for (int k = 0; k < steps; ++k) {
                if (delta > 0) {
                    uint8_t next = k_len_presets[5];
                    for (uint8_t pi = 0u; pi < 6u; ++pi) {
                        if (k_len_presets[pi] > len) { next = k_len_presets[pi]; ui->length_preset_idx = pi; break; }
                        if (pi == 5u) ui->length_preset_idx = 5u;
                    }
                    len = next;
                } else {
                    uint8_t prev = k_len_presets[0];
                    ui->length_preset_idx = 0u;
                    for (int pi = 5; pi >= 0; --pi) {
                        if (k_len_presets[pi] < len) { prev = k_len_presets[pi]; ui->length_preset_idx = (uint8_t)pi; break; }
                    }
                    len = prev;
                }
            }
            set_track_length_safe(eng, trk, trk_idx, len);
        } else if (enc_id == 2u) {
            int nl = (int)cur_len + (int)delta;
            if (nl < 1) nl = 1;
            if (nl > (int)MNA_MAX_STEPS) nl = (int)MNA_MAX_STEPS;
            set_track_length_safe(eng, trk, trk_idx, (uint8_t)nl);
        } else if (enc_id == 3u) {
            int idx = (int)ui->length_preset_idx + (delta > 0 ? 1 : -1);
            if (idx < 0) idx = 0;
            if (idx > 5) idx = 5;
            ui->length_preset_idx = (uint8_t)idx;
            uint8_t all_len = k_len_presets[ui->length_preset_idx];
            for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
                set_track_length_safe(eng, &pat->tracks[t], t, all_len);
            }
        }
        ui->needs_full_redraw = true;
    } else if (ui->page == MNA_PAGE_FX) {
        if (enc_id == 0u) {
            float v = eng->project.delay_feedback + (float)delta * 0.08f;
            eng->project.delay_feedback = (v < 0.0f) ? 0.0f : (v > 0.90f ? 0.90f : v);
        } else if (enc_id == 1u) {
            float v = eng->project.delay_return + (float)delta * 0.08f;
            eng->project.delay_return = (v < 0.0f) ? 0.0f : (v > 1.0f ? 1.0f : v);
        } else if (enc_id == 2u) {
            float v = eng->project.reverb_decay + (float)delta * 0.08f;
            eng->project.reverb_decay = (v < 0.15f) ? 0.15f : (v > 0.88f ? 0.88f : v);
        } else if (enc_id == 3u) {
            float v = eng->project.reverb_return + (float)delta * 0.08f;
            eng->project.reverb_return = (v < 0.0f) ? 0.0f : (v > 1.0f ? 1.0f : v);
        }
        mna_cmd_t cmd = { .type = MNA_CMD_SYNC_PROJECT, .fval = 0.0f, .uval = 0u };
        mna_engine_post_cmd(eng, &cmd);
        ui->needs_full_redraw = true;
    } else if (ui->page == MNA_PAGE_SONG) {
        if (enc_id == 0u) {
            int np = ((int)eng->project.active_pattern + (delta > 0 ? 1 : -1)) % (int)MNA_PATTERNS_PER_BANK;
            if (np < 0) np += (int)MNA_PATTERNS_PER_BANK;
            eng->project.active_pattern = (uint8_t)np;
        } else if (enc_id == 1u) {
            eng->project.active_bank = (uint8_t)((eng->project.active_bank + 1u) % MNA_MAX_BANKS);
        } else if (enc_id == 2u) {
            float bpm = eng->project.bpm + (float)(delta > 0 ? 1 : -1);
            eng->project.bpm = (bpm < 60.0f) ? 60.0f : (bpm > 200.0f ? 200.0f : bpm);
            mna_cmd_t cmd = { .type = MNA_CMD_SYNC_PROJECT, .fval = 0.0f, .uval = 0u };
            mna_engine_post_cmd(eng, &cmd);
        } else if (enc_id == 3u) {
            int sw = (int)eng->project.global_swing + (delta > 0 ? 3 : -3);
            eng->project.global_swing = (uint8_t)(sw < 0 ? 0 : (sw > 75 ? 75 : sw));
        }
        ui->needs_full_redraw = true;
    } else if (ui->page == MNA_PAGE_VOICE && ui->selected_track >= 4u) {
        int ai = ui->selected_track - 4;
        mna_acid_params_t *ap = &eng->project.acid_params[ai];
        if (ui->voice_subpage == 0u) {
            /* Sub-page 0: LPF (K1:CUTOFF, K2:RESONANCE, K3:ENV MOD, K4:DECAY) */
            if (enc_id == 0u) {
                float c = ap->cutoff_hz * powf(1.22f, (float)delta);
                if (c < 40.0f) c = 40.0f;
                if (c > 12000.0f) c = 12000.0f;
                ap->cutoff_hz = c;
            } else if (enc_id == 1u) {
                float r = ap->resonance + (float)delta * 0.06f;
                if (r < 0.0f) r = 0.0f;
                if (r > 1.0f) r = 1.0f;
                ap->resonance = r;
            } else if (enc_id == 2u) {
                float em = ap->env_mod + (float)delta * 0.06f;
                if (em < 0.0f) em = 0.0f;
                if (em > 1.0f) em = 1.0f;
                ap->env_mod = em;
            } else if (enc_id == 3u) {
                float max_dec = ap->extended_mode ? 3000.0f : 1200.0f;
                float d = ap->decay_ms * powf(1.16f, (float)delta);
                if (d < 50.0f) d = 50.0f;
                if (d > max_dec) d = max_dec;
                ap->decay_ms = d;
            }
        } else {
            /* Sub-page 1: TONE (K1:WAVE, K2:ACCENT, K3:OVERDRIVE, K4:18/24DB) */
            if (enc_id == 0u) {
                ap->waveform = (ap->waveform == MNA_ACID_WAVE_SAW)
                    ? MNA_ACID_WAVE_SQUARE : MNA_ACID_WAVE_SAW;
            } else if (enc_id == 1u) {
                float ac = ap->accent_amt + (float)delta * 0.06f;
                if (ac < 0.0f) ac = 0.0f;
                if (ac > 1.0f) ac = 1.0f;
                ap->accent_amt = ac;
            } else if (enc_id == 2u) {
                float od = ap->overdrive + (float)delta * 0.07f;
                if (od < 0.0f) od = 0.0f;
                if (od > 1.0f) od = 1.0f;
                ap->overdrive = od;
            } else if (enc_id == 3u) {
                ap->filter_18db = !ap->filter_18db;
            }
        }
        mna_cmd_t cmd = { .type = MNA_CMD_SYNC_PROJECT, .fval = 0.0f, .uval = 0u };
        mna_engine_post_cmd(eng, &cmd);
        ui->needs_full_redraw = true;
    } else if (ui->page == MNA_PAGE_GEN) {
        int step10 = delta * 10;
        if (enc_id == 0u) {
            int v = (int)ui->acidgen_cfg.density_pct + step10;
            ui->acidgen_cfg.density_pct = (uint8_t)(v < 10 ? 10 : (v > 100 ? 100 : v));
        } else if (enc_id == 1u) {
            int v = (int)ui->acidgen_cfg.accent_pct + step10;
            ui->acidgen_cfg.accent_pct = (uint8_t)(v < 0 ? 0 : (v > 100 ? 100 : v));
        } else if (enc_id == 2u) {
            int v = (int)ui->acidgen_cfg.slide_pct + step10;
            ui->acidgen_cfg.slide_pct = (uint8_t)(v < 0 ? 0 : (v > 100 ? 100 : v));
        } else if (enc_id == 3u) {
            int sc = ((int)ui->acidgen_cfg.scale + (delta > 0 ? 1 : -1)) % (int)MNA_SCALE_COUNT;
            if (sc < 0) sc += (int)MNA_SCALE_COUNT;
            ui->acidgen_cfg.scale = (mna_scale_t)sc;
        }
        ui->needs_full_redraw = true;
    } else if (ui->page == MNA_PAGE_RAND) {
        if (enc_id == 0u) {
            int nc = ((int)ui->rand_cursor + (delta > 0 ? 1 : -1)) % (int)MNA_CH_COUNT;
            if (nc < 0) nc += (int)MNA_CH_COUNT;
            ui->rand_cursor = (uint8_t)nc;
        } else if (enc_id == 1u) {
            int v = (int)ui->rand_mix_pct[ui->rand_cursor] + delta * 10;
            ui->rand_mix_pct[ui->rand_cursor] = (uint8_t)(v < 0 ? 0 : (v > 100 ? 100 : v));
        }
        ui->needs_full_redraw = true;
    } else if (ui->page == MNA_PAGE_GLOBAL) {
        if (enc_id == 0u) {
            int nm = ((int)eng->project.midi_clock_mode + (delta > 0 ? 1 : -1)) & 3;
            eng->project.midi_clock_mode = (uint8_t)nm;
        } else if (enc_id == 1u) {
            int sw = (int)eng->project.global_swing + delta * 3;
            eng->project.global_swing = (uint8_t)(sw < 0 ? 0 : (sw > 75 ? 75 : sw));
        } else if (enc_id == 2u) {
            float bpm = eng->project.bpm + (float)(delta > 0 ? 1 : -1);
            eng->project.bpm = (bpm < 60.0f) ? 60.0f : (bpm > 200.0f ? 200.0f : bpm);
            mna_cmd_t cmd = { .type = MNA_CMD_SYNC_PROJECT, .fval = 0.0f, .uval = 0u };
            mna_engine_post_cmd(eng, &cmd);
        }
        ui->needs_full_redraw = true;
    }
}

static uint8_t current_play_step(const mna_engine_t *eng, uint8_t trk_idx);

/* ---- Cute Quirky Acid Blob Mascot (zero heavy math, ultra-fast dirty-rect friendly) ---- */
static void draw_acid_blob_sprite(mna_gfx_t *g, uint16_t cx, uint16_t cy,
                                  uint32_t frame, float kick_pk, float acid_pk,
                                  float cut_hz, float res, bool accented, bool slided, bool playing)
{
    /* Squash & stretch on Kick hit + playful idle breathing */
    int bounce = 0;
    int squash = 0;
    if (kick_pk > 0.25f) {
        squash = 2;
        bounce = -2;
    } else if (playing) {
        bounce = ((frame >> 2) & 1u) ? -1 : 0;
    } else {
        bounce = ((frame >> 4) & 1u) ? -1 : 0;
    }
    int lean = slided ? 2 : 0;

    int bx = (int)cx - 14 - squash;
    int by = (int)cy - 10 + bounce + (squash > 0 ? 1 : 0);
    int bw = 28 + squash * 2;
    int bh = 22 - squash;

    /* Cute glowing antenna on top */
    static const int8_t ant_sway[4] = { -2, 0, 2, 0 };
    int ax = (int)cx + lean + ant_sway[(frame >> 2) & 3u];
    int ay = by - 8;
    uint16_t tip_col = (accented || res > 0.65f || acid_pk > 0.40f) ? C_MAGENTA : C_CYAN;
    mna_gfx_fill_rect(g, (uint16_t)((int)cx + lean), (uint16_t)(by - 5), 2u, 6u, C_CYAN);
    mna_gfx_fill_rect(g, (uint16_t)(ax - 2), (uint16_t)ay, 5u, 5u, tip_col);
    mna_gfx_fill_rect(g, (uint16_t)(ax - 1), (uint16_t)(ay + 1), 2u, 2u, C_TXT);

    /* Rounded blob silhouette (head + chubby body + little slime feet) */
    uint16_t body_col = (accented && playing) ? 0x5FF4u : C_ACID;
    uint16_t shade_col = 0x1B88u;
    /* Shadow underneath */
    mna_gfx_fill_rect(g, (uint16_t)((int)cx - 11), (uint16_t)((int)cy + 14), 22u, 3u, C_SCAN);
    /* Slime body layers */
    mna_gfx_fill_rect(g, (uint16_t)(bx + 4 + lean), (uint16_t)by, (uint16_t)(bw - 8), 4u, body_col);
    mna_gfx_fill_rect(g, (uint16_t)(bx + 2 + lean), (uint16_t)(by + 3), (uint16_t)(bw - 4), (uint16_t)(bh - 6), body_col);
    mna_gfx_fill_rect(g, (uint16_t)bx, (uint16_t)(by + 8), (uint16_t)bw, (uint16_t)(bh - 10), body_col);
    /* Soft bottom shade + cute stubby feet */
    mna_gfx_fill_rect(g, (uint16_t)(bx + 2), (uint16_t)(by + bh - 4), (uint16_t)(bw - 4), 3u, shade_col);
    mna_gfx_fill_rect(g, (uint16_t)(bx + 4), (uint16_t)(by + bh - 1), 6u, 3u, body_col);
    mna_gfx_fill_rect(g, (uint16_t)(bx + bw - 10), (uint16_t)(by + bh - 1), 6u, 3u, body_col);
    /* Specular glossy highlight on top-left forehead */
    mna_gfx_fill_rect(g, (uint16_t)(bx + 5 + lean), (uint16_t)(by + 3), 5u, 2u, C_TXT);
    mna_gfx_fill_rect(g, (uint16_t)(bx + 4 + lean), (uint16_t)(by + 5), 2u, 2u, C_TXT);

    /* Expressive eyes: blink periodically & widen as Cutoff opens! */
    bool blink = ((frame & 63u) == 0u || (frame & 63u) == 1u);
    int ex1 = (int)cx - 7 + lean;
    int ex2 = (int)cx + 3 + lean;
    int ey = by + 7;
    if (blink) {
        mna_gfx_fill_rect(g, (uint16_t)ex1, (uint16_t)(ey + 2), 5u, 2u, C_BG);
        mna_gfx_fill_rect(g, (uint16_t)ex2, (uint16_t)(ey + 2), 5u, 2u, C_BG);
    } else if (cut_hz < 380.0f) {
        /* Chill half-lidded eyes at low cutoff */
        mna_gfx_fill_rect(g, (uint16_t)ex1, (uint16_t)(ey + 1), 5u, 3u, C_BG);
        mna_gfx_fill_rect(g, (uint16_t)ex2, (uint16_t)(ey + 1), 5u, 3u, C_BG);
        mna_gfx_fill_rect(g, (uint16_t)(ex1 + 1), (uint16_t)(ey + 2), 2u, 1u, C_CYAN);
        mna_gfx_fill_rect(g, (uint16_t)(ex2 + 1), (uint16_t)(ey + 2), 2u, 1u, C_CYAN);
    } else {
        /* Bright wide eyes; electric sparkle at high cutoff */
        uint16_t eh = (cut_hz > 2200.0f) ? 6u : 5u;
        mna_gfx_fill_rect(g, (uint16_t)ex1, (uint16_t)ey, 5u, eh, C_BG);
        mna_gfx_fill_rect(g, (uint16_t)ex2, (uint16_t)ey, 5u, eh, C_BG);
        mna_gfx_fill_rect(g, (uint16_t)(ex1 + 1), (uint16_t)(ey + 1), 2u, 2u, C_TXT);
        mna_gfx_fill_rect(g, (uint16_t)(ex2 + 1), (uint16_t)(ey + 1), 2u, 2u, C_TXT);
        if (cut_hz > 2200.0f) {
            mna_gfx_fill_rect(g, (uint16_t)(ex1 + 3), (uint16_t)(ey + 4), 1u, 1u, C_MAGENTA);
            mna_gfx_fill_rect(g, (uint16_t)(ex2 + 3), (uint16_t)(ey + 4), 1u, 1u, C_MAGENTA);
        }
    }

    /* Rosy cyberpunk cheeks */
    mna_gfx_fill_rect(g, (uint16_t)(ex1 - 3), (uint16_t)(ey + 6), 3u, 2u, C_MAGENTA);
    mna_gfx_fill_rect(g, (uint16_t)(ex2 + 5), (uint16_t)(ey + 6), 3u, 2u, C_MAGENTA);

    /* Reactive mouth: squelch "O" on high reso/accent/audio peak, happy grin when grooving */
    int my = by + 14;
    if (accented || res > 0.68f || acid_pk > 0.35f) {
        mna_gfx_fill_rect(g, (uint16_t)((int)cx - 3 + lean), (uint16_t)my, 6u, 5u, C_BG);
        mna_gfx_fill_rect(g, (uint16_t)((int)cx - 2 + lean), (uint16_t)(my + 2), 4u, 2u, C_MAGENTA);
    } else if (playing) {
        mna_gfx_fill_rect(g, (uint16_t)((int)cx - 4 + lean), (uint16_t)my, 8u, 2u, C_BG);
        mna_gfx_fill_rect(g, (uint16_t)((int)cx - 3 + lean), (uint16_t)(my + 2), 6u, 1u, C_BG);
    } else {
        mna_gfx_fill_rect(g, (uint16_t)((int)cx - 3 + lean), (uint16_t)(my + 1), 6u, 2u, C_BG);
    }

    /* Floating acid bubbles / squelch sparks */
    if (playing || res > 0.55f) {
        int b1y = (int)cy - 14 - (int)((frame * 2u) % 14u);
        int b2y = (int)cy - 10 - (int)(((frame * 2u) + 7u) % 14u);
        if (b1y > (int)cy - 28) {
            mna_gfx_fill_rect(g, (uint16_t)((int)cx - 24), (uint16_t)b1y, 3u, 3u, C_CYAN);
        }
        if (b2y > (int)cy - 28) {
            mna_gfx_fill_rect(g, (uint16_t)((int)cx + 21), (uint16_t)b2y, 3u, 3u,
                              (res > 0.60f || accented) ? C_MAGENTA : C_ACID);
        }
    }
}

static void draw_steps_live_widgets(mna_gfx_t *g, const mna_ui_t *ui, const mna_engine_t *eng)
{
    uint8_t b = eng->project.active_bank % MNA_MAX_BANKS;
    uint8_t p = eng->project.active_pattern % MNA_PATTERNS_PER_BANK;
    uint8_t trk_idx = ui->selected_track % MNA_NUM_TRACKS;
    const mna_track_t *trk = &eng->project.banks[b][p].tracks[trk_idx];
    uint8_t cur_play = current_play_step(eng, trk_idx);
    const mna_step_t *live_st = (cur_play < MNA_MAX_STEPS) ? &trk->steps[cur_play]
                                                           : &trk->steps[ui->selected_step % MNA_MAX_STEPS];

    int ai = (trk_idx == 5u) ? 1 : 0;
    const mna_acid_params_t *ap = &eng->project.acid_params[ai];
    float kick_pk = eng->mixer.peak[1];
    float acid_pk = eng->mixer.peak[6 + ai];

    /* Left Creature Pod (x=8..90, y=142..214) */
    mna_gfx_fill_rect(g, 8u, 142u, 82u, 72u, C_PANEL);
    mna_gfx_draw_rect(g, 8u, 142u, 82u, 72u, (acid_pk > 0.40f || live_st->accent) ? C_MAGENTA : C_CYAN);
    /* Twinkling mini stars inside pod */
    uint16_t stc = (ui->anim_frame & 4u) ? C_TXT : C_PURPLE;
    mna_gfx_fill_rect(g, 14u, 148u, 2u, 2u, stc);
    mna_gfx_fill_rect(g, 80u, 150u, 2u, 2u, (ui->anim_frame & 4u) ? C_CYAN : C_SCAN);
    mna_gfx_fill_rect(g, 16u, 192u, 1u, 1u, C_AMBER);
    mna_gfx_fill_rect(g, 82u, 188u, 1u, 1u, C_ACID);

    draw_acid_blob_sprite(g, 49u, 178u, ui->anim_frame, kick_pk, acid_pk,
                          ap->cutoff_hz, ap->resonance,
                          (live_st->active && live_st->accent),
                          (live_st->active && live_st->slide),
                          eng->seq.playing);

    const char *mood = "ACID LAB";
    uint16_t mcol = C_CYAN;
    if (ui->key_note_mode) { mood = "LIVE KEY"; mcol = C_AMBER; }
    else if (live_st->active && live_st->slide) { mood = "SLIDE~~"; mcol = C_CYAN; }
    else if (live_st->active && live_st->accent) { mood = "SQUELCH!"; mcol = C_MAGENTA; }
    else if (eng->seq.playing) { mood = "GROOVIN"; mcol = C_ACID; }
    mna_gfx_draw_text(g, 24u, 203u, mood, mcol, C_PANEL, 1u);

    /* Right Mini Live Oscilloscope (x=98..228, y=164..195) */
    const uint16_t sx = 98u, sy = 164u, sw = 130u, sh = 30u;
    mna_gfx_fill_rect(g, sx, sy, sw, sh, C_BG);
    mna_gfx_draw_rect(g, sx, sy, sw, sh, C_SCAN);
    mna_gfx_fill_rect(g, (uint16_t)(sx + 1u), (uint16_t)(sy + sh / 2u), (uint16_t)(sw - 2u), 1u, C_HDR);
    uint32_t start = eng->scope_pos;
    uint16_t prev_y = (uint16_t)(sy + sh / 2u);
    for (uint16_t x = 0u; x < sw - 4u; x += 2u) {
        uint32_t idx = (start + ((uint32_t)x * MNA_SCOPE_LEN) / (sw - 4u)) & (MNA_SCOPE_LEN - 1u);
        float s = eng->scope_buf[idx];
        if (s > 1.0f) s = 1.0f;
        if (s < -1.0f) s = -1.0f;
        int iy = (int)(sy + sh / 2u) - (int)(s * 12.0f);
        if (iy < (int)sy + 2) iy = (int)sy + 2;
        if (iy > (int)(sy + sh) - 3) iy = (int)(sy + sh) - 3;
        uint16_t py = (uint16_t)iy;
        uint16_t y0 = (py < prev_y) ? py : prev_y;
        uint16_t y1 = (py > prev_y) ? py : prev_y;
        uint16_t col = (fabsf(s) > 0.65f) ? C_MAGENTA : C_ACID;
        mna_gfx_fill_rect(g, (uint16_t)(sx + 2u + x), y0, 2u, (uint16_t)(y1 - y0 + 1u), col);
        prev_y = py;
    }
}

static void render_screensaver(mna_ui_t *ui, const mna_engine_t *eng)
{
    mna_gfx_t *g = &ui->gfx;
    if (ui->needs_full_redraw) {
        draw_space_bg(g);
        draw_brackets(g, 4u, 4u, MNA_UI_W - 8u, MNA_UI_H - 8u, 14u, C_CYAN);
        mna_gfx_draw_text(g, 14u, 10u, "MOONACID // SCOPE", C_CYAN, C_BG, 1u);
        mna_gfx_draw_text(g, 148u, 10u, eng->seq.playing ? "LIVE" : "IDLE",
                          eng->seq.playing ? C_ACID : C_MAGENTA, C_BG, 1u);
        mna_gfx_draw_text(g, 24u, 224u, "TOUCH ANY KEY TO RETURN", C_MUTED, C_BG, 1u);
        ui->needs_full_redraw = false;
    }

    /* Oscilloscope viewport (12, 30, 216 x 120) */
    const uint16_t vx = 12u, vy = 30u, vw = 216u, vh = 120u;
    mna_gfx_fill_rect(g, vx, vy, vw, vh, C_PANEL);
    mna_gfx_draw_rect(g, vx, vy, vw, vh, C_CYAN);
    mna_gfx_fill_rect(g, vx + 1u, vy + vh / 2u, vw - 2u, 1u, C_SCAN);

    /* Parallax drifting pixel stars inside viewport */
    for (int st = 0; st < 8; ++st) {
        uint16_t sx = (uint16_t)(vx + 4u + (((uint32_t)st * 37u + ui->anim_frame * (uint32_t)(1 + (st & 1))) % (vw - 8u)));
        uint16_t sy = (uint16_t)(vy + 6u + ((uint32_t)st * 15u) % (vh - 12u));
        mna_gfx_fill_rect(g, sx, sy, 2u, 2u, (st & 1) ? C_PURPLE : C_CYAN);
    }

    uint32_t start = eng->scope_pos;
    uint16_t prev_y = vy + vh / 2u;
    for (uint16_t x = 0u; x < vw - 4u; ++x) {
        uint32_t idx = (start + (x * MNA_SCOPE_LEN) / (vw - 4u)) & (MNA_SCOPE_LEN - 1u);
        float s = eng->scope_buf[idx];
        if (s > 1.0f) s = 1.0f;
        if (s < -1.0f) s = -1.0f;
        int iy = (int)(vy + vh / 2u) - (int)(s * (float)(vh / 2u - 6u));
        uint16_t py = (uint16_t)iy;

        uint16_t col = (fabsf(s) > 0.70f) ? C_MAGENTA : C_ACID;
        if (py + 2u < vy + vh - 2u) {
            mna_gfx_fill_rect(g, (uint16_t)(vx + 2u + x), (uint16_t)(py + 2u), 1u, 1u, C_CYAN);
        }
        uint16_t y0 = (py < prev_y) ? py : prev_y;
        uint16_t y1 = (py > prev_y) ? py : prev_y;
        uint16_t seg_h = (uint16_t)(y1 - y0 + 2u);
        if (y0 + seg_h >= vy + vh) seg_h = (uint16_t)(vy + vh - y0 - 1u);
        mna_gfx_fill_rect(g, (uint16_t)(vx + 2u + x), y0, 1u, seg_h, col);
        prev_y = py;
    }

    /* Dancing Acid Blob mascot riding the wave! */
    draw_acid_blob_sprite(g, 194u, 62u, ui->anim_frame, eng->mixer.peak[1], eng->mixer.peak[6],
                          eng->project.acid_params[0].cutoff_hz, eng->project.acid_params[0].resonance,
                          eng->mixer.peak[6] > 0.45f, false, eng->seq.playing);

    /* 8-channel VFD level bars below scope */
    const uint16_t by = 162u;
    mna_gfx_fill_rect(g, 12u, by, 216u, 52u, C_BG);
    for (int ch = 0; ch < MNA_CH_COUNT; ++ch) {
        uint16_t bx = (uint16_t)(16u + ch * 26u);
        float pk = eng->mixer.peak[ch];
        if (pk > 1.0f) pk = 1.0f;
        int segs = (int)(pk * 8.0f + 0.2f);
        if (segs > 8) segs = 8;
        for (int s = 0; s < 8; ++s) {
            uint16_t sy = (uint16_t)(by + 40u - s * 5u);
            uint16_t scol = (s >= 6) ? C_MAGENTA : ((s >= 4) ? C_AMBER : ((ch >= 6) ? C_ACID : C_CYAN));
            mna_gfx_fill_rect(g, bx, sy, 18u, 3u, (s < segs) ? scol : C_DARKPAD);
        }
    }
}

static void draw_orbital_moon_bg(mna_gfx_t *g)
{
    /* Deep space background + multi-layer pixel stars */
    mna_gfx_fill_rect(g, 0u, 0u, MNA_UI_W, MNA_UI_H, C_BG);
    static const uint16_t splash_stars[20][3] = {
        {14, 18, C_CYAN}, {38, 42, C_TXT}, {64, 22, C_PURPLE}, {92, 16, C_TXT},
        {148, 20, C_CYAN}, {182, 34, C_TXT}, {218, 24, C_MAGENTA}, {226, 66, C_CYAN},
        {22, 88, C_PURPLE}, {44, 128, C_TXT}, {204, 108, C_TXT}, {224, 146, C_PURPLE},
        {16, 178, C_CYAN}, {58, 198, C_TXT}, {112, 222, C_PURPLE}, {168, 194, C_CYAN},
        {212, 214, C_TXT}, {84, 164, C_MAGENTA}, {194, 172, C_AMBER}, {32, 220, C_TXT}
    };
    for (int i = 0; i < 20; ++i) {
        mna_gfx_fill_rect(g, splash_stars[i][0], splash_stars[i][1], 1u, 1u, splash_stars[i][2]);
    }

    /* Pixel-art Acid Moon + tilted orbital ring centered at (120, 96) */
    const int cx = 120, cy = 96, rad = 40;
    for (int dy = -rad; dy <= rad; ++dy) {
        for (int dx = -rad; dx <= rad; ++dx) {
            int d2 = dx * dx + dy * dy;
            if (d2 <= rad * rad) {
                /* Crescent/celestial shading from top-left */
                int shade = dx + dy;
                uint16_t col;
                if (shade < -18)      col = 0x24AAu; /* bright cyan-teal highlight */
                else if (shade < 10)  col = 0x1A68u; /* deep orbital teal-purple */
                else if (shade < 28)  col = 0x208Au; /* dark violet shadow */
                else                  col = 0x1044u; /* night side */
                /* Subtle pixel craters */
                int c1 = (dx + 14) * (dx + 14) + (dy + 10) * (dy + 10);
                int c2 = (dx - 12) * (dx - 12) + (dy - 14) * (dy - 14);
                int c3 = (dx + 4)  * (dx + 4)  + (dy - 18) * (dy - 18);
                if (c1 < 36 || c2 < 25 || c3 < 16) {
                    col = (shade < 0) ? 0x1866u : 0x0822u;
                }
                mna_gfx_fill_rect(g, (uint16_t)(cx + dx), (uint16_t)(cy + dy), 1u, 1u, col);
            }
        }
    }

    /* Tilted orbital ring passing in front of the lower half and behind the upper */
    for (int a = -72; a <= 72; ++a) {
        float t = (float)a / 72.0f;
        int rx = cx + a;
        int ry_front = cy + (int)(14.0f * sqrtf(1.0f - t * t * 0.85f)) + (a / 5);
        int ry_back  = cy - (int)(14.0f * sqrtf(1.0f - t * t * 0.85f)) + (a / 5);

        /* Back arc only outside moon radius */
        int dx_b = rx - cx, dy_b = ry_back - cy;
        if (dx_b * dx_b + dy_b * dy_b > rad * rad && ry_back >= 0 && ry_back < (int)MNA_UI_H) {
            mna_gfx_fill_rect(g, (uint16_t)rx, (uint16_t)ry_back, 1u, 2u, C_PURPLE);
        }
        /* Front arc */
        if (rx >= 0 && rx < (int)MNA_UI_W && ry_front >= 0 && ry_front < (int)MNA_UI_H) {
            uint16_t rcol = (a & 3) ? C_CYAN : C_MAGENTA;
            mna_gfx_fill_rect(g, (uint16_t)rx, (uint16_t)ry_front, 1u, 2u, rcol);
        }
    }
}

static void draw_footer_hint(mna_gfx_t *g, const char *hint)
{
    mna_gfx_fill_rect(g, 0u, 220u, MNA_UI_W, 16u, C_HDR);
    mna_gfx_fill_rect(g, 0u, 219u, MNA_UI_W, 1u, C_SCAN);
    size_t len = strlen(hint);
    uint16_t tw = (uint16_t)(len * 6u);
    uint16_t x = (tw < MNA_UI_W) ? (uint16_t)((MNA_UI_W - tw) / 2u) : 2u;
    mna_gfx_draw_text(g, x, 224u, hint, C_CYAN, C_HDR, 1u);
}

static void draw_hold_bar(mna_gfx_t *g, const mna_ui_t *ui)
{
    if (!ui->hold_active || ui->hold_fired || ui->hold_ms == 0u) return;
    uint32_t w = (ui->hold_ms * MNA_UI_W) / MNA_UI_HOLD_MS;
    if (w > MNA_UI_W) w = MNA_UI_W;
    uint16_t col = C_CYAN;
    if (ui->hold_btn == 33u)      col = C_MAGENTA; /* REC: clear track */
    else if (ui->hold_btn == 31u) col = C_ACID;    /* SEQ: random track */
    else if (ui->hold_btn == 30u) col = C_CYAN;    /* ARP: variation */
    mna_gfx_fill_rect(g, 0u, 236u, MNA_UI_W, 4u, C_DARKPAD);
    if (w > 0u) {
        mna_gfx_fill_rect(g, 0u, 236u, (uint16_t)w, 4u, col);
    }
}

static void draw_toast_overlay(mna_gfx_t *g, const mna_ui_t *ui)
{
    if (ui->toast_ms == 0u || ui->toast_msg[0] == '\0') return;
    const uint16_t bx = 14u, by = 104u, bw = 212u, bh = 30u;
    mna_gfx_fill_rect(g, bx, by, bw, bh, C_BG);
    mna_gfx_draw_rect(g, bx, by, bw, bh, C_ACID);
    mna_gfx_draw_rect(g, (uint16_t)(bx + 2u), (uint16_t)(by + 2u),
                      (uint16_t)(bw - 4u), (uint16_t)(bh - 4u), C_CYAN);
    size_t len = strlen(ui->toast_msg);
    uint16_t tw = (uint16_t)(len * 6u);
    uint16_t tx = (tw < bw - 8u) ? (uint16_t)(bx + (bw - tw) / 2u) : (uint16_t)(bx + 4u);
    mna_gfx_draw_text(g, tx, (uint16_t)(by + 12u), ui->toast_msg, C_TXT, C_BG, 1u);
}

static uint8_t current_play_step(const mna_engine_t *eng, uint8_t trk_idx)
{
    if (!eng || !eng->seq.playing) return 255u;
    uint8_t b = eng->project.active_bank % MNA_MAX_BANKS;
    uint8_t p = eng->project.active_pattern % MNA_PATTERNS_PER_BANK;
    const mna_track_t *trk = &eng->project.banks[b][p].tracks[trk_idx % MNA_NUM_TRACKS];
    uint8_t len = (trk->length >= 1u && trk->length <= MNA_MAX_STEPS) ? trk->length : 16u;
    return (uint8_t)((eng->seq.step_idx[trk_idx % MNA_NUM_TRACKS] + len - 1u) % len);
}

static void draw_step_cell(mna_gfx_t *g, const mna_track_t *trk, uint8_t step_page,
                           uint16_t cell_i, uint8_t selected_step, uint8_t play_step)
{
    uint16_t gx = (uint16_t)(10u + (cell_i % 8u) * 28u);
    uint16_t gy = (uint16_t)(60u + (cell_i / 8u) * 39u);
    uint8_t step_idx = (uint8_t)(step_page * 16u + cell_i);
    uint8_t len = (trk->length >= 1u && trk->length <= MNA_MAX_STEPS) ? trk->length : 16u;
    bool in_len = (step_idx < len);
    bool is_play = (play_step < MNA_MAX_STEPS && step_idx == play_step);
    const mna_step_t *st = &trk->steps[step_idx];

    /* Clear outer selection ring area */
    mna_gfx_fill_rect(g, (uint16_t)(gx - 1u), (uint16_t)(gy - 1u), 26u, 35u, C_BG);

    uint16_t fill = !in_len ? C_BG : (is_play ? 0x2948u : C_PANEL);
    uint16_t border = !in_len ? C_SCAN
                    : (is_play ? C_AMBER
                    : (st->active ? (st->accent ? C_MAGENTA : C_ACID) : C_MUTED));
    mna_gfx_fill_rect(g, gx, gy, 24u, 33u, fill);
    mna_gfx_draw_rect(g, gx, gy, 24u, 33u, border);
    if (st->active && in_len) {
        uint16_t acol = st->accent ? C_MAGENTA : C_ACID;
        mna_gfx_fill_rect(g, (uint16_t)(gx + 3u), (uint16_t)(gy + 4u), 18u, 10u, acol);
    } else if (in_len && (cell_i & 3u) == 0u) {
        mna_gfx_fill_rect(g, (uint16_t)(gx + 8u), (uint16_t)(gy + 15u), 8u, 2u, C_SCAN);
    }
    if (is_play) {
        mna_gfx_fill_rect(g, (uint16_t)(gx + 3u), (uint16_t)(gy + 16u), 18u, 5u, C_AMBER);
    }
    if (st->slide && in_len) {
        mna_gfx_fill_rect(g, (uint16_t)(gx + 3u), (uint16_t)(gy + 25u), 18u, 4u, C_CYAN);
    }
    if (selected_step == step_idx) {
        mna_gfx_draw_rect(g, (uint16_t)(gx - 1u), (uint16_t)(gy - 1u), 26u, 35u, C_TXT);
    }
}

static uint8_t mixer_peak_to_px(float pk)
{
    if (!(pk > 0.0f)) return 0u;
    if (pk > 1.0f) pk = 1.0f;
    uint32_t px = (uint32_t)(pk * 118.0f + 0.5f);
    if (px > 118u) px = 118u;
    return (uint8_t)px;
}

static void draw_mixer_meter(mna_gfx_t *g, int ch, uint8_t mpx)
{
    uint16_t y = (uint16_t)(27u + ch * 22u);
    const uint16_t mx = 65u, my = (uint16_t)(y + 13u), mw = 118u, mh = 4u;
    mna_gfx_fill_rect(g, mx, my, mw, mh, C_DARKPAD);
    if (mpx > 0u) {
        uint16_t col = (mpx >= 100u) ? C_MAGENTA : ((mpx >= 76u) ? C_AMBER : ((ch >= 6) ? C_ACID : C_CYAN));
        mna_gfx_fill_rect(g, mx, my, (uint16_t)mpx, mh, col);
    }
}

static float voice_hz_to_norm(float hz)
{
    if (hz < 40.0f) hz = 40.0f;
    if (hz > 12000.0f) hz = 12000.0f;
    float n = logf(hz / 40.0f) / logf(300.0f);
    if (n < 0.0f) n = 0.0f;
    if (n > 1.0f) n = 1.0f;
    return 0.04f + 0.90f * n;
}

static uint8_t voice_pack_flags(const mna_ui_t *ui, const mna_engine_t *eng, int ai)
{
    uint8_t f = (uint8_t)(ai & 1);
    if (eng->project.acid_params[ai].waveform == MNA_ACID_WAVE_SQUARE) f |= 2u;
    if (eng->project.acid_params[ai].filter_18db) f |= 4u;
    if (ui->voice_subpage) f |= 8u;
    return f;
}

static bool voice_params_changed(const mna_ui_t *ui, const mna_engine_t *eng)
{
    if (ui->selected_track < 4u) return false;
    int ai = (int)ui->selected_track - 4;
    const mna_acid_params_t *ap = &eng->project.acid_params[ai];
    return (ap->cutoff_hz != ui->last_voice_cut_hz) ||
           (ap->resonance != ui->last_voice_res) ||
           (ap->env_mod != ui->last_voice_env) ||
           (ap->decay_ms != ui->last_voice_decay_ms) ||
           (ap->accent_amt != ui->last_voice_acc) ||
           (ap->overdrive != ui->last_voice_od) ||
           (eng->project.dj_filter != ui->last_voice_dj) ||
           (voice_pack_flags(ui, eng, ai) != ui->last_voice_flags);
}

void mna_ui_render(mna_ui_t *ui, const mna_engine_t *eng)
{
    if (!ui || !eng || !ui->gfx.fb) return;

    if (ui->page == MNA_PAGE_SCREENSAVER) {
        render_screensaver(ui, eng);
        return;
    }

    mna_gfx_t *g = &ui->gfx;

    /* Partial dirty-rect fast path when no full redraw is pending */
    if (!ui->needs_full_redraw) {
        if (ui->page != MNA_PAGE_SPLASH && eng->seq.playing != ui->last_playing) {
            ui->needs_full_redraw = true;
        } else if (ui->page == MNA_PAGE_VOICE && voice_params_changed(ui, eng)) {
            ui->needs_full_redraw = true;
        } else {
            if (ui->hold_bar_dirty) {
                draw_hold_bar(g, ui);
                ui->hold_bar_dirty = false;
                ui->anim_dirty = false;
                return;
            }
            if (ui->toast_ms == 0u) {
                if (ui->page == MNA_PAGE_SPLASH && ui->anim_dirty) {
                    /* Cute animated Acid Blob floating & blinking on the splash! */
                    mna_gfx_fill_rect(g, 88u, 22u, 64u, 46u, C_BG);
                    draw_acid_blob_sprite(g, 120u, 48u, ui->anim_frame, 0.0f, 0.0f,
                                          1200.0f, 0.45f, ((ui->anim_frame >> 4) & 3u) == 0u, false, true);
                    uint16_t pbg = ((ui->anim_frame >> 3) & 1u) ? C_MAGENTA : C_PURPLE;
                    mna_gfx_fill_rect(g, 36u, 158u, 168u, 18u, pbg);
                    mna_gfx_draw_text(g, 44u, 164u, "PRESS ANY KEY TO START", C_TXT, pbg, 1u);
                    ui->anim_dirty = false;
                } else if (ui->page == MNA_PAGE_STEPS) {
                    uint8_t b = eng->project.active_bank % MNA_MAX_BANKS;
                    uint8_t p = eng->project.active_pattern % MNA_PATTERNS_PER_BANK;
                    uint8_t trk_idx = ui->selected_track % MNA_NUM_TRACKS;
                    const mna_track_t *trk = &eng->project.banks[b][p].tracks[trk_idx];
                    uint8_t cur_play = current_play_step(eng, trk_idx);
                    if (cur_play != ui->last_play_step) {
                        uint8_t old_play = ui->last_play_step;
                        uint8_t base = (uint8_t)(ui->step_page * 16u);
                        if (old_play >= base && old_play < (uint8_t)(base + 16u)) {
                            draw_step_cell(g, trk, ui->step_page, (uint16_t)(old_play - base), ui->selected_step, cur_play);
                        }
                        if (cur_play >= base && cur_play < (uint8_t)(base + 16u)) {
                            draw_step_cell(g, trk, ui->step_page, (uint16_t)(cur_play - base), ui->selected_step, cur_play);
                        }
                        ui->last_play_step = cur_play;
                    }
                    if (ui->anim_dirty) {
                        draw_steps_live_widgets(g, ui, eng);
                        ui->anim_dirty = false;
                    }
                } else if (ui->page == MNA_PAGE_MIXER) {
                    for (int ch = 0; ch < MNA_CH_COUNT; ++ch) {
                        uint8_t mpx = mixer_peak_to_px(eng->mixer.peak[ch]);
                        if (mpx != ui->last_meter_px[ch]) {
                            draw_mixer_meter(g, ch, mpx);
                            ui->last_meter_px[ch] = mpx;
                        }
                    }
                    ui->anim_dirty = false;
                } else {
                    ui->anim_dirty = false;
                }
            }
            return;
        }
    }

    if (ui->page == MNA_PAGE_SPLASH) {
        draw_orbital_moon_bg(g);
        draw_brackets(g, 6u, 6u, MNA_UI_W - 12u, MNA_UI_H - 12u, 16u, C_CYAN);
        /* Floating cute Acid Blob mascot above the title! */
        draw_acid_blob_sprite(g, 120u, 48u, ui->anim_frame, 0.0f, 0.0f, 1200.0f, 0.50f, false, false, true);
        /* Crisp dark title ribbon over the moon */
        mna_gfx_fill_rect(g, 24u, 80u, 192u, 42u, C_BG);
        mna_gfx_draw_rect(g, 24u, 80u, 192u, 42u, C_MAGENTA);
        mna_gfx_draw_text(g, 48u, 87u, "MOONACID", C_ACID, C_BG, 3u);
        mna_gfx_draw_text(g, 46u, 130u, "ORBITAL ACID OS V1.0", C_CYAN, C_BG, 1u);
        mna_gfx_fill_rect(g, 36u, 158u, 168u, 18u, C_MAGENTA);
        mna_gfx_draw_text(g, 44u, 164u, "PRESS ANY KEY TO START", C_TXT, C_MAGENTA, 1u);
        mna_gfx_draw_text(g, 45u, 214u, MNA_ABOUT_AUTHOR, C_CYAN, C_BG, 1u);
        ui->needs_full_redraw = false;
        ui->anim_dirty = false;
        ui->last_playing = eng->seq.playing;
        return;
    }

    draw_space_bg(g);

    /* Consistent Cyber-Space Header bar: Page | Bank/Pat | REC | PLAY/STOP BPM */
    mna_gfx_fill_rect(g, 0u, 0u, MNA_UI_W, 24u, C_HDR);
    mna_gfx_fill_rect(g, 0u, 23u, MNA_UI_W, 2u, C_CYAN);
    mna_gfx_draw_text(g, 6u, 8u, k_page_names[ui->page], C_CYAN, C_HDR, 1u);
    {
        char bp_buf[12];
        snprintf(bp_buf, sizeof(bp_buf), "B%d:P%d",
                 (int)(eng->project.active_bank % MNA_MAX_BANKS) + 1,
                 (int)(eng->project.active_pattern % MNA_PATTERNS_PER_BANK) + 1);
        mna_gfx_draw_text(g, 50u, 8u, bp_buf, C_AMBER, C_HDR, 1u);
    }
    if (eng->seq.motion_rec) {
        mna_gfx_fill_rect(g, 88u, 5u, 24u, 14u, C_MAGENTA);
        mna_gfx_draw_text(g, 91u, 8u, "REC", C_TXT, C_MAGENTA, 1u);
    }
    {
        char hdr_r[24];
        snprintf(hdr_r, sizeof(hdr_r), "%s BPM:%d", eng->seq.playing ? "PLAY" : "STOP", (int)eng->project.bpm);
        uint16_t badge_bg = eng->seq.playing ? C_ACID : C_MAGENTA;
        uint16_t badge_fg = eng->seq.playing ? C_BG : C_TXT;
        mna_gfx_fill_rect(g, 120u, 4u, 116u, 16u, badge_bg);
        mna_gfx_draw_text(g, 126u, 8u, hdr_r, badge_fg, badge_bg, 1u);
    }
    ui->last_playing = eng->seq.playing;

    if (ui->page == MNA_PAGE_STEPS) {
        uint8_t b = eng->project.active_bank % MNA_MAX_BANKS;
        uint8_t p = eng->project.active_pattern % MNA_PATTERNS_PER_BANK;
        uint8_t trk_idx = ui->selected_track % MNA_NUM_TRACKS;
        const mna_track_t *trk = &eng->project.banks[b][p].tracks[trk_idx];
        uint8_t trk_len = (trk->length >= 1u && trk->length <= MNA_MAX_STEPS) ? trk->length : 16u;

        /* 6-Track Quick Strip (OP1..OP6 -> KK RD CP HH A1 A2) */
        for (uint8_t ti = 0u; ti < MNA_NUM_TRACKS; ++ti) {
            uint16_t tx = (uint16_t)(8u + (uint16_t)ti * 38u);
            bool sel = (ti == trk_idx);
            int ch = mna_track_to_channel((int)ti);
            bool muted = (ch >= 0) && eng->project.mixer_strips[ch].mute;
            uint16_t accent_c = (ti >= 4u) ? (ti == 4u ? C_ACID : C_MAGENTA) : C_CYAN;
            uint16_t bg = muted ? C_DARKPAD : (sel ? accent_c : C_PANEL);
            uint16_t brd = ui->page_mute_held ? C_MAGENTA : (muted ? C_MAGENTA : (sel ? C_TXT : C_MUTED));
            uint16_t fg = muted ? C_MAGENTA : (sel ? C_BG : C_TXT);
            mna_gfx_fill_rect(g, tx, 27u, 34u, 16u, bg);
            mna_gfx_draw_rect(g, tx, 27u, 34u, 16u, brd);
            mna_gfx_draw_text(g, (uint16_t)(tx + 11u), 31u, k_trk_short[ti], fg, bg, 1u);
            if (muted) {
                mna_gfx_fill_rect(g, (uint16_t)(tx + 28u), 29u, 4u, 4u, C_MAGENTA);
            }
        }

        /* Compact Track + Wave/Style + Loop Length Banner */
        if (ui->page_mute_held) {
            mna_gfx_draw_text(g, 8u, 47u, "MUTE SHIFT: PRESS OP1..OP6", C_MAGENTA, C_BG, 1u);
        } else {
            char tbuf[28];
            const char *tag = "808";
            if (trk_idx >= 4u) {
                int ai = (int)trk_idx - 4;
                tag = (eng->project.acid_params[ai].waveform == MNA_ACID_WAVE_SQUARE) ? "SQR" : "SAW";
            } else {
                bool is909 = (trk_idx == 0u && eng->project.kick_params.style == MNA_STYLE_909)
                          || (trk_idx == 1u && eng->project.ride_params.style == MNA_STYLE_909)
                          || (trk_idx == 2u && eng->project.clap_params.style == MNA_STYLE_909)
                          || (trk_idx == 3u && eng->project.hihats_params.style == MNA_STYLE_909);
                tag = is909 ? "909" : "808";
            }
            snprintf(tbuf, sizeof(tbuf), "%s [%s] %s",
                     k_trk_title[trk_idx], tag, ui->key_note_mode ? "LIVE" : "X0X");
            mna_gfx_draw_text(g, 10u, 47u, tbuf, (trk_idx >= 4u) ? C_ACID : C_CYAN, C_BG, 1u);
        }
        {
            char lbuf[16];
            if (trk_len > 16u) snprintf(lbuf, sizeof(lbuf), "L:%2u P%u", (unsigned)trk_len, (unsigned)(ui->step_page + 1u));
            else               snprintf(lbuf, sizeof(lbuf), "LEN:%2u", (unsigned)trk_len);
            mna_gfx_draw_text(g, 188u, 47u, lbuf, C_AMBER, C_BG, 1u);
        }

        uint8_t cur_play = current_play_step(eng, trk_idx);
        for (uint16_t i = 0u; i < 16u; ++i) {
            draw_step_cell(g, trk, ui->step_page, i, ui->selected_step, cur_play);
        }
        ui->last_play_step = cur_play;

        /* Right Step Card Frame (x=94..232, y=142..214) */
        const mna_step_t *sel_st = &trk->steps[ui->selected_step % MNA_MAX_STEPS];
        mna_gfx_fill_rect(g, 94u, 142u, 138u, 72u, C_PANEL);
        mna_gfx_draw_rect(g, 94u, 142u, 138u, 72u, C_CYAN);
        {
            char nstr[5];
            format_note_name(sel_st->note, nstr);
            char sbuf[18];
            snprintf(sbuf, sizeof(sbuf), "S%02u %s", (unsigned)(ui->selected_step + 1u), nstr);
            mna_gfx_draw_text(g, 99u, 149u, sbuf, C_TXT, C_PANEL, 1u);
            mna_gfx_fill_rect(g, 166u, 147u, 28u, 12u, sel_st->accent ? C_MAGENTA : C_DARKPAD);
            mna_gfx_draw_text(g, 171u, 149u, "ACC", sel_st->accent ? C_TXT : C_MUTED,
                              sel_st->accent ? C_MAGENTA : C_DARKPAD, 1u);
            mna_gfx_fill_rect(g, 198u, 147u, 28u, 12u, sel_st->slide ? C_CYAN : C_DARKPAD);
            mna_gfx_draw_text(g, 203u, 149u, "SLD", sel_st->slide ? C_BG : C_MUTED,
                              sel_st->slide ? C_CYAN : C_DARKPAD, 1u);
        }
        /* Compact live Cutoff bar below mini oscilloscope */
        {
            int ai = (trk_idx == 5u) ? 1 : 0;
            float cut_hz = eng->project.acid_params[ai].cutoff_hz;
            float cnorm = voice_hz_to_norm(cut_hz);
            char cbuf[16];
            snprintf(cbuf, sizeof(cbuf), "CUT %4d", (int)(cut_hz + 0.5f));
            mna_gfx_draw_text(g, 99u, 201u, cbuf, C_CYAN, C_PANEL, 1u);
            mna_gfx_draw_rect(g, 154u, 200u, 72u, 9u, C_MUTED);
            mna_gfx_fill_rect(g, 156u, 202u, 68u, 5u, C_DARKPAD);
            uint16_t cw = (uint16_t)(cnorm * 68.0f + 0.5f);
            if (cw > 68u) cw = 68u;
            if (cw > 0u) mna_gfx_fill_rect(g, 156u, 202u, cw, 5u, C_ACID);
        }

        /* Draw Cute Acid Blob Creature Pod + Live Mini Scope */
        draw_steps_live_widgets(g, ui, eng);
        ui->anim_dirty = false;

        draw_footer_hint(g, "K1:NOTE K2:ACC K3:SLD K4:BPM");
    } else if (ui->page == MNA_PAGE_VOICE) {
        if (ui->selected_track >= 4u) {
            int ai = ui->selected_track - 4;
            const mna_acid_params_t *ap = &eng->project.acid_params[ai];
            char buf[44];
            float cut_hz = ap->cutoff_hz;
            float res = ap->resonance;
            float env_mod = ap->env_mod;
            float dec_ms = ap->decay_ms;
            float acc_amt = ap->accent_amt;
            float od = ap->overdrive;
            float dj = eng->project.dj_filter;
            ui->last_voice_cut_hz = cut_hz;
            ui->last_voice_res = res;
            ui->last_voice_env = env_mod;
            ui->last_voice_decay_ms = dec_ms;
            ui->last_voice_acc = acc_amt;
            ui->last_voice_od = od;
            ui->last_voice_dj = dj;
            ui->last_voice_flags = voice_pack_flags(ui, eng, ai);

            mna_gfx_draw_text(g, 10u, 30u, ai == 0 ? "ACID A" : "ACID B", C_CYAN, C_BG, 1u);
            /* Sub-page tabs: [LPF] (1st option on EDIT) | [TONE] */
            bool is_lpf = (ui->voice_subpage == 0u);
            mna_gfx_fill_rect(g, 118u, 27u, 46u, 14u, is_lpf ? C_ACID : C_PANEL);
            mna_gfx_draw_text(g, 126u, 30u, "LPF", is_lpf ? C_BG : C_MUTED, is_lpf ? C_ACID : C_PANEL, 1u);
            mna_gfx_fill_rect(g, 168u, 27u, 60u, 14u, !is_lpf ? C_MAGENTA : C_PANEL);
            mna_gfx_draw_text(g, 178u, 30u, "TONE", !is_lpf ? C_TXT : C_MUTED, !is_lpf ? C_MAGENTA : C_PANEL, 1u);

            mna_gfx_fill_rect(g, 12u, 46u, 216u, 72u, C_PANEL);
            mna_gfx_draw_rect(g, 12u, 46u, 216u, 72u, is_lpf ? C_CYAN : C_MAGENTA);

            /* Logarithmic frequency grid landmarks: 100 Hz, 1 kHz, 10 kHz */
            const uint16_t gx0 = 16u;
            const uint16_t gw  = 206u;
            const uint16_t gy0 = 48u;
            const uint16_t gy1 = 115u;
            const float grid_hz[3] = { 100.0f, 1000.0f, 10000.0f };
            for (int gi = 0; gi < 3; ++gi) {
                uint16_t gx = (uint16_t)(gx0 + (uint16_t)(voice_hz_to_norm(grid_hz[gi]) * (float)gw + 0.5f));
                mna_gfx_fill_rect(g, gx, gy0, 1u, (uint16_t)(gy1 - gy0), C_SCAN);
            }

            float cut_norm = voice_hz_to_norm(cut_hz);
            uint16_t cut_x = (uint16_t)(gx0 + (uint16_t)(cut_norm * (float)gw + 0.5f));

            /* Envelope modulation sweep range (magenta band + ghost peak curve) */
            float env_hz = cut_hz * powf(2.0f, env_mod * 4.0f);
            float env_norm = voice_hz_to_norm(env_hz);
            uint16_t env_x = (uint16_t)(gx0 + (uint16_t)(env_norm * (float)gw + 0.5f));
            if (env_mod > 0.02f && env_x > cut_x + 2u) {
                mna_gfx_fill_rect(g, cut_x, 51u, (uint16_t)(env_x - cut_x), 3u, C_MAGENTA);
                for (uint16_t x = gx0; x < (uint16_t)(gx0 + gw); x += 3u) {
                    float t = (float)(x - gx0) / (float)gw;
                    float epk = (res * 22.0f) * expf(-((t - env_norm) * (t - env_norm)) / 0.0045f);
                    float eroll = (t < env_norm) ? 0.0f : (t - env_norm) * (ap->filter_18db ? 105.0f : 140.0f);
                    int efy = 84 - (int)epk + (int)eroll;
                    if (efy < 54) efy = 54;
                    if (efy > 113) efy = 113;
                    mna_gfx_fill_rect(g, x, (uint16_t)efy, 2u, 1u, C_PURPLE);
                }
            }

            /* Vertical cyan cutoff marker line */
            for (uint16_t y = gy0; y < gy1; y += 3u) {
                mna_gfx_fill_rect(g, cut_x, y, 1u, 2u, C_CYAN);
            }

            /* Main diode-ladder filter response curve (connected vertical spans) */
            float slope = ap->filter_18db ? 105.0f : 145.0f;
            int prev_fy = -1;
            for (uint16_t x = gx0; x < (uint16_t)(gx0 + gw); ++x) {
                float t = (float)(x - gx0) / (float)gw;
                float pk = (res * 28.0f) * expf(-((t - cut_norm) * (t - cut_norm)) / 0.0042f);
                float roll = (t < cut_norm) ? 0.0f : (t - cut_norm) * slope;
                int fy = 84 - (int)pk + (int)roll;
                if (fy < 52) fy = 52;
                if (fy > 113) fy = 113;
                int y_lo = (prev_fy < 0 || fy < prev_fy) ? fy : prev_fy;
                int y_hi = (prev_fy < 0 || fy > prev_fy) ? fy : prev_fy;
                int h = (y_hi - y_lo) + 2;
                if (y_lo + h > 115) h = 115 - y_lo;
                if (h < 1) h = 1;
                mna_gfx_fill_rect(g, x, (uint16_t)y_lo, 2u, (uint16_t)h, C_ACID);
                prev_fy = fy;
            }
            /* Bright white highlight dot at the cutoff resonance peak */
            {
                int pk_y = 84 - (int)(res * 28.0f);
                if (pk_y < 52) pk_y = 52;
                if (pk_y > 112) pk_y = 112;
                mna_gfx_fill_rect(g, (uint16_t)(cut_x > 1u ? cut_x - 1u : cut_x), (uint16_t)(pk_y - 1), 3u, 3u, C_TXT);
            }

            /* Master DJ Filter overlay (amber) when PRESETS knob is off center */
            bool dj_active = (fabsf(dj - 0.5f) > 0.02f);
            bool dj_hp = (dj > 0.5f);
            float dj_hz = 0.0f;
            if (dj_active) {
                if (!dj_hp) {
                    float dt = dj / 0.48f;
                    dj_hz = 80.0f * powf(200.0f, dt);
                } else {
                    float dt = (dj - 0.52f) / 0.48f;
                    dj_hz = 40.0f * powf(220.0f, dt);
                }
                float dj_norm = voice_hz_to_norm(dj_hz);
                uint16_t dj_x = (uint16_t)(gx0 + (uint16_t)(dj_norm * (float)gw + 0.5f));
                for (uint16_t y = gy0; y < gy1; y += 4u) {
                    mna_gfx_fill_rect(g, dj_x, y, 1u, 2u, C_AMBER);
                }
                for (uint16_t x = gx0; x < (uint16_t)(gx0 + gw); x += 2u) {
                    float t = (float)(x - gx0) / (float)gw;
                    float droll = dj_hp
                        ? ((t > dj_norm) ? 0.0f : (dj_norm - t) * 115.0f)
                        : ((t < dj_norm) ? 0.0f : (t - dj_norm) * 115.0f);
                    int dfy = 76 + (int)droll;
                    if (dfy < 52) dfy = 52;
                    if (dfy > 113) dfy = 113;
                    mna_gfx_fill_rect(g, x, (uint16_t)dfy, 1u, 2u, C_AMBER);
                }
            }

            if (is_lpf) {
                snprintf(buf, sizeof(buf), "CUT:%4dHZ  RES:%3d%%",
                         (int)(cut_hz + 0.5f),
                         (int)(res * 100.0f + 0.5f));
                mna_gfx_draw_text(g, 14u, 125u, buf, C_ACID, C_BG, 1u);
                snprintf(buf, sizeof(buf), "ENV:%3d%%    DEC:%4dMS",
                         (int)(env_mod * 100.0f + 0.5f),
                         (int)(dec_ms + 0.5f));
                mna_gfx_draw_text(g, 14u, 143u, buf, C_MAGENTA, C_BG, 1u);
                /* Visual decay bar */
                float dnorm = (dec_ms - 50.0f) / 1150.0f;
                if (dnorm < 0.0f) dnorm = 0.0f;
                if (dnorm > 1.0f) dnorm = 1.0f;
                mna_gfx_draw_rect(g, 14u, 159u, 212u, 7u, C_MUTED);
                mna_gfx_fill_rect(g, 16u, 161u, (uint16_t)(dnorm * 208.0f + 0.5f), 3u, C_CYAN);
                mna_gfx_draw_text(g, 14u, 173u, "EDIT:TONE  PRE:DJ  OCT:TRK", C_CYAN, C_BG, 1u);
            } else {
                snprintf(buf, sizeof(buf), "WAV:%s  ACC:%3d%%  OD:%3d%%",
                         ap->waveform == MNA_ACID_WAVE_SQUARE ? "SQR" : "SAW",
                         (int)(acc_amt * 100.0f + 0.5f),
                         (int)(od * 100.0f + 0.5f));
                mna_gfx_draw_text(g, 14u, 125u, buf, C_MAGENTA, C_BG, 1u);
                snprintf(buf, sizeof(buf), "CUT:%4dHZ  RES:%3d%%  DEC:%d",
                         (int)(cut_hz + 0.5f),
                         (int)(res * 100.0f + 0.5f),
                         (int)(dec_ms + 0.5f));
                mna_gfx_draw_text(g, 14u, 145u, buf, C_CYAN, C_BG, 1u);
                mna_gfx_draw_text(g, 14u, 173u, "EDIT:GEN  ALG:CUT  OCT:TRK", C_ACID, C_BG, 1u);
            }
            if (dj_active) {
                snprintf(buf, sizeof(buf), "%s DIODE  DJ:%s %dHZ",
                         ap->filter_18db ? "18DB" : "24DB",
                         dj_hp ? "HP" : "LP",
                         (int)(dj_hz + 0.5f));
                mna_gfx_draw_text(g, 14u, 193u, buf, C_AMBER, C_BG, 1u);
            } else {
                mna_gfx_draw_text(g, 14u, 193u,
                                  ap->filter_18db ? "FILTER: 18DB DIODE  DJ:OFF" : "FILTER: 24DB DIODE  DJ:OFF",
                                  C_MUTED, C_BG, 1u);
            }
            draw_footer_hint(g, is_lpf ? "K1:CUT K2:RES K3:ENV K4:DEC" : "K1:WAV K2:ACC K3:OD K4:FLT");
        } else {
            const char *st_str = "808-STYLE";
            if (ui->selected_track == 0u && eng->project.kick_params.style == MNA_STYLE_909) st_str = "909-STYLE";
            if (ui->selected_track == 1u && eng->project.ride_params.style == MNA_STYLE_909) st_str = "909-STYLE";
            if (ui->selected_track == 2u && eng->project.clap_params.style == MNA_STYLE_909) st_str = "909-STYLE";
            if (ui->selected_track == 3u && eng->project.hihats_params.style == MNA_STYLE_909) st_str = "909-STYLE";
            mna_gfx_draw_text(g, 12u, 40u, k_trk_names[ui->selected_track % MNA_NUM_TRACKS], C_CYAN, C_BG, 2u);
            mna_gfx_draw_rect(g, 12u, 70u, 216u, 52u, C_MAGENTA);
            mna_gfx_draw_text(g, 24u, 86u, st_str, C_ACID, C_BG, 2u);
            draw_footer_hint(g, "OCT:TRK  HOME:MIX  SEQ:STEPS");
        }
    } else if (ui->page == MNA_PAGE_MIXER) {
        for (int ch = 0; ch < MNA_CH_COUNT; ++ch) {
            uint16_t y = (uint16_t)(27u + ch * 22u);
            uint16_t col = (ch >= 6) ? (ch == 6 ? C_ACID : C_MAGENTA) : ((ch >= 3) ? C_PURPLE : C_CYAN);
            bool sel = (ch == (int)(ui->mixer_cursor % MNA_CH_COUNT));
            bool is_mute = eng->project.mixer_strips[ch].mute;
            bool is_solo = eng->project.mixer_strips[ch].solo;
            uint16_t row_bg = sel ? C_PANEL : C_BG;
            if (sel) {
                mna_gfx_fill_rect(g, 4u, y, 232u, 20u, C_PANEL);
                mna_gfx_draw_rect(g, 3u, y, 234u, 20u, C_TXT);
                mna_gfx_fill_rect(g, 4u, (uint16_t)(y + 1u), 3u, 18u, C_ACID);
            }
            mna_gfx_draw_text(g, 9u, (uint16_t)(y + 6u), k_ch_names[ch], sel ? C_TXT : col, row_bg, 1u);

            /* Volume bar (top) */
            mna_gfx_draw_rect(g, 64u, (uint16_t)(y + 2u), 120u, 9u, sel ? C_TXT : C_MUTED);
            float vnorm = eng->project.mixer_strips[ch].volume / 1.2f;
            if (vnorm < 0.0f) vnorm = 0.0f;
            if (vnorm > 1.0f) vnorm = 1.0f;
            uint16_t vbar = (uint16_t)(vnorm * 116.0f + 0.5f);
            if (vbar > 116u) vbar = 116u;
            mna_gfx_fill_rect(g, 66u, (uint16_t)(y + 4u), 116u, 5u, C_DARKPAD);
            if (vbar > 0u) {
                mna_gfx_fill_rect(g, 66u, (uint16_t)(y + 4u), vbar, 5u, is_mute ? C_MUTED : col);
            }

            /* Live peak level meter (bottom) */
            uint8_t mpx = mixer_peak_to_px(eng->mixer.peak[ch]);
            draw_mixer_meter(g, ch, mpx);
            ui->last_meter_px[ch] = mpx;

            /* Clear M and S badges */
            uint16_t m_bg = is_mute ? C_MAGENTA : C_DARKPAD;
            uint16_t m_fg = is_mute ? C_TXT : C_MUTED;
            mna_gfx_fill_rect(g, 190u, (uint16_t)(y + 3u), 19u, 14u, m_bg);
            mna_gfx_draw_rect(g, 190u, (uint16_t)(y + 3u), 19u, 14u, is_mute ? C_TXT : C_MUTED);
            mna_gfx_draw_text(g, 197u, (uint16_t)(y + 7u), "M", m_fg, m_bg, 1u);

            uint16_t s_bg = is_solo ? C_AMBER : C_DARKPAD;
            uint16_t s_fg = is_solo ? C_BG : C_MUTED;
            mna_gfx_fill_rect(g, 213u, (uint16_t)(y + 3u), 19u, 14u, s_bg);
            mna_gfx_draw_rect(g, 213u, (uint16_t)(y + 3u), 19u, 14u, is_solo ? C_TXT : C_MUTED);
            mna_gfx_draw_text(g, 220u, (uint16_t)(y + 7u), "S", s_fg, s_bg, 1u);
        }
        /* Selected channel readout */
        {
            uint8_t sc_ch = ui->mixer_cursor % MNA_CH_COUNT;
            char sbuf[40];
            snprintf(sbuf, sizeof(sbuf), ">%s VOL:%3d%% M:%s S:%s",
                     k_ch_names[sc_ch],
                     (int)(eng->project.mixer_strips[sc_ch].volume * 100.0f + 0.5f),
                     eng->project.mixer_strips[sc_ch].mute ? "ON " : "OFF",
                     eng->project.mixer_strips[sc_ch].solo ? "ON " : "OFF");
            mna_gfx_fill_rect(g, 4u, 204u, 232u, 14u, C_PANEL);
            mna_gfx_draw_text(g, 8u, 207u, sbuf, C_ACID, C_PANEL, 1u);
        }
        draw_footer_hint(g, "K1:CH K2:VOL K3:MUTE K4:SOLO");
    } else if (ui->page == MNA_PAGE_LENGTH) {
        uint8_t b = eng->project.active_bank % MNA_MAX_BANKS;
        uint8_t p = eng->project.active_pattern % MNA_PATTERNS_PER_BANK;
        const mna_pattern_t *pat = &eng->project.banks[b][p];
        uint8_t sel_t = ui->selected_track % MNA_NUM_TRACKS;

        mna_gfx_draw_text(g, 8u, 30u, "TRACK STEP LENGTH (1-32)", C_CYAN, C_BG, 1u);
        for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
            uint16_t y = (uint16_t)(46u + t * 26u);
            bool sel = (t == sel_t);
            uint16_t col = (t >= 4u) ? (t == 4u ? C_ACID : C_MAGENTA) : C_CYAN;
            uint16_t row_bg = sel ? C_PANEL : C_BG;
            uint8_t len = (pat->tracks[t].length >= 1u && pat->tracks[t].length <= MNA_MAX_STEPS)
                          ? pat->tracks[t].length : 16u;

            if (sel) {
                mna_gfx_fill_rect(g, 4u, y, 232u, 22u, C_PANEL);
                mna_gfx_draw_rect(g, 3u, y, 234u, 22u, C_TXT);
                mna_gfx_fill_rect(g, 4u, (uint16_t)(y + 1u), 3u, 20u, C_ACID);
            }
            mna_gfx_draw_text(g, 10u, (uint16_t)(y + 7u), k_trk_names[t], sel ? C_TXT : col, row_bg, 1u);

            /* 32-step visual length bar (x=66, w=130 -> 4px per step = 128px inside border) */
            mna_gfx_draw_rect(g, 66u, (uint16_t)(y + 5u), 132u, 12u, sel ? C_TXT : C_MUTED);
            mna_gfx_fill_rect(g, 68u, (uint16_t)(y + 7u), 128u, 8u, C_DARKPAD);
            uint16_t fill_w = (uint16_t)(len * 4u);
            if (fill_w > 128u) fill_w = 128u;
            mna_gfx_fill_rect(g, 68u, (uint16_t)(y + 7u), fill_w, 8u, col);
            /* Beat dividers every 4 steps */
            for (uint16_t beat = 4u; beat < 32u; beat += 4u) {
                mna_gfx_fill_rect(g, (uint16_t)(68u + beat * 4u), (uint16_t)(y + 7u), 1u, 8u, C_BG);
            }

            char lbuf[8];
            snprintf(lbuf, sizeof(lbuf), "%2u", (unsigned)len);
            mna_gfx_draw_text(g, 206u, (uint16_t)(y + 7u), lbuf, sel ? C_AMBER : C_TXT, row_bg, 1u);
        }
        {
            char pbuf[36];
            snprintf(pbuf, sizeof(pbuf), "ALL PRESET: %2u STEPS (GLO:DIAG)",
                     (unsigned)k_len_presets[ui->length_preset_idx % 6u]);
            mna_gfx_draw_text(g, 8u, 206u, pbuf, C_AMBER, C_BG, 1u);
        }
        draw_footer_hint(g, "K1:TRK K2:PRE K3:+-1 K4:ALL");
    } else if (ui->page == MNA_PAGE_FX) {
        char buf[40];
        mna_gfx_draw_text(g, 12u, 32u, "SEND FX & MASTER FILTER", C_CYAN, C_BG, 1u);
        snprintf(buf, sizeof(buf), "DJ FILTER: %3d%%", (int)(eng->project.dj_filter * 100.0f));
        mna_gfx_draw_text(g, 12u, 56u, buf, C_CYAN, C_BG, 1u);
        snprintf(buf, sizeof(buf), "DELAY FB:  %3d%%", (int)(eng->project.delay_feedback * 100.0f));
        mna_gfx_draw_text(g, 12u, 80u, buf, C_ACID, C_BG, 1u);
        snprintf(buf, sizeof(buf), "DELAY LVL: %3d%%", (int)(eng->project.delay_return * 100.0f));
        mna_gfx_draw_text(g, 12u, 104u, buf, C_ACID, C_BG, 1u);
        snprintf(buf, sizeof(buf), "REVERB DC: %3d%%", (int)(eng->project.reverb_decay * 100.0f));
        mna_gfx_draw_text(g, 12u, 128u, buf, C_MAGENTA, C_BG, 1u);
        snprintf(buf, sizeof(buf), "REVERB LV: %3d%%", (int)(eng->project.reverb_return * 100.0f));
        mna_gfx_draw_text(g, 12u, 152u, buf, C_MAGENTA, C_BG, 1u);
        draw_footer_hint(g, "K1:DFB K2:DLV K3:RDC K4:RLV");
    } else if (ui->page == MNA_PAGE_SONG) {
        mna_gfx_draw_text(g, 12u, 40u, "SONG CHAIN / BANKS", C_CYAN, C_BG, 1u);
        char buf[40];
        snprintf(buf, sizeof(buf), "BANK:%d PAT:%d", eng->project.active_bank + 1, eng->project.active_pattern + 1);
        mna_gfx_draw_text(g, 12u, 68u, buf, C_ACID, C_BG, 2u);
        snprintf(buf, sizeof(buf), "BPM:%d  SWING:%u%%", (int)eng->project.bpm, (unsigned)eng->project.global_swing);
        mna_gfx_draw_text(g, 12u, 108u, buf, C_TXT, C_BG, 1u);
        draw_footer_hint(g, "K1:PAT K2:BNK K3:BPM K4:SWG");
    } else if (ui->page == MNA_PAGE_GEN) {
        mna_gfx_draw_rect(g, 10u, 30u, 220u, 28u, C_MAGENTA);
        mna_gfx_draw_text(g, 18u, 37u, "ACID GENERATOR", C_CYAN, C_BG, 2u);
        char buf[40];
        snprintf(buf, sizeof(buf), "DENSITY %3d%%", (int)ui->acidgen_cfg.density_pct);
        mna_gfx_draw_text(g, 12u, 72u, buf, C_ACID, C_BG, 1u);
        mna_gfx_draw_rect(g, 100u, 70u, 128u, 12u, C_ACID);
        mna_gfx_fill_rect(g, 102u, 72u, (uint16_t)(ui->acidgen_cfg.density_pct * 124u / 100u), 8u, C_ACID);

        snprintf(buf, sizeof(buf), "ACCENT  %3d%%", (int)ui->acidgen_cfg.accent_pct);
        mna_gfx_draw_text(g, 12u, 100u, buf, C_MAGENTA, C_BG, 1u);
        mna_gfx_draw_rect(g, 100u, 98u, 128u, 12u, C_MAGENTA);
        mna_gfx_fill_rect(g, 102u, 100u, (uint16_t)(ui->acidgen_cfg.accent_pct * 124u / 100u), 8u, C_MAGENTA);

        snprintf(buf, sizeof(buf), "SLIDE   %3d%%", (int)ui->acidgen_cfg.slide_pct);
        mna_gfx_draw_text(g, 12u, 128u, buf, C_CYAN, C_BG, 1u);
        mna_gfx_draw_rect(g, 100u, 126u, 128u, 12u, C_CYAN);
        mna_gfx_fill_rect(g, 102u, 128u, (uint16_t)(ui->acidgen_cfg.slide_pct * 124u / 100u), 8u, C_CYAN);

        snprintf(buf, sizeof(buf), "SCALE: %s (OCT %d)",
                 k_scale_names[ui->acidgen_cfg.scale % MNA_SCALE_COUNT],
                 (int)ui->acidgen_cfg.octave_span);
        mna_gfx_draw_text(g, 12u, 158u, buf, C_PURPLE, C_BG, 1u);
        mna_gfx_fill_rect(g, 10u, 190u, 106u, 20u, C_ACID);
        mna_gfx_draw_text(g, 22u, 196u, "EDIT:MUTATE", C_BG, C_ACID, 1u);
        mna_gfx_fill_rect(g, 124u, 190u, 106u, 20u, C_MAGENTA);
        mna_gfx_draw_text(g, 130u, 196u, "HLD SEQ:GEN", C_TXT, C_MAGENTA, 1u);
        draw_footer_hint(g, "K1:DEN K2:ACC K3:SLD K4:SCL");
    } else if (ui->page == MNA_PAGE_RAND) {
        mna_gfx_draw_text(g, 8u, 27u, "KEY 1-8 SELECT / K2 AMOUNT", C_CYAN, C_BG, 1u);
        for (int ch = 0; ch < MNA_CH_COUNT; ++ch) {
            uint16_t y = (uint16_t)(38u + ch * 19u);
            uint16_t col = (ch >= 6) ? (ch == 6 ? C_ACID : C_MAGENTA) : ((ch >= 3) ? C_PURPLE : C_CYAN);
            bool sel = (ch == (int)ui->rand_cursor);
            if (sel) {
                mna_gfx_draw_rect(g, 4u, (uint16_t)(y - 1u), 232u, 17u, C_TXT);
            }
            mna_gfx_draw_text(g, 8u, (uint16_t)(y + 4u), k_ch_names[ch], sel ? C_TXT : col, C_BG, 1u);
            mna_gfx_draw_rect(g, 74u, (uint16_t)(y + 3u), 104u, 10u, col);
            uint16_t fw = (uint16_t)(ui->rand_mix_pct[ch]);
            if (fw > 100u) fw = 100u;
            mna_gfx_fill_rect(g, 76u, (uint16_t)(y + 5u), fw, 6u, col);
            char pbuf[8];
            snprintf(pbuf, sizeof(pbuf), "%3d%%", (int)ui->rand_mix_pct[ch]);
            mna_gfx_draw_text(g, 184u, (uint16_t)(y + 4u), pbuf, sel ? C_ACID : C_TXT, C_BG, 1u);
        }
        mna_gfx_fill_rect(g, 10u, 196u, 220u, 18u, C_MAGENTA);
        mna_gfx_draw_text(g, 28u, 201u, "ARP / KEY 9: APPLY RAND MIX", C_TXT, C_MAGENTA, 1u);
        draw_footer_hint(g, "K1:CH K2:AMT HLD ARP:VARY");
    } else if (ui->page == MNA_PAGE_GLOBAL) {
        static const char *k_clk_modes[4] = {"INT", "OUT USB", "IN USB", "IN TRS"};
        char gbuf[40];
        mna_gfx_draw_text(g, 8u, 32u, "GLOBAL // MIDI & DIAG", C_CYAN, C_BG, 1u);
        snprintf(gbuf, sizeof(gbuf), "K1 CLK:%s  K2 SWG:%u%%",
                 k_clk_modes[eng->project.midi_clock_mode & 3u],
                 (unsigned)eng->project.global_swing);
        mna_gfx_draw_text(g, 8u, 52u, gbuf, C_ACID, C_BG, 1u);
        snprintf(gbuf, sizeof(gbuf), "MIDI RX:%u TX:%u DRP:%u",
                 (unsigned)eng->midi_rx.rx_msgs,
                 (unsigned)eng->midi_tx_bytes,
                 (unsigned)eng->midi_tx_drops);
        mna_gfx_draw_text(g, 8u, 70u, gbuf, C_TXT, C_BG, 1u);
        draw_footer_hint(g, "K1:CLK K2:SWG K3:BPM GLO:LEN");
    } else if (ui->page == MNA_PAGE_PERF) {
        for (unsigned slot = 0; slot < 4u; ++slot) {
            uint16_t x = (uint16_t)(2u + slot * 60u);
            uint16_t col = slot == ui->perf_slot ? C_CYAN : C_MUTED;
            uint8_t mask = live_mask(eng,slot);
            mna_gfx_fill_rect(g, x, 26u, 58u, 182u, C_PANEL);
            mna_gfx_draw_rect(g, x, 26u, 58u, 182u, col);
            char title[10]; snprintf(title, sizeof(title), "CHAIN%d", (int)slot+1);
            mna_gfx_draw_text(g, x+4u, 29u, title, col, C_PANEL, 1u);
            char tr[9]; unsigned n = 0;
            for (unsigned t = 0; t < sizeof(live_channels); ++t)
                if (mask & (1u << live_channels[t])) tr[n++] = live_names[t][0];
            tr[n] = 0;
            mna_gfx_draw_text(g, x+4u, 39u, n ? tr : "-", C_TXT, C_PANEL, 1u);
            for (unsigned row = 0; row < 5u; ++row) {
                uint16_t y = (uint16_t)(51u + row*25u);
                uint16_t rc = row == ui->perf_row ? C_CYAN : C_MUTED;
                float sum = 0.0f; unsigned num = 0u;
                for (unsigned t = 0; t < MNA_CH_COUNT; ++t)
                    if (mask & (1u << t)) { sum += live_value(eng,t,row); ++num; }
                float v = num ? sum/(float)num : 0.0f;
                if (!(v >= 0.0f)) v = 0.0f;
                if (v > 1.0f) v = 1.0f;
                char val[10]; snprintf(val,sizeof(val),"%s %d",live_rows[row],(int)(v*100.0f));
                mna_gfx_draw_text(g,x+3u,y+2u,val,row==ui->perf_row?C_TXT:C_MUTED,C_PANEL,1u);
                mna_gfx_draw_rect(g,x+3u,y+12u,52u,7u,rc);
                mna_gfx_fill_rect(g,x+5u,y+14u,(uint16_t)(48.0f*v),3u,rc);
            }
            bool solo = (ui->perf_solo & (1u << slot)) != 0u;
            bool mute = (ui->perf_mute & (1u << slot)) != 0u;
            mna_gfx_fill_rect(g,x+2u,177u,54u,13u,solo?C_ACID:C_BG);
            mna_gfx_draw_text(g,x+5u,180u,"SOLO",solo?C_BG:C_TXT,solo?C_ACID:C_BG,1u);
            mna_gfx_fill_rect(g,x+2u,192u,54u,13u,mute?C_MAGENTA:C_BG);
            mna_gfx_draw_text(g,x+5u,195u,"MUTE",mute?C_BG:C_TXT,mute?C_MAGENTA:C_BG,1u);
        }
        mna_gfx_draw_text(g,3u,210u,"K1-4 EDIT / ALG/1-2 ROW / OCT CHN",C_TXT,C_BG,1u);
        mna_gfx_draw_text(g,3u,219u,"9-16 ASSIGN  3-6 MUTE 18-21 SOLO",C_MUTED,C_BG,1u);
        mna_gfx_draw_text(g,3u,228u,"AUTO SAVE ASSIGN: STOP + 2S",C_MUTED,C_BG,1u);
    } else if (ui->page == MNA_PAGE_ABOUT) {
        mna_gfx_draw_text(g, 30u, 30u, "MOONACID V" MNA_VERSION_STRING, C_ACID, C_BG, 2u);
        mna_gfx_draw_text(g, 45u, 50u, MNA_ABOUT_AUTHOR, C_CYAN, C_BG, 1u);
        mna_gfx_draw_text(g, 33u, 62u, MNA_ABOUT_TAGLINE, C_MUTED, C_BG, 1u);
        /* Real ISO/IEC 18004 V3-L QR Code (29x29 + 4 quiet = 33x33 @ scale 4 = 132x132 px) */
        mna_gfx_draw_qr(g, 54u, 74u, 4u, MNA_ABOUT_PROJECT_URL);
        mna_gfx_draw_text(g, 36u, 212u, "AUDIOTECH.PROJETOPRIMATA.COM", C_TXT, C_BG, 1u);
        mna_gfx_draw_text(g, 24u, 224u, "PP.GAMES // PROJETOPRIMATA.COM", C_MAGENTA, C_BG, 1u);
    }

    draw_toast_overlay(g, ui);
    draw_hold_bar(g, ui);
    ui->hold_bar_dirty = false;
    ui->needs_full_redraw = false;
}
