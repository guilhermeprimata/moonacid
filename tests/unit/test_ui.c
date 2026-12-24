#include "../../platform/fm1/include/fm1_master_gain.h"
#include "mna_test.h"
#include "mna/ui.h"
#include "mna_hal.h"
#include <string.h>

MNA_TEST(test_physical_master_curve)
{
    MNA_ASSERT_TRUE(fm1_master_gain(0u) == 0.0f);
    MNA_ASSERT_TRUE(fm1_master_gain(12u) == 0.0f);
    MNA_ASSERT_TRUE(fm1_master_gain(1023u) == 1.0f);
    MNA_ASSERT_TRUE(fm1_master_gain(65535u) == 0.0f);
    float prev = 0.0f;
    for (unsigned k = 0u; k <= 1023u; ++k) {
        float g = fm1_master_gain((uint16_t)k);
        MNA_ASSERT_TRUE(g >= prev && g <= 1.0f);
        prev = g;
    }
}

MNA_TEST(test_ui_unified_navigation_hold_rings_and_screensaver)
{
    static mna_engine_t eng;
    static mna_ui_t ui;
    uint16_t *fb = mna_hal_display_framebuffer();
    mna_engine_init(&eng, MNA_DEFAULT_SAMPLE_RATE);
    mna_ui_init(&ui, fb);

    /* Splash -> render -> idle clean */
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_SPLASH);
    mna_ui_render(&ui, &eng);
    MNA_ASSERT_TRUE(ui.gfx.dirty);
    mna_gfx_clear_dirty(&ui.gfx);
    mna_ui_render(&ui, &eng);
    MNA_ASSERT_FALSE(ui.gfx.dirty);

    /* OCT+ wakes splash AND starts playback immediately! */
    mna_ui_on_button(&ui, &eng, MNA_BTN_OCT_PLUS, true);
    mna_ui_on_button(&ui, &eng, MNA_BTN_OCT_PLUS, false);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_MIXER);
    float tmp[64 * 2];
    mna_engine_process(&eng, tmp, 64u);
    MNA_ASSERT_TRUE(eng.seq.playing);

    /* 7 HOME tap -> toggles MIXER <-> TRACK */
    mna_ui_on_button(&ui, &eng, MNA_BTN_HOME, true);
    mna_ui_service(&ui, &eng, 80u);
    mna_ui_on_button(&ui, &eng, MNA_BTN_HOME, false);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_TRACK);

    /* 7 HOME hold (>=450ms) -> opens MAIN page via Circular Hold Ring */
    mna_ui_on_button(&ui, &eng, MNA_BTN_HOME, true);
    mna_ui_service(&ui, &eng, 260u);
    MNA_ASSERT_TRUE(ui.hold_overlay_visible);
    MNA_ASSERT_EQ_INT(ui.active_hold, MNA_HOLD_OPEN_MAIN);
    mna_ui_service(&ui, &eng, 250u);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_MAIN);
    mna_ui_on_button(&ui, &eng, MNA_BTN_HOME, false);

    /* MAIN K1..K4 edit BPM, SWING, STEPS (4..64), CAOS */
    uint16_t bpm0 = eng.project.bpm;
    mna_ui_on_encoder(&ui, &eng, MNA_ENC_K1, 2);
    MNA_ASSERT_TRUE(eng.project.bpm > bpm0);
    mna_ui_on_encoder(&ui, &eng, MNA_ENC_K3, 1); /* 16 -> 24 */
    MNA_ASSERT_EQ_INT(eng.project.tracks[0].length, 24);
    mna_ui_on_encoder(&ui, &eng, MNA_ENC_K4, 5);
    MNA_ASSERT_TRUE(eng.project.chaos > 35u);

    /* 1 FX opens 5-page Global FX; SELECT cycles 1/5..5/5 */
    mna_ui_on_button(&ui, &eng, MNA_BTN_FX, true);
    mna_ui_on_button(&ui, &eng, MNA_BTN_FX, false);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_FX);
    MNA_ASSERT_EQ_INT(ui.fx_subpage, 0);
    mna_ui_on_encoder(&ui, &eng, MNA_ENC_SELECT, -1); /* wraps to 5/5 FX Mini-Mixer */
    MNA_ASSERT_EQ_INT(ui.fx_subpage, 4);
    mna_ui_on_encoder(&ui, &eng, MNA_ENC_K1, 5); /* raise Filter Mix from 0% */
    MNA_ASSERT_TRUE(eng.project.fx.flt_mix > 0u);

    /* 12 REC tap opens CHOP_FX; K1..K4 adjust chop_mix; 12 REC hold sets ALL 4 tracks to 100%! */
    mna_ui_on_button(&ui, &eng, MNA_BTN_REC, true);
    mna_ui_service(&ui, &eng, 80u);
    mna_ui_on_button(&ui, &eng, MNA_BTN_REC, false);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_CHOP);
    eng.project.tracks[0].chop_mix = 20u;
    eng.project.tracks[2].chop_mix = 0u;
    mna_ui_on_button(&ui, &eng, MNA_BTN_REC, true);
    mna_ui_service(&ui, &eng, 850u);
    mna_ui_on_button(&ui, &eng, MNA_BTN_REC, false);
    for (uint8_t t = 0u; t < MNA_NUM_TRACKS; ++t) {
        MNA_ASSERT_EQ_INT(eng.project.tracks[t].chop_mix, 100);
    }

    /* 6 GLO tap toggles Acid Auto-Mix; 6 GLO hold generates New Acid Track */
    mna_ui_on_button(&ui, &eng, MNA_BTN_GLO, true);
    mna_ui_service(&ui, &eng, 80u);
    mna_ui_on_button(&ui, &eng, MNA_BTN_GLO, false);
    MNA_ASSERT_EQ_INT(eng.project.auto_mode, 1);
    mna_ui_on_button(&ui, &eng, MNA_BTN_GLO, true);
    mna_ui_service(&ui, &eng, 80u);
    mna_ui_on_button(&ui, &eng, MNA_BTN_GLO, false);
    MNA_ASSERT_EQ_INT(eng.project.auto_mode, 0);

    /* 27-Key Live CHOP triggers white + black keys cleanly */
    mna_ui_on_key(&ui, &eng, 4u, true); /* White key 2 = RPT 1/16 */
    mna_ui_on_key(&ui, &eng, 1u, true); /* Black key 0 = DJ LPF */
    MNA_ASSERT_EQ_INT(ui.chop_white, 2);
    MNA_ASSERT_EQ_INT(ui.chop_black, 0);
    mna_ui_on_key(&ui, &eng, 4u, false);
    mna_ui_on_key(&ui, &eng, 1u, false);
    MNA_ASSERT_EQ_INT(ui.chop_white, 255);
    MNA_ASSERT_EQ_INT(ui.chop_black, 255);

    /* Render every page cleanly including ABOUT QR & 20s idle SCREENSAVER */
    for (int p = (int)MNA_PAGE_MIXER; p < (int)MNA_PAGE_COUNT; ++p) {
        mna_ui_set_page(&ui, (mna_ui_page_t)p);
        mna_ui_render(&ui, &eng);
        MNA_ASSERT_TRUE(ui.gfx.dirty);
        mna_gfx_clear_dirty(&ui.gfx);
    }

    mna_ui_set_page(&ui, MNA_PAGE_MIXER);
    mna_ui_service(&ui, &eng, 20100u);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_SCREENSAVER);
    mna_ui_on_key(&ui, &eng, 0u, true);
    MNA_ASSERT_EQ_INT(ui.page, MNA_PAGE_MIXER);
}

int main(void)
{
    MNA_RUN_TEST(test_physical_master_curve);
    MNA_RUN_TEST(test_ui_unified_navigation_hold_rings_and_screensaver);
    MNA_TEST_SUMMARY();
}
