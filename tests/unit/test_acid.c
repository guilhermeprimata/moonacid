#include "mna_test.h"
#include "mna/acid.h"
#include <math.h>

MNA_TEST(test_acid_accent_sweep_accumulates)
{
    mna_acid_voice_t v;
    mna_acid_init(&v, 44118.0f);

    mna_acid_note_on(&v, 36, true, false);
    float cap_after_1 = v.accent_sweep_cap;
    for (int i = 0; i < 200; ++i) {
        (void)mna_acid_tick(&v);
    }
    mna_acid_note_on(&v, 36, true, false);
    float cap_after_2 = v.accent_sweep_cap;

    MNA_ASSERT_TRUE(cap_after_1 > 0.5f);
    MNA_ASSERT_TRUE(cap_after_2 > cap_after_1);
}

MNA_TEST(test_acid_slide_glides_without_retrigger)
{
    mna_acid_voice_t v;
    mna_acid_init(&v, 44118.0f);

    mna_acid_note_on(&v, 36, false, false);
    for (int i = 0; i < 4000; ++i) {
        (void)mna_acid_tick(&v);
    }
    float env_before = v.meg_env.value;

    /* Trigger next note with slide active on previous step */
    v.sliding = true;
    mna_acid_note_on(&v, 48, false, true);
    /* Should NOT jump immediately to 48 and should NOT reset MEG to 1.0 */
    MNA_ASSERT_NEAR(v.curr_midi, 36.0f, 0.01f);
    MNA_ASSERT_TRUE(v.meg_env.value <= env_before + 0.01f);

    /* After ~60 ms (2647 samples), curr_midi should move ~63% toward 48 */
    for (int i = 0; i < 2647; ++i) {
        float s = mna_acid_tick(&v);
        MNA_ASSERT_TRUE(isfinite(s));
    }
    MNA_ASSERT_TRUE(v.curr_midi > 42.0f && v.curr_midi < 46.5f);
}

MNA_TEST(test_acid_modes_18_24_and_devilfish)
{
    mna_acid_voice_t v;
    mna_acid_init(&v, 44118.0f);

    mna_acid_params_t p = v.params;
    p.waveform = MNA_ACID_WAVE_SQUARE;
    p.resonance = 0.98f;
    p.overdrive = 0.95f;
    p.filter_18db = false;
    p.extended_mode = true;
    p.decay_ms = 2400.0f;
    p.filter_tracking = 0.8f;
    mna_acid_set_params(&v, &p);

    mna_acid_note_on(&v, 48, true, false);
    double rms2 = 0.0;
    for (int i = 0; i < 8820; ++i) {
        float s = mna_acid_tick(&v);
        MNA_ASSERT_TRUE(isfinite(s));
        MNA_ASSERT_TRUE(fabsf(s) <= 1.51f);
        rms2 += (double)s * (double)s;
    }
    MNA_ASSERT_TRUE(rms2 > 1.0);
}

int main(void)
{
    MNA_RUN_TEST(test_acid_accent_sweep_accumulates);
    MNA_RUN_TEST(test_acid_slide_glides_without_retrigger);
    MNA_RUN_TEST(test_acid_modes_18_24_and_devilfish);
    MNA_TEST_SUMMARY();
}
