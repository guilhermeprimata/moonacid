/* MOONACID v2.0 FM-1 Main Entry Point (Product ID: FM-1_701, Flash: 0x097000 2x52 KiB) */
#include "mna_hal.h"
#include "mna/engine.h"
#include "mna/ui.h"
#include "mna/storage.h"
#include <stdio.h>

extern void     mna_fm1_led_level(uint16_t, uint8_t);
extern uint32_t mna_fm1_audio_late(void);
extern uint8_t  mna_fm1_cpu_peak(void);
extern uint8_t  mna_fm1_dsp_peak(void);
extern uint8_t  mna_fm1_cpu_pctl(uint32_t num, uint32_t den);
extern uint32_t mna_fm1_midi_tx_drops(void);
extern uint32_t mna_fm1_midi_rx_drops(void);
extern bool     mna_fm1_midi_consume_panic(void);
extern unsigned mna_fm1_master_raw(void);
extern unsigned mna_fm1_master_pct(void);

extern void mna_fm1_bsp_boot_init(void);
extern void mna_fm1_start_irqs(void);
extern void mna_fm1_show_audio_err(void);
extern void mna_fm1_housekeeping(void);
extern void mna_fm1_wait_tick(void);

static mna_engine_t g_engine;
static mna_ui_t     g_ui;

static void fm1_audio_cb(float *out_lr, uint32_t frames, void *user)
{
    mna_engine_process((mna_engine_t *)user, out_lr, frames);
}

static void update_leds(const mna_ui_t *ui, const mna_engine_t *eng)
{
    for (uint16_t b = 0u; b < MNA_BTN_COUNT; ++b) {
        mna_fm1_led_level(b, mna_ui_btn_led(ui, eng, b));
    }
    for (uint16_t k = 0u; k < 27u; ++k) {
        mna_fm1_led_level((uint16_t)(14u + k), mna_ui_key_led(ui, eng, k));
    }
}

int main(void)
{
    mna_fm1_bsp_boot_init();

    uint32_t sr = mna_hal_audio_sample_rate();
    mna_engine_init(&g_engine, sr);

    mna_storage_io_t sio = {
        .read       = mna_hal_storage_read,
        .erase_slot = mna_hal_storage_erase_slot,
        .write      = mna_hal_storage_write,
        .slot_count = (uint32_t)mna_hal_storage_slot_count()
    };
    if (mna_storage_load(&sio, &g_engine.project, NULL)) {
        mna_analyze_harmony(&g_engine.project, &g_engine.harmony);
        mna_engine_sync_params(&g_engine);
    }

    mna_ui_init(&g_ui, mna_hal_display_framebuffer());
    mna_ui_render(&g_ui, &g_engine);
    if (g_ui.gfx.dirty) {
        mna_hal_display_flush_rect(g_ui.gfx.dx0, g_ui.gfx.dy0,
                                   (uint16_t)(g_ui.gfx.dx1 - g_ui.gfx.dx0),
                                   (uint16_t)(g_ui.gfx.dy1 - g_ui.gfx.dy0));
        mna_gfx_clear_dirty(&g_ui.gfx);
    }

    /* Audio init MUST run with global IRQs disabled and BEFORE fm1_guard_lock_top() */
    bool audio_ok = mna_hal_audio_start(fm1_audio_cb, sr, 256u, &g_engine);
    mna_fm1_start_irqs();
    if (!audio_ok) {
        mna_fm1_show_audio_err();
        g_ui.needs_full_redraw = true;
    }

    uint32_t saved_gen = g_engine.dirty_gen;
    uint32_t last_edit_us = mna_hal_time_us();
    uint32_t last_us = last_edit_us;
    uint32_t last_led_us = last_us;
    uint32_t last_draw_us = last_us;

    for (;;) {
        mna_fm1_housekeeping();

        if (mna_fm1_midi_consume_panic()) {
            (void)mna_engine_post_midi_panic(&g_engine);
        }
        {
            uint8_t mbuf[32];
            size_t nu = mna_hal_midi_recv(MNA_MIDI_USB, mbuf, sizeof(mbuf));
            for (size_t i = 0u; i < nu; ++i) (void)mna_engine_post_midi_byte(&g_engine, mbuf[i]);
            size_t nt = mna_hal_midi_recv(MNA_MIDI_TRS, mbuf, sizeof(mbuf));
            for (size_t i = 0u; i < nt; ++i) (void)mna_engine_post_midi_byte(&g_engine, mbuf[i]);
            size_t tx = mna_engine_pop_midi_tx(&g_engine, mbuf, sizeof(mbuf));
            for (size_t i = 0u; i < tx; ++i) (void)mna_hal_midi_send(MNA_MIDI_USB, &mbuf[i], 1u);
        }

        uint32_t now_us = mna_hal_time_us();
        uint32_t dt_ms = (now_us - last_us) / 1000u;
        if (dt_ms >= 20u) {
            last_us = now_us;
            mna_ui_service(&g_ui, &g_engine, dt_ms);
        }

        mna_input_event_t evt;
        for (unsigned budget = 0u; budget < 24u && mna_hal_input_poll(&evt); ++budget) {
            if (evt.type == MNA_EVT_KEY_DOWN)       mna_ui_on_key(&g_ui, &g_engine, evt.code, true);
            else if (evt.type == MNA_EVT_KEY_UP)    mna_ui_on_key(&g_ui, &g_engine, evt.code, false);
            else if (evt.type == MNA_EVT_BTN_DOWN)  mna_ui_on_button(&g_ui, &g_engine, evt.code, true);
            else if (evt.type == MNA_EVT_BTN_UP)    mna_ui_on_button(&g_ui, &g_engine, evt.code, false);
            else if (evt.type == MNA_EVT_ENC_DELTA) mna_ui_on_encoder(&g_ui, &g_engine, evt.code, evt.value);
        }

        if (g_engine.dirty_gen != saved_gen) {
            last_edit_us = now_us;
        }
        /* Debounced A/B Flash commit only when transport is stopped or manual OCT- hold */
        if (g_ui.manual_save_req || (!g_engine.seq.playing && g_engine.dirty_gen != saved_gen && (now_us - last_edit_us >= 2000000u))) {
            mna_storage_result_t res = mna_storage_save_ex(&sio, &g_engine.project);
            g_ui.manual_save_req = false;
            if (res == MNA_STORE_OK || res == MNA_STORE_ERR_FOREIGN) {
                saved_gen = g_engine.dirty_gen;
            }
            g_ui.needs_full_redraw = true;
        }

        if (now_us - last_led_us >= 50000u) {
            last_led_us = now_us;
            update_leds(&g_ui, &g_engine);
        }

        uint32_t draw_period = (g_ui.page == MNA_PAGE_SCREENSAVER) ? 125000u : 50000u;
        if (mna_hal_cpu_load_pct() > 75u) draw_period = 125000u;
        if (now_us - last_draw_us < draw_period) {
            mna_fm1_wait_tick();
            continue;
        }
        last_draw_us = now_us;
        mna_ui_render(&g_ui, &g_engine);
        if (g_ui.gfx.dirty) {
            mna_hal_display_flush_rect(g_ui.gfx.dx0, g_ui.gfx.dy0,
                                       (uint16_t)(g_ui.gfx.dx1 - g_ui.gfx.dx0),
                                       (uint16_t)(g_ui.gfx.dy1 - g_ui.gfx.dy0));
            mna_gfx_clear_dirty(&g_ui.gfx);
        }
        mna_fm1_wait_tick();
    }
    return 0;
}
