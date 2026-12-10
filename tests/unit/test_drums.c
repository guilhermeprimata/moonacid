#include "mna_test.h"
#include "mna/drums.h"
#include <math.h>

static double render_energy(float (*tick_fn)(void *), void *ctx, int frames)
{
    double e = 0.0;
    for (int i = 0; i < frames; ++i) {
        float s = tick_fn(ctx);
        if (!isfinite(s) || fabsf(s) > 2.0f) return -1.0;
        e += (double)s * (double)s;
    }
    return e;
}

static float kick_tick_wrap(void *ctx)   { return mna_kick_tick((mna_kick_t *)ctx); }
static float clap_tick_wrap(void *ctx)   { return mna_clap_tick((mna_clap_t *)ctx); }
static float hihats_tick_wrap(void *ctx) { return mna_hihats_tick((mna_hihats_t *)ctx); }
static float ride_tick_wrap(void *ctx)   { return mna_ride_tick((mna_ride_t *)ctx); }

MNA_TEST(test_drums_808_vs_909_and_stability)
{
    const float sr = 44118.0f;
    mna_drums_kit_t kit;
    mna_drums_init(&kit, sr);

    /* Kick 808 vs 909 */
    kit.kick.params.style = MNA_STYLE_808;
    mna_kick_trigger(&kit.kick, true);
    double e808 = render_energy(kick_tick_wrap, &kit.kick, 22059);
    MNA_ASSERT_TRUE(e808 > 10.0);

    kit.kick.params.style = MNA_STYLE_909;
    mna_kick_trigger(&kit.kick, true);
    double e909 = render_energy(kick_tick_wrap, &kit.kick, 22059);
    MNA_ASSERT_TRUE(e909 > 10.0);
    MNA_ASSERT_TRUE(fabs(e808 - e909) > 1.0);

    /* Clap 808 vs 909 */
    kit.clap.params.style = MNA_STYLE_808;
    mna_clap_trigger(&kit.clap, true);
    MNA_ASSERT_TRUE(render_energy(clap_tick_wrap, &kit.clap, 15000) > 0.5);
    kit.clap.params.style = MNA_STYLE_909;
    mna_clap_trigger(&kit.clap, true);
    MNA_ASSERT_TRUE(render_energy(clap_tick_wrap, &kit.clap, 15000) > 0.5);

    /* Ride 909 vs 808 */
    kit.ride.params.style = MNA_STYLE_909;
    mna_ride_trigger(&kit.ride, true);
    MNA_ASSERT_TRUE(render_energy(ride_tick_wrap, &kit.ride, 22059) > 0.5);
    kit.ride.params.style = MNA_STYLE_808;
    mna_ride_trigger(&kit.ride, true);
    MNA_ASSERT_TRUE(render_energy(ride_tick_wrap, &kit.ride, 22059) > 0.5);

    /* Hihats 808 vs 909 */
    kit.hihats.params.style = MNA_STYLE_808;
    mna_hihats_trigger(&kit.hihats, true, true);
    MNA_ASSERT_TRUE(render_energy(hihats_tick_wrap, &kit.hihats, 15000) > 0.2);
    kit.hihats.params.style = MNA_STYLE_909;
    mna_hihats_trigger(&kit.hihats, true, true);
    MNA_ASSERT_TRUE(render_energy(hihats_tick_wrap, &kit.hihats, 15000) > 0.2);
}

MNA_TEST(test_hihats_open_closed_choke)
{
    const float sr = 44118.0f;
    mna_hihats_t hats;
    mna_hihats_init(&hats, sr);

    mna_hihats_trigger(&hats, true, false); /* open hat */
    for (int i = 0; i < 400; ++i) {
        (void)mna_hihats_tick(&hats);
    }
    MNA_ASSERT_TRUE(hats.open_env.stage != MNA_ENV_IDLE);

    /* Trigger closed hat -> must choke open hat within ~4 ms */
    mna_hihats_trigger(&hats, false, false);
    MNA_ASSERT_TRUE(hats.choking);
    for (int i = 0; i < 300; ++i) {
        float s = mna_hihats_tick(&hats);
        MNA_ASSERT_TRUE(isfinite(s));
    }
    MNA_ASSERT_FALSE(hats.choking);
    MNA_ASSERT_EQ_INT(hats.open_env.stage, MNA_ENV_IDLE);
}

int main(void)
{
    MNA_RUN_TEST(test_drums_808_vs_909_and_stability);
    MNA_RUN_TEST(test_hihats_open_closed_choke);
    MNA_TEST_SUMMARY();
}
