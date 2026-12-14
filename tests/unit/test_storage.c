#include "mna_test.h"
#include "mna/storage.h"
#include "mna_hal.h"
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

MNA_TEST(test_storage_ab_slots_and_corruption_recovery)
{
    mna_hal_storage_erase_slot(0u);
    mna_hal_storage_erase_slot(1u);
    mna_storage_io_t io = test_io();

    mna_project_t p1;
    mna_project_init_defaults(&p1);
    p1.bpm = 138.0f;
    MNA_ASSERT_TRUE(mna_storage_save(&io, &p1));

    mna_project_t p2 = p1;
    p2.bpm = 142.0f;
    p2.banks[0][0].tracks[4].steps[1].note = 55u;
    MNA_ASSERT_TRUE(mna_storage_save(&io, &p2));

    mna_project_t loaded;
    uint32_t active = 99u;
    MNA_ASSERT_TRUE(mna_storage_load(&io, &loaded, &active));
    MNA_ASSERT_EQ_INT(memcmp(&p2, &loaded, sizeof(p2)), 0);

    /* Corrupt the active slot -> must automatically recover previous valid slot (p1) */
    uint8_t garbage[16] = {0};
    MNA_ASSERT_TRUE(mna_hal_storage_write(active, 64u, garbage, sizeof(garbage)));

    mna_project_t recovered;
    uint32_t rec_slot = 99u;
    MNA_ASSERT_TRUE(mna_storage_load(&io, &recovered, &rec_slot));
    MNA_ASSERT_EQ_INT(rec_slot, 1u - active);
    MNA_ASSERT_EQ_INT(memcmp(&p1, &recovered, sizeof(p1)), 0);
}

MNA_TEST(test_sysex_roundtrip_bit_identical)
{
    mna_hal_storage_erase_slot(0u);
    mna_hal_storage_erase_slot(1u);
    mna_storage_io_t io = test_io();

    mna_project_t orig;
    mna_project_init_defaults(&orig);
    orig.bpm = 128.5f;
    orig.acid_params[0].cutoff_hz = 999.0f;
    MNA_ASSERT_TRUE(mna_storage_save(&io, &orig));

    mna_project_t loaded;
    MNA_ASSERT_TRUE(mna_storage_load(&io, &loaded, NULL));

    static uint8_t syx[MNA_SYSEX_MAX_BYTES];
    size_t len = mna_sysex_encode_project(&loaded, syx, sizeof(syx));
    MNA_ASSERT_TRUE(len > 100u);
    for (size_t i = 1u; i < len - 1u; ++i) {
        MNA_ASSERT_TRUE((syx[i] & 0x80u) == 0u);
    }

    mna_project_t decoded;
    MNA_ASSERT_TRUE(mna_sysex_decode_project(syx, len, &decoded));
    MNA_ASSERT_EQ_INT(memcmp(&orig, &decoded, sizeof(orig)), 0);
}

MNA_TEST(test_live_groups_persist)
{
    static mna_project_t orig, loaded;
    mna_project_init_defaults(&orig);
    mna_storage_io_t io = { .read = mna_hal_storage_read, .erase_slot = mna_hal_storage_erase_slot,
        .write = mna_hal_storage_write, .slot_count = 2u };
    mna_hal_storage_erase_slot(0u);
    mna_hal_storage_erase_slot(1u);
    orig.live_groups = 0x8040200au;
    MNA_ASSERT_TRUE(mna_storage_save(&io,&orig));
    MNA_ASSERT_TRUE(mna_storage_load(&io,&loaded,NULL));
    MNA_ASSERT_EQ_INT(loaded.live_groups,orig.live_groups);
    /* Legacy payload (without appended mask word) remains readable. */
    mna_hal_storage_erase_slot(0u);
    mna_hal_storage_erase_slot(1u);
    mna_save_header_t hdr = { .magic = MNA_SAVE_MAGIC, .format_version = 1u,
        .seq_gen = 1u, .payload_bytes = sizeof(orig)-4u };
    hdr.crc32 = mna_crc32(&orig,hdr.payload_bytes);
    MNA_ASSERT_TRUE(mna_hal_storage_write(0u,sizeof(hdr),&orig,hdr.payload_bytes));
    MNA_ASSERT_TRUE(mna_hal_storage_write(0u,0u,&hdr,sizeof(hdr)));
    MNA_ASSERT_TRUE(mna_storage_load(&io,&loaded,NULL));
    MNA_ASSERT_EQ_INT(loaded.live_groups,MNA_LIVE_DEFAULT_GROUPS);
}

int main(void)
{
    MNA_RUN_TEST(test_live_groups_persist);
    MNA_RUN_TEST(test_storage_ab_slots_and_corruption_recovery);
    MNA_RUN_TEST(test_sysex_roundtrip_bit_identical);
    MNA_TEST_SUMMARY();
}
