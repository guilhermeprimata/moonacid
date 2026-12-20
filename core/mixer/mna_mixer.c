#include "mna/mixer.h"
#include "mna_dsp_math.h"
#include <math.h>
#include <string.h>

void mna_mixer_init(mna_mixer_t *mx, float sample_rate)
{
    if (!mx) return;
    memset(mx, 0, sizeof(*mx));
    mx->sample_rate = (sample_rate > 0.0f) ? sample_rate : 44118.0f;

    for (int i = 0; i < MNA_CH_COUNT; ++i) {
        mx->strips[i].volume = 0.85f;
        mx->strips[i].pan = 0.0f;
        mx->strips[i].drive = 0.0f;
        mx->strips[i].send_delay = 0.0f;
        mx->strips[i].send_reverb = 0.0f;
        mx->strips[i].mute = false;
        mx->strips[i].solo = false;
        mna_smooth_init(&mx->sm_vol[i], 0.85f, 5.0f, mx->sample_rate);
    }

    /* Musical default sends */
    mx->strips[MNA_CH_CLAP].send_reverb = 0.25f;
    mx->strips[MNA_CH_HIHATS].send_delay = 0.15f;
    mx->strips[MNA_CH_ACID_A].send_delay = 0.30f;
    mx->strips[MNA_CH_ACID_A].send_reverb = 0.15f;
    mx->strips[MNA_CH_ACID_B].send_delay = 0.20f;
    mx->strips[MNA_CH_ACID_B].send_reverb = 0.20f;

    mna_comp_init(&mx->elsekick_comp, mx->sample_rate);
    mna_comp_set(&mx->elsekick_comp, 0.25f, 4.0f, 2.0f, 110.0f, 1.0f, 0.65f, mx->sample_rate);

    mna_comp_init(&mx->drums_comp, mx->sample_rate);
    mna_comp_set(&mx->drums_comp, 0.45f, 3.0f, 4.0f, 100.0f, 1.05f, 0.40f, mx->sample_rate);

    mna_comp_init(&mx->acid_a_sc, mx->sample_rate);
    mna_comp_set(&mx->acid_a_sc, 0.20f, 6.0f, 2.0f, 130.0f, 1.0f, 0.55f, mx->sample_rate);

    mna_comp_init(&mx->acid_b_sc, mx->sample_rate);
    mna_comp_set(&mx->acid_b_sc, 0.20f, 6.0f, 2.0f, 130.0f, 1.0f, 0.55f, mx->sample_rate);

    mx->sc_to_elsekick = 0.65f;
    mx->sc_to_acid_a = 0.55f;
    mx->sc_to_acid_b = 0.55f;

    mna_delay_init(&mx->delay, mx->sample_rate);
    mna_reverb_init(&mx->reverb);
    mna_master_init(&mx->master, mx->sample_rate);
}

void mna_mixer_set_bpm(mna_mixer_t *mx, float bpm)
{
    if (!mx) return;
    mna_delay_set_bpm(&mx->delay, bpm, mx->delay.div);
}

static void apply_strip_mono(mna_mixer_t *mx, mna_channel_id_t ch, float in,
                             bool solo_muted, float *out_l, float *out_r,
                             float *del_l, float *del_r, float *rev_l, float *rev_r)
{
    mna_strip_t *st = &mx->strips[ch];
    mna_smooth_set_target(&mx->sm_vol[ch], st->volume);
    float vol = mna_smooth_tick(&mx->sm_vol[ch]);

    if (st->mute || solo_muted || (mx->live_mute_mask & (1u << ch)) ||
        (mx->live_solo_mask && !(mx->live_solo_mask & (1u << ch)))) {
        *out_l = 0.0f;
        *out_r = 0.0f;
        return;
    }

    float s = in;
    float amt = mx->live_lpf[ch];
    float a = 1.0f - 0.997f * amt;
    a = a * a;
    mx->live_lp_state[ch] += a * (s - mx->live_lp_state[ch]);
    if (amt > 0.001f) s = mx->live_lp_state[ch];
    float sat = mx->live_sat[ch];
    if (sat > 0.001f) s = mna_fast_tanhf(s * (1.0f + sat * 3.0f)) / (1.0f + sat);
    if (st->drive > 0.01f) {
        s = mna_fast_tanhf(s * (1.0f + st->drive * 4.0f));
    }
    s *= vol;

    float pan = mna_clampf(st->pan, -1.0f, 1.0f);
    float gl = (pan <= 0.0f) ? 1.0f : (1.0f - pan);
    float gr = (pan >= 0.0f) ? 1.0f : (1.0f + pan);

    float l = s * gl;
    float r = s * gr;
    *out_l = l;
    *out_r = r;

    float pk = fmaxf(fabsf(l), fabsf(r));
    if (pk > mx->peak[ch]) mx->peak[ch] = pk;

    *del_l += l * st->send_delay;
    *del_r += r * st->send_delay;
    *rev_l += l * st->send_reverb;
    *rev_r += r * st->send_reverb;
}

static void apply_strip_stereo(mna_mixer_t *mx, mna_channel_id_t ch,
                               float *l, float *r,
                               float *del_l, float *del_r, float *rev_l, float *rev_r)
{
    mna_strip_t *st = &mx->strips[ch];
    mna_smooth_set_target(&mx->sm_vol[ch], st->volume);
    float vol = mna_smooth_tick(&mx->sm_vol[ch]);

    if (st->mute) {
        *l = 0.0f;
        *r = 0.0f;
        return;
    }

    float xl = *l;
    float xr = *r;
    if (st->drive > 0.01f) {
        float drv = 1.0f + st->drive * 3.5f;
        xl = mna_fast_tanhf(xl * drv);
        xr = mna_fast_tanhf(xr * drv);
    }

    float pan = mna_clampf(st->pan, -1.0f, 1.0f);
    float gl = (pan <= 0.0f) ? 1.0f : (1.0f - pan);
    float gr = (pan >= 0.0f) ? 1.0f : (1.0f + pan);

    xl *= vol * gl;
    xr *= vol * gr;
    *l = xl;
    *r = xr;

    float pk = fmaxf(fabsf(xl), fabsf(xr));
    if (pk > mx->peak[ch]) mx->peak[ch] = pk;

    *del_l += xl * st->send_delay;
    *del_r += xr * st->send_delay;
    *rev_l += xl * st->send_reverb;
    *rev_r += xr * st->send_reverb;
}

void mna_mixer_process_frame(mna_mixer_t *mx,
                             float kick_in, float ride_in, float clap_in, float hihats_in,
                             float acid_a_in, float acid_b_in,
                             float *out_l, float *out_r)
{
    if (!mx || !out_l || !out_r) return;

    /* Decay peak meters */
    for (int i = 0; i < MNA_CH_COUNT; ++i) {
        mx->peak[i] *= 0.9995f;
    }
    mx->master_peak *= 0.9995f;

    bool any_solo = false;
    for (int i = 0; i < MNA_CH_COUNT; ++i) {
        if (mx->strips[i].solo) { any_solo = true; break; }
    }
    bool drums_solo = mx->strips[MNA_CH_DRUMS_GROUP].solo;
    bool elsek_solo = mx->strips[MNA_CH_ELSEKICK_GROUP].solo || drums_solo;

    float del_l = 0.0f, del_r = 0.0f;
    float rev_l = 0.0f, rev_r = 0.0f;

    /* Channels 4, 5, 6 -> 3: Elsekick Group */
    float rl, rr, cl, cr, hl, hr;
    bool mute_ride   = any_solo && !(mx->strips[MNA_CH_RIDE].solo || elsek_solo);
    bool mute_clap   = any_solo && !(mx->strips[MNA_CH_CLAP].solo || elsek_solo);
    bool mute_hihats = any_solo && !(mx->strips[MNA_CH_HIHATS].solo || elsek_solo);
    apply_strip_mono(mx, MNA_CH_RIDE,   ride_in,   mute_ride,   &rl, &rr, &del_l, &del_r, &rev_l, &rev_r);
    apply_strip_mono(mx, MNA_CH_CLAP,   clap_in,   mute_clap,   &cl, &cr, &del_l, &del_r, &rev_l, &rev_r);
    apply_strip_mono(mx, MNA_CH_HIHATS, hihats_in, mute_hihats, &hl, &hr, &del_l, &del_r, &rev_l, &rev_r);

    float ek_l = rl + cl + hl;
    float ek_r = rr + cr + hr;

    /* Channel 2: Kick */
    float kl, kr;
    bool mute_kick = any_solo && !(mx->strips[MNA_CH_KICK].solo || drums_solo);
    apply_strip_mono(mx, MNA_CH_KICK, kick_in, mute_kick, &kl, &kr, &del_l, &del_r, &rev_l, &rev_r);
    float kick_key = 0.5f * (fabsf(kl) + fabsf(kr));

    /* Elsekick Group bus comp + kick sidechain */
    mx->elsekick_comp.amount = mx->sc_to_elsekick;
    mna_comp_process_stereo(&mx->elsekick_comp, &ek_l, &ek_r, kick_key + 0.25f * (fabsf(ek_l) + fabsf(ek_r)));
    apply_strip_stereo(mx, MNA_CH_ELSEKICK_GROUP, &ek_l, &ek_r, &del_l, &del_r, &rev_l, &rev_r);

    /* Channel 1: Drums Group = Kick + Elsekick Group */
    float dg_l = kl + ek_l;
    float dg_r = kr + ek_r;
    mna_comp_process_stereo(&mx->drums_comp, &dg_l, &dg_r, 0.5f * (fabsf(dg_l) + fabsf(dg_r)));
    apply_strip_stereo(mx, MNA_CH_DRUMS_GROUP, &dg_l, &dg_r, &del_l, &del_r, &rev_l, &rev_r);

    /* Channels 7 & 8: ACID A & ACID B with Kick Sidechain */
    float al, ar, bl, br;
    bool mute_acid_a = any_solo && !mx->strips[MNA_CH_ACID_A].solo;
    bool mute_acid_b = any_solo && !mx->strips[MNA_CH_ACID_B].solo;
    apply_strip_mono(mx, MNA_CH_ACID_A, acid_a_in, mute_acid_a, &al, &ar, &del_l, &del_r, &rev_l, &rev_r);
    apply_strip_mono(mx, MNA_CH_ACID_B, acid_b_in, mute_acid_b, &bl, &br, &del_l, &del_r, &rev_l, &rev_r);

    mx->acid_a_sc.amount = mx->sc_to_acid_a;
    mx->acid_b_sc.amount = mx->sc_to_acid_b;
    mna_comp_process_stereo(&mx->acid_a_sc, &al, &ar, kick_key);
    mna_comp_process_stereo(&mx->acid_b_sc, &bl, &br, kick_key);

    /* Global Send FX */
    float dl_out, dr_out, rv_l_out, rv_r_out;
    mna_delay_process(&mx->delay, del_l, del_r, &dl_out, &dr_out);
    mna_reverb_process(&mx->reverb, rev_l, rev_r, &rv_l_out, &rv_r_out);

    float sum_l = dg_l + al + bl + dl_out + rv_l_out;
    float sum_r = dg_r + ar + br + dr_out + rv_r_out;

    mna_master_process(&mx->master, &sum_l, &sum_r);

    float mpk = fmaxf(fabsf(sum_l), fabsf(sum_r));
    if (mpk > mx->master_peak) mx->master_peak = mpk;

    *out_l = sum_l;
    *out_r = sum_r;
}
