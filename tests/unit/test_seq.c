#include "mna_test.h"
#include "mna/engine.h"
#include <math.h>
#include <string.h>

MNA_TEST(test_acid_harmony_analyzer_and_caos_gen)
{
    static mna_project_t p;
    mna_project_init_default(&p);

    /* Write an unmistakable F Phrygian riff into ACID A & verify live analyzer locks to F (pc=5)! */
    mna_gen_clear_track(&p, MNA_TRK_ACID_A);
    mna_gen_clear_track(&p, MNA_TRK_ACID_B);
    mna_gen_clear_track(&p, MNA_TRK_RAVE_HI);
    static const uint8_t f_phryg[8] = { 41u, 41u, 42u, 48u, 41u, 44u, 49u, 48u }; /* F, F, Gb, C, F, Ab, Db, C */
    for (uint8_t i = 0u; i < 8u; ++i) {
        p.scenes[0].acid_a[i * 2u].note = f_phryg[i];
        p.scenes[0].acid_a[i * 2u].vel = 110u;
        p.scenes[0].acid_a[i * 2u].flags = (uint8_t)(MNA_STEP_GATE | (i == 0u ? MNA_STEP_ACCENT : 0u));
        p.scenes[0].acid_a[i * 2u].gate_len = 1u;
    }

    mna_harmony_ctx_t h;
    mna_analyze_harmony(&p, &h);
    MNA_ASSERT_EQ_INT(h.root_pc, 5); /* F */
    MNA_ASSERT_TRUE(h.confidence >= 40u);

    /* Pattern variation on ACID B keeps ACID B preset/params strictly untouched! */
    uint8_t pr_before = p.tracks[MNA_TRK_ACID_B].preset;
    uint8_t params_before[4];
    memcpy(params_before, p.tracks[MNA_TRK_ACID_B].p, 4u);
    uint32_t rng = 0x303909u;
    mna_gen_vary_track_pattern(&p, MNA_TRK_ACID_B, &rng);
    MNA_ASSERT_EQ_INT(p.tracks[MNA_TRK_ACID_B].preset, pr_before);
    MNA_ASSERT_EQ_INT(memcmp(params_before, p.tracks[MNA_TRK_ACID_B].p, 4u), 0);

    /* Morph timbre params keeps preset & pattern untouched */
    mna_scene_t sc_before = p.scenes[0];
    mna_gen_mutate_track_params(&p, MNA_TRK_ACID_A, &rng);
    MNA_ASSERT_EQ_INT(memcmp(&sc_before, &p.scenes[0], sizeof(sc_before)), 0);

    /* New preset picks a DIFFERENT preset while keeping pattern untouched */
    uint8_t old_pr = p.tracks[MNA_TRK_ACID_A].preset;
    mna_gen_new_track_preset(&p, MNA_TRK_ACID_A, &rng);
    MNA_ASSERT_TRUE(p.tracks[MNA_TRK_ACID_A].preset != old_pr);
    MNA_ASSERT_EQ_INT(memcmp(&sc_before, &p.scenes[0], sizeof(sc_before)), 0);
}

MNA_TEST(test_acid_dj_automix_16bar_cycle_and_restore)
{
    static mna_project_t p;
    mna_project_init_default(&p);
    p.chaos = 65u;
    p.tracks[MNA_TRK_ACID_A].p[0] = 35u;
    p.tracks[MNA_TRK_ACID_A].p[1] = 60u;
    p.fx.flt_mix = 0u;
    p.fx.flt_cutoff = 50u;

    mna_automix_t am;
    mna_automix_init(&am);
    mna_automix_set_active(&am, &p, true);
    MNA_ASSERT_EQ_INT(p.auto_mode, 1);

    uint32_t rng = 0xAC1D16u;
    bool saw_build = false, saw_breakdown = false, saw_slam = false;
    for (int bar = 0; bar < 16; ++bar) {
        mna_automix_on_bar(&am, &p, &rng);
        if (am.phase == 1u && p.tracks[MNA_TRK_ACID_A].p[0] > 35u) saw_build = true;
        if (am.phase == 2u && p.tracks[MNA_TRK_DRUMS].mute == 1u && p.fx.flt_cutoff > 50u) saw_breakdown = true;
        if (am.phase == 3u && p.tracks[MNA_TRK_DRUMS].mute == 0u) saw_slam = true;
    }
    MNA_ASSERT_TRUE(saw_build);
    MNA_ASSERT_TRUE(saw_breakdown);
    MNA_ASSERT_TRUE(saw_slam);

    /* Turning Auto-Mix OFF restores exact initial mutes, cutoffs & FX snapshot! */
    mna_automix_set_active(&am, &p, false);
    MNA_ASSERT_EQ_INT(p.auto_mode, 0);
    MNA_ASSERT_EQ_INT(p.tracks[MNA_TRK_DRUMS].mute, 0);
    MNA_ASSERT_EQ_INT(p.tracks[MNA_TRK_ACID_A].p[0], 35);
    MNA_ASSERT_EQ_INT(p.tracks[MNA_TRK_ACID_A].p[1], 60);
    MNA_ASSERT_EQ_INT(p.fx.flt_mix, 0);
    MNA_ASSERT_EQ_INT(p.fx.flt_cutoff, 50);
}

MNA_TEST(test_seq_polymetric_timing_at_44118hz)
{
    static mna_engine_t eng;
    mna_engine_init(&eng, 44118u);
    eng.project.bpm = 120u;
    eng.project.swing = 50u;
    eng.project.tracks[MNA_TRK_DRUMS].length = 16u;
    eng.project.tracks[MNA_TRK_ACID_B].length = 12u; /* Polymetric Acid! */
    mna_engine_sync_params(&eng);
    mna_seq_start(&eng.seq, &eng.project);

    float buf[256 * 2];
    /* 4 seconds @ 120 BPM = 8 beats = 32 sixteenth steps */
    const uint32_t total = 44118u * 4u;
    for (uint32_t done = 0u; done < total; done += 256u) {
        uint32_t chunk = (total - done < 256u) ? (total - done) : 256u;
        mna_engine_process(&eng, buf, chunk);
    }
    MNA_ASSERT_TRUE(eng.seq.total_steps >= 32u && eng.seq.total_steps <= 33u);
    MNA_ASSERT_TRUE(eng.seq.step_idx[MNA_TRK_ACID_B] < 12u);
}

int main(void)
{
    MNA_RUN_TEST(test_acid_harmony_analyzer_and_caos_gen);
    MNA_RUN_TEST(test_acid_dj_automix_16bar_cycle_and_restore);
    MNA_RUN_TEST(test_seq_polymetric_timing_at_44118hz);
    MNA_TEST_SUMMARY();
}
