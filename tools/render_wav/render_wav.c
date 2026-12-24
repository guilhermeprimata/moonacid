/* MOONACID v2.0 Offline WAV Renderer */
#include "mna/engine.h"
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
    if (!f) return 1;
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
        float s = mna_clampf(lr[i], -1.0f, 1.0f);
        int16_t pcm = (int16_t)(s * 32767.0f);
        write_u16_le(f, (uint16_t)pcm);
    }
    fclose(f);
    return 0;
}

int main(int argc, char **argv)
{
    const char *out_path = "out/renders/moonacid_v2.wav";
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) out_path = argv[++i];
    }

    const uint32_t sr = MNA_DEFAULT_SAMPLE_RATE;
    const uint32_t frames = sr * 4u;
    float *buf = (float *)calloc((size_t)frames * 2u, sizeof(float));
    if (!buf) return 1;

    static mna_engine_t eng;
    mna_engine_init(&eng, sr);
    mna_seq_start(&eng.seq, &eng.project);
    for (uint32_t done = 0u; done < frames; done += 128u) {
        uint32_t chunk = (frames - done < 128u) ? (frames - done) : 128u;
        mna_engine_process(&eng, &buf[2u * done], chunk);
    }

    int rc = save_wav_stereo_f32(out_path, buf, frames, sr);
    free(buf);
    if (rc == 0) printf("Rendered %s (%u frames @ %u Hz)\n", out_path, frames, sr);
    return rc;
}
