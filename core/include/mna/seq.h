#ifndef MNA_SEQ_H
#define MNA_SEQ_H

#include "mna/model.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*mna_seq_trigger_cb_t)(int track_idx, const mna_step_t *step,
                                     bool gate_on, void *user);

typedef struct {
    float    sample_rate;
    bool     playing;
    bool     fill_active;
    bool     motion_rec;

    /* Sample-accurate clock accumulators */
    double   samples_per_step_exact; /* used only on tempo change, never per-sample */
    uint32_t samples_per_16th;
    uint32_t sample_in_step;
    uint32_t sub_rem;
    uint32_t sub_den;

    /* Per-track step & loop counters */
    uint8_t  step_idx[MNA_NUM_TRACKS];
    uint32_t loop_count[MNA_NUM_TRACKS];
    bool     prev_fired[MNA_NUM_TRACKS];
    uint32_t global_step;

    /* Song chain playback */
    uint8_t  song_pos;
    uint8_t  song_rep_left;

    /* Deterministic PRNG for step probability */
    uint32_t rng_state;

    /* MIDI Clock (24 PPQN = 6 ticks per 16th note) */
    uint32_t midi_tick_acc;
    uint32_t midi_ticks_sent;
    bool     ext_clock_sync;
    uint32_t ext_tick_counter;
    uint32_t ext_frames_since_tick;
} mna_seq_t;

void mna_seq_init(mna_seq_t *seq, float sample_rate, float bpm);
void mna_seq_set_bpm(mna_seq_t *seq, float bpm);
void mna_seq_start(mna_seq_t *seq, mna_project_t *proj);
void mna_seq_stop(mna_seq_t *seq);

/* Advance sequencer by `frames` samples, invoking `cb` at exact sample offsets */
void mna_seq_advance(mna_seq_t *seq, mna_project_t *proj, uint32_t frames,
                     mna_seq_trigger_cb_t cb, void *user);

/* --- Acid Pattern Generator & Mutator --- */
typedef enum {
    MNA_SCALE_MINOR = 0,
    MNA_SCALE_PHRYGIAN,
    MNA_SCALE_DORIAN,
    MNA_SCALE_MAJOR,
    MNA_SCALE_PENTATONIC,
    MNA_SCALE_CHROMATIC,
    MNA_SCALE_COUNT
} mna_scale_t;

typedef struct {
    mna_scale_t scale;
    uint8_t     root_note;   /* 24 .. 60 */
    uint8_t     density_pct; /* 10 .. 100 */
    uint8_t     accent_pct;  /* 0 .. 100 */
    uint8_t     slide_pct;   /* 0 .. 100 */
    uint8_t     tie_pct;     /* 0 .. 100 */
    uint8_t     octave_span; /* 1 .. 3 */
    uint32_t    seed;
} mna_acidgen_cfg_t;

void mna_acidgen_generate(mna_track_t *trk, const mna_acidgen_cfg_t *cfg);
void mna_acidgen_mutate(mna_track_t *trk, const mna_acidgen_cfg_t *cfg, uint8_t amount_pct);
void mna_drumgen_generate(mna_track_t *trk, uint8_t drum_track_idx,
                          uint8_t density_pct, uint8_t accent_pct, uint32_t seed);
void mna_pattern_vary(mna_pattern_t *pat, const mna_acidgen_cfg_t *cfg,
                      uint8_t amount_pct, uint32_t seed);

/* Per-channel dosage randomization (0% = keep all, 50% = half/half blend, 100% = full new) */
void mna_randmix_apply(mna_project_t *proj, const uint8_t ch_pct[MNA_CH_COUNT], uint32_t seed);

/* --- MIDI Clock Sync --- */
typedef void (*mna_midi_tx_fn)(int port, uint8_t byte, void *user);

void mna_midi_sync_on_start(mna_seq_t *seq, bool usb, bool trs, mna_midi_tx_fn tx, void *user);
void mna_midi_sync_on_stop(mna_seq_t *seq, bool usb, bool trs, mna_midi_tx_fn tx, void *user);
void mna_midi_sync_step_ticks(mna_seq_t *seq, uint32_t frames, float bpm,
                              bool out_usb, bool out_trs, mna_midi_tx_fn tx, void *user);
void mna_midi_sync_handle_byte(mna_seq_t *seq, mna_project_t *proj, uint8_t byte);

#ifdef __cplusplus
}
#endif

#endif /* MNA_SEQ_H */
