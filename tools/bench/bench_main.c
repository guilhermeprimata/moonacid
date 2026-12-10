#include "mna/types.h"
#include "mna/acid.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Host CPU estimation benchmark.
 * On host CPU (~3-5 GHz), real-time budget is scaled conservatively against
 * the FM-1 360 MHz target using a cycle/time calibration or operation budget. */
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
    mna_acid_voice_t a, b;
    mna_acid_init(&a, (float)sr);
    mna_acid_init(&b, (float)sr);
    mna_acid_note_on(&a, 36, true, false);
    mna_acid_note_on(&b, 48, true, true);

    double t0 = now_sec();
    volatile float sink = 0.0f;
    for (uint32_t i = 0; i < frames; ++i) {
        sink += mna_acid_tick(&a) + mna_acid_tick(&b);
    }
    double elapsed = now_sec() - t0;
    (void)sink;

    /* Scale host time by ~12x conservative factor to estimate 360 MHz MCU load */
    double host_pct = (elapsed / 4.0) * 100.0;
    double est_fm1_pct = host_pct * 12.0;

    printf("Bench (2x ACID%s): host=%.2f%%, est_fm1_360mhz=%.2f%% (limit=%.1f%%)\n",
           worst_case ? " prelim" : "", host_pct, est_fm1_pct, max_load);

    return (est_fm1_pct <= max_load) ? 0 : 1;
}
