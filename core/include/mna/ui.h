#ifndef MNA_INCLUDE_UI_H
#define MNA_INCLUDE_UI_H

#include "mna/engine.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MNA_UI_W 240u
#define MNA_UI_H 240u

#define MNA_SCREENSAVER_TIMEOUT_MS 20000u
#define MNA_UI_HOLD_MS             700u
#define MNA_UI_TOAST_MS            1400u

typedef enum {
    MNA_PAGE_SPLASH = 0,
    MNA_PAGE_STEPS,
    MNA_PAGE_VOICE,
    MNA_PAGE_MIXER,
    MNA_PAGE_FX,
    MNA_PAGE_SONG,
    MNA_PAGE_GEN,
    MNA_PAGE_RAND,
    MNA_PAGE_GLOBAL,
    MNA_PAGE_ABOUT,
    MNA_PAGE_PERF,
    MNA_PAGE_LENGTH,
    MNA_PAGE_SCREENSAVER,
    MNA_PAGE_COUNT
} mna_ui_page_t;

#define MNA_PAGE_NAV_END MNA_PAGE_LENGTH

typedef struct {
    uint16_t *fb; /* 240 x 240 RGB565 */
    bool      dirty;
    uint16_t  dx0, dy0, dx1, dy1;
} mna_gfx_t;

typedef struct {
    mna_gfx_t         gfx;
    mna_ui_page_t     page;
    mna_ui_page_t     prev_page;
    uint8_t           selected_track; /* 0..5 (source tracks) or 0..7 in mixer */
    uint8_t           selected_step;  /* 0..31 */
    uint8_t           step_page;      /* 0 (1..16) or 1 (17..32) */
    uint8_t           mixer_cursor;   /* 0..7 */
    uint8_t           rand_cursor;    /* 0..7 */
    uint8_t           rand_mix_pct[MNA_CH_COUNT]; /* 0..100% per channel */
    uint8_t           perf_row; /* 0 volume, 1 reverb, 2 LPF, 3 sat, 4 delay */
    uint8_t           perf_mute, perf_solo; /* group bitsets */
    uint8_t           perf_slot;
    uint8_t           length_preset_idx; /* 0..5 -> {4, 8, 12, 16, 24, 32} */
    bool              key_note_mode;  /* false = x0x steps, true = live acid keys */
    bool              needs_full_redraw;
    uint32_t          idle_ms;
    uint32_t          anim_frame;
    mna_acidgen_cfg_t acidgen_cfg;

    /* Hold-action & combo state */
    uint16_t          hold_btn;
    uint32_t          hold_ms;
    bool              hold_active;
    bool              hold_fired;
    bool              hold_bar_dirty;
    bool              oct_plus_down;
    bool              oct_minus_down;
    bool              oct_combo_fired;
    bool              page_mute_held;
    bool              page_mute_combo_used;
    bool              anim_dirty;

    /* Timed toast overlay banner */
    char              toast_msg[36];
    uint32_t          toast_ms;

    /* Fresh non-repeating seed nonce & dirty-rect animation caches */
    uint32_t          rand_nonce;
    uint8_t           last_play_step;
    bool              last_playing;
    uint8_t           last_meter_px[MNA_CH_COUNT];

    /* VOICE page sub-page (0 = LPF: CUT/RES/ENV/DEC, 1 = TONE: WAV/ACC/OD/FLT) & live sync cache */
    uint8_t           voice_subpage;
    float             last_voice_cut_hz;
    float             last_voice_res;
    float             last_voice_env;
    float             last_voice_decay_ms;
    float             last_voice_acc;
    float             last_voice_od;
    float             last_voice_dj;
    uint8_t           last_voice_flags;
} mna_ui_t;

/* GFX & Font */
void mna_gfx_init(mna_gfx_t *g, uint16_t *fb);
void mna_gfx_mark_dirty(mna_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h);
void mna_gfx_clear_dirty(mna_gfx_t *g);
void mna_gfx_fill_rect(mna_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void mna_gfx_draw_rect(mna_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void mna_gfx_draw_char(mna_gfx_t *g, uint16_t x, uint16_t y, char ch, uint16_t fg, uint16_t bg, uint8_t scale);
void mna_gfx_draw_text(mna_gfx_t *g, uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg, uint8_t scale);

/* Lightweight QR Code matrix generator (max 29x29 Version 3) */
int  mna_qr_encode(const char *text, uint8_t out_modules[29 * 29]);
void mna_gfx_draw_qr(mna_gfx_t *g, uint16_t x, uint16_t y, uint8_t scale, const char *text);

/* UI Controller */
void mna_ui_init(mna_ui_t *ui, uint16_t *fb);
void mna_ui_set_page(mna_ui_t *ui, mna_ui_page_t page);
void mna_ui_toast(mna_ui_t *ui, const char *msg);
void mna_ui_tick(mna_ui_t *ui, uint32_t dt_ms);
void mna_ui_service(mna_ui_t *ui, mna_engine_t *eng, uint32_t dt_ms);
void mna_ui_on_key(mna_ui_t *ui, mna_engine_t *eng, uint16_t key_id, bool down);
void mna_ui_on_button(mna_ui_t *ui, mna_engine_t *eng, uint16_t btn_id, bool down);
void mna_ui_on_encoder(mna_ui_t *ui, mna_engine_t *eng, uint16_t enc_id, int16_t delta);
uint8_t mna_ui_live_led(const mna_ui_t *ui, unsigned raw_key);
uint8_t mna_ui_key_led(const mna_ui_t *ui, const mna_engine_t *eng, uint16_t raw_key);
void mna_ui_render(mna_ui_t *ui, const mna_engine_t *eng);

#ifdef __cplusplus
}
#endif

#endif /* MNA_INCLUDE_UI_H */
