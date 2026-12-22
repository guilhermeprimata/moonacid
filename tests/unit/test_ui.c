#include "../../platform/fm1/include/fm1_master_gain.h"
#include "mna_test.h"
#include "mna/ui.h"
#include "mna_hal.h"
#include <math.h>
#include <string.h>

MNA_TEST(test_ui_dirty_rects_and_navigation)
{
    mna_engine_t eng;
    mna_engine_init(&eng, MNA_DEFAULT_SAMPLE_RATE);

    mna_ui_t ui;
    uint16_t *fb = mna_hal_display_framebuffer();
    mna_ui_init(&ui, fb);

    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_SPLASH);
    mna_ui_render(&ui, &eng);
    MNA_ASSERT_TRUE(ui.gfx.dirty);

    mna_gfx_clear_dirty(&ui.gfx);
    MNA_ASSERT_FALSE(ui.gfx.dirty);

    /* Calling render again without state changes must NOT dirty the framebuffer */
    mna_ui_render(&ui, &eng);
    MNA_ASSERT_FALSE(ui.gfx.dirty);

    /* Any key dismisses SPLASH -> STEPS */
    mna_ui_on_key(&ui, &eng, 0u, true);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_STEPS);
    mna_ui_render(&ui, &eng);
    MNA_ASSERT_TRUE(ui.gfx.dirty);
    mna_gfx_clear_dirty(&ui.gfx);

    /* Toggle step 3 on ACID A via white key 3 (raw chromatic key 6 = B3) */
    uint8_t prev = eng.project.banks[0][0].tracks[4].steps[3].active;
    mna_ui_on_key(&ui, &eng, 6u, true);
    MNA_ASSERT_EQ_INT(eng.project.banks[0][0].tracks[4].steps[3].active, prev ^ 1u);

    /* Top black keys select tracks instantly (OP1=key 1 -> KICK, OP6=key 13 -> ACID B, OP5=key 10 -> ACID A) */
    mna_ui_on_key(&ui, &eng, 1u, true);
    MNA_ASSERT_EQ_INT(ui.selected_track, 0);
    mna_ui_on_key(&ui, &eng, 13u, true);
    MNA_ASSERT_EQ_INT(ui.selected_track, 5);
    mna_ui_on_key(&ui, &eng, 10u, true);
    MNA_ASSERT_EQ_INT(ui.selected_track, 4);

    /* Hold last black key (25) + OP1 (1) toggles KICK mute without switching track */
    bool kmute0 = eng.project.mixer_strips[1].mute;
    mna_ui_on_key(&ui, &eng, 25u, true);
    mna_ui_on_key(&ui, &eng, 1u, true);
    mna_ui_on_key(&ui, &eng, 1u, false);
    mna_ui_on_key(&ui, &eng, 25u, false);
    MNA_ASSERT_EQ_INT(eng.project.mixer_strips[1].mute, !kmute0);
    MNA_ASSERT_EQ_INT(ui.selected_track, 4);
    eng.project.mixer_strips[1].mute = kmute0;

    /* Test dedicated encoders 4 (Cutoff) and 5 (DJ Filter) */
    float cut_before = eng.project.acid_params[0].cutoff_hz;
    mna_ui_on_encoder(&ui, &eng, 4u, 2);
    MNA_ASSERT_TRUE(eng.project.acid_params[0].cutoff_hz > cut_before);

    float dj_before = eng.project.dj_filter;
    mna_ui_on_encoder(&ui, &eng, 5u, -3);
    MNA_ASSERT_TRUE(eng.project.dj_filter < dj_before);

    /* Walk through all navigation pages including ABOUT (QR code) */
    for (int p = (int)MNA_PAGE_STEPS; p <= (int)MNA_PAGE_NAV_END; ++p) {
        mna_ui_set_page(&ui, (mna_ui_page_t)p);
        mna_ui_render(&ui, &eng);
        MNA_ASSERT_TRUE(ui.gfx.dirty);
        mna_gfx_clear_dirty(&ui.gfx);
    }

    /* 20-second idle -> Oscilloscope screensaver -> wake restores previous page */
    mna_ui_set_page(&ui, MNA_PAGE_VOICE);
    mna_ui_tick(&ui, 19900u);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_VOICE);

    mna_ui_tick(&ui, 200u); /* 20100 ms total */
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_SCREENSAVER);
    mna_ui_render(&ui, &eng);
    MNA_ASSERT_TRUE(ui.gfx.dirty);
    mna_gfx_clear_dirty(&ui.gfx);

    /* Any touch wakes up back to MNA_PAGE_VOICE without altering step data */
    uint8_t step2_before = eng.project.banks[0][0].tracks[4].steps[2].active;
    mna_ui_on_key(&ui, &eng, 2u, true);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_VOICE);
    MNA_ASSERT_EQ_INT(eng.project.banks[0][0].tracks[4].steps[2].active, step2_before);
}

MNA_TEST(test_live_groups)
{
    static mna_engine_t eng;
    static mna_ui_t ui;
    mna_engine_init(&eng, MNA_DEFAULT_SAMPLE_RATE);
    mna_ui_init(&ui, mna_hal_display_framebuffer());
    mna_ui_set_page(&ui, MNA_PAGE_PERF);
    eng.project.live_groups = 0u;
    mna_ui_on_key(&ui, &eng, 14u, true);
    mna_ui_on_key(&ui, &eng, 16u, true);
    MNA_ASSERT_EQ_INT(eng.project.live_groups, 10u);
    eng.project.mixer_strips[1].volume = 0.4f;
    eng.project.mixer_strips[3].volume = 0.5f;
    float other = eng.project.mixer_strips[4].volume;
    mna_ui_on_encoder(&ui, &eng, 0u, 2);
    MNA_ASSERT_TRUE(eng.project.mixer_strips[1].volume > 0.4f);
    MNA_ASSERT_TRUE(eng.project.mixer_strips[3].volume > 0.5f);
    MNA_ASSERT_TRUE(eng.project.mixer_strips[4].volume == other);
    mna_ui_on_key(&ui, &eng, 4u, true);
    MNA_ASSERT_EQ_INT(eng.mixer.live_mute_mask, 10u);
    mna_ui_on_key(&ui, &eng, 3u, true);
    MNA_ASSERT_EQ_INT(eng.mixer.live_solo_mask, 10u);
    MNA_ASSERT_EQ_INT(mna_ui_live_led(&ui, 3u),3u);
    mna_ui_on_encoder(&ui, &eng, 4u, 1);
    MNA_ASSERT_EQ_INT(ui.perf_row, 1u);
    mna_ui_on_button(&ui, &eng, 3u, true);
    mna_ui_on_button(&ui, &eng, 3u, false);
    MNA_ASSERT_EQ_INT(ui.perf_slot, 1u);
    mna_ui_render(&ui, &eng);
    MNA_ASSERT_TRUE(ui.gfx.dirty);
}

MNA_TEST(test_physical_master_curve)
{
    MNA_ASSERT_TRUE(fm1_master_gain(0u)==0.0f);
    MNA_ASSERT_TRUE(fm1_master_gain(12u)==0.0f);
    MNA_ASSERT_TRUE(fm1_master_gain(1023u)==1.0f);
    MNA_ASSERT_TRUE(fm1_master_gain(65535u)==0.0f);
    float prev=0.0f;
    for(unsigned k=0;k<=1023u;++k){
        float g=fm1_master_gain((uint16_t)k);
        MNA_ASSERT_TRUE(g>=prev && g<=1.0f);
        prev=g;
    }
    MNA_ASSERT_TRUE(fm1_master_gain(510u)>0.24f && fm1_master_gain(510u)<0.26f);
}

MNA_TEST(test_project_size_and_rec_hold_clear_track)
{
    MNA_ASSERT_EQ_INT((int)sizeof(mna_project_t), 50060);

    static mna_engine_t eng;
    static mna_ui_t ui;
    mna_engine_init(&eng, MNA_DEFAULT_SAMPLE_RATE);
    mna_ui_init(&ui, mna_hal_display_framebuffer());
    mna_ui_set_page(&ui, MNA_PAGE_STEPS);

    /* Configure track 4 (ACID A) with custom length & p-lock */
    ui.selected_track = 4u;
    mna_track_t *acid_a = &eng.project.banks[0][0].tracks[4];
    mna_track_t *kick   = &eng.project.banks[0][0].tracks[0];
    acid_a->length = 12u;
    acid_a->steps[0].active = 1u;
    acid_a->steps[0].plocks[0].param_id = MNA_PLOCK_CUTOFF;
    acid_a->steps[0].plocks[0].value = 200u;
    MNA_ASSERT_EQ_INT(kick->steps[0].active, 1);

    /* Short REC press (<700ms) toggles motion_rec on release without clearing track */
    mna_ui_on_button(&ui, &eng, 33u, true);
    mna_ui_service(&ui, &eng, 200u);
    MNA_ASSERT_FALSE(ui.hold_fired);
    mna_ui_on_button(&ui, &eng, 33u, false);
    MNA_ASSERT_TRUE(eng.seq.motion_rec);
    MNA_ASSERT_EQ_INT(acid_a->steps[0].active, 1);

    /* Toggle motion_rec back off */
    mna_ui_on_button(&ui, &eng, 33u, true);
    mna_ui_service(&ui, &eng, 100u);
    mna_ui_on_button(&ui, &eng, 33u, false);
    MNA_ASSERT_FALSE(eng.seq.motion_rec);

    /* REC press-and-hold: must NOT fire before 700ms, fires ONCE at 700ms, suppresses short action */
    mna_ui_on_button(&ui, &eng, 33u, true);
    mna_ui_service(&ui, &eng, 680u);
    MNA_ASSERT_FALSE(ui.hold_fired);
    MNA_ASSERT_EQ_INT(acid_a->steps[0].active, 1);

    mna_ui_service(&ui, &eng, 20u); /* 700ms total */
    MNA_ASSERT_TRUE(ui.hold_fired);
    MNA_ASSERT_EQ_INT(strcmp(ui.toast_msg, "TRACK CLEARED"), 0);
    MNA_ASSERT_EQ_INT(acid_a->length, 12); /* length preserved */
    for (uint32_t s = 0u; s < MNA_MAX_STEPS; ++s) {
        MNA_ASSERT_EQ_INT(acid_a->steps[s].active, 0);
        MNA_ASSERT_EQ_INT(acid_a->steps[s].plocks[0].param_id, MNA_PLOCK_NONE);
    }
    /* Kick track must remain untouched */
    MNA_ASSERT_EQ_INT(kick->steps[0].active, 1);

    /* Keeping REC held must NOT fire a second time */
    acid_a->steps[1].active = 1u;
    mna_ui_service(&ui, &eng, 800u);
    MNA_ASSERT_EQ_INT(acid_a->steps[1].active, 1);

    /* Releasing REC after hold must suppress short-press motion_rec toggle */
    mna_ui_on_button(&ui, &eng, 33u, false);
    MNA_ASSERT_FALSE(eng.seq.motion_rec);
}

MNA_TEST(test_oct_combo_clears_all_tracks_and_suppresses_short)
{
    static mna_engine_t eng;
    static mna_ui_t ui;
    mna_engine_init(&eng, MNA_DEFAULT_SAMPLE_RATE);
    mna_ui_init(&ui, mna_hal_display_framebuffer());
    mna_ui_set_page(&ui, MNA_PAGE_STEPS);
    ui.selected_track = 4u;
    eng.project.banks[0][0].tracks[4].length = 24u;

    /* Short OCT+ and OCT- cycle tracks on release */
    mna_ui_on_button(&ui, &eng, 3u, true);
    MNA_ASSERT_EQ_INT(ui.selected_track, 4);
    mna_ui_on_button(&ui, &eng, 3u, false);
    MNA_ASSERT_EQ_INT(ui.selected_track, 5);

    mna_ui_on_button(&ui, &eng, 9u, true);
    mna_ui_on_button(&ui, &eng, 9u, false);
    MNA_ASSERT_EQ_INT(ui.selected_track, 4);

    /* Pressing OCT+ and OCT- simultaneously clears all 6 tracks immediately */
    mna_ui_on_button(&ui, &eng, 3u, true);
    mna_ui_on_button(&ui, &eng, 9u, true);
    MNA_ASSERT_EQ_INT(strcmp(ui.toast_msg, "PATTERN CLEARED"), 0);
    for (uint32_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
        for (uint32_t s = 0u; s < MNA_MAX_STEPS; ++s) {
            MNA_ASSERT_EQ_INT(eng.project.banks[0][0].tracks[t].steps[s].active, 0);
        }
    }
    MNA_ASSERT_EQ_INT(eng.project.banks[0][0].tracks[4].length, 24);

    /* Releasing both suppresses normal track-change actions */
    mna_ui_on_button(&ui, &eng, 3u, false);
    MNA_ASSERT_EQ_INT(ui.selected_track, 4);
    mna_ui_on_button(&ui, &eng, 9u, false);
    MNA_ASSERT_EQ_INT(ui.selected_track, 4);

    /* Subsequent short OCT+ works again */
    mna_ui_on_button(&ui, &eng, 3u, true);
    mna_ui_on_button(&ui, &eng, 3u, false);
    MNA_ASSERT_EQ_INT(ui.selected_track, 5);
}

MNA_TEST(test_home_mixer_controls_and_meters)
{
    static mna_engine_t eng;
    static mna_ui_t ui;
    mna_engine_init(&eng, MNA_DEFAULT_SAMPLE_RATE);
    mna_ui_init(&ui, mna_hal_display_framebuffer());
    mna_ui_set_page(&ui, MNA_PAGE_VOICE);

    /* HOME (btn 28) always navigates directly to MNA_PAGE_MIXER */
    mna_ui_on_button(&ui, &eng, 28u, true);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_MIXER);

    /* K1 selects channel */
    ui.mixer_cursor = 0u;
    mna_ui_on_encoder(&ui, &eng, 0u, 1);
    MNA_ASSERT_EQ_INT(ui.mixer_cursor, 1);
    mna_ui_on_key(&ui, &eng, 6u, true);
    MNA_ASSERT_EQ_INT(ui.mixer_cursor, 6);

    /* K2 controls volume [0..1.2] */
    float v0 = eng.project.mixer_strips[6].volume;
    mna_ui_on_encoder(&ui, &eng, 1u, 2);
    MNA_ASSERT_TRUE(eng.project.mixer_strips[6].volume > v0);
    mna_ui_on_encoder(&ui, &eng, 1u, 40);
    MNA_ASSERT_NEAR(eng.project.mixer_strips[6].volume, 1.2f, 1e-4f);

    /* K3 controls mute (CW=ON, CCW=OFF) */
    mna_ui_on_encoder(&ui, &eng, 2u, 1);
    MNA_ASSERT_TRUE(eng.project.mixer_strips[6].mute);
    mna_ui_on_encoder(&ui, &eng, 2u, -1);
    MNA_ASSERT_FALSE(eng.project.mixer_strips[6].mute);

    /* K4 controls solo (CW=ON, CCW=OFF) */
    mna_ui_on_encoder(&ui, &eng, 3u, 1);
    MNA_ASSERT_TRUE(eng.project.mixer_strips[6].solo);

    /* Sync via engine process and verify mixer solo takes effect */
    float buf[64 * 2];
    mna_engine_process(&eng, buf, 64u);
    MNA_ASSERT_TRUE(eng.mixer.strips[6].solo);

    /* Render MIXER, verify idle redraw does NOT dirty, peak change DOES dirty */
    mna_ui_render(&ui, &eng);
    MNA_ASSERT_TRUE(ui.gfx.dirty);
    mna_gfx_clear_dirty(&ui.gfx);
    mna_ui_render(&ui, &eng);
    MNA_ASSERT_FALSE(ui.gfx.dirty);

    eng.mixer.peak[6] = 0.75f;
    mna_ui_render(&ui, &eng);
    MNA_ASSERT_TRUE(ui.gfx.dirty);
}

MNA_TEST(test_glo_cycles_length_and_global_safe_while_playing)
{
    static mna_engine_t eng;
    static mna_ui_t ui;
    mna_engine_init(&eng, MNA_DEFAULT_SAMPLE_RATE);
    eng.test_tone_enabled = false;
    mna_ui_init(&ui, mna_hal_display_framebuffer());
    mna_ui_set_page(&ui, MNA_PAGE_STEPS);

    /* GLO (btn 27) cycles LENGTH <-> GLOBAL */
    mna_ui_on_button(&ui, &eng, 27u, true);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_LENGTH);
    mna_ui_on_button(&ui, &eng, 27u, true);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_GLOBAL);
    mna_ui_on_button(&ui, &eng, 27u, true);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_LENGTH);

    /* K1 selects track 0..5 */
    ui.selected_track = 0u;
    mna_ui_on_encoder(&ui, &eng, 0u, 1);
    MNA_ASSERT_EQ_INT(ui.selected_track, 1);

    /* K2 steps presets {4, 8, 12, 16, 24, 32} */
    mna_track_t *t1 = &eng.project.banks[0][0].tracks[1];
    MNA_ASSERT_EQ_INT(t1->length, 16);
    mna_ui_on_encoder(&ui, &eng, 1u, 1);
    MNA_ASSERT_EQ_INT(t1->length, 24);
    mna_ui_on_encoder(&ui, &eng, 1u, 1);
    MNA_ASSERT_EQ_INT(t1->length, 32);
    mna_ui_on_encoder(&ui, &eng, 1u, -1);
    MNA_ASSERT_EQ_INT(t1->length, 24);

    /* K3 fine-steps 1..32 */
    mna_ui_on_encoder(&ui, &eng, 2u, -1);
    MNA_ASSERT_EQ_INT(t1->length, 23);

    /* K4 sets ALL 6 tracks to preset length at once */
    mna_ui_on_encoder(&ui, &eng, 3u, -1);
    uint8_t all_len = eng.project.banks[0][0].tracks[0].length;
    for (uint32_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
        MNA_ASSERT_EQ_INT(eng.project.banks[0][0].tracks[t].length, all_len);
    }

    /* Safe wrap while playing when playhead > new length */
    mna_seq_start(&eng.seq, &eng.project);
    eng.seq.step_idx[1] = 15u;
    ui.selected_track = 1u;
    mna_ui_on_encoder(&ui, &eng, 1u, -5); /* clamp to preset 4 */
    MNA_ASSERT_EQ_INT(t1->length, 4);
    MNA_ASSERT_TRUE(eng.seq.step_idx[1] < 4u);

    float buf[256 * 2];
    for (int i = 0; i < 8; ++i) {
        mna_engine_process(&eng, buf, 256u);
        for (int j = 0; j < 512; ++j) {
            MNA_ASSERT_TRUE(isfinite(buf[j]));
        }
    }

    mna_ui_render(&ui, &eng);
    MNA_ASSERT_TRUE(ui.gfx.dirty);
}

MNA_TEST(test_seq_hold_random_and_arp_hold_variation)
{
    static mna_engine_t eng;
    static mna_ui_t ui;
    mna_engine_init(&eng, MNA_DEFAULT_SAMPLE_RATE);
    mna_ui_init(&ui, mna_hal_display_framebuffer());
    mna_ui_set_page(&ui, MNA_PAGE_STEPS);
    ui.selected_track = 4u; /* ACID A */
    ui.step_page = 0u;

    /* SEQ hold generates new random ACID pattern and suppresses step_page toggle */
    mna_ui_on_button(&ui, &eng, 31u, true);
    mna_ui_service(&ui, &eng, 700u);
    MNA_ASSERT_EQ_INT(strcmp(ui.toast_msg, "NEW RANDOM TRACK"), 0);
    mna_ui_on_button(&ui, &eng, 31u, false);
    MNA_ASSERT_EQ_INT(ui.step_page, 0);

    mna_track_t snap1 = eng.project.banks[0][0].tracks[4];

    /* Successive SEQ hold must generate a different pattern */
    mna_ui_on_button(&ui, &eng, 31u, true);
    mna_ui_service(&ui, &eng, 700u);
    mna_ui_on_button(&ui, &eng, 31u, false);
    mna_track_t snap2 = eng.project.banks[0][0].tracks[4];
    MNA_ASSERT_TRUE(memcmp(snap1.steps, snap2.steps, sizeof(snap1.steps)) != 0);

    /* SEQ hold on drum tracks (Kick & Hihats) generates active differing drum patterns */
    ui.selected_track = 0u;
    mna_ui_on_button(&ui, &eng, 31u, true);
    mna_ui_service(&ui, &eng, 700u);
    mna_ui_on_button(&ui, &eng, 31u, false);
    mna_track_t k1 = eng.project.banks[0][0].tracks[0];
    int k_active = 0;
    for (int s = 0; s < 16; ++s) k_active += k1.steps[s].active;
    MNA_ASSERT_TRUE(k_active >= 1);

    ui.selected_track = 3u;
    mna_ui_on_button(&ui, &eng, 31u, true);
    mna_ui_service(&ui, &eng, 700u);
    mna_ui_on_button(&ui, &eng, 31u, false);
    int h_active = 0;
    for (int s = 0; s < 16; ++s) h_active += eng.project.banks[0][0].tracks[3].steps[s].active;
    MNA_ASSERT_TRUE(h_active >= 1);

    /* Short SEQ toggles step_page on release */
    mna_ui_on_button(&ui, &eng, 31u, true);
    mna_ui_service(&ui, &eng, 100u);
    mna_ui_on_button(&ui, &eng, 31u, false);
    MNA_ASSERT_EQ_INT(ui.step_page, 1);

    /* ARP hold mutates ~20-30% across all 6 tracks while preserving pattern identity */
    mna_pattern_t before = eng.project.banks[0][0];
    mna_ui_on_button(&ui, &eng, 30u, true);
    mna_ui_service(&ui, &eng, 700u);
    MNA_ASSERT_EQ_INT(strcmp(ui.toast_msg, "PATTERN VARIATION"), 0);
    mna_ui_on_button(&ui, &eng, 30u, false);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_STEPS); /* short ARP suppressed */

    int changed = 0;
    int total = 0;
    for (uint32_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
        uint8_t len = before.tracks[t].length;
        for (uint8_t s = 0u; s < len; ++s) {
            total++;
            if (memcmp(&before.tracks[t].steps[s], &eng.project.banks[0][0].tracks[t].steps[s], sizeof(mna_step_t)) != 0) {
                changed++;
            }
        }
    }
    MNA_ASSERT_TRUE(changed >= 10 && changed <= (total * 45) / 100);

    /* Short ARP opens MNA_PAGE_RAND on release */
    mna_ui_on_button(&ui, &eng, 30u, true);
    mna_ui_service(&ui, &eng, 100u);
    mna_ui_on_button(&ui, &eng, 30u, false);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_RAND);

    /* Toast expiry clears toast and triggers redraw */
    mna_ui_toast(&ui, "TEST TOAST");
    MNA_ASSERT_TRUE(ui.toast_ms > 0u);
    ui.needs_full_redraw = false;
    mna_ui_service(&ui, &eng, MNA_UI_TOAST_MS + 100u);
    MNA_ASSERT_EQ_INT((int)ui.toast_ms, 0);
    MNA_ASSERT_TRUE(ui.needs_full_redraw);

    /* Live playhead & hold-bar dirty-rect updates on MNA_PAGE_STEPS */
    mna_ui_set_page(&ui, MNA_PAGE_STEPS);
    ui.step_page = 0u;
    mna_seq_start(&eng.seq, &eng.project);
    mna_ui_render(&ui, &eng);
    mna_gfx_clear_dirty(&ui.gfx);
    MNA_ASSERT_FALSE(ui.gfx.dirty);

    /* Advance sequencer past one 16th note so playhead moves -> dirty rect updates */
    float buf[256 * 2];
    uint8_t prev_step = ui.last_play_step;
    for (int i = 0; i < 40 && eng.seq.step_idx[ui.selected_track] == 0u; ++i) {
        mna_engine_process(&eng, buf, 256u);
    }
    for (int i = 0; i < 40; ++i) {
        mna_engine_process(&eng, buf, 256u);
    }
    mna_ui_render(&ui, &eng);
    MNA_ASSERT_TRUE(ui.last_play_step != prev_step);
    MNA_ASSERT_TRUE(ui.gfx.dirty);
    mna_gfx_clear_dirty(&ui.gfx);

    /* Hold progress bar dirties ONLY the bottom 4px strip (y = 236..240) */
    mna_ui_on_button(&ui, &eng, 31u, true);
    mna_ui_service(&ui, &eng, 200u);
    mna_ui_render(&ui, &eng);
    MNA_ASSERT_TRUE(ui.gfx.dirty);
    MNA_ASSERT_EQ_INT((int)ui.gfx.dy0, 236);
    MNA_ASSERT_EQ_INT((int)ui.gfx.dy1, 240);
    mna_ui_on_button(&ui, &eng, 31u, false);
}

static int find_voice_peak_x(const uint16_t *fb)
{
    /* Locate the bright white peak highlight (0xF7BEu) inside the VOICE graph box (x=16..222, y=48..115) */
    int sum_x = 0, cnt = 0;
    for (int y = 48; y <= 115; ++y) {
        for (int x = 16; x < 222; ++x) {
            if (fb[y * MNA_UI_W + x] == 0xF7BEu) {
                sum_x += x;
                cnt++;
            }
        }
    }
    return cnt > 0 ? (sum_x / cnt) : -1;
}

static int count_color_in_voice_box(const uint16_t *fb, uint16_t col)
{
    int cnt = 0;
    for (int y = 48; y <= 115; ++y) {
        for (int x = 16; x < 222; ++x) {
            if (fb[y * MNA_UI_W + x] == col) cnt++;
        }
    }
    return cnt;
}

MNA_TEST(test_voice_filter_curve_cutoff_midi_cc_and_dj)
{
    static mna_engine_t eng;
    static mna_ui_t ui;
    uint16_t *fb = mna_hal_display_framebuffer();
    mna_engine_init(&eng, MNA_DEFAULT_SAMPLE_RATE);
    mna_ui_init(&ui, fb);
    mna_ui_set_page(&ui, MNA_PAGE_VOICE);
    ui.selected_track = 4u; /* ACID A */

    /* 1. Low vs mid vs high vs extreme-high cutoff must shift curve monotonically rightward */
    eng.project.acid_params[0].cutoff_hz = 40.0f;
    ui.needs_full_redraw = true;
    mna_ui_render(&ui, &eng);
    int x_40 = find_voice_peak_x(fb);
    mna_gfx_clear_dirty(&ui.gfx);

    eng.project.acid_params[0].cutoff_hz = 520.0f;
    mna_ui_render(&ui, &eng); /* auto-detects cutoff change even without manual needs_full_redraw */
    MNA_ASSERT_TRUE(ui.gfx.dirty);
    int x_520 = find_voice_peak_x(fb);
    mna_gfx_clear_dirty(&ui.gfx);

    eng.project.acid_params[0].cutoff_hz = 6000.0f;
    mna_ui_render(&ui, &eng);
    int x_6k = find_voice_peak_x(fb);
    mna_gfx_clear_dirty(&ui.gfx);

    eng.project.acid_params[0].cutoff_hz = 12000.0f;
    mna_ui_render(&ui, &eng);
    int x_12k = find_voice_peak_x(fb);
    mna_gfx_clear_dirty(&ui.gfx);

    MNA_ASSERT_TRUE(x_40 > 16 && x_40 < x_520);
    MNA_ASSERT_TRUE(x_520 < x_6k);
    MNA_ASSERT_TRUE(x_6k < x_12k); /* no premature upper dead-zone clamp at 5kHz */

    /* 2. External MIDI CC 74 (cutoff) in audio thread must trigger VOICE redraw automatically */
    mna_engine_handle_midi_byte(&eng, 0xB0u);
    mna_engine_handle_midi_byte(&eng, 74u);
    mna_engine_handle_midi_byte(&eng, 16u);
    mna_ui_render(&ui, &eng);
    MNA_ASSERT_TRUE(ui.gfx.dirty);
    int x_cc = find_voice_peak_x(fb);
    MNA_ASSERT_TRUE(x_cc < x_520);
    mna_gfx_clear_dirty(&ui.gfx);

    /* Calling render again without changes must stay clean (no wasted SPI blits) */
    mna_ui_render(&ui, &eng);
    MNA_ASSERT_FALSE(ui.gfx.dirty);

    /* 3. PRESETS (enc_id 5 = Master DJ Filter) must draw amber overlay (0xFDE0) on VOICE graph */
    MNA_ASSERT_EQ_INT(count_color_in_voice_box(fb, 0xFDE0u), 0);
    mna_ui_on_encoder(&ui, &eng, 5u, -4);
    mna_ui_render(&ui, &eng);
    MNA_ASSERT_TRUE(ui.gfx.dirty);
    MNA_ASSERT_TRUE(count_color_in_voice_box(fb, 0xFDE0u) > 20);
}

MNA_TEST(test_edit_button_bass_opens_lpf_cut_res_env_dec)
{
    static mna_engine_t eng;
    static mna_ui_t ui;
    mna_engine_init(&eng, MNA_DEFAULT_SAMPLE_RATE);
    mna_ui_init(&ui, mna_hal_display_framebuffer());
    mna_ui_set_page(&ui, MNA_PAGE_STEPS);
    ui.selected_track = 4u; /* ACID A */

    /* 1st press of EDIT (btn 26) on bass track -> MNA_PAGE_VOICE in LPF mode (subpage 0) */
    mna_ui_on_button(&ui, &eng, 26u, true);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_VOICE);
    MNA_ASSERT_EQ_INT(ui.voice_subpage, 0);

    /* K1=CUTOFF, K2=RESONANCE, K3=ENV MOD, K4=DECAY */
    float c0 = eng.project.acid_params[0].cutoff_hz;
    float r0 = eng.project.acid_params[0].resonance;
    float e0 = eng.project.acid_params[0].env_mod;
    float d0 = eng.project.acid_params[0].decay_ms;

    mna_ui_on_encoder(&ui, &eng, 0u, 3);
    mna_ui_on_encoder(&ui, &eng, 1u, 2);
    mna_ui_on_encoder(&ui, &eng, 2u, 2);
    mna_ui_on_encoder(&ui, &eng, 3u, 3);

    MNA_ASSERT_TRUE(eng.project.acid_params[0].cutoff_hz > c0);
    MNA_ASSERT_TRUE(eng.project.acid_params[0].resonance > r0);
    MNA_ASSERT_TRUE(eng.project.acid_params[0].env_mod > e0);
    MNA_ASSERT_TRUE(eng.project.acid_params[0].decay_ms > d0);

    /* 2nd press of EDIT -> TONE subpage (K1:WAV, K2:ACC, K3:OD, K4:18/24DB) */
    mna_ui_on_button(&ui, &eng, 26u, true);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_VOICE);
    MNA_ASSERT_EQ_INT(ui.voice_subpage, 1);

    mna_acid_wave_t w0 = eng.project.acid_params[0].waveform;
    bool flt0 = eng.project.acid_params[0].filter_18db;
    mna_ui_on_encoder(&ui, &eng, 0u, 1);
    mna_ui_on_encoder(&ui, &eng, 3u, 1);
    MNA_ASSERT_TRUE(eng.project.acid_params[0].waveform != w0);
    MNA_ASSERT_TRUE(eng.project.acid_params[0].filter_18db != flt0);

    /* 3rd press of EDIT -> GEN page */
    mna_ui_on_button(&ui, &eng, 26u, true);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_GEN);

    /* Pressing EDIT from GEN on bass track returns directly to LPF (subpage 0) */
    mna_ui_on_button(&ui, &eng, 26u, true);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_VOICE);
    MNA_ASSERT_EQ_INT(ui.voice_subpage, 0);

    /* On drum track (0..3), EDIT opens GEN directly */
    mna_ui_set_page(&ui, MNA_PAGE_STEPS);
    ui.selected_track = 0u; /* KICK */
    mna_ui_on_button(&ui, &eng, 26u, true);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_GEN);
}

int main(void)
{
    MNA_RUN_TEST(test_physical_master_curve);
    MNA_RUN_TEST(test_live_groups);
    MNA_RUN_TEST(test_ui_dirty_rects_and_navigation);
    MNA_RUN_TEST(test_project_size_and_rec_hold_clear_track);
    MNA_RUN_TEST(test_oct_combo_clears_all_tracks_and_suppresses_short);
    MNA_RUN_TEST(test_home_mixer_controls_and_meters);
    MNA_RUN_TEST(test_glo_cycles_length_and_global_safe_while_playing);
    MNA_RUN_TEST(test_seq_hold_random_and_arp_hold_variation);
    MNA_RUN_TEST(test_voice_filter_curve_cutoff_midi_cc_and_dj);
    MNA_RUN_TEST(test_edit_button_bass_opens_lpf_cut_res_env_dec);
    MNA_TEST_SUMMARY();
}
