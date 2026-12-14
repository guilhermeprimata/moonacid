#include "mna_test.h"
#include "mna/seq.h"
#include "mna/engine.h"
#include <math.h>
#include <string.h>

static uint32_t g_sample_cursor = 0u;
static uint32_t g_trigger_offsets[32];
static int      g_trigger_count = 0;

static void jitter_cb(int track_idx, const mna_step_t *st, bool gate_on, void *user)
{
    (void)st; (void)user;
    if (track_idx == 0 && gate_on && g_trigger_count < 32) {
        g_trigger_offsets[g_trigger_count++] = g_sample_cursor;
    }
}

MNA_TEST(test_seq_zero_sample_jitter)
{
    mna_project_t proj;
    mna_project_init_defaults(&proj);
    proj.bpm = 120.0f;
    proj.global_swing = 0u;
    for (uint32_t s = 0; s < 16u; ++s) {
        proj.banks[0][0].tracks[0].steps[s].active = 1u;
    }

    mna_seq_t seq;
    mna_seq_init(&seq, 44118.0f, 120.0f);
    mna_seq_start(&seq, &proj);

    g_sample_cursor = 0u;
    g_trigger_count = 0;

    /* Advance in irregular block sizes (64 frames) sample-by-sample cursor */
    for (uint32_t i = 0; i < 44118u; ++i) {
        g_sample_cursor = i;
        mna_seq_advance(&seq, &proj, 1u, jitter_cb, NULL);
    }

    MNA_ASSERT_TRUE(g_trigger_count >= 7);
    uint32_t expected = seq.samples_per_16th;
    for (int i = 2; i < g_trigger_count; ++i) {
        uint32_t delta = g_trigger_offsets[i] - g_trigger_offsets[i - 1];
        MNA_ASSERT_EQ_INT(delta, expected);
    }
}

static int g_cond_fires[8];
static void cond_cb(int track_idx, const mna_step_t *st, bool gate_on, void *user)
{
    (void)st; (void)user;
    if (track_idx == 1 && gate_on) {
        int *cnt = (int *)user;
        if (*cnt < 8) g_cond_fires[*cnt] = 1;
        (*cnt)++;
    }
}

MNA_TEST(test_seq_elektron_conditions_and_acidgen)
{
    mna_project_t proj;
    mna_project_init_defaults(&proj);
    proj.global_swing = 0u;
    proj.banks[0][0].tracks[1].length = 2u;
    proj.banks[0][0].tracks[1].steps[0].active = 1u;
    proj.banks[0][0].tracks[1].steps[0].condition = MNA_COND_1_2;
    proj.banks[0][0].tracks[1].steps[1].active = 1u;
    proj.banks[0][0].tracks[1].steps[1].condition = MNA_COND_NOT_PRE;

    mna_seq_t seq;
    mna_seq_init(&seq, 44118.0f, 120.0f);
    mna_seq_start(&seq, &proj);

    int cnt = 0;
    for (uint32_t i = 0; i < 44118u; ++i) {
        mna_seq_advance(&seq, &proj, 1u, cond_cb, &cnt);
    }
    MNA_ASSERT_TRUE(cnt >= 3);

    /* Acid generator determinism with fixed seed */
    mna_track_t t1, t2;
    memset(&t1, 0, sizeof(t1));
    memset(&t2, 0, sizeof(t2));
    t1.length = 16u;
    t2.length = 16u;
    mna_acidgen_cfg_t cfg = {
        .scale = MNA_SCALE_PHRYGIAN,
        .root_note = 36u,
        .density_pct = 75u,
        .accent_pct = 35u,
        .slide_pct = 25u,
        .octave_span = 2u,
        .seed = 0x1234ABCDu
    };
    mna_acidgen_generate(&t1, &cfg);
    mna_acidgen_generate(&t2, &cfg);
    MNA_ASSERT_EQ_INT(memcmp(&t1, &t2, sizeof(t1)), 0);

    /* Controlled dosage: 100% density, 0% accent, 100% slide */
    cfg.density_pct = 100u;
    cfg.accent_pct = 0u;
    cfg.slide_pct = 100u;
    mna_acidgen_generate(&t1, &cfg);
    for (int i = 0; i < 16; ++i) {
        MNA_ASSERT_EQ_INT(t1.steps[i].active, 1);
        MNA_ASSERT_EQ_INT(t1.steps[i].accent, 0);
        MNA_ASSERT_EQ_INT(t1.steps[i].slide, 1);
    }

    /* Per-channel Randomize Mix faders: 0% keeps exact project, 100% creates new */
    mna_project_t p_orig, p_zero, p_full;
    mna_project_init_defaults(&p_orig);
    p_zero = p_orig;
    p_full = p_orig;
    uint8_t zeros[MNA_CH_COUNT] = { 0,0,0,0,0,0,0,0 };
    uint8_t fulls[MNA_CH_COUNT] = { 100,100,100,100,100,100,100,100 };
    mna_randmix_apply(&p_zero, zeros, 777u);
    MNA_ASSERT_EQ_INT(memcmp(&p_orig, &p_zero, sizeof(p_orig)), 0);

    mna_randmix_apply(&p_full, fulls, 777u);
    MNA_ASSERT_TRUE(memcmp(&p_orig, &p_full, sizeof(p_orig)) != 0);
}

static uint8_t g_midi_bytes[64];
static int     g_midi_cnt = 0;
static void mock_midi_tx(int port, uint8_t byte, void *user)
{
    (void)port; (void)user;
    if (g_midi_cnt < 64) g_midi_bytes[g_midi_cnt++] = byte;
}

MNA_TEST(test_seq_midi_clock_sync)
{
    mna_project_t proj;
    mna_project_init_defaults(&proj);
    mna_seq_t seq;
    mna_seq_init(&seq, 44118.0f, 120.0f);

    g_midi_cnt = 0;
    mna_seq_start(&seq, &proj);
    mna_midi_sync_on_start(&seq, true, false, mock_midi_tx, NULL);
    mna_midi_sync_step_ticks(&seq, 22059u, 120.0f, true, false, mock_midi_tx, NULL); /* 0.5s = 1 beat = 24 ticks */

    MNA_ASSERT_TRUE(g_midi_cnt >= 20);
    MNA_ASSERT_EQ_INT(g_midi_bytes[0], 0xFA); /* Start */
    MNA_ASSERT_EQ_INT(g_midi_bytes[1], 0xF8); /* Clock */

    mna_seq_t slave;
    mna_seq_init(&slave, 44118.0f, 120.0f);
    mna_midi_sync_handle_byte(&slave, &proj, 0xFA);
    MNA_ASSERT_TRUE(slave.playing);
    mna_midi_sync_handle_byte(&slave, &proj, 0xF8);
    MNA_ASSERT_EQ_INT(slave.ext_tick_counter, 1);
    mna_midi_sync_handle_byte(&slave, &proj, 0xFC);
    MNA_ASSERT_FALSE(slave.playing);
}

MNA_TEST(test_fm1_half_rate_timing)
{
    static mna_project_t proj; mna_project_init_defaults(&proj);
    proj.bpm=120.0f; proj.global_swing=50u; proj.song_mode=0;
    mna_seq_t seq; mna_seq_init(&seq,22059.0f,120.0f); mna_seq_start(&seq,&proj);
    for(unsigned i=0;i<22059u*8u;++i) mna_seq_advance(&seq,&proj,1u,NULL,NULL);
    MNA_ASSERT_TRUE(seq.global_step>=64u && seq.global_step<=65u);
}
int main(void)
{
    MNA_RUN_TEST(test_fm1_half_rate_timing);
    MNA_RUN_TEST(test_seq_zero_sample_jitter);
    MNA_RUN_TEST(test_seq_elektron_conditions_and_acidgen);
    MNA_RUN_TEST(test_seq_midi_clock_sync);
    MNA_TEST_SUMMARY();
}
