#include "mna_hal.h"
#include "mna/engine.h"
#include "mna/ui.h"
#include "mna/storage.h"
#include <stdio.h>
extern void mna_fm1_led_level(uint16_t,uint8_t);
extern uint32_t mna_fm1_audio_late(void);
extern uint8_t  mna_fm1_cpu_peak(void);
extern uint8_t  mna_fm1_dsp_peak(void);
extern uint8_t  mna_fm1_conv_peak(void);
extern uint8_t  mna_fm1_cpu_pctl(uint32_t num, uint32_t den);
extern uint32_t mna_fm1_midi_tx_drops(void);
extern uint32_t mna_fm1_midi_rx_drops(void);
extern bool     mna_fm1_midi_consume_panic(void);
extern bool     mna_fm1_legacy_storage_read(uint32_t slot, uint32_t offset, void *dst, size_t len);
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

static void update_step_leds(const mna_ui_t *ui, const mna_engine_t *eng)
{
    uint8_t b = eng->project.active_bank % MNA_MAX_BANKS;
    uint8_t p = eng->project.active_pattern % MNA_PATTERNS_PER_BANK;
    uint8_t trk_idx = ui->selected_track % MNA_NUM_TRACKS;
    const mna_track_t *trk = &eng->project.banks[b][p].tracks[trk_idx];
    uint8_t len = (trk->length >= 1u && trk->length <= MNA_MAX_STEPS) ? trk->length : 16u;
    uint8_t cur_step = eng->seq.playing ? (uint8_t)((eng->seq.step_idx[trk_idx] + len - 1u) % len) : 255u;

    for (unsigned k=0;k<14u;++k) mna_fm1_led_level(k,1u);
    unsigned active = 8u;
    switch(ui->page) {
    case MNA_PAGE_PERF: case MNA_PAGE_FX: active=2; break;
    case MNA_PAGE_VOICE: active=3; break;
    case MNA_PAGE_MIXER: active=8; break;
    case MNA_PAGE_GEN: active=6; break;
    case MNA_PAGE_RAND: active=10; break;
    case MNA_PAGE_GLOBAL: case MNA_PAGE_LENGTH: active=7; break;
    case MNA_PAGE_SONG: active=9; break;
    case MNA_PAGE_STEPS: active=11; break;
    default: break;
    }
    mna_fm1_led_level(active,3u);
    mna_fm1_led_level(12u,eng->seq.playing?3u:1u);
    mna_fm1_led_level(13u,eng->seq.motion_rec?3u:1u);
    if (ui->page == MNA_PAGE_PERF) {
        for (unsigned k = 0; k < 27u; ++k) {
            uint8_t lv = mna_ui_live_led(ui,k);
            mna_fm1_led_level((uint16_t)(14u+k),lv);
        }
        return;
    }
    for (unsigned k=16u;k<27u;++k) mna_hal_led_set((uint16_t)(14u+k),0u,0u,0u);
    /* Keys 14..29 correspond to the first 16 note keys (steps 1..16) */
    for (uint16_t i = 0u; i < 16u; ++i) {
        uint8_t step_idx = (uint8_t)(ui->step_page * 16u + i);
        bool on = (step_idx < len) && ((trk->steps[step_idx].active != 0u) || (step_idx == cur_step));
        mna_hal_led_set((uint16_t)(14u + i), on ? 255u : 0u, 0u, 0u);
    }
}

int main(void)
{
    mna_fm1_bsp_boot_init();

    uint32_t sr = mna_hal_audio_sample_rate();
    mna_engine_init(&g_engine, sr);
    g_engine.test_tone_enabled = false;

    mna_storage_io_t sio = {
        .read = mna_hal_storage_read,
        .erase_slot = mna_hal_storage_erase_slot,
        .write = mna_hal_storage_write,
        .slot_count = (uint32_t)mna_hal_storage_slot_count()
    };
    if (!mna_storage_load(&sio, &g_engine.project, NULL)) {
        /* Read-only migration from legacy 0x0A0000 partition ONLY if magic == 'MNAC' + valid CRC */
        mna_storage_io_t legacy_io = {
            .read = mna_fm1_legacy_storage_read,
            .erase_slot = NULL,
            .write = NULL,
            .slot_count = 2u
        };
        (void)mna_storage_load(&legacy_io, &g_engine.project, NULL);
    }
    mna_engine_sync_params(&g_engine);

    mna_ui_init(&g_ui, mna_hal_display_framebuffer());
    mna_ui_render(&g_ui, &g_engine);
    if (g_ui.gfx.dirty) {
        mna_hal_display_flush_rect(g_ui.gfx.dx0, g_ui.gfx.dy0,
                                   (uint16_t)(g_ui.gfx.dx1 - g_ui.gfx.dx0),
                                   (uint16_t)(g_ui.gfx.dy1 - g_ui.gfx.dy0));
        mna_gfx_clear_dirty(&g_ui.gfx);
    }

    /* Audio init MUST run with global IRQs disabled and BEFORE fm1_guard_lock_top() */
    bool audio_ok = mna_hal_audio_start(fm1_audio_cb, sr, 128u, &g_engine);
    mna_fm1_start_irqs();
    if (!audio_ok) {
        mna_fm1_show_audio_err();
        g_ui.needs_full_redraw = true;
    }

    uint32_t saved_groups = g_engine.project.live_groups;
    uint32_t observed_groups = saved_groups;
    uint32_t changed_us = mna_hal_time_us();
    uint32_t last_us = mna_hal_time_us();
    uint32_t last_led_us = last_us, last_draw_us=last_us, last_diag_us=last_us;
    bool save_pending=false;
    mna_storage_result_t last_save_res = MNA_STORE_OK;
    for (;;) {
        mna_fm1_housekeeping();

        /* Bidirectional MIDI service (USB IN + TRS IN -> engine; engine clock TX -> USB OUT) */
        if (mna_fm1_midi_consume_panic()) {
            (void)mna_engine_post_midi_panic(&g_engine);
        }
        {
            uint8_t mbuf[32];
            size_t n_usb = mna_hal_midi_recv(MNA_MIDI_USB, mbuf, sizeof(mbuf));
            for (size_t i = 0u; i < n_usb; ++i) {
                (void)mna_engine_post_midi_byte(&g_engine, mbuf[i]);
            }
            size_t n_trs = mna_hal_midi_recv(MNA_MIDI_TRS, mbuf, sizeof(mbuf));
            for (size_t i = 0u; i < n_trs; ++i) {
                (void)mna_engine_post_midi_byte(&g_engine, mbuf[i]);
            }
            size_t n_tx = mna_engine_pop_midi_tx(&g_engine, mbuf, sizeof(mbuf));
            for (size_t i = 0u; i < n_tx; ++i) {
                (void)mna_hal_midi_send(MNA_MIDI_USB, &mbuf[i], 1u);
            }
        }

        uint32_t now_us = mna_hal_time_us();
        uint32_t dt_ms = (now_us - last_us) / 1000u;
        if (dt_ms >= 20u) {
            last_us = now_us;
            mna_ui_service(&g_ui, &g_engine, dt_ms);
        }

        mna_input_event_t evt;
        for (unsigned budget=0; budget<24u && mna_hal_input_poll(&evt); ++budget) {
            if (evt.type == MNA_EVT_KEY_DOWN) {
                mna_ui_on_key(&g_ui, &g_engine, evt.code, true);
            } else if (evt.type == MNA_EVT_KEY_UP) {
                mna_ui_on_key(&g_ui,&g_engine,evt.code,false);
            } else if (evt.type == MNA_EVT_BTN_DOWN) {
                if (evt.code == 29u) { save_pending=true; changed_us=now_us; }
                mna_ui_on_button(&g_ui, &g_engine, evt.code, true);
            } else if (evt.type == MNA_EVT_BTN_UP) {
                mna_ui_on_button(&g_ui, &g_engine, evt.code, false);
            } else if (evt.type == MNA_EVT_ENC_DELTA) {
                mna_ui_on_encoder(&g_ui, &g_engine, evt.code, evt.value);
            }
        }

        /* Debounced A/B project commit only when transport is stopped.
         * Never erase flash during performance; refuse foreign-instrument slots. */
        if (observed_groups != g_engine.project.live_groups) {
            observed_groups = g_engine.project.live_groups;
            changed_us = now_us;
        }
        if (!g_engine.seq.playing && (save_pending || saved_groups != observed_groups) && now_us - changed_us >= 2000000u) {
            last_save_res = mna_storage_save_ex(&sio, &g_engine.project);
            if (last_save_res == MNA_STORE_OK) {
                saved_groups = observed_groups;
                save_pending = false;
            } else if (last_save_res == MNA_STORE_ERR_FOREIGN) {
                save_pending = false; /* Never retry erasing a foreign instrument's data */
            }
            g_ui.needs_full_redraw=true;
            changed_us = mna_hal_time_us();
        }
        if (now_us - last_led_us >= 50000u) {
            last_led_us = now_us;
            update_step_leds(&g_ui, &g_engine);
        }

        if (g_ui.page==MNA_PAGE_GLOBAL && now_us-last_diag_us>=500000u) {
            last_diag_us=now_us; g_ui.needs_full_redraw=true;
        }
        uint32_t draw_period=g_ui.page==MNA_PAGE_SCREENSAVER?125000u:50000u;
        if (mna_hal_cpu_load_pct()>80u) draw_period=125000u;
        if (now_us-last_draw_us<draw_period) {
            mna_fm1_wait_tick();
            continue;
        }
        last_draw_us=now_us;
        mna_ui_render(&g_ui, &g_engine);
        if (g_ui.gfx.dirty && g_ui.page==MNA_PAGE_GLOBAL) {
            char buf[38];
            const char *fstr = save_pending ? "PEND"
                : (last_save_res == MNA_STORE_OK ? "OK"
                : (last_save_res == MNA_STORE_ERR_FOREIGN ? "FOREIGN" : "ERR"));
            snprintf(buf,sizeof(buf),"CPU %u%% PEAK %u%%",(unsigned)mna_hal_cpu_load_pct(),(unsigned)mna_fm1_cpu_peak());
            mna_gfx_draw_text(&g_ui.gfx,8u,96u,buf,0xffffu,0x0822u,1u);
            snprintf(buf,sizeof(buf),"P50:%u%% P99:%u%% DSP:%u%%",
                     (unsigned)mna_fm1_cpu_pctl(50u,100u),
                     (unsigned)mna_fm1_cpu_pctl(99u,100u),
                     (unsigned)mna_fm1_dsp_peak());
            mna_gfx_draw_text(&g_ui.gfx,8u,114u,buf,0x3ff0u,0x0822u,1u);
            snprintf(buf,sizeof(buf),"LATE BLOCKS %u",(unsigned)mna_fm1_audio_late());
            mna_gfx_draw_text(&g_ui.gfx,8u,132u,buf,0xffffu,0x0822u,1u);
            snprintf(buf,sizeof(buf),"MASTER %u%% ADC %u",mna_fm1_master_pct(),mna_fm1_master_raw());
            mna_gfx_draw_text(&g_ui.gfx,8u,150u,buf,0x07bfu,0x0822u,1u);
            snprintf(buf,sizeof(buf),"FLASH:%s DRP:%u/%u",
                     fstr, (unsigned)mna_fm1_midi_rx_drops(), (unsigned)mna_fm1_midi_tx_drops());
            mna_gfx_draw_text(&g_ui.gfx,8u,168u,buf,0xfde0u,0x0822u,1u);
        }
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
