#ifndef MNA_HAL_H
#define MNA_HAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* --- Audio --- */
typedef void (*mna_audio_cb_t)(float *out_lr, uint32_t frames, void *user);

bool     mna_hal_audio_start(mna_audio_cb_t cb, uint32_t sample_rate,
                             uint32_t block_size, void *user);
void     mna_hal_audio_stop(void);
uint32_t mna_hal_audio_sample_rate(void);

/* --- Input (keys, buttons, encoders, pot) --- */
typedef enum {
    MNA_EVT_NONE = 0,
    MNA_EVT_KEY_DOWN,
    MNA_EVT_KEY_UP,
    MNA_EVT_BTN_DOWN,
    MNA_EVT_BTN_UP,
    MNA_EVT_ENC_DELTA,
    MNA_EVT_POT_MASTER
} mna_input_type_t;

typedef struct {
    mna_input_type_t type;
    uint16_t         code;    /* key (0..26), button (0..13), encoder (0..6) */
    int16_t          value;   /* encoder delta, velocity, or pot 0..1023 */
    uint32_t         time_us;
} mna_input_event_t;

bool mna_hal_input_poll(mna_input_event_t *out_evt);
void mna_hal_led_set(uint16_t led_id, uint8_t r, uint8_t g, uint8_t b);

/* --- Display (240x240 RGB565) --- */
#define MNA_DISP_W 240u
#define MNA_DISP_H 240u

uint16_t *mna_hal_display_framebuffer(void);
void      mna_hal_display_flush_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h);

/* --- MIDI (USB + TRS) --- */
typedef enum {
    MNA_MIDI_USB = 0,
    MNA_MIDI_TRS = 1
} mna_midi_port_t;

bool   mna_hal_midi_send(mna_midi_port_t port, const uint8_t *data, size_t len);
size_t mna_hal_midi_recv(mna_midi_port_t port, uint8_t *buf, size_t max_len);

/* --- Storage (sector/slot abstraction) --- */
size_t mna_hal_storage_sector_size(void);
size_t mna_hal_storage_slot_count(void);
bool   mna_hal_storage_read(uint32_t slot, uint32_t offset, void *dst, size_t len);
bool   mna_hal_storage_erase_slot(uint32_t slot);
bool   mna_hal_storage_write(uint32_t slot, uint32_t offset, const void *src, size_t len);

/* --- Timing & CPU telemetry --- */
uint32_t mna_hal_time_us(void);
uint32_t mna_hal_cycles_now(void);
uint8_t  mna_hal_cpu_load_pct(void);

#ifdef __cplusplus
}
#endif

#endif /* MNA_HAL_H */
