#include "mna_test.h"
#include "mna/spsc.h"
#include "mna/engine.h"
#include <math.h>

MNA_TEST(test_spsc_basic_fifo)
{
    mna_spsc_t q;
    uint32_t storage[8];
    MNA_ASSERT_TRUE(mna_spsc_init(&q, storage, sizeof(uint32_t), 8u));
    MNA_ASSERT_EQ_INT(mna_spsc_count(&q), 0);

    for (uint32_t i = 1u; i <= 7u; ++i) {
        MNA_ASSERT_TRUE(mna_spsc_push(&q, &i));
    }
    uint32_t extra = 99u;
    MNA_ASSERT_FALSE(mna_spsc_push(&q, &extra));

    for (uint32_t i = 1u; i <= 7u; ++i) {
        uint32_t v = 0u;
        MNA_ASSERT_TRUE(mna_spsc_pop(&q, &v));
        MNA_ASSERT_EQ_INT(v, i);
    }
    uint32_t empty = 0u;
    MNA_ASSERT_FALSE(mna_spsc_pop(&q, &empty));
}

MNA_TEST(test_engine_play_and_audio_smoke)
{
    static mna_engine_t eng;
    mna_engine_init(&eng, MNA_DEFAULT_SAMPLE_RATE);

    float out[256 * 2];
    /* Stopped engine starts silent */
    mna_engine_process(&eng, out, 256u);
    for (int i = 0; i < 512; ++i) {
        MNA_ASSERT_TRUE(isfinite(out[i]));
        MNA_ASSERT_NEAR(out[i], 0.0f, 1e-6f);
    }

    /* Post PLAY command -> generates lively 4-track Acid audio within [-0.985, 0.985] */
    MNA_ASSERT_TRUE(mna_engine_post_play_toggle(&eng));
    float peak = 0.0f;
    for (int b = 0; b < 32; ++b) {
        mna_engine_process(&eng, out, 256u);
        for (int i = 0; i < 512; ++i) {
            MNA_ASSERT_TRUE(isfinite(out[i]));
            float a = fabsf(out[i]);
            if (a > peak) peak = a;
        }
    }
    MNA_ASSERT_TRUE(eng.seq.playing);
    MNA_ASSERT_TRUE(peak > 0.08f && peak <= 0.99f);
}

int main(void)
{
    MNA_RUN_TEST(test_spsc_basic_fifo);
    MNA_RUN_TEST(test_engine_play_and_audio_smoke);
    MNA_TEST_SUMMARY();
}
