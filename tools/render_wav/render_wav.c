#include "mna/types.h"
#include "mna_osc.h"
#include "mna_filter.h"
#include "mna_env.h"
#include "mna_noise.h"
#include "mna_sat.h"
#include "mna_smooth.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void write_u16_le(FILE *f, uint16_t v)
{
    uint8_t b[2] = { (uint8_t)(v & 0xFFu), (uint8_t)((v >> 8) & 0xFFu) };
    fwrite(b, 1, 2, f);
}

static void write_u32_le(FILE *f, uint32_t v)
{
    uint8_t b[4] = {
        (uint8_t)(v & 0xFFu),
        (uint8_t)((v >> 8) & 0xFFu),
        (uint8_t)((v >> 16) & 0xFFu),
        (uint8_t)((v >> 24) & 0xFFu)
    };
    fwrite(b, 1, 4, f);
}

static int save_wav_stereo_f32(const char *path, const float *lr, uint32_t frames, uint32_t sr)
{
    FILE *f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "render_wav: failed to open '%s'\n", path);
        return 1;
    }

    uint32_t data_bytes = frames * 2u * 2u; /* 16-bit stereo */
    fwrite("RIFF", 1, 4, f);
    write_u32_le(f, 36u + data_bytes);
    fwrite("WAVE", 1, 4, f);

    fwrite("fmt ", 1, 4, f);
    write_u32_le(f, 16u);
    write_u16_le(f, 1u);       /* PCM */
    write_u16_le(f, 2u);       /* stereo */
    write_u32_le(f, sr);
    write_u32_le(f, sr * 4u);
    write_u16_le(f, 4u);
    write_u16_le(f, 16u);

    fwrite("data", 1, 4, f);
    write_u32_le(f, data_bytes);

    for (uint32_t i = 0; i < frames * 2u; ++i) {
        float s = mna_clampf(lr[i], -1.0f, 1.0f);
        int16_t pcm = (int16_t)(s * 32767.0f);
        write_u16_le(f, (uint16_t)pcm);
    }

    fclose(f);
    return 0;
}

int main(int argc, char **argv)
{
    const char *voice = "dsp_test";
    const char *out_path = "out/renders/f2_dsp_test.wav";

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--voice") == 0 && i + 1 < argc) {
            voice = argv[++i];
        } else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
            out_path = argv[++i];
        }
    }

    const uint32_t sr = MNA_DEFAULT_SAMPLE_RATE;
    const uint32_t frames = sr * 2u; /* 2 seconds */
    float *buf = (float *)calloc((size_t)frames * 2u, sizeof(float));
    if (!buf) {
        return 1;
    }

    if (strcmp(voice, "dsp_test") == 0 || strcmp(voice, "polyblep") == 0) {
        mna_osc_t osc;
        mna_diode_ladder_t filt;
        mna_env_t env;
        mna_osc_init(&osc);
        mna_diode_init(&filt);
        mna_env_init(&env);
        mna_osc_set_freq(&osc, 110.0f, (float)sr);
        mna_env_set_times(&env, 2.0f, 350.0f, (float)sr);
        mna_env_trigger(&env, 1.0f);

        for (uint32_t n = 0; n < frames; ++n) {
            if (n % (sr / 4u) == 0u) {
                mna_env_trigger(&env, 1.0f);
            }
            float ev = mna_env_tick(&env);
            mna_diode_set(&filt, 180.0f + ev * 3200.0f, 0.75f, (float)sr);
            float s = mna_diode_tick(&filt, mna_osc_tick(&osc, MNA_WAVE_SAW)) * ev * 0.6f;
            buf[2u * n] = s;
            buf[2u * n + 1u] = s;
        }
    } else {
        fprintf(stderr, "render_wav: unknown voice '%s'\n", voice);
        free(buf);
        return 1;
    }

    int rc = save_wav_stereo_f32(out_path, buf, frames, sr);
    free(buf);
    if (rc == 0) {
        printf("Rendered %s (%u frames @ %u Hz)\n", out_path, frames, sr);
    }
    return rc;
}
