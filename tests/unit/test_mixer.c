#include "mna_test.h"
#include "mna/fx.h"
#include "mna/engine.h"
#include <math.h>
#include <string.h>

MNA_TEST(test_mixer_mute_solo_sidechain_and_limiter)
{
    static mna_project_t proj;
    mna_project_init_default(&proj);
    proj.fx.flt_mix = 0u;
    proj.fx.sat_mix = 0u;
    proj.fx.dly_mix = 0u;
    proj.fx.rev_mix = 0u;

    static mna_mixer_fx_t mx;
    mna_mixer_fx_init(&mx, 44118.0f);

    static float zero[256], sig[256], out[256 * 2];
    memset(zero, 0, sizeof(zero));
    for (int i = 0; i < 256; ++i) sig[i] = 0.45f;

    const float *in_l[MNA_NUM_TRACKS] = { zero, sig, zero, zero };
    const float *in_r[MNA_NUM_TRACKS] = { zero, sig, zero, zero };

    /* Measure ACID A without kick sidechain */
    for (int b = 0; b < 4; ++b) mna_mixer_fx_process(&mx, &proj, in_l, in_r, 0.0f, out, 256u);
    float level_dry = fabsf(out[510]);
    MNA_ASSERT_TRUE(level_dry > 0.25f);

    /* Measure ACID A with strong kick sidechain -> visibly ducked */
    proj.sidechain = 100u;
    for (int b = 0; b < 4; ++b) mna_mixer_fx_process(&mx, &proj, in_l, in_r, 1.0f, out, 256u);
    float level_sc = fabsf(out[510]);
    MNA_ASSERT_TRUE(level_sc < level_dry * 0.70f);

    /* Soloing RAVE HI silences ACID A */
    proj.tracks[MNA_TRK_RAVE_HI].solo = 1u;
    for (int b = 0; b < 8; ++b) mna_mixer_fx_process(&mx, &proj, in_l, in_r, 0.0f, out, 256u);
    MNA_ASSERT_NEAR(out[510], 0.0f, 1e-4f);
    proj.tracks[MNA_TRK_RAVE_HI].solo = 0u;

    /* Brickwall limiter enforces <= 0.985 on extreme overdrive */
    for (int i = 0; i < 256; ++i) sig[i] = 4.0f;
    mx.master_gain = 1.5f;
    const float *loud[MNA_NUM_TRACKS] = { sig, sig, sig, sig };
    mna_mixer_fx_process(&mx, &proj, loud, loud, 0.0f, out, 256u);
    for (int i = 0; i < 512; ++i) {
        MNA_ASSERT_TRUE(isfinite(out[i]));
        MNA_ASSERT_TRUE(fabsf(out[i]) <= 0.986f);
    }
}

MNA_TEST(test_chop_engine_and_per_track_chop_mix)
{
    static mna_project_t proj;
    mna_project_init_default(&proj);
    proj.fx.flt_mix = proj.fx.sat_mix = proj.fx.dly_mix = proj.fx.rev_mix = 0u;

    static mna_mixer_fx_t mx;
    mna_mixer_fx_init(&mx, 44118.0f);

    static float tone[256], zero[256], out[256 * 2];
    memset(zero, 0, sizeof(zero));
    for (int i = 0; i < 256; ++i) tone[i] = 0.5f * mna_fast_sin_phase((float)i * (440.0f / 44118.0f));
    const float *in_l[MNA_NUM_TRACKS] = { zero, tone, zero, zero };
    const float *in_r[MNA_NUM_TRACKS] = { zero, tone, zero, zero };

    /* Feed audio into CHOP buffer */
    for (int b = 0; b < 8; ++b) mna_mixer_fx_process(&mx, &proj, in_l, in_r, 0.0f, out, 256u);

    /* Black key 7 = SLIP CUT (mutes chop_bus completely):
     * At chop_mix = 100%, output is silent; at chop_mix = 0%, dry signal passes untouched! */
    proj.tracks[MNA_TRK_ACID_A].chop_mix = 100u;
    mna_chop_set_keys(&mx.chop, (1u << 17), 255u, 7u);
    mna_mixer_fx_process(&mx, &proj, in_l, in_r, 0.0f, out, 256u);
    double e_cut = 0.0;
    for (int i = 0; i < 512; ++i) e_cut += (double)out[i] * out[i];
    MNA_ASSERT_TRUE(e_cut < 1e-6);

    proj.tracks[MNA_TRK_ACID_A].chop_mix = 0u;
    mna_mixer_fx_process(&mx, &proj, in_l, in_r, 0.0f, out, 256u);
    double e_dry = 0.0;
    for (int i = 0; i < 512; ++i) e_dry += (double)out[i] * out[i];
    MNA_ASSERT_TRUE(e_dry > 5.0);

    /* Verify all 16 white and 11 black CHOP pads run cleanly without NaN/Inf */
    proj.tracks[MNA_TRK_ACID_A].chop_mix = 100u;
    for (uint8_t w = 0u; w < 16u; ++w) {
        mna_chop_set_keys(&mx.chop, 1u, w, 255u);
        mna_mixer_fx_process(&mx, &proj, in_l, in_r, 0.0f, out, 256u);
        for (int i = 0; i < 512; ++i) MNA_ASSERT_TRUE(isfinite(out[i]));
    }
    for (uint8_t b = 0u; b < 11u; ++b) {
        mna_chop_set_keys(&mx.chop, 2u, 255u, b);
        mna_mixer_fx_process(&mx, &proj, in_l, in_r, 0.0f, out, 256u);
        for (int i = 0; i < 512; ++i) MNA_ASSERT_TRUE(isfinite(out[i]));
    }
}

int main(void)
{
    MNA_RUN_TEST(test_mixer_mute_solo_sidechain_and_limiter);
    MNA_RUN_TEST(test_chop_engine_and_per_track_chop_mix);
    MNA_TEST_SUMMARY();
}
