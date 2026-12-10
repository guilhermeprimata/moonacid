#include "mna_test.h"
#include "mna_dsp_math.h"
#include "mna_osc.h"
#include "mna_filter.h"
#include "mna_env.h"
#include "mna_noise.h"
#include "mna_sat.h"
#include "mna_smooth.h"
#include <math.h>

static float test_nl_tanh(float x, float drive, void *ctx)
{
    (void)ctx;
    return mna_sat_asym_diode(x, drive);
}

MNA_TEST(test_dsp_polyblep_reduces_aliasing)
{
    const float sr = 44118.0f;
    const float f_high = 3500.0f;
    const int N = 4096;

    mna_osc_t blep_osc, naive_osc;
    mna_osc_init(&blep_osc);
    mna_osc_init(&naive_osc);
    mna_osc_set_freq(&blep_osc, f_high, sr);
    mna_osc_set_freq(&naive_osc, f_high, sr);

    /* Measure high-frequency energy (> ~10 kHz) via simple 1st-diff HP proxy.
     * Naive saw has strong aliasing steps; PolyBLEP smooths transitions -> lower HF roughness. */
    double hf_blep = 0.0;
    double hf_naive = 0.0;
    float prev_b = 0.0f, prev_n = 0.0f;
    for (int i = 0; i < N; ++i) {
        float b = mna_osc_tick(&blep_osc, MNA_WAVE_SAW);
        float n = mna_osc_tick_naive_saw(&naive_osc);
        MNA_ASSERT_TRUE(isfinite(b) && isfinite(n));
        if (i > 10) {
            double db = (double)(b - prev_b);
            double dn = (double)(n - prev_n);
            hf_blep  += db * db;
            hf_naive += dn * dn;
        }
        prev_b = b;
        prev_n = n;
    }
    MNA_ASSERT_TRUE(hf_blep < hf_naive);
}

MNA_TEST(test_dsp_filters_stable_at_high_resonance)
{
    const float sr = 44118.0f;
    mna_svf_t svf;
    mna_svf_init(&svf);
    mna_svf_set(&svf, 18000.0f, 20.0f, sr);

    mna_diode_ladder_t diode;
    mna_diode_init(&diode);
    diode.drive = 4.0f;

    for (int mode = 0; mode <= 1; ++mode) {
        diode.mode_18db = mode;
        mna_diode_set(&diode, 16000.0f, 1.0f, sr);
        for (int i = 0; i < 4096; ++i) {
            float in = (i == 0) ? 1.0f : ((i % 2 == 0) ? 0.5f : -0.5f);
            float lp, bp, hp;
            mna_svf_tick(&svf, in, &lp, &bp, &hp);
            float dy = mna_diode_tick(&diode, in);
            MNA_ASSERT_TRUE(isfinite(lp) && isfinite(bp) && isfinite(hp));
            MNA_ASSERT_TRUE(isfinite(dy));
            MNA_ASSERT_TRUE(fabsf(dy) < 10.0f);
        }
    }
}

MNA_TEST(test_dsp_envelope_and_smoother)
{
    const float sr = 44118.0f;
    mna_env_t env;
    mna_env_init(&env);
    mna_env_set_times(&env, 5.0f, 100.0f, sr);
    mna_env_trigger(&env, 1.0f);

    float max_v = 0.0f;
    for (int i = 0; i < 1000; ++i) {
        float v = mna_env_tick(&env);
        MNA_ASSERT_TRUE(isfinite(v) && v >= 0.0f);
        if (v > max_v) max_v = v;
    }
    MNA_ASSERT_TRUE(max_v >= 0.99f);

    for (int i = 0; i < 44118; ++i) {
        mna_env_tick(&env);
    }
    MNA_ASSERT_NEAR(env.value, 0.0f, 1e-4f);

    mna_smooth_t sm;
    mna_smooth_init(&sm, 0.0f, 10.0f, sr);
    mna_smooth_set_target(&sm, 1.0f);
    for (int i = 0; i < 4411; ++i) {
        mna_smooth_tick(&sm);
    }
    MNA_ASSERT_NEAR(sm.current, 1.0f, 1e-3f);
}

MNA_TEST(test_dsp_noise_and_oversampling)
{
    mna_noise_t n;
    mna_noise_init(&n, 42u);
    double sum_w = 0.0, sum_p = 0.0;
    for (int i = 0; i < 8192; ++i) {
        float w = mna_noise_white(&n);
        float p = mna_noise_pink(&n);
        MNA_ASSERT_TRUE(isfinite(w) && isfinite(p));
        MNA_ASSERT_TRUE(w >= -1.01f && w <= 1.01f);
        sum_w += w * w;
        sum_p += p * p;
    }
    MNA_ASSERT_TRUE(sum_w > 100.0 && sum_p > 10.0);

    mna_os2x_t os;
    mna_os2x_init(&os);
    float y = 0.0f;
    for (int i = 0; i < 64; ++i) {
        y = mna_os2x_process(&os, 0.5f, test_nl_tanh, 2.0f, NULL);
        MNA_ASSERT_TRUE(isfinite(y));
    }
    MNA_ASSERT_NEAR(y, mna_sat_asym_diode(0.5f, 2.0f), 1e-3f);
}

int main(void)
{
    MNA_RUN_TEST(test_dsp_polyblep_reduces_aliasing);
    MNA_RUN_TEST(test_dsp_filters_stable_at_high_resonance);
    MNA_RUN_TEST(test_dsp_envelope_and_smoother);
    MNA_RUN_TEST(test_dsp_noise_and_oversampling);
    MNA_TEST_SUMMARY();
}
