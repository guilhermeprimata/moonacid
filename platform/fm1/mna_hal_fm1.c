/* MOONACID HAL implementation for M-VAVE FM-1 over felucca-bsp (MPL-2.0) */
#include "mna_hal.h"

#define FELUCCA_OTA 1
#define FELUCCA_ID "FM-1_MNA1"
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")

#include "fm1_time.h"
#include "fm1_sys.h"
#include "fm1_irq.h"
#include "fm1_guard.h"
#include "fm1_clock.h"
#include "fm1_timer.h"
#include "fm1_input.h"
#include "fm1_adc.h"
#include "fm1_lcd.h"
#include "fm1_audio.h"
#include "fm1_flash.h"
#include "libc.c"
#include "usb.c"
#include "ota.c"

#define FM1_BLOCK_FRAMES 64u
#define FM1_HALF_WORDS   (FM1_BLOCK_FRAMES * FM1_AUDIO_CHANNELS)

static int32_t  g_dma_buf[2u * FM1_HALF_WORDS] __attribute__((aligned(4)));
static float    g_flt_buf[FM1_BLOCK_FRAMES * 2u];
static uint16_t g_fb[MNA_DISP_W * MNA_DISP_H];

static mna_audio_cb_t g_audio_cb = NULL;
static void          *g_audio_user = NULL;
static uint8_t        g_cpu_load = 0u;
static volatile uint32_t g_ms = 0u;

extern void isr_alnk0(void);

void fm1_alnk0_irq(void)
{
    uint8_t p = fm1_audio_pending();
    fm1_audio_ack_aux(p);
    if (p & FM1_AUDIO_HALF) {
        uint32_t half = fm1_audio_free_half();
        int32_t *dst = g_dma_buf + half * FM1_HALF_WORDS;
        if (g_audio_cb) {
            uint32_t t0 = fm1_ticks();
            g_audio_cb(g_flt_buf, FM1_BLOCK_FRAMES, g_audio_user);
            uint32_t dt = fm1_ticks() - t0;
            /* Physical period of 64 frames @ 44117.647 Hz is ~34,816 ticks of 24 MHz TIMER4 */
            uint32_t pct = (dt * 100u) / 34816u;
            g_cpu_load = (uint8_t)(pct > 255u ? 255u : pct);

            for (uint32_t i = 0; i < FM1_HALF_WORDS; ++i) {
                float s = g_flt_buf[i];
                if (s > 1.0f) s = 1.0f;
                if (s < -1.0f) s = -1.0f;
                dst[i] = (int32_t)(s * 8388607.0f);
            }
        } else {
            for (uint32_t i = 0; i < FM1_HALF_WORDS; ++i) {
                dst[i] = 0;
            }
        }
        fm1_audio_ack_half();
    }
}

void fm1_timer5_irq(void)
{
    static uint32_t sub = 0u;
    fm1_timer5_ack();
    fm1_input_tick();
    if (++sub >= 10u) {
        sub = 0u;
        g_ms++;
    }
}

bool mna_hal_audio_start(mna_audio_cb_t cb, uint32_t sample_rate,
                         uint32_t block_size, void *user)
{
    (void)sample_rate;
    (void)block_size;
    g_audio_cb = cb;
    g_audio_user = user;
    int rc = fm1_audio_init_checked(g_dma_buf, sizeof(g_dma_buf) / sizeof(g_dma_buf[0]),
                                    FM1_HALF_WORDS, FM1_AUDIO_RATE, isr_alnk0, 3u);
    return (rc == FM1_AUDIO_OK);
}

void mna_hal_audio_stop(void)
{
    fm1_audio_stop();
}

uint32_t mna_hal_audio_sample_rate(void)
{
    return 44118u;
}

bool mna_hal_input_poll(mna_input_event_t *out_evt)
{
    if (!out_evt) return false;

    uint32_t pressed = 0u, released = 0u;
    fm1_input_edges(&pressed, &released);
    for (uint16_t b = 0u; b < 14u; ++b) {
        if (pressed & (1u << b)) {
            out_evt->type = MNA_EVT_BTN_DOWN;
            out_evt->code = b;
            out_evt->value = 1;
            out_evt->time_us = mna_hal_time_us();
            return true;
        }
    }

    uint32_t np = fm1_input_note_edges();
    for (uint16_t k = 0u; k < 27u; ++k) {
        if (np & (1u << k)) {
            out_evt->type = MNA_EVT_KEY_DOWN;
            out_evt->code = k;
            out_evt->value = 1;
            out_evt->time_us = mna_hal_time_us();
            return true;
        }
    }

    for (uint16_t e = 0u; e < FM1_NENC; ++e) {
        int16_t d = fm1_enc_take(e);
        if (d != 0) {
            out_evt->type = MNA_EVT_ENC_DELTA;
            out_evt->code = e;
            out_evt->value = d;
            out_evt->time_us = mna_hal_time_us();
            return true;
        }
    }
    return false;
}

void mna_hal_led_set(uint16_t led_id, uint8_t r, uint8_t g, uint8_t b)
{
    (void)g; (void)b;
    if (led_id < FM1_NCOL) {
        fm1_led[led_id] = (r > 0u) ? 1u : 0u;
    }
}

uint16_t *mna_hal_display_framebuffer(void)
{
    return g_fb;
}

void mna_hal_display_flush_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    if (w == 0u || h == 0u) return;
    if (x == 0u && w == MNA_DISP_W) {
        (void)fm1_lcd_blit(0u, y, w, h, &g_fb[y * MNA_DISP_W], (uint32_t)w * (uint32_t)h);
    } else {
        /* Row-by-row blit for sub-rectangles */
        for (uint16_t r = 0u; r < h; ++r) {
            (void)fm1_lcd_blit(x, (uint16_t)(y + r), w, 1u,
                               &g_fb[(y + r) * MNA_DISP_W + x], w);
        }
    }
}

bool mna_hal_midi_send(mna_midi_port_t port, const uint8_t *data, size_t len)
{
    (void)port; (void)data; (void)len;
    return true;
}

size_t mna_hal_midi_recv(mna_midi_port_t port, uint8_t *buf, size_t max_len)
{
    (void)port; (void)buf; (void)max_len;
    return 0u;
}

#define FM1_SLOT_BASE 0x0C0000u /* After app XIP region */
#define FM1_SLOT_SIZE (64u * 1024u)

size_t mna_hal_storage_sector_size(void) { return 4096u; }
size_t mna_hal_storage_slot_count(void) { return 2u; }

bool mna_hal_storage_read(uint32_t slot, uint32_t offset, void *dst, size_t len)
{
    if (slot >= 2u || !dst || offset + len > FM1_SLOT_SIZE) return false;
    const volatile uint8_t *xip = (const volatile uint8_t *)(0x02000000u + FM1_SLOT_BASE + slot * FM1_SLOT_SIZE + offset);
    uint8_t *d = (uint8_t *)dst;
    for (size_t i = 0; i < len; ++i) d[i] = xip[i];
    return true;
}

bool mna_hal_storage_erase_slot(uint32_t slot)
{
    if (slot >= 2u) return false;
    uint32_t took = 0u;
    for (uint32_t off = 0u; off < FM1_SLOT_SIZE; off += 4096u) {
        if (fl_erase4k(FM1_SLOT_BASE + slot * FM1_SLOT_SIZE + off, &took) != 0) return false;
    }
    return true;
}

bool mna_hal_storage_write(uint32_t slot, uint32_t offset, const void *src, size_t len)
{
    if (slot >= 2u || !src || offset + len > FM1_SLOT_SIZE) return false;
    return fl_write(FM1_SLOT_BASE + slot * FM1_SLOT_SIZE + offset, src, (uint32_t)len) == 0;
}

uint32_t mna_hal_time_us(void) { return g_ms * 1000u; }
uint32_t mna_hal_cycles_now(void) { return fm1_ticks(); }
uint8_t  mna_hal_cpu_load_pct(void) { return g_cpu_load; }

void mna_fm1_bsp_boot_init(void)
{
    fm1_clock_stock();
    fm1_time_init();
    fm1_lcd_init();
    fm1_input_init();
    fm1_timer5_init(10000u, 2u);
}
