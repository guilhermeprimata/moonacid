#include "mna_test.h"
#include "mna/engine.h"
#include "mna/storage.h"
#include "mna/ui.h"
#include "mna_hal.h"
#include <math.h>
#include <string.h>

static mna_storage_io_t test_io(void)
{
    mna_storage_io_t io = {
        .read = mna_hal_storage_read,
        .erase_slot = mna_hal_storage_erase_slot,
        .write = mna_hal_storage_write,
        .slot_count = (uint32_t)mna_hal_storage_slot_count()
    };
    return io;
}

MNA_TEST(test_foreign_flash_guard_refuses_overwrite)
{
    mna_storage_io_t io = test_io();
    mna_hal_storage_erase_slot(0u);
    mna_hal_storage_erase_slot(1u);

    /* Simulate a MoonLoFi ('MLOF') project occupying slot 0 */
    uint32_t lofi_hdr[4] = { MNA_FOREIGN_MAGIC_LOFI, 1u, 7u, 0x12345678u };
    MNA_ASSERT_TRUE(mna_hal_storage_write(0u, 0u, lofi_hdr, sizeof(lofi_hdr)));

    static mna_project_t p;
    mna_project_init_defaults(&p);
    MNA_ASSERT_EQ_INT((int)mna_storage_save_ex(&io, &p), (int)MNA_STORE_ERR_FOREIGN);

    /* Verify foreign header was NOT erased or modified */
    uint32_t verify[4] = {0};
    MNA_ASSERT_TRUE(mna_hal_storage_read(0u, 0u, verify, sizeof(verify)));
    MNA_ASSERT_EQ_INT(memcmp(lofi_hdr, verify, sizeof(lofi_hdr)), 0);

    /* Same guard for MoonDrum ('MDRM') */
    mna_hal_storage_erase_slot(0u);
    uint32_t drum_hdr[4] = { MNA_FOREIGN_MAGIC_DRUM, 1u, 3u, 0xAABBCCDDu };
    MNA_ASSERT_TRUE(mna_hal_storage_write(0u, 0u, drum_hdr, sizeof(drum_hdr)));
    MNA_ASSERT_EQ_INT((int)mna_storage_save_ex(&io, &p), (int)MNA_STORE_ERR_FOREIGN);
    MNA_ASSERT_TRUE(mna_hal_storage_read(0u, 0u, verify, sizeof(verify)));
    MNA_ASSERT_EQ_INT(memcmp(drum_hdr, verify, sizeof(drum_hdr)), 0);
}

MNA_TEST(test_20_reboots_persist_bit_exact)
{
    mna_storage_io_t io = test_io();
    mna_hal_storage_erase_slot(0u);
    mna_hal_storage_erase_slot(1u);

    static mna_project_t p, loaded;
    mna_project_init_defaults(&p);

    for (uint32_t boot = 0u; boot < 20u; ++boot) {
        p.bpm = 120.0f + (float)boot;
        p.live_groups = 0x80403802u ^ (boot << 8);
        MNA_ASSERT_EQ_INT((int)mna_storage_save_ex(&io, &p), (int)MNA_STORE_OK);
        memset(&loaded, 0, sizeof(loaded));
        MNA_ASSERT_TRUE(mna_storage_load(&io, &loaded, NULL));
        MNA_ASSERT_EQ_INT(memcmp(&p, &loaded, sizeof(p)), 0);
    }
}

MNA_TEST(test_midi_bidirectional_panic_clock_and_truncated_sysex)
{
    static mna_engine_t eng;
    mna_engine_init(&eng, 22059u);
    eng.test_tone_enabled = false;
    eng.project.bpm = 120.0f;
    eng.project.midi_clock_mode = 1u; /* Clock OUT */
    mna_engine_sync_params(&eng);

    /* 1. Start -> Clock OUT: 120 BPM = 2 beats/sec = 48 ticks/sec -> 4s = 192 ticks */
    mna_cmd_t start = { .type = MNA_CMD_SEQ_START };
    MNA_ASSERT_TRUE(mna_engine_post_cmd(&eng, &start));

    float buf[256 * 2];
    uint8_t tx[128];
    uint32_t start_seen = 0u, clk_seen = 0u, stop_seen = 0u;
    const uint32_t total_frames = 22059u * 4u;
    for (uint32_t done = 0u; done < total_frames; done += 128u) {
        uint32_t chunk = (total_frames - done < 128u) ? (total_frames - done) : 128u;
        mna_engine_process(&eng, buf, chunk);
        size_t n = mna_engine_pop_midi_tx(&eng, tx, sizeof(tx));
        for (size_t i = 0u; i < n; ++i) {
            if (tx[i] == 0xFAu) start_seen++;
            else if (tx[i] == 0xF8u) clk_seen++;
            else if (tx[i] == 0xFCu) stop_seen++;
        }
    }
    mna_cmd_t stop = { .type = MNA_CMD_SEQ_STOP };
    MNA_ASSERT_TRUE(mna_engine_post_cmd(&eng, &stop));
    mna_engine_process(&eng, buf, 64u);
    size_t n = mna_engine_pop_midi_tx(&eng, tx, sizeof(tx));
    for (size_t i = 0u; i < n; ++i) {
        if (tx[i] == 0xFCu) stop_seen++;
    }
    MNA_ASSERT_EQ_INT((int)start_seen, 1);
    MNA_ASSERT_EQ_INT((int)stop_seen, 1);
    /* Initial tick on Start + 192 periodic ticks = 193 (within +-1 rounding boundary) */
    MNA_ASSERT_TRUE(clk_seen >= 191u && clk_seen <= 194u);
    MNA_ASSERT_EQ_INT((int)eng.midi_tx_drops, 0);

    /* 2. Zero MIDI echo + truncated SysEx recovery + vel=0 NoteOff + CC123 panic */
    uint32_t tx_before = eng.midi_tx_bytes;
    mna_engine_handle_midi_byte(&eng, 0xF0u);
    mna_engine_handle_midi_byte(&eng, 0x7Du);
    mna_engine_handle_midi_byte(&eng, 'M');
    /* Abruptly truncate SysEx with a Note On on ch 1 (ACID A) */
    mna_engine_handle_midi_byte(&eng, 0x90u);
    mna_engine_handle_midi_byte(&eng, 45u);
    mna_engine_handle_midi_byte(&eng, 110u);
    MNA_ASSERT_EQ_INT((int)eng.midi_rx.sysex_aborts, 1);
    MNA_ASSERT_EQ_INT((int)eng.midi_rx.active_note[0], 45);
    /* Note On vel=0 must act as Note Off */
    mna_engine_handle_midi_byte(&eng, 0x90u);
    mna_engine_handle_midi_byte(&eng, 45u);
    mna_engine_handle_midi_byte(&eng, 0u);
    MNA_ASSERT_EQ_INT((int)eng.midi_rx.active_note[0], 0xFF);
    /* Retrigger and verify CC 123 All Notes Off panic */
    mna_engine_handle_midi_byte(&eng, 0x90u);
    mna_engine_handle_midi_byte(&eng, 48u);
    mna_engine_handle_midi_byte(&eng, 100u);
    MNA_ASSERT_EQ_INT((int)eng.midi_rx.active_note[0], 48);
    mna_engine_handle_midi_byte(&eng, 0xB0u);
    mna_engine_handle_midi_byte(&eng, 123u);
    mna_engine_handle_midi_byte(&eng, 0u);
    MNA_ASSERT_EQ_INT((int)eng.midi_rx.active_note[0], 0xFF);
    /* Zero MIDI echo verified */
    MNA_ASSERT_EQ_INT((int)eng.midi_tx_bytes, (int)tx_before);
}

MNA_TEST(test_block_size_invariance_64_128_256)
{
    static mna_engine_t e64, e128, e256;
    static float o64[4096 * 2], o128[4096 * 2], o256[4096 * 2];

    mna_engine_init(&e64, 44118u);
    mna_engine_init(&e128, 44118u);
    mna_engine_init(&e256, 44118u);
    e64.test_tone_enabled = e128.test_tone_enabled = e256.test_tone_enabled = false;
    mna_seq_start(&e64.seq, &e64.project);
    mna_seq_start(&e128.seq, &e128.project);
    mna_seq_start(&e256.seq, &e256.project);

    for (uint32_t i = 0u; i < 4096u; i += 64u)  mna_engine_process(&e64,  &o64[2u * i],  64u);
    for (uint32_t i = 0u; i < 4096u; i += 128u) mna_engine_process(&e128, &o128[2u * i], 128u);
    for (uint32_t i = 0u; i < 4096u; i += 256u) mna_engine_process(&e256, &o256[2u * i], 256u);

    float max_diff = 0.0f;
    for (uint32_t i = 0u; i < 4096u * 2u; ++i) {
        float d1 = fabsf(o64[i] - o128[i]);
        float d2 = fabsf(o64[i] - o256[i]);
        if (d1 > max_diff) max_diff = d1;
        if (d2 > max_diff) max_diff = d2;
    }
    MNA_ASSERT_TRUE(max_diff == 0.0f);
}

MNA_TEST(test_100_play_stop_and_100_pattern_switches)
{
    static mna_engine_t eng;
    mna_engine_init(&eng, 22059u);
    eng.test_tone_enabled = false;

    float buf[128 * 2];
    float peak = 0.0f;
    for (uint32_t c = 0u; c < 100u; ++c) {
        mna_seq_start(&eng.seq, &eng.project);
        mna_engine_process(&eng, buf, 128u);
        eng.project.active_pattern = (uint8_t)((c + 1u) % MNA_PATTERNS_PER_BANK);
        mna_engine_process(&eng, buf, 128u);
        mna_seq_stop(&eng.seq);
        mna_engine_midi_panic(&eng);
        mna_engine_process(&eng, buf, 128u);
        for (uint32_t i = 0u; i < 256u; ++i) {
            MNA_ASSERT_TRUE(isfinite(buf[i]));
            float a = fabsf(buf[i]);
            if (a > peak) peak = a;
        }
    }
    MNA_ASSERT_TRUE(peak <= 1.001f);
}

int main(void)
{
    MNA_RUN_TEST(test_foreign_flash_guard_refuses_overwrite);
    MNA_RUN_TEST(test_20_reboots_persist_bit_exact);
    MNA_RUN_TEST(test_midi_bidirectional_panic_clock_and_truncated_sysex);
    MNA_RUN_TEST(test_block_size_invariance_64_128_256);
    MNA_RUN_TEST(test_100_play_stop_and_100_pattern_switches);
    MNA_TEST_SUMMARY();
}
