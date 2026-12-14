#ifndef MNA_MIXER_H
#define MNA_MIXER_H

#include "mna/types.h"
#include "mna/acid.h"
#include "mna/drums.h"
#include "mna_filter.h"
#include "mna_smooth.h"

#ifdef __cplusplus
extern "C" {
#endif

/* --- Compressor / Sidechain --- */
typedef struct {
    float env;
    float atk_coeff;
    float rel_coeff;
    float threshold; /* linear 0.05 .. 1.0 */
    float ratio;     /* 1.0 .. 12.0 */
    float makeup;    /* 1.0 .. 4.0 */
    float amount;    /* 0.0 .. 1.0 (ducking/comp mix) */
    float cached_gain;
    uint8_t gain_tick;
} mna_comp_t;

void  mna_comp_init(mna_comp_t *c, float sample_rate);
void  mna_comp_set(mna_comp_t *c, float threshold, float ratio,
                   float atk_ms, float rel_ms, float makeup, float amount, float sr);
void  mna_comp_process_stereo(mna_comp_t *c, float *l, float *r, float sc_key);

/* --- Synced Delay (Tape / Ping-Pong) --- */
#ifdef MNA_TARGET_FM1
#define MNA_DELAY_MAX_SAMPLES 8192u
#else
#define MNA_DELAY_MAX_SAMPLES 16384u
#endif // original 16384u /* 16384 * 2 * 2B = 64 KB static SRAM */

typedef enum {
    MNA_DELAY_TAPE = 0,
    MNA_DELAY_PING_PONG = 1
} mna_delay_mode_t;

typedef enum {
    MNA_DIV_1_16 = 0,
    MNA_DIV_1_8D,
    MNA_DIV_1_8,
    MNA_DIV_3_16,
    MNA_DIV_1_4
} mna_delay_div_t;

typedef struct {
    int16_t          buf_l[MNA_DELAY_MAX_SAMPLES];
    int16_t          buf_r[MNA_DELAY_MAX_SAMPLES];
    uint32_t         write_idx;
    uint32_t         delay_samples;
    float            sample_rate;
    mna_delay_mode_t mode;
    mna_delay_div_t  div;
    float            feedback; /* clamped < 0.94 */
    float            tone_lp;  /* tape feedback damping */
    float            lp_state_l;
    float            lp_state_r;
    float            return_level;
} mna_delay_t;

void mna_delay_init(mna_delay_t *d, float sample_rate);
void mna_delay_set_bpm(mna_delay_t *d, float bpm, mna_delay_div_t div);
void mna_delay_process(mna_delay_t *d, float in_l, float in_r, float *out_l, float *out_r);

/* --- Lightweight 4x4 FDN Reverb --- */
#define MNA_REV_LEN0 1051u
#define MNA_REV_LEN1 1307u
#define MNA_REV_LEN2 1567u
#define MNA_REV_LEN3 1877u

typedef struct {
    int16_t  d0[MNA_REV_LEN0];
    int16_t  d1[MNA_REV_LEN1];
    int16_t  d2[MNA_REV_LEN2];
    int16_t  d3[MNA_REV_LEN3];
    uint32_t idx[4];
    float    lp[4];
    float    decay;        /* 0.2 .. 0.90 */
    float    damping;      /* 0.1 .. 0.9 */
    float    return_level; /* 0.0 .. 1.0 */
} mna_reverb_t;

void mna_reverb_init(mna_reverb_t *r);
void mna_reverb_process(mna_reverb_t *r, float in_l, float in_r, float *out_l, float *out_r);

/* --- Master Chain (DJ Filter -> Bitcrusher -> Master Comp -> Limiter) --- */
typedef struct {
    float       sample_rate;
    float       dj_filter;      /* 0.5 = bypass, <0.5 = LP, >0.5 = HP */
    float       last_dj, last_dj_reso;
    float       dj_reso;        /* 0.5 .. 4.0 */
    mna_svf_t   svf_l;
    mna_svf_t   svf_r;

    float       crush_mix;      /* 0.0 .. 1.0 */
    uint8_t     crush_bits;     /* 3 .. 16 */
    uint8_t     crush_hold;     /* 1 .. 16 sample-rate divider */
    uint8_t     hold_cnt;
    float       hold_l;
    float       hold_r;

    mna_comp_t  comp;
    float       limiter_env;
    float       master_gain;
} mna_master_t;

void mna_master_init(mna_master_t *m, float sample_rate);
void mna_master_process(mna_master_t *m, float *l, float *r);

/* --- 8-Channel Strip & Full Mixer --- */
typedef struct {
    float volume;      /* 0.0 .. 1.2 */
    float pan;         /* -1.0 .. +1.0 */
    float drive;       /* 0.0 .. 1.0 */
    float send_delay;  /* 0.0 .. 1.0 */
    float send_reverb; /* 0.0 .. 1.0 */
    bool  mute;
    bool  solo;
} mna_strip_t;

typedef struct {
    uint8_t          live_mute_mask, live_solo_mask;
    float            live_lpf[MNA_CH_COUNT], live_sat[MNA_CH_COUNT], live_lp_state[MNA_CH_COUNT];
    float            sample_rate;
    mna_strip_t      strips[MNA_CH_COUNT];
    mna_smooth_t     sm_vol[MNA_CH_COUNT];

    mna_comp_t       elsekick_comp;
    mna_comp_t       drums_comp;
    mna_comp_t       acid_a_sc;
    mna_comp_t       acid_b_sc;

    float            sc_to_elsekick; /* 0.0 .. 1.0 */
    float            sc_to_acid_a;   /* 0.0 .. 1.0 */
    float            sc_to_acid_b;   /* 0.0 .. 1.0 */

    mna_delay_t      delay;
    mna_reverb_t     reverb;
    mna_master_t     master;

    /* Peak meters (0..1+) for UI */
    float            peak[MNA_CH_COUNT];
    float            master_peak;
} mna_mixer_t;

void mna_mixer_init(mna_mixer_t *mx, float sample_rate);
void mna_mixer_set_bpm(mna_mixer_t *mx, float bpm);
void mna_mixer_process_frame(mna_mixer_t *mx,
                             float kick_in, float ride_in, float clap_in, float hihats_in,
                             float acid_a_in, float acid_b_in,
                             float *out_l, float *out_r);

#ifdef __cplusplus
}
#endif

#endif /* MNA_MIXER_H */
