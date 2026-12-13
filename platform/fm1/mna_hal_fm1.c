/* MOONACID HAL implementation for M-VAVE FM-1 over felucca-bsp (MPL-2.0) */
#include "mna_hal.h"

#define FELUCCA_CDC 0
#define FELUCCA_OTA 1
#define FELUCCA_ID "FM-1_701"
#define FELUCCA_USB_MANUFACTURER "Projeto Primata"
#define FELUCCA_USB_PRODUCT      "MOONACID FM-1"
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")

static uint32_t          g_jedec_id = 0u;
#define OTA_FLASH_ID()   g_jedec_id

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

extern uint32_t _data_start[], _data_end[], _data_load[], _bss_start[], _bss_end[];
extern uint32_t _rt_start[], _rt_end[], _rt_load[];
extern int main(void);
extern void isr_alnk0(void);
extern void isr_timer5(void);

#define FM1_BLOCK_FRAMES 64u
#define FM1_HALF_WORDS   (FM1_BLOCK_FRAMES * FM1_AUDIO_CHANNELS)

static int32_t  g_dma_buf[2u * FM1_HALF_WORDS] __attribute__((aligned(4)));
static float    g_flt_buf[FM1_BLOCK_FRAMES * 2u];
static uint16_t g_fb[MNA_DISP_W * MNA_DISP_H];

static mna_audio_cb_t    g_audio_cb = NULL;
static void             *g_audio_user = NULL;
static uint8_t           g_cpu_load = 0u;
static volatile uint32_t g_ms = 0u;
static uint8_t           g_flash_ok = 0u;
static uint8_t           g_boots_ok = 0u;
static volatile uint8_t  g_audio_muted = 0u;
static uint32_t          g_btn_pend = 0u;
static uint32_t          g_key_pend = 0u;

static void mna_audio_silence_dma(void)
{
    g_audio_muted = 1u;
    for (uint32_t i = 0u; i < 2u * FM1_HALF_WORDS; ++i) {
        g_dma_buf[i] = 0;
    }
    __asm__ volatile("csync" ::: "memory");
}

static volatile struct {
    uint32_t magic;
    uint32_t pending;
    uint32_t failed;
} g_guard __attribute__((section(".noinit")));

/* --- Fault handler required by fm1_irq.h --- */
static void fm1_fault(const fm1_crash_t *c)
{
    (void)c;
    fm1_lcd_fill_rect(0u, 0u, 240u, 240u, 0xF800u);
    fm1_delay_ms(1500u);
    fm1_reboot();
}

/* --- OTA update hooks required by ota.c --- */
static uint32_t ota_now_ms(void) { return g_ms; }
static void ota_idle(void) { fm1_wdt_feed(); }
static int ota_in_area(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int ota_erase(uint32_t off)
{
    uint32_t took = 0u;
    if (!ota_in_area(off, 0x1000u) || (off & 0xFFFu)) return -8;
    mna_audio_silence_dma();
    return fl_erase4k(off, &took);
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!ota_in_area(off, n)) return -8;
    return fl_write(off, (const uint8_t *)p, n);
}
static int ota_fread(uint32_t off, void *p, uint32_t n)
{
    return fl_read(off, (uint8_t *)p, n);
}
static void ota_show(uint32_t step, int32_t code)
{
    fm1_lcd_fill_rect(0u, 208u, 240u, 20u, 0x0000u);
    if (step < 9u) {
        uint32_t w = (step > 6u ? 6u : step) * 40u;
        if (w > 0u) fm1_lcd_fill_rect(0u, 208u, w, 20u, 0x07FFu);
    } else {
        fm1_lcd_fill_rect(0u, 208u, 240u, 20u, code == 1 ? 0x07E0u : 0xF800u);
    }
}
static void ota_commit(const uint8_t *parm)
{
    g_guard.pending = 0u;
    g_guard.failed = 0u;
    usb_detach();
    fm1_delay_ms(30u);
    fm1_enter_update(parm);
}

/* --- ISRs --- */
void fm1_alnk0_irq(void)
{
    uint8_t p = fm1_audio_pending();
    fm1_audio_ack_aux(p);
    if (p & FM1_AUDIO_HALF) {
        uint32_t half = fm1_audio_free_half();
        int32_t *dst = g_dma_buf + half * FM1_HALF_WORDS;
        if (g_audio_cb && !g_audio_muted) {
            uint32_t t0 = fm1_ticks();
            g_audio_cb(g_flt_buf, FM1_BLOCK_FRAMES, g_audio_user);
            uint32_t dt = fm1_ticks() - t0;
            /* Physical period of 64 frames @ 44117.647 Hz is ~34,816 ticks of 24 MHz TIMER4 */
            uint32_t pct = (dt * 100u) / 34816u;
            g_cpu_load = (uint8_t)(pct > 255u ? 255u : pct);

            for (uint32_t i = 0u; i < FM1_HALF_WORDS; ++i) {
                float s = g_flt_buf[i];
                if (s > 1.0f) s = 1.0f;
                if (s < -1.0f) s = -1.0f;
                dst[i] = (int32_t)(s * 8388607.0f);
            }
        } else {
            for (uint32_t i = 0u; i < FM1_HALF_WORDS; ++i) {
                dst[i] = 0;
            }
        }
        fm1_audio_ack_half();
    }
}

void fm1_timer5_irq(void)
{
    static uint32_t sub_usb = 0u;
    static uint32_t last_t = 0u;
    static uint32_t acc_t = 0u;
    uint32_t t = fm1_ticks();
    fm1_timer5_ack();
    fm1_input_tick();
    acc_t += t - last_t;
    last_t = t;
    while (acc_t >= 1000u * FM1_TICKS_PER_US) {
        acc_t -= 1000u * FM1_TICKS_PER_US;
        g_ms++;
    }
    if (++sub_usb >= 5u) {
        sub_usb = 0u;
        usb_poll();
    }
}

/* --- HAL Audio --- */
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

/* --- HAL Input --- */
/* Map physical FM-1 buttons (0..13) to MOONACID logical button IDs:
 * 0:OCT- -> Prev Track (9), 1:OCT+ -> Next Track (3),
 * remaining 12 panel buttons -> Play/Stop, Page, Mutate, Wave/Style, Gen, RandMix, NoteMode */
static const uint16_t k_fm1_btn_map[14] = {
    9u,  /* 0: OCT- -> Prev Track */
    3u,  /* 1: OCT+ -> Next Track */
    2u,  /* 2: Prev Page */
    1u,  /* 3: Next Page */
    0u,  /* 4: Play / Stop */
    4u,  /* 5: Mutate Acid */
    11u, /* 6: Wave / 808-909 Style */
    6u,  /* 7: Generate Acid */
    8u,  /* 8: Apply Random Mix */
    10u, /* 9: Toggle Steps / Notes */
    0u,  /* 10: Play / Stop */
    1u,  /* 11: Next Page */
    0u,  /* 12: Play / Stop */
    10u  /* 13: Toggle Steps / Notes */
};

bool mna_hal_input_poll(mna_input_event_t *out_evt)
{
    if (!out_evt) return false;

    uint32_t released = 0u;
    g_btn_pend |= fm1_input_edges(&released);
    if (g_btn_pend) {
        for (uint16_t b = 0u; b < 14u; ++b) {
            if (g_btn_pend & (1u << b)) {
                g_btn_pend &= ~(1u << b);
                out_evt->type = MNA_EVT_BTN_DOWN;
                out_evt->code = k_fm1_btn_map[b];
                out_evt->value = 1;
                out_evt->time_us = mna_hal_time_us();
                return true;
            }
        }
        g_btn_pend = 0u;
    }

    g_key_pend |= fm1_input_note_edges();
    if (g_key_pend) {
        for (uint16_t k = 0u; k < 27u; ++k) {
            if (g_key_pend & (1u << k)) {
                g_key_pend &= ~(1u << k);
                out_evt->type = MNA_EVT_KEY_DOWN;
                out_evt->code = k;
                out_evt->value = 1;
                out_evt->time_us = mna_hal_time_us();
                return true;
            }
        }
        g_key_pend = 0u;
    }

    for (uint16_t e = 0u; e < FM1_NENC; ++e) {
        int32_t d = fm1_enc_take(e);
        if (d != 0) {
            out_evt->type = MNA_EVT_ENC_DELTA;
            out_evt->code = e;
            out_evt->value = (int16_t)d;
            out_evt->time_us = mna_hal_time_us();
            return true;
        }
    }
    return false;
}

void mna_hal_led_set(uint16_t led_id, uint8_t r, uint8_t g, uint8_t b)
{
    if (led_id < FM1_NKEY) {
        fm1_led_key(led_id, (r > 0u || g > 0u || b > 0u) ? 1 : 0);
    }
}

/* --- HAL Display --- */
uint16_t *mna_hal_display_framebuffer(void)
{
    return g_fb;
}

void mna_hal_display_flush_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    if (w == 0u || h == 0u) return;
    if (x == 0u && w == MNA_DISP_W) {
        (void)fm1_lcd_blit(0u, y, w, h, &g_fb[(uint32_t)y * MNA_DISP_W], (uint32_t)w * (uint32_t)h);
    } else {
        for (uint16_t r = 0u; r < h; ++r) {
            (void)fm1_lcd_blit(x, (uint16_t)(y + r), w, 1u,
                               &g_fb[(uint32_t)(y + r) * MNA_DISP_W + x], w);
        }
    }
}

/* --- HAL MIDI --- */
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

/* --- HAL Flash Storage (inside FL_DATA [0x97000, 0xE0000)) --- */
#define FM1_SLOT_BASE 0x0A0000u
#define FM1_SLOT_SIZE (64u * 1024u)

size_t mna_hal_storage_sector_size(void) { return 4096u; }
size_t mna_hal_storage_slot_count(void) { return 2u; }

bool mna_hal_storage_read(uint32_t slot, uint32_t offset, void *dst, size_t len)
{
    if (slot >= 2u || !dst || offset + len > FM1_SLOT_SIZE) return false;
    return fl_read(FM1_SLOT_BASE + slot * FM1_SLOT_SIZE + offset, (uint8_t *)dst, (uint32_t)len) == 0;
}

bool mna_hal_storage_erase_slot(uint32_t slot)
{
    if (slot >= 2u || !g_flash_ok) return false;
    mna_audio_silence_dma();
    uint32_t took = 0u;
    bool ok = true;
    for (uint32_t off = 0u; off < FM1_SLOT_SIZE; off += 4096u) {
        if (fl_erase4k(FM1_SLOT_BASE + slot * FM1_SLOT_SIZE + off, &took) != 0) {
            ok = false;
            break;
        }
    }
    g_audio_muted = 0u;
    return ok;
}

bool mna_hal_storage_write(uint32_t slot, uint32_t offset, const void *src, size_t len)
{
    if (slot >= 2u || !g_flash_ok || !src || offset + len > FM1_SLOT_SIZE) return false;
    mna_audio_silence_dma();
    bool ok = (fl_write(FM1_SLOT_BASE + slot * FM1_SLOT_SIZE + offset, (const uint8_t *)src, (uint32_t)len) == 0);
    g_audio_muted = 0u;
    return ok;
}

/* --- HAL Time & CPU --- */
uint32_t mna_hal_time_us(void) { return g_ms * 1000u; }
uint32_t mna_hal_cycles_now(void) { return fm1_ticks(); }
uint8_t  mna_hal_cpu_load_pct(void) { return g_cpu_load; }

/* --- BSP Boot & Housekeeping Hooks --- */
void mna_fm1_bsp_boot_init(void)
{
    fm1_clock_stock();
    (void)fl_plain_window_init();
    {
        uint32_t id = fl_jedec();
        g_jedec_id = id;
        g_flash_ok = (id == 0x856014u || id == 0xB36014u) ? 1u : 0u;
        if (g_flash_ok) ota_boot_cleanup();
    }
    fm1_lcd_init();
    fm1_input_init();
    fm1_adc_init();
    usb_start();
    fm1_timer5_start(isr_timer5, 4u);
    fm1_guard_lock_top();
}

void mna_fm1_irq_enable_and_backlight(void)
{
    fm1_irq_enable_all();
    fm1_lcd_backlight(1u);
}

void mna_fm1_housekeeping(void)
{
    uint32_t now = g_ms;
    fm1_wdt_feed();
    usb_retry(now);
    if (usb.uboot_req) {
        usb_detach();
        fm1_delay_ms(30u);
        fm1_enter_uboot();
    }
    ota_service();
    if (usb.ota_req) {
        usb.ota_req = 0u;
        if (g_flash_ok) {
            mna_audio_silence_dma();
            (void)ota_session();
            g_audio_muted = 0u;
        }
    }
    if (!g_boots_ok && now > 2000u) {
        g_boots_ok = 1u;
        g_guard.pending = 0u;
        g_guard.failed = 0u;
    }
}

/* --- Entry point called by felucca-bsp chip/crt0.S --- */
void fm1_cstart(void)
{
    uint32_t *s, *d;
    fm1_time_init();
    fm1_wdt_arm(0x0Du);
    if (g_guard.magic != 0x4D4E4131u || g_guard.pending > 1u || g_guard.failed > 1u) {
        g_guard.magic = 0x4D4E4131u;
        g_guard.failed = 0u;
        g_guard.pending = 0u;
    }
    if (g_guard.pending) g_guard.failed++;
    g_guard.pending = 1u;
    if (g_guard.failed >= 2u) {
        g_guard.failed = 0u;
        g_guard.pending = 0u;
        fm1_enter_uboot();
    }
    fm1_irq_init();
    for (d = _bss_start; d < _bss_end; d++) *d = 0u;
    for (s = _data_load, d = _data_start; d < _data_end; s++, d++) *d = *s;
    for (s = _rt_load, d = _rt_start; d < _rt_end; s++, d++) *d = *s;
    fm1_guard_enable(FM1_GUARD_STACK | FM1_GUARD_WRITE | FM1_GUARD_BUS | FM1_GUARD_PC);
    (void)main();
    for (;;) ;
}
