#include "mna_test.h"
#include "mna/mixer.h"
#include <math.h>

MNA_TEST(test_mixer_channel_order_and_group_mutes)
{
    MNA_ASSERT_EQ_INT(MNA_CH_DRUMS_GROUP, 0);
    MNA_ASSERT_EQ_INT(MNA_CH_KICK, 1);
    MNA_ASSERT_EQ_INT(MNA_CH_ELSEKICK_GROUP, 2);
    MNA_ASSERT_EQ_INT(MNA_CH_RIDE, 3);
    MNA_ASSERT_EQ_INT(MNA_CH_CLAP, 4);
    MNA_ASSERT_EQ_INT(MNA_CH_HIHATS, 5);
    MNA_ASSERT_EQ_INT(MNA_CH_ACID_A, 6);
    MNA_ASSERT_EQ_INT(MNA_CH_ACID_B, 7);

    mna_mixer_t mx;
    mna_mixer_init(&mx, 44118.0f);
    mx.delay.return_level = 0.0f;
    mx.reverb.return_level = 0.0f;

    /* Mute Drums Group -> silences Kick..Hihats, keeps ACID A */
    mx.strips[MNA_CH_DRUMS_GROUP].mute = true;
    float l = 0.0f, r = 0.0f;
    for (int i = 0; i < 512; ++i) {
        mna_mixer_process_frame(&mx, 0.5f, 0.3f, 0.3f, 0.3f, 0.0f, 0.0f, &l, &r);
    }
    MNA_ASSERT_NEAR(l, 0.0f, 1e-5f);
    MNA_ASSERT_NEAR(r, 0.0f, 1e-5f);

    mna_mixer_process_frame(&mx, 0.5f, 0.3f, 0.3f, 0.3f, 0.4f, 0.0f, &l, &r);
    MNA_ASSERT_TRUE(fabsf(l) > 0.05f);

    /* Unmute Drums Group, mute Elsekick Group -> silences 4..6 while Kick plays */
    mx.strips[MNA_CH_DRUMS_GROUP].mute = false;
    mx.strips[MNA_CH_ELSEKICK_GROUP].mute = true;
    for (int i = 0; i < 512; ++i) {
        mna_mixer_process_frame(&mx, 0.0f, 0.4f, 0.4f, 0.4f, 0.0f, 0.0f, &l, &r);
    }
    MNA_ASSERT_NEAR(l, 0.0f, 1e-5f);

    mna_mixer_process_frame(&mx, 0.6f, 0.4f, 0.4f, 0.4f, 0.0f, 0.0f, &l, &r);
    MNA_ASSERT_TRUE(fabsf(l) > 0.1f);
}

MNA_TEST(test_mixer_sidechain_and_limiter)
{
    mna_mixer_t mx;
    mna_mixer_init(&mx, 44118.0f);
    mx.delay.return_level = 0.0f;
    mx.reverb.return_level = 0.0f;
    mx.master.comp.amount = 0.0f;

    /* Measure ACID A RMS without kick */
    double rms_no_kick = 0.0;
    for (int i = 0; i < 1024; ++i) {
        float l, r;
        mna_mixer_process_frame(&mx, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f, 0.0f, &l, &r);
        rms_no_kick += (double)l * (double)l;
    }

    /* Measure ACID A RMS with strong kick sidechain (mute Drums Group so only ACID A is heard) */
    mna_mixer_init(&mx, 44118.0f);
    mx.delay.return_level = 0.0f;
    mx.reverb.return_level = 0.0f;
    mx.master.comp.amount = 0.0f;
    mx.strips[MNA_CH_DRUMS_GROUP].mute = true;
    mx.sc_to_acid_a = 1.0f;

    double rms_with_sc = 0.0;
    for (int i = 0; i < 1024; ++i) {
        float l, r;
        mna_mixer_process_frame(&mx, 0.9f, 0.0f, 0.0f, 0.0f, 0.5f, 0.0f, &l, &r);
        rms_with_sc += (double)l * (double)l;
    }
    MNA_ASSERT_TRUE(rms_with_sc < rms_no_kick * 0.85);

    /* Limiter prevents output > 1.0 (0 dBFS) even on huge input */
    mna_mixer_init(&mx, 44118.0f);
    mx.master.master_gain = 4.0f;
    for (int i = 0; i < 1024; ++i) {
        float l, r;
        mna_mixer_process_frame(&mx, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, &l, &r);
        MNA_ASSERT_TRUE(isfinite(l) && isfinite(r));
        MNA_ASSERT_TRUE(fabsf(l) <= 1.0f && fabsf(r) <= 1.0f);
    }
}

int main(void)
{
    MNA_RUN_TEST(test_mixer_channel_order_and_group_mutes);
    MNA_RUN_TEST(test_mixer_sidechain_and_limiter);
    MNA_TEST_SUMMARY();
}
