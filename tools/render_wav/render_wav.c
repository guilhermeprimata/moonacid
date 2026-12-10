#include "mna/types.h"
#include "mna/acid.h"
#include "mna/drums.h"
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
    } else if (strcmp(voice, "acid") == 0 || strcmp(voice, "acid_devilfish") == 0) {
        mna_acid_voice_t acid;
        mna_acid_init(&acid, (float)sr);
        mna_acid_params_t p = acid.params;
        p.cutoff_hz = 420.0f;
        p.resonance = 0.85f;
        p.env_mod = 0.80f;
        p.decay_ms = 280.0f;
        p.accent_amt = 0.90f;
        p.overdrive = 0.45f;
        if (strcmp(voice, "acid_devilfish") == 0) {
            p.extended_mode = true;
            p.filter_18db = false;
            p.decay_ms = 1400.0f;
            p.overdrive = 0.75f;
            p.waveform = MNA_ACID_WAVE_SQUARE;
        }
        mna_acid_set_params(&acid, &p);

        static const uint8_t notes[8]   = { 36, 36, 48, 39, 36, 43, 46, 48 };
        static const bool    accents[8] = { true, false, true, false, true, true, false, true };
        static const bool    slides[8]  = { false, true, false, false, true, false, true, false };
        const uint32_t step_frames = sr / 9u; /* ~135 BPM 16ths */

        for (uint32_t n = 0; n < frames; ++n) {
            if (n % step_frames == 0u) {
                uint32_t st = (n / step_frames) % 8u;
                mna_acid_note_on(&acid, notes[st], accents[st], slides[st]);
            }
            float s = mna_acid_tick(&acid);
            buf[2u * n] = s;
            buf[2u * n + 1u] = s;
        }
    } else if (strcmp(voice, "drums_ab") == 0) {
        mna_drums_kit_t kit;
        mna_drums_init(&kit, (float)sr);
        const uint32_t hit_len = sr / 2u; /* 0.5s per hit: 808 then 909 */
        for (uint32_t n = 0; n < frames; ++n) {
            uint32_t slot = n / hit_len;
            uint32_t pos  = n % hit_len;
            if (pos == 0u) {
                if (slot == 0u) { kit.kick.params.style = MNA_STYLE_808; mna_kick_trigger(&kit.kick, true); }
                if (slot == 1u) { kit.kick.params.style = MNA_STYLE_909; mna_kick_trigger(&kit.kick, true); }
                if (slot == 2u) { kit.clap.params.style = MNA_STYLE_808; mna_clap_trigger(&kit.clap, true); }
                if (slot == 3u) { kit.clap.params.style = MNA_STYLE_909; mna_clap_trigger(&kit.clap, true); }
            }
            float s = 0.0f;
            if (slot <= 1u) s = mna_kick_tick(&kit.kick);
            else            s = mna_clap_tick(&kit.clap);
            if (n % (sr / 4u) == 0u && slot >= 2u) {
                kit.hihats.params.style = (slot == 2u) ? MNA_STYLE_808 : MNA_STYLE_909;
                mna_hihats_trigger(&kit.hihats, (n / (sr / 4u)) % 2u == 1u, false);
            }
            s += mna_hihats_tick(&kit.hihats) * 0.5f;
            buf[2u * n] = s * 0.7f;
            buf[2u * n + 1u] = s * 0.7f;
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
