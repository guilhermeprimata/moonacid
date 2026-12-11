#include "mna/ui.h"
#include "about_links.h"
#include <stdio.h>
#include <string.h>

#define C_BG      0x0841u
#define C_HDR     0x10A2u
#define C_ACID    0x07E0u
#define C_WARN    0xFD20u
#define C_TXT     0xFFFFu
#define C_MUTED   0x8410u
#define C_ACCENT  0xF81Fu
#define C_STEP_ON 0x07FFu

static const char *k_page_names[MNA_PAGE_COUNT] = {
    "SPLASH", "STEPS", "VOICE", "MIXER", "FX", "SONG", "GEN", "GLOBAL", "ABOUT"
};

static const char *k_scale_names[MNA_SCALE_COUNT] = {
    "MINOR", "PHRYG", "DORIAN", "MAJOR", "PENTA", "CHROM"
};

static const char *k_ch_names[MNA_CH_COUNT] = {
    "1:DRUMS", "2:KICK", "3:ELSEK", "4:RIDE", "5:CLAP", "6:HATS", "7:ACID A", "8:ACID B"
};

void mna_ui_init(mna_ui_t *ui, uint16_t *fb)
{
    if (!ui) return;
    memset(ui, 0, sizeof(*ui));
    mna_gfx_init(&ui->gfx, fb);
    ui->page = MNA_PAGE_SPLASH;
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
}

void mna_ui_set_page(mna_ui_t *ui, mna_ui_page_t page)
{
    if (!ui || page >= MNA_PAGE_COUNT) return;
    if (ui->page != page) {
        ui->page = page;
        ui->needs_full_redraw = true;
    }
}

void mna_ui_on_key(mna_ui_t *ui, mna_engine_t *eng, uint16_t key_id, bool down)
{
    if (!ui || !eng || !down) return;
    if (ui->page == MNA_PAGE_SPLASH) {
        mna_ui_set_page(ui, MNA_PAGE_STEPS);
        return;
    }
    if (key_id < 16u) {
        if (ui->key_note_mode) {
            /* Play live note on ACID A or B */
            int ai = (ui->selected_track == 5u) ? 1 : 0;
            mna_acid_note_on(&eng->acid[ai], (uint8_t)(36u + key_id), false, false);
        } else {
            uint8_t b = eng->project.active_bank % MNA_MAX_BANKS;
            uint8_t p = eng->project.active_pattern % MNA_PATTERNS_PER_BANK;
            uint8_t s = (uint8_t)(ui->step_page * 16u + key_id);
            mna_track_t *trk = &eng->project.banks[b][p].tracks[ui->selected_track % MNA_NUM_TRACKS];
            trk->steps[s].active ^= 1u;
            ui->selected_step = s;
            ui->needs_full_redraw = true;
        }
    }
}

void mna_ui_on_button(mna_ui_t *ui, mna_engine_t *eng, uint16_t btn_id, bool down)
{
    if (!ui || !eng || !down) return;
    if (ui->page == MNA_PAGE_SPLASH) {
        mna_ui_set_page(ui, MNA_PAGE_STEPS);
        return;
    }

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
        mna_ui_set_page(ui, (mna_ui_page_t)(((int)ui->page + 1) % MNA_PAGE_COUNT));
        if (ui->page == MNA_PAGE_SPLASH) mna_ui_set_page(ui, MNA_PAGE_STEPS);
        break;
    case 2: /* Prev Page */
        if (ui->page <= MNA_PAGE_STEPS) mna_ui_set_page(ui, MNA_PAGE_ABOUT);
        else mna_ui_set_page(ui, (mna_ui_page_t)(ui->page - 1));
        break;
    case 3: /* Next Track */
        ui->selected_track = (uint8_t)((ui->selected_track + 1u) % MNA_NUM_TRACKS);
        ui->needs_full_redraw = true;
        break;
    case 4: /* Mutate Acid (uses controlled dosage from acidgen_cfg) */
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
    default:
        break;
    }
}

void mna_ui_on_encoder(mna_ui_t *ui, mna_engine_t *eng, uint16_t enc_id, int16_t delta)
{
    if (!ui || !eng || delta == 0) return;

    /* Dedicated performance encoders approved after F0:
     * Enc 4 -> Active ACID Cutoff; Enc 5 -> Master DJ Filter; Enc 6 -> Page/Cursor */
    if (enc_id == 4u) {
        int ai = (ui->selected_track == 5u) ? 1 : 0;
        float c = eng->project.acid_params[ai].cutoff_hz * (delta > 0 ? 1.06f : 0.94f);
        if (c < 40.0f) c = 40.0f;
        if (c > 12000.0f) c = 12000.0f;
        eng->project.acid_params[ai].cutoff_hz = c;
        mna_cmd_t cmd = { .type = MNA_CMD_SYNC_PROJECT, .fval = 0.0f, .uval = 0u };
        mna_engine_post_cmd(eng, &cmd);
        ui->needs_full_redraw = true;
        return;
    }
    if (enc_id == 5u) {
        float dj = eng->project.dj_filter + (float)delta * 0.03f;
        if (dj < 0.0f) dj = 0.0f;
        if (dj > 1.0f) dj = 1.0f;
        eng->project.dj_filter = dj;
        mna_cmd_t cmd = { .type = MNA_CMD_SYNC_PROJECT, .fval = 0.0f, .uval = 0u };
        mna_engine_post_cmd(eng, &cmd);
        ui->needs_full_redraw = true;
        return;
    }
    if (enc_id == 6u) {
        int np = ((int)ui->page + (delta > 0 ? 1 : -1));
        if (np < (int)MNA_PAGE_STEPS) np = (int)MNA_PAGE_ABOUT;
        if (np >= (int)MNA_PAGE_COUNT) np = (int)MNA_PAGE_STEPS;
        mna_ui_set_page(ui, (mna_ui_page_t)np);
        return;
    }

    if (ui->page == MNA_PAGE_MIXER && enc_id == 0u) {
        float v = eng->project.mixer_strips[ui->mixer_cursor].volume + (float)delta * 0.04f;
        if (v < 0.0f) v = 0.0f;
        if (v > 1.2f) v = 1.2f;
        eng->project.mixer_strips[ui->mixer_cursor].volume = v;
        mna_cmd_t cmd = { .type = MNA_CMD_SYNC_PROJECT, .fval = 0.0f, .uval = 0u };
        mna_engine_post_cmd(eng, &cmd);
        ui->needs_full_redraw = true;
    } else if (ui->page == MNA_PAGE_GEN) {
        int step5 = (delta > 0) ? 5 : -5;
        if (enc_id == 0u) {
            int v = (int)ui->acidgen_cfg.density_pct + step5;
            ui->acidgen_cfg.density_pct = (uint8_t)(v < 10 ? 10 : (v > 100 ? 100 : v));
        } else if (enc_id == 1u) {
            int v = (int)ui->acidgen_cfg.accent_pct + step5;
            ui->acidgen_cfg.accent_pct = (uint8_t)(v < 0 ? 0 : (v > 100 ? 100 : v));
        } else if (enc_id == 2u) {
            int v = (int)ui->acidgen_cfg.slide_pct + step5;
            ui->acidgen_cfg.slide_pct = (uint8_t)(v < 0 ? 0 : (v > 100 ? 100 : v));
        } else if (enc_id == 3u) {
            int sc = ((int)ui->acidgen_cfg.scale + (delta > 0 ? 1 : -1)) % (int)MNA_SCALE_COUNT;
            if (sc < 0) sc += (int)MNA_SCALE_COUNT;
            ui->acidgen_cfg.scale = (mna_scale_t)sc;
        }
        ui->needs_full_redraw = true;
    }
}

void mna_ui_render(mna_ui_t *ui, const mna_engine_t *eng)
{
    if (!ui || !eng || !ui->gfx.fb) return;
    if (!ui->needs_full_redraw) return;

    mna_gfx_t *g = &ui->gfx;
    mna_gfx_fill_rect(g, 0u, 0u, MNA_UI_W, MNA_UI_H, C_BG);

    if (ui->page == MNA_PAGE_SPLASH) {
        mna_gfx_fill_rect(g, 20u, 70u, 200u, 60u, C_HDR);
        mna_gfx_draw_rect(g, 20u, 70u, 200u, 60u, C_ACID);
        mna_gfx_draw_text(g, 48u, 86u, "MOONACID", C_ACID, C_HDR, 3u);
        mna_gfx_draw_text(g, 52u, 145u, "ACID GROOVEBOX V1.0", C_TXT, C_BG, 1u);
        mna_gfx_draw_text(g, 44u, 165u, "PRESS ANY KEY TO START", C_MUTED, C_BG, 1u);
        ui->needs_full_redraw = false;
        return;
    }

    /* Header bar */
    mna_gfx_fill_rect(g, 0u, 0u, MNA_UI_W, 24u, C_HDR);
    mna_gfx_draw_text(g, 6u, 8u, k_page_names[ui->page], C_ACID, C_HDR, 1u);
    char hdr_r[32];
    snprintf(hdr_r, sizeof(hdr_r), "%s BPM:%d", eng->seq.playing ? "PLAY" : "STOP", (int)eng->project.bpm);
    mna_gfx_draw_text(g, 110u, 8u, hdr_r, eng->seq.playing ? C_ACID : C_WARN, C_HDR, 1u);

    if (ui->page == MNA_PAGE_STEPS) {
        uint8_t b = eng->project.active_bank % MNA_MAX_BANKS;
        uint8_t p = eng->project.active_pattern % MNA_PATTERNS_PER_BANK;
        const mna_track_t *trk = &eng->project.banks[b][p].tracks[ui->selected_track % MNA_NUM_TRACKS];
        int ch = mna_track_to_channel((int)ui->selected_track);
        mna_gfx_draw_text(g, 8u, 32u, ch >= 0 ? k_ch_names[ch] : "TRACK", C_TXT, C_BG, 2u);

        for (uint16_t i = 0; i < 16u; ++i) {
            uint16_t gx = (uint16_t)(12u + (i % 8u) * 28u);
            uint16_t gy = (uint16_t)(64u + (i / 8u) * 34u);
            const mna_step_t *st = &trk->steps[ui->step_page * 16u + i];
            uint16_t col = st->active ? (st->accent ? C_ACCENT : C_STEP_ON) : 0x2104u;
            mna_gfx_fill_rect(g, gx, gy, 24u, 26u, col);
            if (ui->selected_step == ui->step_page * 16u + i) {
                mna_gfx_draw_rect(g, gx, gy, 24u, 26u, C_TXT);
            }
        }
    } else if (ui->page == MNA_PAGE_VOICE) {
        if (ui->selected_track >= 4u) {
            int ai = ui->selected_track - 4;
            char buf[40];
            mna_gfx_draw_text(g, 8u, 34u, ai == 0 ? "ACID A" : "ACID B", C_ACID, C_BG, 2u);
            snprintf(buf, sizeof(buf), "CUTOFF:%d HZ", (int)eng->project.acid_params[ai].cutoff_hz);
            mna_gfx_draw_text(g, 8u, 64u, buf, C_TXT, C_BG, 1u);
            snprintf(buf, sizeof(buf), "RESO:%d%%  OD:%d%%",
                     (int)(eng->project.acid_params[ai].resonance * 100.0f),
                     (int)(eng->project.acid_params[ai].overdrive * 100.0f));
            mna_gfx_draw_text(g, 8u, 82u, buf, C_TXT, C_BG, 1u);
        } else {
            const char *st_str = "808-STYLE";
            if (ui->selected_track == 0u && eng->project.kick_params.style == MNA_STYLE_909) st_str = "909-STYLE";
            if (ui->selected_track == 1u && eng->project.ride_params.style == MNA_STYLE_909) st_str = "909-STYLE";
            if (ui->selected_track == 2u && eng->project.clap_params.style == MNA_STYLE_909) st_str = "909-STYLE";
            if (ui->selected_track == 3u && eng->project.hihats_params.style == MNA_STYLE_909) st_str = "909-STYLE";
            mna_gfx_draw_text(g, 8u, 34u, "DRUM VOICE", C_ACID, C_BG, 2u);
            mna_gfx_draw_text(g, 8u, 64u, st_str, C_TXT, C_BG, 2u);
        }
    } else if (ui->page == MNA_PAGE_MIXER) {
        for (int ch = 0; ch < MNA_CH_COUNT; ++ch) {
            uint16_t y = (uint16_t)(32u + ch * 24u);
            uint16_t fg = (ch == (int)ui->mixer_cursor) ? C_ACID : C_TXT;
            mna_gfx_draw_text(g, 8u, y + 4u, k_ch_names[ch], fg, C_BG, 1u);
            uint16_t bar = (uint16_t)(eng->project.mixer_strips[ch].volume * 100.0f);
            if (bar > 120u) bar = 120u;
            mna_gfx_fill_rect(g, 96u, y + 4u, bar, 10u, eng->project.mixer_strips[ch].mute ? C_WARN : C_ACID);
        }
    } else if (ui->page == MNA_PAGE_FX) {
        char buf[40];
        snprintf(buf, sizeof(buf), "DJ FILTER: %d%%", (int)(eng->project.dj_filter * 100.0f));
        mna_gfx_draw_text(g, 8u, 40u, buf, C_TXT, C_BG, 1u);
        snprintf(buf, sizeof(buf), "DELAY FB:  %d%%", (int)(eng->project.delay_feedback * 100.0f));
        mna_gfx_draw_text(g, 8u, 60u, buf, C_TXT, C_BG, 1u);
        snprintf(buf, sizeof(buf), "REVERB:    %d%%", (int)(eng->project.reverb_return * 100.0f));
        mna_gfx_draw_text(g, 8u, 80u, buf, C_TXT, C_BG, 1u);
    } else if (ui->page == MNA_PAGE_SONG) {
        mna_gfx_draw_text(g, 8u, 40u, "SONG CHAIN / BANKS", C_ACID, C_BG, 1u);
        char buf[40];
        snprintf(buf, sizeof(buf), "BANK:%d PAT:%d", eng->project.active_bank + 1, eng->project.active_pattern + 1);
        mna_gfx_draw_text(g, 8u, 64u, buf, C_TXT, C_BG, 2u);
    } else if (ui->page == MNA_PAGE_GEN) {
        mna_gfx_draw_text(g, 8u, 32u, "ACID GENERATOR", C_ACID, C_BG, 2u);
        char buf[40];
        snprintf(buf, sizeof(buf), "DENSITY: %3d%%", (int)ui->acidgen_cfg.density_pct);
        mna_gfx_draw_text(g, 8u, 64u, buf, C_TXT, C_BG, 1u);
        snprintf(buf, sizeof(buf), "ACCENT:  %3d%%", (int)ui->acidgen_cfg.accent_pct);
        mna_gfx_draw_text(g, 8u, 84u, buf, C_ACCENT, C_BG, 1u);
        snprintf(buf, sizeof(buf), "SLIDE:   %3d%%", (int)ui->acidgen_cfg.slide_pct);
        mna_gfx_draw_text(g, 8u, 104u, buf, C_STEP_ON, C_BG, 1u);
        snprintf(buf, sizeof(buf), "SCALE:   %s (OCT %d)",
                 k_scale_names[ui->acidgen_cfg.scale % MNA_SCALE_COUNT],
                 (int)ui->acidgen_cfg.octave_span);
        mna_gfx_draw_text(g, 8u, 124u, buf, C_TXT, C_BG, 1u);
        mna_gfx_draw_text(g, 8u, 160u, "BTN4:MUTATE  BTN6:NEW", C_WARN, C_BG, 1u);
    } else if (ui->page == MNA_PAGE_GLOBAL) {
        mna_gfx_draw_text(g, 8u, 40u, "GLOBAL & MIDI CLOCK", C_ACID, C_BG, 1u);
        mna_gfx_draw_text(g, 8u, 64u, "X0X-STYLE SEQUENCER", C_TXT, C_BG, 1u);
    } else if (ui->page == MNA_PAGE_ABOUT) {
        mna_gfx_draw_text(g, 8u, 32u, "MOONACID V" MNA_VERSION_STRING, C_ACID, C_BG, 2u);
        mna_gfx_draw_text(g, 8u, 56u, MNA_ABOUT_TAGLINE, C_TXT, C_BG, 1u);
        mna_gfx_draw_text(g, 8u, 72u, MNA_ABOUT_AUTHOR, C_MUTED, C_BG, 1u);
        mna_gfx_draw_qr(g, 76u, 96u, 4u, MNA_ABOUT_PROJECT_URL);
    }

    ui->needs_full_redraw = false;
}
