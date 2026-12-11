#include "mna_hal.h"
#include "mna/engine.h"
#include "mna/ui.h"
#include "mna/storage.h"

extern void mna_fm1_bsp_boot_init(void);

static mna_engine_t g_engine;
static mna_ui_t     g_ui;

static void fm1_audio_cb(float *out_lr, uint32_t frames, void *user)
{
    mna_engine_process((mna_engine_t *)user, out_lr, frames);
}

int main(void)
{
    mna_fm1_bsp_boot_init();

    mna_engine_init(&g_engine, MNA_DEFAULT_SAMPLE_RATE);

    mna_storage_io_t sio = {
        .read = mna_hal_storage_read,
        .erase_slot = mna_hal_storage_erase_slot,
        .write = mna_hal_storage_write,
        .slot_count = (uint32_t)mna_hal_storage_slot_count()
    };
    (void)mna_storage_load(&sio, &g_engine.project, NULL);
    mna_engine_sync_params(&g_engine);

    mna_ui_init(&g_ui, mna_hal_display_framebuffer());
    mna_ui_render(&g_ui, &g_engine);
    if (g_ui.gfx.dirty) {
        mna_hal_display_flush_rect(g_ui.gfx.dx0, g_ui.gfx.dy0,
                                   (uint16_t)(g_ui.gfx.dx1 - g_ui.gfx.dx0),
                                   (uint16_t)(g_ui.gfx.dy1 - g_ui.gfx.dy0));
        mna_gfx_clear_dirty(&g_ui.gfx);
    }

    mna_hal_audio_start(fm1_audio_cb, MNA_DEFAULT_SAMPLE_RATE, 64u, &g_engine);

    uint32_t last_us = mna_hal_time_us();
    for (;;) {
        uint32_t now_us = mna_hal_time_us();
        uint32_t dt_ms = (now_us - last_us) / 1000u;
        if (dt_ms > 0u) {
            last_us = now_us;
            mna_ui_tick(&g_ui, dt_ms);
        }
        mna_input_event_t evt;
        while (mna_hal_input_poll(&evt)) {
            if (evt.type == MNA_EVT_KEY_DOWN) {
                mna_ui_on_key(&g_ui, &g_engine, evt.code, true);
            } else if (evt.type == MNA_EVT_BTN_DOWN) {
                mna_ui_on_button(&g_ui, &g_engine, evt.code, true);
            } else if (evt.type == MNA_EVT_ENC_DELTA) {
                mna_ui_on_encoder(&g_ui, &g_engine, evt.code, evt.value);
            }
        }
        mna_ui_render(&g_ui, &g_engine);
        if (g_ui.gfx.dirty) {
            mna_hal_display_flush_rect(g_ui.gfx.dx0, g_ui.gfx.dy0,
                                       (uint16_t)(g_ui.gfx.dx1 - g_ui.gfx.dx0),
                                       (uint16_t)(g_ui.gfx.dy1 - g_ui.gfx.dy0));
            mna_gfx_clear_dirty(&g_ui.gfx);
        }
    }
    return 0;
}
