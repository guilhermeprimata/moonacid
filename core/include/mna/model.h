#ifndef MNA_MODEL_H
#define MNA_MODEL_H

#include "mna/types.h"
#include "mna/acid.h"
#include "mna/drums.h"
#include "mna/mixer.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MNA_MAX_BANKS        2u
#define MNA_PATTERNS_PER_BANK 8u
#define MNA_NUM_TRACKS       6u /* Kick, Ride, Clap, Hihats, ACID A, ACID B */
#define MNA_MAX_STEPS        32u
#define MNA_MAX_PLOCKS       4u
#define MNA_SONG_MAX_LEN     32u

typedef enum {
    MNA_COND_ALWAYS = 0,
    MNA_COND_1_2,
    MNA_COND_2_2,
    MNA_COND_1_3,
    MNA_COND_2_3,
    MNA_COND_3_3,
    MNA_COND_1_4,
    MNA_COND_2_4,
    MNA_COND_3_4,
    MNA_COND_4_4,
    MNA_COND_FILL,
    MNA_COND_PRE,
    MNA_COND_NOT_PRE,
    MNA_COND_FIRST,
    MNA_COND_COUNT
} mna_step_cond_t;

typedef enum {
    MNA_PLOCK_NONE = 0,
    MNA_PLOCK_CUTOFF,
    MNA_PLOCK_RESO,
    MNA_PLOCK_ENV_MOD,
    MNA_PLOCK_DECAY,
    MNA_PLOCK_DRIVE,
    MNA_PLOCK_VOLUME
} mna_plock_param_t;

typedef struct {
    uint8_t param_id; /* mna_plock_param_t */
    uint8_t value;    /* 0 .. 255 normalized */
} mna_plock_t;

typedef struct {
    uint8_t     active;      /* 0 or 1 */
    uint8_t     note;        /* MIDI 0..127 */
    uint8_t     accent;      /* 0 or 1 */
    uint8_t     slide;       /* 0 or 1 */
    uint8_t     tie;         /* 0 or 1 */
    uint8_t     hat_open;    /* 0 = closed, 1 = open */
    uint8_t     probability; /* 0 .. 100 */
    uint8_t     condition;   /* mna_step_cond_t */
    mna_plock_t plocks[MNA_MAX_PLOCKS];
} mna_step_t;

typedef struct {
    uint8_t    length;         /* 1 .. 32 */
    int8_t     swing_override; /* -1 = use global, 0..75 = override % */
    uint8_t    reserved[2];
    mna_step_t steps[MNA_MAX_STEPS];
} mna_track_t;

typedef struct {
    mna_track_t tracks[MNA_NUM_TRACKS];
} mna_pattern_t;

typedef struct {
    uint8_t bank;
    uint8_t pattern;
    uint8_t repeats; /* 1 .. 16 */
} mna_song_entry_t;

typedef struct {
    uint32_t          magic;          /* 'MNAC' = 0x43414E4D */
    uint16_t          format_version; /* 1 */
    uint16_t          flags;

    float             bpm;            /* 40.0 .. 240.0 */
    uint8_t           global_swing;   /* 0 .. 75 (%) */
    uint8_t           active_bank;
    uint8_t           active_pattern;
    uint8_t           song_mode;
    uint8_t           song_len;
    uint8_t           midi_clock_mode; /* 0=internal, 1=out, 2=in_usb, 3=in_trs */
    uint8_t           pitch_wheel_dest;/* 0=dj_filter, 1=accent_boost */

    mna_acid_params_t acid_params[2];
    mna_kick_params_t kick_params;
    mna_ride_params_t ride_params;
    mna_clap_params_t clap_params;
    mna_hihats_params_t hihats_params;

    mna_strip_t       mixer_strips[MNA_CH_COUNT];
    float             sc_to_elsekick;
    float             sc_to_acid_a;
    float             sc_to_acid_b;
    float             delay_feedback;
    uint8_t           delay_mode;
    uint8_t           delay_div;
    float             delay_return;
    float             reverb_decay;
    float             reverb_return;
    float             dj_filter;
    float             crush_mix;
    uint8_t           crush_bits;
    uint8_t           crush_hold;

    mna_song_entry_t  song[MNA_SONG_MAX_LEN];
    mna_pattern_t     banks[MNA_MAX_BANKS][MNA_PATTERNS_PER_BANK];
    uint32_t          live_groups; /* 4 packed channel masks; appended for legacy compatibility */
} mna_project_t;

#define MNA_LIVE_DEFAULT_GROUPS 0x80403802u
#define MNA_LIVE_CHANNEL_MASK 0xfau

void mna_project_init_defaults(mna_project_t *proj);

/* Map mixer channel id (Kick=1, Ride=3, Clap=4, Hihats=5, AcidA=6, AcidB=7) <-> track index (0..5) */
int mna_track_to_channel(int track_idx);
int mna_channel_to_track(mna_channel_id_t ch);

#ifdef __cplusplus
}
#endif

#endif /* MNA_MODEL_H */
