#include "mna_test.h"
#include "mna/voices.h"
#include <math.h>
#include <string.h>

static double buf_energy(const float *l, const float *r, uint32_t n)
{
    double e = 0.0;
    for (uint32_t i = 0u; i < n; ++i) {
        if (!isfinite(l[i]) || !isfinite(r[i])) return -1.0;
        e += (double)l[i] * l[i] + (double)r[i] * r[i];
    }
    return e;
}

MNA_TEST(test_all_6_drum_kits_and_hat_choke)
{
    const float sr = 44118.0f;
    static float l[1024], r[1024];
    mna_drums_t d;
    mna_track_cfg_t cfg;
    memset(&cfg, 0, sizeof(cfg));

    /* All 6 Acid Techno/House 808/909 kits produce finite punchy energy */
    for (uint8_t k = 0u; k < MNA_NUM_PRESETS; ++k) {
        mna_drums_init(&d, sr);
        cfg.preset = k;
        mna_preset_defaults(MNA_TRK_DRUMS, k, cfg.p);
        mna_drums_trigger(&d, MNA_DRUM_BIT_KICK | MNA_DRUM_BIT_SNARE | MNA_DRUM_BIT_CLAP | MNA_DRUM_BIT_OH | MNA_DRUM_BIT_RIDE, 115u, MNA_DRUM_BIT_KICK, &cfg);
        mna_drums_process(&d, &cfg, l, r, 1024u);
        MNA_ASSERT_TRUE(buf_energy(l, r, 1024u) > 5.0);
        MNA_ASSERT_TRUE(d.kick_env_out > 0.0f);
    }

    /* Open hat choked smoothly by closed hat */
    mna_drums_init(&d, sr);
    cfg.preset = MNA_KIT_909_TECHNO;
    mna_preset_defaults(MNA_TRK_DRUMS, cfg.preset, cfg.p);
    mna_drums_trigger(&d, MNA_DRUM_BIT_OH, 110u, 0u, &cfg);
    mna_drums_process(&d, &cfg, l, r, 256u);
    MNA_ASSERT_EQ_INT(d.oh_active, 1);

    mna_drums_trigger(&d, MNA_DRUM_BIT_CH, 110u, 0u, &cfg);
    MNA_ASSERT_TRUE(d.oh_choke_mul < 1.0f);
    for (int i = 0; i < 4; ++i) {
        mna_drums_process(&d, &cfg, l, r, 256u);
    }
    MNA_ASSERT_EQ_INT(d.oh_active, 0);
}

MNA_TEST(test_all_24_presets_acid_b_stereo_and_rave_hi)
{
    const float sr = 44118.0f;
    static float l[1024], r[1024];

    /* ACID A (6 presets, strict mono) & ACID B (6 presets, stereo Haas + HPF) */
    for (uint8_t p = 0u; p < MNA_NUM_PRESETS; ++p) {
        mna_acid_track_t a, b;
        mna_acid_track_init(&a, sr, false);
        mna_acid_track_init(&b, sr, true);

        mna_track_cfg_t ca = { .preset = p };
        mna_track_cfg_t cb = { .preset = p };
        mna_preset_defaults(MNA_TRK_ACID_A, p, ca.p);
        mna_preset_defaults(MNA_TRK_ACID_B, p, cb.p);

        mna_acid_track_note_on(&a, 36u, true, false, &ca);
        mna_acid_track_process(&a, &ca, l, r, 1024u);
        MNA_ASSERT_TRUE(buf_energy(l, r, 1024u) > 0.5);
        for (int i = 0; i < 1024; ++i) {
            MNA_ASSERT_NEAR(l[i], r[i], 1e-6f); /* ACID A strict mono */
        }

        mna_acid_track_note_on(&b, 55u, true, false, &cb);
        mna_acid_track_process(&b, &cb, l, r, 1024u);
        MNA_ASSERT_TRUE(buf_energy(l, r, 1024u) > 0.2);
        double stereo_diff = 0.0;
        for (int i = 0; i < 1024; ++i) stereo_diff += fabs((double)l[i] - (double)r[i]);
        MNA_ASSERT_TRUE(stereo_diff > 0.1); /* ACID B stereo spread active */
    }

    /* RAVE HI (6 presets, 2-voice polyphony) */
    for (uint8_t p = 0u; p < MNA_NUM_PRESETS; ++p) {
        mna_rave_hi_t rh;
        mna_rave_hi_init(&rh, sr);
        mna_track_cfg_t cr = { .preset = p };
        mna_preset_defaults(MNA_TRK_RAVE_HI, p, cr.p);
        mna_rave_hi_note_on(&rh, 64u, 110u, false, &cr);
        mna_rave_hi_note_on(&rh, 71u, 100u, false, &cr);
        mna_rave_hi_process(&rh, &cr, l, r, 1024u);
        MNA_ASSERT_TRUE(buf_energy(l, r, 1024u) > 0.05);
    }
}

int main(void)
{
    MNA_RUN_TEST(test_all_6_drum_kits_and_hat_choke);
    MNA_RUN_TEST(test_all_24_presets_acid_b_stereo_and_rave_hi);
    MNA_TEST_SUMMARY();
}
