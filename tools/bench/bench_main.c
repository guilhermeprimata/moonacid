/* MOONACID v2.0 CPU Benchmark Tool (worst-case 4 tracks + CHOP + all 4 Global FX) */
#include "mna/engine.h"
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
    double max_load = 70.0;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--max-load") == 0 && i + 1 < argc) max_load = atof(argv[++i]);
    }

    const uint32_t sr = MNA_DEFAULT_SAMPLE_RATE;
    const uint32_t frames = sr * 4u;
    static mna_engine_t eng;
    mna_engine_init(&eng, sr);

    /* Worst case: all 4 tracks active + CHOP + all 4 Global FX ON */
    eng.project.fx.flt_mix = 60u;
    eng.project.fx.sat_mix = 50u;
    eng.project.fx.dly_mix = 40u;
    eng.project.fx.rev_mix = 40u;
    mna_chop_set_keys(&eng.mixer.chop, (1u << 2) | (1u << 1), 1u, 0u);
    mna_seq_start(&eng.seq, &eng.project);

    float blk[256 * 2];
    double t0 = now_sec();
    volatile float sink = 0.0f;
    for (uint32_t done = 0u; done < frames; done += 256u) {
        uint32_t chunk = (frames - done < 256u) ? (frames - done) : 256u;
        mna_engine_process(&eng, blk, chunk);
        sink += blk[0];
    }
    double elapsed = now_sec() - t0;
    (void)sink;

    double host_pct = (elapsed / 4.0) * 100.0;
    double est_fm1_pct = host_pct * 12.0;
    printf("MOONACID v2.0 Bench (4-trk+CHOP+4FX @ 44.1kHz): host=%.2f%%, est_fm1=%.2f%% (limit=%.1f%%)\n",
           host_pct, est_fm1_pct, max_load);
    return (est_fm1_pct <= max_load) ? 0 : 1;
}
