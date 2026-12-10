#ifndef MNA_DRUMS_H
#define MNA_DRUMS_H

#include "mna/types.h"
#include "mna_env.h"
#include "mna_filter.h"
#include "mna_noise.h"
#include "mna_osc.h"

#ifdef __cplusplus
extern "C" {
#endif

/* --- 2: Kick --- */
typedef struct {
    mna_drum_style_t style;
    float            tune_hz;   /* 38 .. 75 Hz */
    float            decay_ms;  /* 80 .. 900 ms */
    float            tone;      /* 0.0 .. 1.0 (click / brightness) */
    float            drive;     /* 0.0 .. 1.0 */
} mna_kick_params_t;

typedef struct {
    float             sample_rate;
    mna_kick_params_t params;
    float             phase;
    mna_env_t         amp_env;
    mna_env_t         pitch_env;
    mna_env_t         click_env;
    mna_noise_t       noise;
    mna_svf_t         click_filt;
    float             accent_gain;
} mna_kick_t;

void  mna_kick_init(mna_kick_t *k, float sample_rate);
void  mna_kick_set_params(mna_kick_t *k, const mna_kick_params_t *p);
void  mna_kick_trigger(mna_kick_t *k, bool accent);
float mna_kick_tick(mna_kick_t *k);

/* --- 5: Clap --- */
typedef struct {
    mna_drum_style_t style;
    float            tone;      /* 0.0 .. 1.0 (BPF freq/brightness) */
    float            decay_ms;  /* 80 .. 500 ms */
    float            spread_ms; /* 5.0 .. 18.0 ms burst spacing */
} mna_clap_params_t;

typedef struct {
    float             sample_rate;
    mna_clap_params_t params;
    mna_noise_t       noise;
    mna_svf_t         bp_filt;
    mna_svf_t         hp_filt;
    mna_env_t         tail_env;
    uint32_t          sample_pos;
    uint32_t          burst_samples;
    bool              active;
    float             accent_gain;
} mna_clap_t;

void  mna_clap_init(mna_clap_t *c, float sample_rate);
void  mna_clap_set_params(mna_clap_t *c, const mna_clap_params_t *p);
void  mna_clap_trigger(mna_clap_t *c, bool accent);
float mna_clap_tick(mna_clap_t *c);

/* --- 6: Hihats (Closed + Open with mutual choke) --- */
typedef struct {
    mna_drum_style_t style;
    float            tune;           /* 0.5 .. 1.8 multiplier */
    float            closed_decay_ms;/* 20 .. 160 ms */
    float            open_decay_ms;  /* 150 .. 1000 ms */
    float            tone;           /* 0.0 .. 1.0 */
} mna_hihats_params_t;

typedef struct {
    float               sample_rate;
    mna_hihats_params_t params;
    float               osc_phase[6];
    mna_noise_t         noise;
    mna_svf_t           bp_filt;
    mna_svf_t           hp_filt;
    mna_env_t           closed_env;
    mna_env_t           open_env;
    float               open_choke_gain;
    float               choke_step;
    bool                choking;
    float               closed_acc;
    float               open_acc;
} mna_hihats_t;

void  mna_hihats_init(mna_hihats_t *h, float sample_rate);
void  mna_hihats_set_params(mna_hihats_t *h, const mna_hihats_params_t *p);
void  mna_hihats_trigger(mna_hihats_t *h, bool open_hat, bool accent);
float mna_hihats_tick(mna_hihats_t *h);

/* --- 4: Ride --- */
typedef struct {
    mna_drum_style_t style;
    float            tune;      /* 0.6 .. 1.6 */
    float            decay_ms;  /* 250 .. 1800 ms */
    float            tone;      /* 0.0 .. 1.0 */
} mna_ride_params_t;

typedef struct {
    float             sample_rate;
    mna_ride_params_t params;
    float             osc_phase[6];
    float             fm_phase;
    mna_noise_t       noise;
    mna_svf_t         bp_filt;
    mna_svf_t         hp_filt;
    mna_env_t         amp_env;
    float             accent_gain;
} mna_ride_t;

void  mna_ride_init(mna_ride_t *r, float sample_rate);
void  mna_ride_set_params(mna_ride_t *r, const mna_ride_params_t *p);
void  mna_ride_trigger(mna_ride_t *r, bool accent);
float mna_ride_tick(mna_ride_t *r);

/* --- Combined 4-piece Drum Kit --- */
typedef struct {
    mna_kick_t   kick;
    mna_ride_t   ride;
    mna_clap_t   clap;
    mna_hihats_t hihats;
} mna_drums_kit_t;

void mna_drums_init(mna_drums_kit_t *kit, float sample_rate);

#ifdef __cplusplus
}
#endif

#endif /* MNA_DRUMS_H */
