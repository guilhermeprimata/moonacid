/* MoonAcid offline verification & frozen-scene audio suite (C11 host tool) */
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

static bool write_wav_stereo_16(const char *path, const float *lr, uint32_t frames, uint32_t sr, float gain)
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
        float v = lr[i] * gain;
        if (v > 1.0f) v = 1.0f;
        if (v < -1.0f) v = -1.0f;
        int16_t s = (int16_t)(v * 32767.0f);
        write_u16_le(f, (uint16_t)s);
    }
    fclose(f);
    return true;
}

typedef struct {
    float peak;
    float rms;
    float dc;
    float max_step;
    uint32_t clips;
    uint32_t nans;
    double elapsed_ms;
    double rt_ratio;
} scene_metrics_t;

static scene_metrics_t analyze_and_save(const char *wav_raw, const char *wav_eq,
                                        const float *lr, uint32_t frames, uint32_t sr, double elapsed_ms)
{
    scene_metrics_t m;
    memset(&m, 0, sizeof(m));
    double sum_sq = 0.0, sum_dc = 0.0;
    float prev_l = 0.0f, prev_r = 0.0f;
    for (uint32_t i = 0u; i < frames; ++i) {
        float l = lr[2u * i], r = lr[2u * i + 1u];
        if (!isfinite(l) || !isfinite(r)) { m.nans++; continue; }
        float al = fabsf(l), ar = fabsf(r);
        if (al > m.peak) m.peak = al;
        if (ar > m.peak) m.peak = ar;
        if (al >= 0.999f || ar >= 0.999f) m.clips++;
        float dl = fabsf(l - prev_l), dr = fabsf(r - prev_r);
        if (dl > m.max_step) m.max_step = dl;
        if (dr > m.max_step) m.max_step = dr;
        prev_l = l; prev_r = r;
        sum_sq += (double)l * l + (double)r * r;
        sum_dc += (double)l + (double)r;
    }
    m.rms = (float)sqrt(sum_sq / (double)(frames * 2u));
    m.dc = (float)(sum_dc / (double)(frames * 2u));
    m.elapsed_ms = elapsed_ms;
    double audio_ms = ((double)frames / (double)sr) * 1000.0;
    m.rt_ratio = (audio_ms > 0.0) ? (elapsed_ms / audio_ms) : 0.0;
    if (wav_raw) write_wav_stereo_16(wav_raw, lr, frames, sr, 1.0f);
    if (wav_eq && m.rms > 1e-5f) {
        /* Equal loudness target: -14 dBFS RMS (~0.1995) */
        float g = 0.199526f / m.rms;
        if (g > 4.0f) g = 4.0f;
        write_wav_stereo_16(wav_eq, lr, frames, sr, g);
    }
    return m;
}

static void setup_scene(mna_engine_t *eng, int scene_id, bool fx_on)
{
    mna_engine_init(eng, 44118u);
    eng->test_tone_enabled = false;
    mna_project_t *p = &eng->project;

    if (scene_id == 0) {
        /* Scene 1 — Light: Kick + single ACID A, minimal FX */
        p->bpm = 122.0f;
        p->mixer_strips[MNA_CH_RIDE].mute = true;
        p->mixer_strips[MNA_CH_CLAP].mute = true;
        p->mixer_strips[MNA_CH_HIHATS].mute = true;
        p->mixer_strips[MNA_CH_ACID_B].mute = true;
        p->delay_return = fx_on ? 0.12f : 0.0f;
        p->reverb_return = fx_on ? 0.08f : 0.0f;
    } else if (scene_id == 1) {
        /* Scene 2 — Musical: Full 808/909 groove + dual acid lines + delay/reverb */
        p->bpm = 132.0f;
        p->acid_params[0].cutoff_hz = 720.0f;
        p->acid_params[0].resonance = 0.72f;
        p->acid_params[0].overdrive = 0.35f;
        p->acid_params[1].waveform = MNA_ACID_WAVE_SQUARE;
        p->acid_params[1].cutoff_hz = 540.0f;
        p->acid_params[1].resonance = 0.65f;
        p->delay_return = fx_on ? 0.32f : 0.0f;
        p->reverb_return = fx_on ? 0.24f : 0.0f;
    } else {
        /* Scene 3 — Critical: 145 BPM, dual accented acid slides, Devilfish overdrive,
         * 909/808 dense drums, sidechain, LIVE saturation + LPF, delay + reverb tails */
        p->bpm = 145.0f;
        p->acid_params[0].cutoff_hz = 950.0f;
        p->acid_params[0].resonance = 0.88f;
        p->acid_params[0].env_mod = 0.90f;
        p->acid_params[0].overdrive = 0.75f;
        p->acid_params[0].extended_mode = true;
        p->acid_params[1].waveform = MNA_ACID_WAVE_SQUARE;
        p->acid_params[1].cutoff_hz = 620.0f;
        p->acid_params[1].resonance = 0.85f;
        p->acid_params[1].env_mod = 0.85f;
        p->acid_params[1].overdrive = 0.70f;
        p->acid_params[1].extended_mode = true;
        p->kick_params.style = MNA_STYLE_909;
        p->clap_params.style = MNA_STYLE_909;
        p->hihats_params.style = MNA_STYLE_909;
        p->ride_params.style = MNA_STYLE_909;
        p->sc_to_elsekick = 0.65f;
        p->sc_to_acid_a = 0.70f;
        p->sc_to_acid_b = 0.70f;
        p->delay_feedback = 0.58f;
        p->delay_return = fx_on ? 0.45f : 0.0f;
        p->reverb_decay = 0.78f;
        p->reverb_return = fx_on ? 0.38f : 0.0f;
        p->crush_mix = fx_on ? 0.18f : 0.0f;
        for (uint32_t s = 0u; s < 16u; ++s) {
            p->banks[0][0].tracks[0].steps[s].active = (s % 4u == 0u || s == 14u) ? 1u : 0u;
            p->banks[0][0].tracks[1].steps[s].active = (s % 2u == 0u) ? 1u : 0u;
            p->banks[0][0].tracks[2].steps[s].active = (s == 4u || s == 12u || s == 15u) ? 1u : 0u;
            p->banks[0][0].tracks[3].steps[s].active = 1u;
            p->banks[0][0].tracks[3].steps[s].hat_open = (s % 4u == 2u) ? 1u : 0u;
            p->banks[0][0].tracks[4].steps[s].active = 1u;
            p->banks[0][0].tracks[4].steps[s].accent = (s % 3u == 0u) ? 1u : 0u;
            p->banks[0][0].tracks[4].steps[s].slide  = (s % 4u == 1u) ? 1u : 0u;
            p->banks[0][0].tracks[5].steps[s].active = 1u;
            p->banks[0][0].tracks[5].steps[s].accent = (s % 5u == 0u) ? 1u : 0u;
            p->banks[0][0].tracks[5].steps[s].slide  = (s % 3u == 2u) ? 1u : 0u;
        }
    }
    mna_engine_sync_params(eng);
    if (scene_id == 2 && fx_on) {
        eng->mixer.live_sat[MNA_CH_ACID_A] = 0.45f;
        eng->mixer.live_sat[MNA_CH_ACID_B] = 0.40f;
        eng->mixer.live_lpf[MNA_CH_HIHATS] = 0.20f;
    }
}

int main(int argc, char **argv)
{
    const char *out_dir = (argc > 1) ? argv[1] : "out/verify_moonacid";
    const uint32_t sr = 44118u;
    const uint32_t secs = 8u;
    const uint32_t frames = sr * secs;
    float *buf = (float *)malloc((size_t)frames * 2u * sizeof(float));
    if (!buf) return 1;

    static mna_engine_t eng;
    const char *names[3] = { "scene1_light", "scene2_musical", "scene3_critical" };

    printf("=== MOONACID FROZEN 3-SCENE VERIFICATION ===\n");
    for (int s = 0; s < 3; ++s) {
        setup_scene(&eng, s, true);
        mna_seq_start(&eng.seq, &eng.project);
        clock_t t0 = clock();
        for (uint32_t done = 0u; done < frames; done += 128u) {
            uint32_t chunk = (frames - done < 128u) ? (frames - done) : 128u;
            if (s == 2 && done == frames / 2u) {
                /* Mid-scene live chain switch + acid mutation */
                mna_acidgen_cfg_t cfg = { MNA_SCALE_MINOR, 36u, 85u, 45u, 35u, 15u, 2u, 0x303909u };
                mna_acidgen_mutate(&eng.project.banks[0][0].tracks[4], &cfg, 40u);
            }
            mna_engine_process(&eng, &buf[2u * done], chunk);
        }
        double ms = ((double)(clock() - t0) / (double)CLOCKS_PER_SEC) * 1000.0;
        char p_raw[512], p_eq[512];
        snprintf(p_raw, sizeof(p_raw), "%s/moonacid_%s_raw.wav", out_dir, names[s]);
        snprintf(p_eq,  sizeof(p_eq),  "%s/moonacid_%s_eqloud.wav", out_dir, names[s]);
        scene_metrics_t m = analyze_and_save(p_raw, p_eq, buf, frames, sr, ms);
        printf("%s: peak=%.4f (%.2f dBFS) rms=%.4f (%.2f dBFS) dc=%.6f max_step=%.4f clips=%u nans=%u host_ms=%.1f (%.2f%% RT)\n",
               names[s], m.peak, 20.0f * log10f(m.peak + 1e-9f),
               m.rms, 20.0f * log10f(m.rms + 1e-9f),
               m.dc, m.max_step, m.clips, m.nans, m.elapsed_ms, m.rt_ratio * 100.0);
        if (m.nans > 0u) return 2;
    }

    /* FX OFF comparison for Critical scene */
    setup_scene(&eng, 2, false);
    mna_seq_start(&eng.seq, &eng.project);
    for (uint32_t done = 0u; done < frames; done += 128u) {
        uint32_t chunk = (frames - done < 128u) ? (frames - done) : 128u;
        mna_engine_process(&eng, &buf[2u * done], chunk);
    }
    {
        char p_dry[512];
        snprintf(p_dry, sizeof(p_dry), "%s/moonacid_scene3_critical_fx_off.wav", out_dir);
        scene_metrics_t md = analyze_and_save(p_dry, NULL, buf, frames, sr, 0.0);
        printf("scene3_critical_fx_off: peak=%.4f rms=%.4f dc=%.6f nans=%u\n",
               md.peak, md.rms, md.dc, md.nans);
    }

    /* 30-minute continuous dense stress test @ 22,059 Hz FM-1 DSP rate */
    printf("=== MOONACID 30-MINUTE CONTINUOUS STRESS (@ 22059 Hz DSP RATE) ===\n");
    mna_engine_init(&eng, 22059u);
    setup_scene(&eng, 2, true);
    eng.sample_rate = 22059u;
    mna_seq_init(&eng.seq, 22059.0f, 145.0f);
    mna_acid_init(&eng.acid[0], 22059.0f);
    mna_acid_init(&eng.acid[1], 22059.0f);
    mna_drums_init(&eng.drums, 22059.0f);
    mna_mixer_init(&eng.mixer, 22059.0f);
    mna_engine_sync_params(&eng);
    mna_seq_start(&eng.seq, &eng.project);

    float blk[128 * 2];
    const uint32_t total_stress_blocks = (22059u * 1800u) / 128u; /* 30 minutes */
    float s_peak = 0.0f;
    uint32_t s_nans = 0u;
    clock_t st0 = clock();
    for (uint32_t b = 0u; b < total_stress_blocks; ++b) {
        if ((b & 1023u) == 0u) {
            eng.project.active_pattern = (uint8_t)((b >> 10) % MNA_PATTERNS_PER_BANK);
        }
        mna_engine_process(&eng, blk, 128u);
        for (uint32_t i = 0u; i < 256u; ++i) {
            if (!isfinite(blk[i])) s_nans++;
            else if (fabsf(blk[i]) > s_peak) s_peak = fabsf(blk[i]);
        }
    }
    double stress_ms = ((double)(clock() - st0) / (double)CLOCKS_PER_SEC) * 1000.0;
    printf("30min_stress: blocks=%u peak=%.4f nans=%u host_elapsed_ms=%.1f (%.2fx faster than RT)\n",
           total_stress_blocks, s_peak, s_nans, stress_ms, (1800000.0 / (stress_ms + 0.001)));

    free(buf);
    return (s_nans == 0u && s_peak <= 1.001f) ? 0 : 3;
}
