#include "mna/types.h"
#include "mna/acid.h"
#include "mna/drums.h"
#include "mna/mixer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double now_sec(void)
{
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

int main(int argc, char **argv)
{
    int worst_case = 0;
    double max_load = 70.0;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--worst-case") == 0) {
            worst_case = 1;
        } else if (strcmp(argv[i], "--max-load") == 0 && i + 1 < argc) {
            max_load = atof(argv[++i]);
        }
    }

    const uint32_t sr = MNA_DEFAULT_SAMPLE_RATE;
    const uint32_t frames = sr * 4u; /* 4 seconds */

    mna_acid_voice_t acid_a, acid_b;
    mna_drums_kit_t drums;
    mna_mixer_t mx;

    mna_acid_init(&acid_a, (float)sr);
    mna_acid_init(&acid_b, (float)sr);
    mna_drums_init(&drums, (float)sr);
    mna_mixer_init(&mx, (float)sr);

    /* Worst-case: all 6 voices sounding + DJ filter + bitcrusher + delay + reverb + sidechain */
    acid_a.params.extended_mode = true;
    acid_b.params.extended_mode = true;
    mx.master.dj_filter = 0.35f;
    mx.master.crush_mix = 0.25f;

    mna_acid_note_on(&acid_a, 36, true, false);
    mna_acid_note_on(&acid_b, 48, true, true);
    mna_kick_trigger(&drums.kick, true);
    mna_ride_trigger(&drums.ride, true);
    mna_clap_trigger(&drums.clap, true);
    mna_hihats_trigger(&drums.hihats, true, true);

    double t0 = now_sec();
    volatile float sink = 0.0f;
    for (uint32_t i = 0; i < frames; ++i) {
        if ((i & 4095u) == 0u) {
            mna_kick_trigger(&drums.kick, true);
            mna_ride_trigger(&drums.ride, true);
            mna_clap_trigger(&drums.clap, true);
            mna_hihats_trigger(&drums.hihats, true, true);
        }
        float k = mna_kick_tick(&drums.kick);
        float r = mna_ride_tick(&drums.ride);
        float c = mna_clap_tick(&drums.clap);
        float h = mna_hihats_tick(&drums.hihats);
        float a = mna_acid_tick(&acid_a);
        float b = mna_acid_tick(&acid_b);
        float ol = 0.0f, or_ = 0.0f;
        mna_mixer_process_frame(&mx, k, r, c, h, a, b, &ol, &or_);
        sink += ol + or_;
    }
    double elapsed = now_sec() - t0;
    (void)sink;

    /* Conservative 12x scaling factor from host CPU to 360 MHz embedded target */
    double host_pct = (elapsed / 4.0) * 100.0;
    double est_fm1_pct = host_pct * 12.0;

    printf("Bench (%s): host=%.2f%%, est_fm1_360mhz=%.2f%% (limit=%.1f%%)\n",
           worst_case ? "worst-case 6v+8ch+FX" : "full", host_pct, est_fm1_pct, max_load);

    return (est_fm1_pct <= max_load) ? 0 : 1;
}
