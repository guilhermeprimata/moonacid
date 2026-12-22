/* MOONACID HAL implementation for M-VAVE FM-1 over felucca-bsp (MPL-2.0) */
#include "mna_hal.h"
#include "mna/ui.h"
#include "fm1_master_gain.h"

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
#include "fm1_uart.h"
#include "libc.c"
#include "usb.c"
#include "ota.c"

extern uint32_t _data_start[], _data_end[], _data_load[], _bss_start[], _bss_end[];
extern uint32_t _rt_start[], _rt_end[], _rt_load[];
extern int main(void);
extern void isr_alnk0(void);
extern void isr_timer5(void);

/* 128 frames @ 44,117.647 Hz = 2.90 ms per half-buffer (69,632 TIMER4 ticks @ 24 MHz).
 * Low latency (< 3 ms) while comfortably absorbing 10 kHz TIMER5 and sequencer peaks. */
#define FM1_BLOCK_FRAMES 256u
#define FM1_DSP_RATE 22059u
#define FM1_PERIOD_TICKS 139264u
#define FM1_HALF_WORDS   (FM1_BLOCK_FRAMES * FM1_AUDIO_CHANNELS)

static int32_t  g_dma_buf[2u * FM1_HALF_WORDS] __attribute__((aligned(4)));
static float    g_flt_buf[FM1_BLOCK_FRAMES]; /* stereo at half the physical rate */
static int32_t g_prev_pcm[2];
/* Main-loop ADC owns the output level, audio ISR reads one aligned word
 * per block. Start muted until a real pot reading is obtained. */
static volatile float g_master_target;
static float g_master_current;
static uint16_t g_master_raw=0xffffu;
static int32_t g_master_filtered_q4;
static uint32_t g_master_last_poll, g_master_last_valid;
static uint8_t g_master_adc_pending;

static void master_accept(uint16_t raw)
{
    if(raw>1023u)return;
    if(g_master_raw==0xffffu)g_master_filtered_q4=(int32_t)raw*16;
    else g_master_filtered_q4+=((int32_t)raw*16-g_master_filtered_q4)/2;
    g_master_raw=raw;
    /* End stops are immediate targets; in-between values are filtered. */
    uint16_t filtered=(uint16_t)((g_master_filtered_q4+8)/16);
    if(raw<=12u || raw>=1008u)filtered=raw;
    g_master_target=fm1_master_gain(filtered);
}
unsigned mna_fm1_master_raw(void){return g_master_raw;}
unsigned mna_fm1_master_pct(void){return (unsigned)(g_master_target*100.0f+0.5f);}

static uint32_t g_audio_late;
static uint32_t g_audio_blocks;
static uint32_t g_tick_hist[64];
static uint32_t g_prev_isr_t0;
static uint32_t g_isr_gap_max;
static uint8_t  g_cpu_peak;
static uint8_t  g_dsp_peak;
static uint8_t  g_conv_peak;
static uint32_t g_midi_tx_drops;
static uint32_t g_midi_rx_drops;
static uint32_t g_prev_notes, g_key_up_pend;
static uint16_t g_fb[MNA_DISP_W * MNA_DISP_H];
static volatile uint8_t g_trs_ring[256] __attribute__((aligned(16)));
static uint32_t g_trs_r = 0u, g_trs_w = 0u;

static mna_audio_cb_t    g_audio_cb = NULL;
static void             *g_audio_user = NULL;
static int               g_audio_last_rc = 0;
static uint8_t           g_cpu_load = 0u;
static volatile uint32_t g_ms = 0u;
static uint8_t           g_flash_ok = 0u;
static uint8_t           g_boots_ok = 0u;
static volatile uint8_t  g_audio_muted = 0u;
static uint32_t          g_btn_pend = 0u;
static uint32_t          g_btn_up_pend = 0u;
static uint32_t          g_key_pend = 0u;

/* Non-static volatile in .noinit (same contract as fm1_crash in fm1_irq.h):
 * prevents -Os from assuming zero-init or folding magic checks away. */
volatile struct {
    uint32_t magic;
    uint32_t pending;
    uint32_t failed;
} mna_boot_guard __attribute__((section(".noinit")));

static void fmt_hex8(char *dst, uint32_t v)
{
    static const char H[16] = "0123456789ABCDEF";
    for (int i = 7; i >= 0; --i) {
        dst[7 - i] = H[(v >> (i * 4)) & 0xFu];
    }
    dst[8] = '\0';
}

static void fmt_kv_hex(char *dst, const char *label, uint32_t v)
{
    while (*label) *dst++ = *label++;
    fmt_hex8(dst, v);
}

static void mna_fm1_show_banner(const char *title, const char *sub, uint16_t bg)
{
    mna_gfx_t g;
    mna_gfx_init(&g, g_fb);
    mna_gfx_fill_rect(&g, 0u, 0u, MNA_DISP_W, MNA_DISP_H, bg);
    mna_gfx_draw_rect(&g, 8u, 76u, 224u, 88u, 0xFFFFu);
    mna_gfx_draw_text(&g, 18u, 96u, title, 0xFFFFu, bg, 1u);
    mna_gfx_draw_text(&g, 18u, 124u, sub, 0xFFE0u, bg, 1u);
    (void)fm1_lcd_blit(0u, 0u, MNA_DISP_W, MNA_DISP_H, g_fb, MNA_DISP_W * MNA_DISP_H);
}

static void mna_audio_silence_dma(void)
{
    g_audio_muted = 1u;
    g_prev_pcm[0]=g_prev_pcm[1]=0;
    g_master_current=0.0f;
    for (uint32_t i = 0u; i < 2u * FM1_HALF_WORDS; ++i) {
        g_dma_buf[i] = 0;
    }
    __asm__ volatile("csync" ::: "memory");
}

/* --- Fault handler required by fm1_irq.h (IRQs are already OFF here) --- */
static void fm1_fault(const fm1_crash_t *c)
{
    fm1_audio_stop();
    if (!(FM1_LCD_SPI_CON & 1u)) {
        (void)fm1_lcd_init();
    }
    fm1_lcd_backlight(1u);

    mna_gfx_t g;
    char line[32];
    const uint16_t bg = 0x8000u; /* Dark crimson */
    mna_gfx_init(&g, g_fb);
    mna_gfx_fill_rect(&g, 0u, 0u, MNA_DISP_W, MNA_DISP_H, bg);
    mna_gfx_draw_text(&g, 16u, 12u, "MOONACID FAULT", 0xFFFFu, bg, 2u);
    if (c) {
        fmt_kv_hex(line, "VEC: ", c->vec);
        mna_gfx_draw_text(&g, 16u, 44u, line, 0xFFE0u, bg, 1u);
        fmt_kv_hex(line, "PC : ", c->pc);
        mna_gfx_draw_text(&g, 16u, 62u, line, 0xFFFFu, bg, 1u);
        fmt_kv_hex(line, "RET: ", c->rets);
        mna_gfx_draw_text(&g, 16u, 80u, line, 0xFFFFu, bg, 1u);
        fmt_kv_hex(line, "EMU: ", c->emu);
        mna_gfx_draw_text(&g, 16u, 98u, line, 0x07FFu, bg, 1u);
        fmt_kv_hex(line, "DBG: ", c->dbg);
        mna_gfx_draw_text(&g, 16u, 116u, line, 0x07FFu, bg, 1u);
        fmt_kv_hex(line, "SP : ", c->sp);
        mna_gfx_draw_text(&g, 16u, 134u, line, 0xFFFFu, bg, 1u);
        fmt_kv_hex(line, "UP : ", c->uptime_ms);
        mna_gfx_draw_text(&g, 16u, 152u, line, 0xFFE0u, bg, 1u);
        fmt_kv_hex(line, "CNT: ", c->count);
        mna_gfx_draw_text(&g, 16u, 170u, line, 0xFFFFu, bg, 1u);
    }
    mna_gfx_draw_text(&g, 16u, 206u, "REBOOTING IN 4S...", 0xFFE0u, bg, 1u);
    (void)fm1_lcd_blit(0u, 0u, MNA_DISP_W, MNA_DISP_H, g_fb, MNA_DISP_W * MNA_DISP_H);

    for (uint32_t i = 0u; i < 80u; ++i) {
        fm1_wdt_feed();
        fm1_delay_ms(50u);
    }
    fm1_clock_restore();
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
    mna_boot_guard.pending = 0u;
    mna_boot_guard.failed = 0u;
    usb_detach();
    fm1_delay_ms(30u);
    fm1_clock_restore();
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
            if (g_prev_isr_t0 != 0u) {
                uint32_t gap = t0 - g_prev_isr_t0;
                if (gap > g_isr_gap_max) g_isr_gap_max = gap;
            }
            g_prev_isr_t0 = t0;
            g_audio_cb(g_flt_buf, FM1_BLOCK_FRAMES / 2u, g_audio_user);
            uint32_t t_dsp = fm1_ticks();
            /* Apply the physical MASTER after all synths, FX and limiting.
             * One ramp per block prevents zipper noise and preserves -18 dBFS. */
            const float target = g_master_target;
            float level = g_master_current;
            const float diff = target - level;
            /* 22.059 kHz engine -> 44.118 kHz I2S, linear interpolator.
             * Keep the signed 24-bit PCM ceiling from the last build. */
            if (diff > -1e-4f && diff < 1e-4f) {
                const float scale = 1048575.0f * target;
                for (uint32_t i = 0u; i < FM1_BLOCK_FRAMES / 2u; ++i) {
                    float sl = g_flt_buf[2u * i];
                    float sr = g_flt_buf[2u * i + 1u];
                    if (!(sl >= -1.0f && sl <= 1.0f)) sl = 0.0f;
                    if (!(sr >= -1.0f && sr <= 1.0f)) sr = 0.0f;
                    int32_t pl = (int32_t)(sl * scale);
                    int32_t pr = (int32_t)(sr * scale);
                    dst[4u * i]      = (g_prev_pcm[0] + pl) >> 1;
                    dst[4u * i + 1u] = (g_prev_pcm[1] + pr) >> 1;
                    dst[4u * i + 2u] = pl;
                    dst[4u * i + 3u] = pr;
                    g_prev_pcm[0] = pl;
                    g_prev_pcm[1] = pr;
                }
            } else {
                const float increment = diff * (2.0f / (float)FM1_BLOCK_FRAMES);
                for (uint32_t i = 0u; i < FM1_BLOCK_FRAMES / 2u; ++i) {
                    level += increment;
                    const float scale = 1048575.0f * level;
                    float sl = g_flt_buf[2u * i];
                    float sr = g_flt_buf[2u * i + 1u];
                    if (!(sl >= -1.0f && sl <= 1.0f)) sl = 0.0f;
                    if (!(sr >= -1.0f && sr <= 1.0f)) sr = 0.0f;
                    int32_t pl = (int32_t)(sl * scale);
                    int32_t pr = (int32_t)(sr * scale);
                    dst[4u * i]      = (g_prev_pcm[0] + pl) >> 1;
                    dst[4u * i + 1u] = (g_prev_pcm[1] + pr) >> 1;
                    dst[4u * i + 2u] = pl;
                    dst[4u * i + 3u] = pr;
                    g_prev_pcm[0] = pl;
                    g_prev_pcm[1] = pr;
                }
            }
            g_master_current = target;
            fm1_audio_ack_half();
            uint32_t t_end = fm1_ticks();
            uint32_t dt = t_end - t0;
            uint32_t dt_dsp = t_dsp - t0;
            uint32_t dt_conv = t_end - t_dsp;
            /* Physical period of 256 frames @ 44117.647 Hz is 139,264 ticks of 24 MHz TIMER4 */
            uint32_t pct = dt >= 3u*FM1_PERIOD_TICKS ? 255u : (dt * 100u) / FM1_PERIOD_TICKS;
            uint32_t pct_dsp = dt_dsp >= 3u*FM1_PERIOD_TICKS ? 255u : (dt_dsp * 100u) / FM1_PERIOD_TICKS;
            uint32_t pct_conv = dt_conv >= 3u*FM1_PERIOD_TICKS ? 255u : (dt_conv * 100u) / FM1_PERIOD_TICKS;
            uint32_t bin = (dt * 32u) / FM1_PERIOD_TICKS;
            if (bin > 63u) bin = 63u;
            g_tick_hist[bin]++;
            g_audio_blocks++;
            if (dt >= FM1_PERIOD_TICKS) ++g_audio_late;
            if (pct > g_cpu_peak) g_cpu_peak = (uint8_t)(pct > 255u ? 255u : pct);
            if (pct_dsp > g_dsp_peak) g_dsp_peak = (uint8_t)(pct_dsp > 255u ? 255u : pct_dsp);
            if (pct_conv > g_conv_peak) g_conv_peak = (uint8_t)(pct_conv > 255u ? 255u : pct_conv);
            g_cpu_load = (uint8_t)(pct > 255u ? 255u : pct);
            return;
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
    static uint32_t sub_ms = 0u;
    static uint32_t sub_usb = 0u;
    fm1_timer5_ack();
    fm1_input_tick();
    if (++sub_ms >= 10u) {
        sub_ms = 0u;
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
    g_audio_muted = 0u;
    g_audio_last_rc = fm1_audio_init_checked(g_dma_buf, sizeof(g_dma_buf) / sizeof(g_dma_buf[0]),
                                             FM1_HALF_WORDS, FM1_AUDIO_RATE, isr_alnk0, 3u);
    return (g_audio_last_rc == FM1_AUDIO_OK);
}

void mna_hal_audio_stop(void)
{
    fm1_audio_stop();
}

uint32_t mna_hal_audio_sample_rate(void)
{
    return FM1_DSP_RATE;
}

/* --- HAL Input --- */
/* Map physical FM-1 buttons (0..13) to MOONACID logical button IDs:
 * 0:OCT- -> Prev Track (9), 1:OCT+ -> Next Track (3),
 * remaining 12 panel buttons -> Play/Stop, Page, Mutate, Wave/Style, Gen, RandMix, NoteMode */
/* Matrix labels: OCT-, OCT+, FX, SEL, ENV, LFO, EDIT, GLO,
 * HOME, SAVE, ARP, SEQ, PLAY, REC. */
static const uint16_t k_fm1_btn_map[14] = {9,3,22,23,24,25,26,27,28,29,30,31,0,33};
/* Raw encoder IDs: SELECT=0, ALGORITHM=1, PRESETS=6, K1..4=2..5. */
static const uint8_t k_enc_map[7] = {6,4,0,1,2,3,5};

bool mna_hal_input_poll(mna_input_event_t *out_evt)
{
    if (!out_evt) return false;

    uint32_t released = 0u;
    g_btn_pend |= fm1_input_edges(&released);
    g_btn_up_pend |= released;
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
    if (g_btn_up_pend) {
        for (uint16_t b = 0u; b < 14u; ++b) {
            if (g_btn_up_pend & (1u << b)) {
                g_btn_up_pend &= ~(1u << b);
                out_evt->type = MNA_EVT_BTN_UP;
                out_evt->code = k_fm1_btn_map[b];
                out_evt->value = 0;
                out_evt->time_us = mna_hal_time_us();
                return true;
            }
        }
        g_btn_up_pend = 0u;
    }

    uint32_t notes = fm1_in.notes;
    g_key_pend |= fm1_input_note_edges() | (notes & ~g_prev_notes);
    g_key_up_pend |= g_prev_notes & ~notes;
    g_prev_notes = notes;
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

    if (g_key_up_pend) {
        for (uint16_t k=0;k<27u;++k) if (g_key_up_pend & (1u<<k)) {
            g_key_up_pend &= ~(1u<<k);
            out_evt->type = MNA_EVT_KEY_UP; out_evt->code=k; out_evt->value=0;
            out_evt->time_us=mna_hal_time_us(); return true;
        }
    }
    for (uint16_t e = 0u; e < FM1_NENC; ++e) {
        int32_t d = fm1_enc_take(e);
        if (d != 0) {
            out_evt->type = MNA_EVT_ENC_DELTA;
            out_evt->code = k_enc_map[e];
            out_evt->value = (int16_t)d;
            out_evt->time_us = mna_hal_time_us();
            return true;
        }
    }
    return false;
}

void mna_fm1_led_level(uint16_t id, uint8_t level)
{
    static uint8_t prev[FM1_NKEY], ready;
    if (!ready) { for (unsigned i=0;i<FM1_NKEY;++i) prev[i]=255u; ready=1u; }
    if (id >= FM1_NKEY || prev[id]==level) return;
    prev[id]=level;
    for (unsigned p=0;p<FM1_NCOL;++p) for (unsigned r=1;r<5u;++r) {
        if (FM1_KEYMAP[r][p] != (int8_t)id) continue;
        uint8_t bit=(uint8_t)(1u<<r);
        fm1_led[p]&=(uint8_t)~bit; fm1_led_dim[p]&=(uint8_t)~bit;
        fm1_led_mid[p]&=(uint8_t)~bit; fm1_led_breath[p]&=(uint8_t)~bit;
        if (level==1u) fm1_led_dim[p]|=bit;
        else if(level==2u) fm1_led_mid[p]|=bit;
        else if(level>=3u) fm1_led[p]|=bit;
        return;
    }
}
void mna_hal_led_set(uint16_t id,uint8_t r,uint8_t g,uint8_t b)
{
    mna_fm1_led_level(id,(r||g||b)?3u:0u);
}
uint32_t mna_fm1_audio_late(void) { return g_audio_late; }
uint8_t  mna_fm1_cpu_peak(void) { return g_cpu_peak; }
uint8_t  mna_fm1_dsp_peak(void) { return g_dsp_peak; }
uint8_t  mna_fm1_conv_peak(void) { return g_conv_peak; }
uint32_t mna_fm1_midi_tx_drops(void) { return g_midi_tx_drops; }
uint32_t mna_fm1_midi_rx_drops(void) { return g_midi_rx_drops; }
uint32_t mna_fm1_isr_gap_max_us(void) { return g_isr_gap_max / 24u; }
uint8_t  mna_fm1_cpu_pctl(uint32_t num, uint32_t den)
{
    uint32_t total = g_audio_blocks;
    if (total == 0u || den == 0u) return 0u;
    uint32_t target = (total * num + den - 1u) / den;
    if (target == 0u) target = 1u;
    uint32_t acc = 0u;
    for (uint32_t b = 0u; b < 64u; ++b) {
        acc += g_tick_hist[b];
        if (acc >= target) {
            uint32_t pct = ((b + 1u) * 100u + 16u) / 32u;
            return (uint8_t)(pct > 255u ? 255u : pct);
        }
    }
    return g_cpu_peak;
}
bool mna_fm1_midi_consume_panic(void)
{
    bool panic = false;
    if (midi_usb_lost) { midi_usb_lost = 0u; panic = true; }
    if (midi_in_overflow) {
        midi_in_overflow = 0u;
        mi_r = mi_w;
        g_midi_rx_drops++;
        panic = true;
    }
    return panic;
}

/* --- HAL Display --- */
uint16_t *mna_hal_display_framebuffer(void)
{
    return g_fb;
}

void mna_hal_display_flush_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    if (w == 0u || h == 0u || x >= MNA_DISP_W || y >= MNA_DISP_H) return;
    if ((uint32_t)x + w > MNA_DISP_W) w = (uint16_t)(MNA_DISP_W - x);
    if ((uint32_t)y + h > MNA_DISP_H) h = (uint16_t)(MNA_DISP_H - y);
    int rc = 0;
    if ((x == 0u && w == MNA_DISP_W) || (h > 1u && w >= 128u)) {
        rc = fm1_lcd_blit(0u, y, MNA_DISP_W, h, &g_fb[(uint32_t)y * MNA_DISP_W], (uint32_t)MNA_DISP_W * (uint32_t)h);
    } else {
        for (uint16_t r = 0u; r < h; ++r) {
            rc = fm1_lcd_blit(x, (uint16_t)(y + r), w, 1u,
                              &g_fb[(uint32_t)(y + r) * MNA_DISP_W + x], w);
            if (rc == -1) break;
        }
    }
    if (rc == -1) {
        /* fm1_lcd_done() turns SPI1 off on timeout: re-init panel SPI safely */
        (void)fm1_lcd_init();
    }
}

/* --- HAL MIDI (USB-MIDI TX/RX via usb.c + TRS-MIDI IN via UART1 PH8) --- */
bool mna_hal_midi_send(mna_midi_port_t port, const uint8_t *data, size_t len)
{
    if (!data || len == 0u) return false;
    if (port == MNA_MIDI_TRS) {
        /* FM-1 felucca-bsp wires UART1 PH8 as TRS MIDI IN only; no TRS TX hardware path */
        return false;
    }
    if (!usb_midi_out_ready()) {
        g_midi_tx_drops++;
        return false;
    }
    /* Pack raw MIDI bytes into 32-bit USB-MIDI CIN event packets */
    if (data[0] == 0xF0u) {
        size_t i = 0u;
        while (i < len) {
            size_t rem = len - i;
            uint32_t pkt = 0u;
            if (rem > 3u) {
                pkt = 4u | ((uint32_t)data[i] << 8) | ((uint32_t)data[i + 1u] << 16) | ((uint32_t)data[i + 2u] << 24);
                i += 3u;
            } else if (rem == 3u) {
                pkt = 7u | ((uint32_t)data[i] << 8) | ((uint32_t)data[i + 1u] << 16) | ((uint32_t)data[i + 2u] << 24);
                i += 3u;
            } else if (rem == 2u) {
                pkt = 6u | ((uint32_t)data[i] << 8) | ((uint32_t)data[i + 1u] << 16);
                i += 2u;
            } else {
                pkt = 5u | ((uint32_t)data[i] << 8);
                i += 1u;
            }
            if (!midi_out_try(pkt)) {
                g_midi_tx_drops++;
                return false;
            }
        }
        return true;
    }

    size_t i = 0u;
    while (i < len) {
        uint8_t st = data[i];
        uint32_t pkt = 0u;
        if (st >= 0xF8u) {
            pkt = 0xFu | ((uint32_t)st << 8);
            i += 1u;
        } else if (st >= 0x80u && st < 0xF0u) {
            uint8_t cin = (uint8_t)(st >> 4);
            size_t msg_len = (cin == 0xCu || cin == 0xDu) ? 2u : 3u;
            if (i + msg_len > len) return false;
            pkt = (uint32_t)cin | ((uint32_t)st << 8) | ((uint32_t)data[i + 1u] << 16);
            if (msg_len == 3u) pkt |= ((uint32_t)data[i + 2u] << 24);
            i += msg_len;
        } else {
            return false;
        }
        if (!midi_out_try(pkt)) {
            g_midi_tx_drops++;
            return false;
        }
    }
    return true;
}

size_t mna_hal_midi_recv(mna_midi_port_t port, uint8_t *buf, size_t max_len)
{
    if (!buf || max_len == 0u) return 0u;
    size_t out = 0u;
    if (port == MNA_MIDI_USB) {
        while (mi_r != mi_w) {
            uint32_t pkt = midi_in_q[mi_r % MQ];
            uint32_t cin = pkt & 0x0Fu;
            size_t need = 0u;
            if (cin == 0xFu) need = 1u;
            else if (cin == 0xCu || cin == 0xDu) need = 2u;
            else if (cin >= 8u && cin <= 0xEu) need = 3u;
            if (need == 0u) {
                mi_r++;
                continue;
            }
            if (out + need > max_len) break;
            buf[out++] = (uint8_t)((pkt >> 8) & 0xFFu);
            if (need >= 2u) buf[out++] = (uint8_t)((pkt >> 16) & 0xFFu);
            if (need >= 3u) buf[out++] = (uint8_t)((pkt >> 24) & 0xFFu);
            RING_PUBLISH();
            mi_r++;
        }
        return out;
    }
    if (port == MNA_MIDI_TRS) {
        uint32_t got = fm1_uart1_rx_take();
        g_trs_w += got;
        if (g_trs_w - g_trs_r > sizeof(g_trs_ring)) {
            g_midi_rx_drops += (g_trs_w - g_trs_r) - (uint32_t)sizeof(g_trs_ring);
            g_trs_r = g_trs_w - (uint32_t)sizeof(g_trs_ring);
        }
        while (g_trs_r != g_trs_w && out < max_len) {
            buf[out++] = g_trs_ring[g_trs_r & (sizeof(g_trs_ring) - 1u)];
            g_trs_r++;
        }
        return out;
    }
    return 0u;
}

/* --- HAL Flash Storage (isolated MoonAcid partition inside FL_DATA [0x97000, 0xE0000)) ---
 * Non-overlapping family layout:
 *   MoonAcid (FM-1_701, 'MNAC'): 0x097000..0x0B1000 (2 x 52 KiB = 104 KiB)
 *   MoonLoFi (FM-1_702, 'MLOF'): 0x0B1000..0x0C3000 (2 x 36 KiB =  72 KiB)
 *   MoonDrum (FM-1_703, 'MDRM'): 0x0C3000..0x0D7000 (2 x 40 KiB =  80 KiB)
 *   Spare FL_DATA:               0x0D7000..0x0E0000 (36 KiB) */
#define FM1_SLOT_BASE        0x097000u
#define FM1_SLOT_SIZE        (52u * 1024u)
#define FM1_LEGACY_SLOT_BASE 0x0A0000u
#define FM1_LEGACY_SLOT_SIZE (64u * 1024u)

bool mna_fm1_legacy_storage_read(uint32_t slot, uint32_t offset, void *dst, size_t len)
{
    if (slot >= 2u || !g_flash_ok || !dst || offset + len > FM1_LEGACY_SLOT_SIZE) return false;
    return fl_read(FM1_LEGACY_SLOT_BASE + slot * FM1_LEGACY_SLOT_SIZE + offset, (uint8_t *)dst, (uint32_t)len) == 0;
}

size_t mna_hal_storage_sector_size(void) { return 4096u; }
size_t mna_hal_storage_slot_count(void) { return 2u; }

bool mna_hal_storage_read(uint32_t slot, uint32_t offset, void *dst, size_t len)
{
    if (slot >= 2u || !g_flash_ok || !dst || offset + len > FM1_SLOT_SIZE) return false;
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
    /* Match stock M-VAVE rails (VDC14=1.60V, SYSVDD=1.38V) before heavy 360 MHz XIP load */
    for (uint32_t tries = 0u; tries < 3u; ++tries) {
        fm1_vdc14_raise(7u);
        fm1_sysvdd_raise(15u);
        if (fm1_vdc14() == 7u && fm1_sysvdd() == 15u) break;
    }
    (void)fm1_power_stock();
    (void)fm1_clock_stock();
    {
        uint32_t id = fl_jedec();
        g_jedec_id = id;
        g_flash_ok = (id == 0x856014u || id == 0xB36014u) ? 1u : 0u;
        if (g_flash_ok) {
            ota_boot_cleanup();
            g_audio_muted = 0u; /* ota_boot_cleanup() -> ota_erase() silences DMA; restore before audio start */
            (void)fl_plain_window_init();
        }
    }
    (void)fm1_lcd_init();
    fm1_input_init();
    fm1_uart1_midi_init(g_trs_ring, (uint32_t)sizeof(g_trs_ring)); /* MUST run before fm1_timer5_start() */
    fm1_adc_init();
    /* No analog key scanner on MOONACID: dedicated pot conversion. */
    fm1_an.con=0u;
    int32_t initial=fm1_adc_read(FM1_ADC_MASTER);
    if(initial>=0)master_accept((uint16_t)initial);
    /* NOTE: usb_start(), fm1_timer5_start(), fm1_guard_lock_top(), and
     * fm1_irq_enable_all() are deferred until mna_fm1_start_irqs() AFTER
     * mna_hal_audio_start() attaches FM1_IRQ_ALNK0 to FM1_VEC[11]. */
}

void mna_fm1_start_irqs(void)
{
    usb_start();
    fm1_timer5_start(isr_timer5, 4u);
    /* Lock 0x01C7FD50..0x01C7FFFF ONLY AFTER the last fm1_irq_attach() (ALNK0 + TIMER5) */
    fm1_guard_lock_top();
    /* Backlight shares Port A with TIMER5 scan: always touch while IRQs are still OFF */
    fm1_lcd_backlight(1u);
    fm1_irq_enable_all();

    /* Hardware recovery escape: holding REC (btn 13) at power-on enters UBOOT cleanly */
    fm1_delay_ms(30u);
    if (fm1_in.buttons & (1u << 13)) {
        mna_fm1_show_banner("UPDATE MODE (REC)", "ENTERING UBOOT...", 0x001Fu);
        fm1_delay_ms(300u);
        mna_boot_guard.pending = 0u;
        mna_boot_guard.failed = 0u;
        usb_detach();
        fm1_delay_ms(30u);
        fm1_clock_restore();
        fm1_enter_uboot();
    }
}

void mna_fm1_show_audio_err(void)
{
    char sub[32];
    fmt_kv_hex(sub, "RC:", (uint32_t)g_audio_last_rc);
    mna_fm1_show_banner("AUDIO INIT WARN", sub, 0x8200u);
    for (uint32_t i = 0u; i < 30u; ++i) {
        fm1_wdt_feed();
        fm1_delay_ms(50u);
    }
}

/* Nonblocking dedicated conversion: only used when matrix ADC is off.
 * Do not wait with interrupts disabled; the DSP must remain realtime. */
static void master_poll(uint32_t now)
{

    if(g_master_adc_pending){
        if(fm1_adc_done()){
            master_accept((uint16_t)fm1_adc_take());
            g_master_adc_pending=0u;
            g_master_last_valid=now;
        }else if(now-g_master_last_poll>=10u){
            fm1_adc_abort();g_master_adc_pending=0u;
        }
    }else if(now-g_master_last_poll>=10u){
        g_master_last_poll=now;
        fm1_adc_start(FM1_ADC_MASTER,FM1_ADC_CON_SDK);
        g_master_adc_pending=1u;
    }
    /* Failed ADC must not leave a loud, stale physical level indefinitely. */
    if(now-g_master_last_valid>=500u)g_master_target=0.0f;
}

void mna_fm1_housekeeping(void)
{
    static uint32_t last_wdt_ms = 0u;
    uint32_t now = g_ms;
    master_poll(now);
    /* Watchdog timeout is ~8 s (0x0D): feed every 100 ms to avoid hammering blocking P33 serial I/O */
    if (now - last_wdt_ms >= 100u) {
        last_wdt_ms = now;
        fm1_wdt_feed();
    }
    usb_retry(now);
    if (usb.uboot_req) {
        mna_boot_guard.pending = 0u;
        mna_boot_guard.failed = 0u;
        usb_detach();
        fm1_delay_ms(30u);
        fm1_clock_restore();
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
        mna_boot_guard.pending = 0u;
        mna_boot_guard.failed = 0u;
    }
}

/* Yield cleanly until the next 1 ms tick (pure RAM poll: zero bus traffic on HW,
 * and allows fm1-live loop-skip to fast-forward idle cycles). */
void mna_fm1_wait_tick(void)
{
    uint32_t t = g_ms;
    while (g_ms == t) {
        __asm__ volatile("" ::: "memory");
    }
}

/* --- Entry point called by felucca-bsp chip/crt0.S --- */
void fm1_cstart(void)
{
    uint32_t *s, *d;
    fm1_cpu1_stop();
    fm1_time_init();
    fm1_reset_reason();
    fm1_wdt_arm(0x0Du);
    if (mna_boot_guard.magic != 0x4D4E4131u || mna_boot_guard.pending > 1u || mna_boot_guard.failed > 1u) {
        mna_boot_guard.magic = 0x4D4E4131u;
        mna_boot_guard.failed = 0u;
        mna_boot_guard.pending = 0u;
    }
    if (mna_boot_guard.pending) mna_boot_guard.failed++;
    mna_boot_guard.pending = 1u;
    if (mna_boot_guard.failed >= 2u) {
        mna_boot_guard.failed = 0u;
        mna_boot_guard.pending = 0u;
        fm1_enter_uboot();
    }
    fm1_irq_init();
    for (d = _bss_start; d < _bss_end; d++) *d = 0u;
    for (s = _data_load, d = _data_start; d < _data_end; s++, d++) *d = *s;
    for (s = _rt_load, d = _rt_start; d < _rt_end; s++, d++) *d = *s;
    fm1_mailbox_clear();
    fm1_guard_enable(FM1_GUARD_STACK | FM1_GUARD_WRITE | FM1_GUARD_BUS | FM1_GUARD_PC);
    (void)main();
    for (;;) ;
}
