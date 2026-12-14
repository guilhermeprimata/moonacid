#include "../../platform/fm1/include/fm1_master_gain.h"
#include "mna_test.h"
#include "mna/ui.h"
#include "mna_hal.h"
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

    /* Toggle step 3 on ACID A */
    uint8_t prev = eng.project.banks[0][0].tracks[4].steps[3].active;
    mna_ui_on_key(&ui, &eng, 3u, true);
    MNA_ASSERT_EQ_INT(eng.project.banks[0][0].tracks[4].steps[3].active, prev ^ 1u);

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

int main(void)
{
    MNA_RUN_TEST(test_physical_master_curve);
    MNA_RUN_TEST(test_live_groups);
    MNA_RUN_TEST(test_ui_dirty_rects_and_navigation);
    MNA_TEST_SUMMARY();
}
