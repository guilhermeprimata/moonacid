/* MOONACID v2.0 Offline Verification & 3-Scene Audio Suite */
#include "mna/engine.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void write_u16_le(FILE *f, uint16_t v)
{
    uint8_t b[2] = { (uint8_t)(v & 0xFFu), (uint8_t)((v >> 8) & 0xFFu) };
    fwrite(b, 1, 2, f);
}

static void write_u32_le(FILE *f, uint32_t v)
{
    uint8_t b[4] = {
        (uint8_t)(v & 0xFFu), (uint8_t)((v >> 8) & 0xFFu),
        (uint8_t)((v >> 16) & 0xFFu), (uint8_t)((v >> 24) & 0xFFu)
    };
    fwrite(b, 1, 4, f);
}

static bool write_wav_stereo_16(const char *path, const float *lr, uint32_t frames, uint32_t sr)
{
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    uint32_t data_bytes = frames * 4u;
    fwrite("RIFF", 1, 4, f);
    write_u32_le(f, 36u + data_bytes);
    fwrite("WAVEfmt ", 1, 8, f);
    write_u32_le(f, 16u);
    write_u16_le(f, 1u);
    write_u16_le(f, 2u);
    write_u32_le(f, sr);
    write_u32_le(f, sr * 4u);
    write_u16_le(f, 4u);
    write_u16_le(f, 16u);
    fwrite("data", 1, 4, f);
    write_u32_le(f, data_bytes);
    for (uint32_t i = 0u; i < frames * 2u; ++i) {
        float v = mna_clampf(lr[i], -1.0f, 1.0f);
        int16_t s = (int16_t)(v * 32767.0f);
        write_u16_le(f, (uint16_t)s);
    }
    fclose(f);
    return true;
}

int main(int argc, char **argv)
{
    const char *out_dir = (argc > 1) ? argv[1] : "out/verify_moonacid";
    const uint32_t sr = MNA_DEFAULT_SAMPLE_RATE;
    const uint32_t frames = sr * 4u;
    float *buf = (float *)malloc((size_t)frames * 2u * sizeof(float));
    if (!buf) return 1;

    static mna_engine_t eng;
    const char *names[3] = { "scene1_acid_house", "scene2_techno_909", "scene3_rave_chop" };
    const uint8_t styles[3] = { MNA_STYLE_ACID_HOUSE, MNA_STYLE_TECHNO_909, MNA_STYLE_RAVE_92 };

    printf("=== MOONACID v2.0 3-SCENE VERIFICATION @ %u Hz ===\n", sr);
    for (int s = 0; s < 3; ++s) {
        mna_engine_init(&eng, sr);
        eng.project.style = styles[s];
        uint32_t seed = 0x303909u + (uint32_t)s * 777u;
        mna_gen_full_track(&eng.project, &seed);
        if (s == 2) {
            eng.project.fx.flt_mix = 45u;
            eng.project.fx.sat_mix = 45u;
            eng.project.fx.dly_mix = 35u;
            eng.project.fx.rev_mix = 35u;
            mna_automix_set_active(&eng.seq.automix, &eng.project, true);
        }
        mna_engine_sync_params(&eng);
        mna_seq_start(&eng.seq, &eng.project);

        clock_t t0 = clock();
        for (uint32_t done = 0u; done < frames; done += 256u) {
            uint32_t chunk = (frames - done < 256u) ? (frames - done) : 256u;
            if (s == 2 && done >= frames / 2u && done < (frames * 3u) / 4u) {
                mna_chop_set_keys(&eng.mixer.chop, (1u << 4) | (1u << 3), 2u, 1u);
            } else {
                mna_chop_set_keys(&eng.mixer.chop, 0u, 255u, 255u);
            }
            mna_engine_process(&eng, &buf[2u * done], chunk);
        }
        double ms = ((double)(clock() - t0) / (double)CLOCKS_PER_SEC) * 1000.0;

        float peak = 0.0f;
        uint32_t nans = 0u;
        for (uint32_t i = 0u; i < frames * 2u; ++i) {
            if (!isfinite(buf[i])) nans++;
            else if (fabsf(buf[i]) > peak) peak = fabsf(buf[i]);
        }
        char path[512];
        snprintf(path, sizeof(path), "%s/moonacid_v2_%s.wav", out_dir, names[s]);
        (void)write_wav_stereo_16(path, buf, frames, sr);
        printf("%s: peak=%.4f nans=%u host_ms=%.1f\n", names[s], peak, nans, ms);
        if (nans > 0u || peak > 1.001f) { free(buf); return 2; }
    }

    free(buf);
    return 0;
}
