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
    "SPLASH", "STEPS", "VOICE", "MIXER", "FX", "SONG", "GEN", "RAND", "GLOBAL", "ABOUT", "LIVE", "SCOPE"
};

static const char *k_scale_names[MNA_SCALE_COUNT] = {
    "MINOR", "PHRYG", "DORIAN", "MAJOR", "PENTA", "CHROM"
};

static const char *k_ch_names[MNA_CH_COUNT] = {
    "1:DRUMS", "2:KICK", "3:ELSEK", "4:RIDE", "5:CLAP", "6:HATS", "7:ACID A", "8:ACID B"
};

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
    ui->needs_full_redraw = true;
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

void mna_ui_tick(mna_ui_t *ui, uint32_t dt_ms)
{
    if (!ui) return;
    ui->anim_frame++;
    if (ui->page == MNA_PAGE_SPLASH || ui->page == MNA_PAGE_SCREENSAVER) {
        return;
    }
    if (ui->page == MNA_PAGE_PERF) return; /* live page must stay visible */
    ui->idle_ms += dt_ms;
    if (ui->idle_ms >= MNA_SCREENSAVER_TIMEOUT_MS) {
        ui->prev_page = ui->page;
        ui->page = MNA_PAGE_SCREENSAVER;
        ui->needs_full_redraw = true;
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
    if (!down) {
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
        if(eng->seq.motion_rec && eng->seq.playing) {
            unsigned t=(unsigned)ai+4u;
            mna_track_t *trk=&eng->project.banks[eng->project.active_bank%MNA_MAX_BANKS][eng->project.active_pattern%MNA_PATTERNS_PER_BANK].tracks[t];
            unsigned len=trk->length?trk->length:16u; if(len>MNA_MAX_STEPS)len=MNA_MAX_STEPS;
            unsigned idx=(eng->seq.step_idx[t]+len-1u)%len;
            trk->steps[idx].active=1u; trk->steps[idx].note=(uint8_t)(29u+key_id);
            trk->steps[idx].probability=100u; ui->needs_full_redraw=true;
        }
        return;
    }
    if (key_id < 16u) {
        uint8_t b = eng->project.active_bank % MNA_MAX_BANKS;
        uint8_t p = eng->project.active_pattern % MNA_PATTERNS_PER_BANK;
        uint8_t s = (uint8_t)(ui->step_page * 16u + key_id);
        mna_track_t *trk = &eng->project.banks[b][p].tracks[ui->selected_track % MNA_NUM_TRACKS];
        trk->steps[s].active ^= 1u;
        ui->selected_step = s;
        ui->needs_full_redraw = true;
    }
}

void mna_ui_on_button(mna_ui_t *ui, mna_engine_t *eng, uint16_t btn_id, bool down)
{
    if (!ui || !eng || !down) return;
    if (wake_if_screensaver(ui)) return;

    if (ui->page == MNA_PAGE_SPLASH) {
        mna_ui_set_page(ui, MNA_PAGE_STEPS);
        return;
    }

    if (btn_id>=22u && btn_id<=31u) {
        mna_ui_page_t page=MNA_PAGE_STEPS;
        switch(btn_id) {
        case 22: page=ui->page==MNA_PAGE_PERF?MNA_PAGE_FX:MNA_PAGE_PERF; break;
        case 23: page=MNA_PAGE_VOICE; break;
        case 24: page=MNA_PAGE_MIXER; break;
        case 25: page=MNA_PAGE_FX; break;
        case 26: page=MNA_PAGE_GEN; if(ui->page==page){mna_ui_on_button(ui,eng,4u,true);return;} break;
        case 27: page=MNA_PAGE_GLOBAL; break;
        case 28: page=MNA_PAGE_STEPS; break;
        case 29: page=MNA_PAGE_SONG; break;
        case 30: page=MNA_PAGE_RAND; if(ui->page==page){mna_ui_on_button(ui,eng,8u,true);return;} break;
        case 31: page=MNA_PAGE_STEPS; if(ui->page==page) ui->step_page^=1u; break;
        default: break;
        }
        mna_ui_set_page(ui,page); ui->needs_full_redraw=true; return;
    }
    if (btn_id==33u) {
        eng->seq.motion_rec=!eng->seq.motion_rec;
        ui->key_note_mode=eng->seq.motion_rec;
        if(eng->seq.motion_rec) {
            if(ui->selected_track<4u) ui->selected_track=4u;
            mna_ui_set_page(ui,MNA_PAGE_STEPS);
            if(!eng->seq.playing) {
                mna_cmd_t c={.type=MNA_CMD_SEQ_START,.fval=0.0f,.uval=0u};
                mna_engine_post_cmd(eng,&c);
            }
        }
        ui->needs_full_redraw=true; return;
    }
    if (ui->page == MNA_PAGE_PERF && (btn_id == 3u || btn_id == 9u)) {
        ui->perf_slot = (uint8_t)((ui->perf_slot + (btn_id == 3u ? 1u : 3u)) & 3u);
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
            float v = eng->project.mixer_strips[ui->mixer_cursor].volume + (float)delta * 0.08f;
            if (v < 0.0f) v = 0.0f;
            if (v > 1.2f) v = 1.2f;
            eng->project.mixer_strips[ui->mixer_cursor].volume = v;
        } else if (enc_id == 2u) {
            eng->project.mixer_strips[ui->mixer_cursor].mute = (delta < 0);
        } else if (enc_id == 3u) {
            float sc = eng->project.sc_to_acid_a + (float)delta * 0.08f;
            if (sc < 0.0f) sc = 0.0f;
            if (sc > 1.0f) sc = 1.0f;
            eng->project.sc_to_acid_a = sc;
            eng->project.sc_to_acid_b = sc;
            eng->project.sc_to_elsekick = sc;
        }
        mna_cmd_t cmd = { .type = MNA_CMD_SYNC_PROJECT, .fval = 0.0f, .uval = 0u };
        mna_engine_post_cmd(eng, &cmd);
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
        if (enc_id == 0u) {
            eng->project.acid_params[ai].waveform =
                (eng->project.acid_params[ai].waveform == MNA_ACID_WAVE_SAW)
                ? MNA_ACID_WAVE_SQUARE : MNA_ACID_WAVE_SAW;
        } else if (enc_id == 1u) {
            float r = eng->project.acid_params[ai].resonance + (float)delta * 0.075f;
            if (r < 0.0f) r = 0.0f;
            if (r > 1.0f) r = 1.0f;
            eng->project.acid_params[ai].resonance = r;
        } else if (enc_id == 2u) {
            float em = eng->project.acid_params[ai].env_mod + (float)delta * 0.075f;
            if (em < 0.0f) em = 0.0f;
            if (em > 1.0f) em = 1.0f;
            eng->project.acid_params[ai].env_mod = em;
        } else if (enc_id == 3u) {
            float od = eng->project.acid_params[ai].overdrive + (float)delta * 0.08f;
            if (od < 0.0f) od = 0.0f;
            if (od > 1.0f) od = 1.0f;
            eng->project.acid_params[ai].overdrive = od;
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

    uint32_t start = eng->scope_pos;
    uint16_t prev_y = vy + vh / 2u;
    for (uint16_t x = 0u; x < vw - 4u; ++x) {
        uint32_t idx = (start + (x * MNA_SCOPE_LEN) / (vw - 4u)) & (MNA_SCOPE_LEN - 1u);
        float s = eng->scope_buf[idx];
        if (s > 1.0f) s = 1.0f;
        if (s < -1.0f) s = -1.0f;
        int iy = (int)(vy + vh / 2u) - (int)(s * (float)(vh / 2u - 6u));
        uint16_t py = (uint16_t)iy;

        /* Cyan echo trace + Acid Green main trace (Magenta on hot peaks) */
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

void mna_ui_render(mna_ui_t *ui, const mna_engine_t *eng)
{
    if (!ui || !eng || !ui->gfx.fb) return;

    if (ui->page == MNA_PAGE_SCREENSAVER) {
        render_screensaver(ui, eng);
        return;
    }

    if (!ui->needs_full_redraw) return;

    mna_gfx_t *g = &ui->gfx;

    if (ui->page == MNA_PAGE_SPLASH) {
        draw_orbital_moon_bg(g);
        draw_brackets(g, 6u, 6u, MNA_UI_W - 12u, MNA_UI_H - 12u, 16u, C_CYAN);
        /* Crisp dark title ribbon over the moon */
        mna_gfx_fill_rect(g, 24u, 76u, 192u, 42u, C_BG);
        mna_gfx_draw_rect(g, 24u, 76u, 192u, 42u, C_MAGENTA);
        mna_gfx_draw_text(g, 48u, 83u, "MOONACID", C_ACID, C_BG, 3u);
        mna_gfx_draw_text(g, 46u, 126u, "ORBITAL ACID OS V1.0", C_CYAN, C_BG, 1u);
        mna_gfx_fill_rect(g, 36u, 154u, 168u, 18u, C_MAGENTA);
        mna_gfx_draw_text(g, 44u, 160u, "PRESS ANY KEY TO START", C_TXT, C_MAGENTA, 1u);
        mna_gfx_draw_text(g, 45u, 214u, MNA_ABOUT_AUTHOR, C_CYAN, C_BG, 1u);
        ui->needs_full_redraw = false;
        return;
    }

    draw_space_bg(g);

    /* Cyber-Space Header bar */
    mna_gfx_fill_rect(g, 0u, 0u, MNA_UI_W, 24u, C_HDR);
    mna_gfx_fill_rect(g, 0u, 23u, MNA_UI_W, 2u, C_CYAN);
    mna_gfx_draw_text(g, 8u, 8u, k_page_names[ui->page], C_CYAN, C_HDR, 1u);
    char hdr_r[32];
    snprintf(hdr_r, sizeof(hdr_r), "%s BPM:%d", eng->seq.playing ? "PLAY" : "STOP", (int)eng->project.bpm);
    uint16_t badge_bg = eng->seq.playing ? C_ACID : C_MAGENTA;
    uint16_t badge_fg = eng->seq.playing ? C_BG : C_TXT;
    mna_gfx_fill_rect(g, 126u, 4u, 108u, 16u, badge_bg);
    mna_gfx_draw_text(g, 132u, 8u, hdr_r, badge_fg, badge_bg, 1u);

    if (ui->page == MNA_PAGE_STEPS) {
        uint8_t b = eng->project.active_bank % MNA_MAX_BANKS;
        uint8_t p = eng->project.active_pattern % MNA_PATTERNS_PER_BANK;
        const mna_track_t *trk = &eng->project.banks[b][p].tracks[ui->selected_track % MNA_NUM_TRACKS];
        int ch = mna_track_to_channel((int)ui->selected_track);
        mna_gfx_draw_text(g, 10u, 32u, ch >= 0 ? k_ch_names[ch] : "TRACK", C_ACID, C_BG, 2u);

        for (uint16_t i = 0; i < 16u; ++i) {
            uint16_t gx = (uint16_t)(10u + (i % 8u) * 28u);
            uint16_t gy = (uint16_t)(60u + (i / 8u) * 38u);
            const mna_step_t *st = &trk->steps[ui->step_page * 16u + i];
            uint16_t border = st->active ? (st->accent ? C_MAGENTA : C_ACID) : C_MUTED;
            mna_gfx_fill_rect(g, gx, gy, 24u, 30u, C_PANEL);
            mna_gfx_draw_rect(g, gx, gy, 24u, 30u, border);
            if (st->active) {
                mna_gfx_fill_rect(g, (uint16_t)(gx + 3u), (uint16_t)(gy + 3u), 18u, 8u, border);
            }
            if (st->slide) {
                mna_gfx_fill_rect(g, (uint16_t)(gx + 3u), (uint16_t)(gy + 22u), 18u, 4u, C_CYAN);
            }
            if (ui->selected_step == ui->step_page * 16u + i) {
                mna_gfx_draw_rect(g, (uint16_t)(gx - 1u), (uint16_t)(gy - 1u), 26u, 32u, C_TXT);
            }
        }
        mna_gfx_draw_rect(g, 8u, 148u, 224u, 78u, C_CYAN);
        mna_gfx_draw_text(g, 14u, 156u, "EDIT:GEN  ARP:RAND  SEL:VOX", C_TXT, C_BG, 1u);
        mna_gfx_draw_text(g, 14u, 176u, "K5:CUTOFF K6:DJFLT K7:PAGE", C_CYAN, C_BG, 1u);
        mna_gfx_draw_text(g, 14u, 198u, "FX:LIVE  PLAY:RUN  REC:NOTE", C_PURPLE, C_BG, 1u);
    } else if (ui->page == MNA_PAGE_VOICE) {
        if (ui->selected_track >= 4u) {
            int ai = ui->selected_track - 4;
            char buf[40];
            mna_gfx_draw_text(g, 10u, 32u, ai == 0 ? "VOICE // ACID A" : "VOICE // ACID B", C_CYAN, C_BG, 1u);
            mna_gfx_fill_rect(g, 12u, 48u, 216u, 68u, C_PANEL);
            mna_gfx_draw_rect(g, 12u, 48u, 216u, 68u, C_CYAN);
            float cut_norm = (logf(eng->project.acid_params[ai].cutoff_hz / 40.0f)) / logf(300.0f);
            if (cut_norm < 0.1f) cut_norm = 0.1f;
            if (cut_norm > 0.85f) cut_norm = 0.85f;
            float res = eng->project.acid_params[ai].resonance;
            for (uint16_t x = 16u; x < 222u; ++x) {
                float t = (float)(x - 16u) / 206.0f;
                float pk = (res * 26.0f) * expf(-((t - cut_norm) * (t - cut_norm)) / 0.004f);
                float roll = (t < cut_norm) ? 0.0f : (t - cut_norm) * 95.0f;
                int fy = 82 - (int)pk + (int)roll;
                if (fy < 52) fy = 52;
                if (fy > 112) fy = 112;
                mna_gfx_fill_rect(g, x, (uint16_t)fy, 2u, 2u, C_ACID);
            }
            snprintf(buf, sizeof(buf), "CUT:%dHZ  WAVE:%s",
                     (int)eng->project.acid_params[ai].cutoff_hz,
                     eng->project.acid_params[ai].waveform == MNA_ACID_WAVE_SQUARE ? "SQR" : "SAW");
            mna_gfx_draw_text(g, 14u, 126u, buf, C_CYAN, C_BG, 1u);
            snprintf(buf, sizeof(buf), "RES:%d%%  ENV:%d%%  OD:%d%%",
                     (int)(res * 100.0f),
                     (int)(eng->project.acid_params[ai].env_mod * 100.0f),
                     (int)(eng->project.acid_params[ai].overdrive * 100.0f));
            mna_gfx_draw_text(g, 14u, 146u, buf, C_MAGENTA, C_BG, 1u);
            mna_gfx_draw_text(g, 14u, 174u, "K1 / SEL: SWITCH SAW/SQR", C_ACID, C_BG, 1u);
            mna_gfx_draw_text(g, 14u, 194u, eng->project.acid_params[ai].filter_18db ? "FILTER: 18DB DIODE" : "FILTER: 24DB DIODE", C_MUTED, C_BG, 1u);
        } else {
            const char *st_str = "808-STYLE";
            if (ui->selected_track == 0u && eng->project.kick_params.style == MNA_STYLE_909) st_str = "909-STYLE";
            if (ui->selected_track == 1u && eng->project.ride_params.style == MNA_STYLE_909) st_str = "909-STYLE";
            if (ui->selected_track == 2u && eng->project.clap_params.style == MNA_STYLE_909) st_str = "909-STYLE";
            if (ui->selected_track == 3u && eng->project.hihats_params.style == MNA_STYLE_909) st_str = "909-STYLE";
            mna_gfx_draw_text(g, 12u, 40u, "DRUM VOICE SYNTH", C_CYAN, C_BG, 1u);
            mna_gfx_draw_rect(g, 12u, 60u, 216u, 52u, C_MAGENTA);
            mna_gfx_draw_text(g, 24u, 76u, st_str, C_ACID, C_BG, 2u);
        }
    } else if (ui->page == MNA_PAGE_MIXER) {
        for (int ch = 0; ch < MNA_CH_COUNT; ++ch) {
            uint16_t y = (uint16_t)(28u + ch * 23u);
            uint16_t col = (ch >= 6) ? (ch == 6 ? C_ACID : C_MAGENTA) : ((ch >= 3) ? C_PURPLE : C_CYAN);
            bool sel = (ch == (int)ui->mixer_cursor);
            uint16_t row_bg = sel ? C_PANEL : C_BG;
            if (sel) {
                mna_gfx_fill_rect(g, 4u, y, 232u, 20u, C_PANEL);
                mna_gfx_draw_rect(g, 3u, y, 234u, 20u, C_TXT);
                mna_gfx_fill_rect(g, 4u, (uint16_t)(y + 1u), 3u, 18u, C_ACID);
            }
            mna_gfx_draw_text(g, 10u, (uint16_t)(y + 6u), k_ch_names[ch], sel ? C_TXT : col, row_bg, 1u);
            mna_gfx_draw_rect(g, 76u, (uint16_t)(y + 4u), 124u, 12u, sel ? C_TXT : C_MUTED);
            uint16_t bar = (uint16_t)(eng->project.mixer_strips[ch].volume * 100.0f);
            if (bar > 120u) bar = 120u;
            mna_gfx_fill_rect(g, 78u, (uint16_t)(y + 6u), bar, 8u, eng->project.mixer_strips[ch].mute ? C_AMBER : col);
            if (eng->project.mixer_strips[ch].mute) {
                mna_gfx_draw_text(g, 206u, (uint16_t)(y + 6u), "MUT", C_AMBER, row_bg, 1u);
            } else if (ch == 2 || ch == 6 || ch == 7) {
                mna_gfx_draw_text(g, 206u, (uint16_t)(y + 6u), "SC", C_AMBER, row_bg, 1u);
            }
        }
        /* Active channel detail bar */
        {
            uint8_t sc_ch = ui->mixer_cursor % MNA_CH_COUNT;
            char sbuf[40];
            snprintf(sbuf, sizeof(sbuf), ">%s V:%3d%% %s SC:%2d%%",
                     k_ch_names[sc_ch],
                     (int)(eng->project.mixer_strips[sc_ch].volume * 100.0f + 0.5f),
                     eng->project.mixer_strips[sc_ch].mute ? "MUTE" : "ON  ",
                     (int)(eng->project.sc_to_acid_a * 100.0f + 0.5f));
            mna_gfx_fill_rect(g, 4u, 216u, 232u, 18u, C_PANEL);
            mna_gfx_draw_rect(g, 4u, 216u, 232u, 18u, C_CYAN);
            mna_gfx_draw_text(g, 8u, 221u, sbuf, C_ACID, C_PANEL, 1u);
        }
    } else if (ui->page == MNA_PAGE_FX) {
        char buf[40];
        snprintf(buf, sizeof(buf), "DJ FILTER: %d%%", (int)(eng->project.dj_filter * 100.0f));
        mna_gfx_draw_text(g, 12u, 44u, buf, C_CYAN, C_BG, 1u);
        snprintf(buf, sizeof(buf), "DELAY FB:  %d%%", (int)(eng->project.delay_feedback * 100.0f));
        mna_gfx_draw_text(g, 12u, 68u, buf, C_ACID, C_BG, 1u);
        snprintf(buf, sizeof(buf), "REVERB:    %d%%", (int)(eng->project.reverb_return * 100.0f));
        mna_gfx_draw_text(g, 12u, 92u, buf, C_MAGENTA, C_BG, 1u);
    } else if (ui->page == MNA_PAGE_SONG) {
        mna_gfx_draw_text(g, 12u, 40u, "SONG CHAIN / BANKS", C_CYAN, C_BG, 1u);
        char buf[40];
        snprintf(buf, sizeof(buf), "BANK:%d PAT:%d", eng->project.active_bank + 1, eng->project.active_pattern + 1);
        mna_gfx_draw_text(g, 12u, 68u, buf, C_ACID, C_BG, 2u);
    } else if (ui->page == MNA_PAGE_GEN) {
        mna_gfx_draw_rect(g, 10u, 32u, 220u, 30u, C_MAGENTA);
        mna_gfx_draw_text(g, 18u, 40u, "ACID GENERATOR", C_CYAN, C_BG, 2u);
        char buf[40];
        snprintf(buf, sizeof(buf), "DENSITY %3d%%", (int)ui->acidgen_cfg.density_pct);
        mna_gfx_draw_text(g, 12u, 76u, buf, C_ACID, C_BG, 1u);
        mna_gfx_draw_rect(g, 100u, 74u, 128u, 12u, C_ACID);
        mna_gfx_fill_rect(g, 102u, 76u, (uint16_t)(ui->acidgen_cfg.density_pct * 124u / 100u), 8u, C_ACID);

        snprintf(buf, sizeof(buf), "ACCENT  %3d%%", (int)ui->acidgen_cfg.accent_pct);
        mna_gfx_draw_text(g, 12u, 104u, buf, C_MAGENTA, C_BG, 1u);
        mna_gfx_draw_rect(g, 100u, 102u, 128u, 12u, C_MAGENTA);
        mna_gfx_fill_rect(g, 102u, 104u, (uint16_t)(ui->acidgen_cfg.accent_pct * 124u / 100u), 8u, C_MAGENTA);

        snprintf(buf, sizeof(buf), "SLIDE   %3d%%", (int)ui->acidgen_cfg.slide_pct);
        mna_gfx_draw_text(g, 12u, 132u, buf, C_CYAN, C_BG, 1u);
        mna_gfx_draw_rect(g, 100u, 130u, 128u, 12u, C_CYAN);
        mna_gfx_fill_rect(g, 102u, 132u, (uint16_t)(ui->acidgen_cfg.slide_pct * 124u / 100u), 8u, C_CYAN);

        snprintf(buf, sizeof(buf), "SCALE: %s (OCT %d)",
                 k_scale_names[ui->acidgen_cfg.scale % MNA_SCALE_COUNT],
                 (int)ui->acidgen_cfg.octave_span);
        mna_gfx_draw_text(g, 12u, 166u, buf, C_PURPLE, C_BG, 1u);
        mna_gfx_fill_rect(g, 10u, 206u, 106u, 20u, C_ACID);
        mna_gfx_draw_text(g, 22u, 212u, "MUTATE", C_BG, C_ACID, 1u);
        mna_gfx_fill_rect(g, 124u, 206u, 106u, 20u, C_MAGENTA);
        mna_gfx_draw_text(g, 132u, 212u, "GENERATE", C_TXT, C_MAGENTA, 1u);
    } else if (ui->page == MNA_PAGE_RAND) {
        mna_gfx_draw_text(g, 8u, 28u, "KEY 1-8 SELECT / P2 AMOUNT", C_CYAN, C_BG, 1u);
        for (int ch = 0; ch < MNA_CH_COUNT; ++ch) {
            uint16_t y = (uint16_t)(42u + ch * 21u);
            uint16_t col = (ch >= 6) ? (ch == 6 ? C_ACID : C_MAGENTA) : ((ch >= 3) ? C_PURPLE : C_CYAN);
            bool sel = (ch == (int)ui->rand_cursor);
            if (sel) {
                mna_gfx_draw_rect(g, 4u, (uint16_t)(y - 1u), 232u, 18u, C_TXT);
            }
            mna_gfx_draw_text(g, 8u, (uint16_t)(y + 4u), k_ch_names[ch], sel ? C_TXT : col, C_BG, 1u);
            mna_gfx_draw_rect(g, 74u, (uint16_t)(y + 3u), 104u, 11u, col);
            uint16_t fw = (uint16_t)(ui->rand_mix_pct[ch]);
            if (fw > 100u) fw = 100u;
            mna_gfx_fill_rect(g, 76u, (uint16_t)(y + 5u), fw, 7u, col);
            char pbuf[8];
            snprintf(pbuf, sizeof(pbuf), "%3d%%", (int)ui->rand_mix_pct[ch]);
            mna_gfx_draw_text(g, 184u, (uint16_t)(y + 4u), pbuf, sel ? C_ACID : C_TXT, C_BG, 1u);
        }
        mna_gfx_fill_rect(g, 10u, 214u, 220u, 18u, C_MAGENTA);
        mna_gfx_draw_text(g, 42u, 219u, "KEY 9: APPLY RAND MIX", C_TXT, C_MAGENTA, 1u);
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
        mna_gfx_draw_text(g,3u,211u,"K1-4 EDIT | K5/1-2 ROW | OCT CHAIN",C_TXT,C_BG,1u);
        mna_gfx_draw_text(g,3u,222u,"9-16 ASSIGN  3-6 MUTE 18-21 SOLO",C_MUTED,C_BG,1u);
        mna_gfx_draw_text(g,3u,232u,"AUTO SAVE ASSIGN: STOP + 2S",C_MUTED,C_BG,1u);
    } else if (ui->page == MNA_PAGE_ABOUT) {
        mna_gfx_draw_text(g, 30u, 30u, "MOONACID V" MNA_VERSION_STRING, C_ACID, C_BG, 2u);
        mna_gfx_draw_text(g, 45u, 50u, MNA_ABOUT_AUTHOR, C_CYAN, C_BG, 1u);
        mna_gfx_draw_text(g, 33u, 62u, MNA_ABOUT_TAGLINE, C_MUTED, C_BG, 1u);
        /* Real ISO/IEC 18004 V3-L QR Code (29x29 + 4 quiet = 33x33 @ scale 4 = 132x132 px) */
        mna_gfx_draw_qr(g, 54u, 74u, 4u, MNA_ABOUT_PROJECT_URL);
        mna_gfx_draw_text(g, 36u, 212u, "AUDIOTECH.PROJETOPRIMATA.COM", C_TXT, C_BG, 1u);
        mna_gfx_draw_text(g, 24u, 224u, "PP.GAMES // PROJETOPRIMATA.COM", C_MAGENTA, C_BG, 1u);
    }

    ui->needs_full_redraw = false;
}
