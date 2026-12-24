#include "mna_test.h"
#include "mna/engine.h"
#include "mna/storage.h"
#include "mna_hal.h"
#include <string.h>

static mna_storage_io_t test_io(void)
{
    mna_storage_io_t io = {
        .read       = mna_hal_storage_read,
        .erase_slot = mna_hal_storage_erase_slot,
        .write      = mna_hal_storage_write,
        .slot_count = (uint32_t)mna_hal_storage_slot_count()
    };
    return io;
}

MNA_TEST(test_storage_ab_slots_and_corruption_recovery)
{
    mna_hal_storage_erase_slot(0u);
    mna_hal_storage_erase_slot(1u);
    mna_storage_io_t io = test_io();

    static mna_project_t p1, p2, loaded, recovered;
    mna_project_init_default(&p1);
    p1.bpm = 138u;
    MNA_ASSERT_TRUE(mna_storage_save(&io, &p1));

    p2 = p1;
    p2.bpm = 142u;
    p2.tracks[MNA_TRK_ACID_A].p[0] = 77u;
    p2.tracks[MNA_TRK_DRUMS].chop_mix = 50u;
    MNA_ASSERT_TRUE(mna_storage_save(&io, &p2));

    uint32_t active = 99u;
    MNA_ASSERT_TRUE(mna_storage_load(&io, &loaded, &active));
    MNA_ASSERT_EQ_INT(memcmp(&p2, &loaded, sizeof(p2)), 0);

    /* Corrupt active slot -> automatically recovers previous valid slot (p1) */
    uint8_t garbage[16] = {0};
    MNA_ASSERT_TRUE(mna_hal_storage_write(active, 64u, garbage, sizeof(garbage)));

    uint32_t rec_slot = 99u;
    MNA_ASSERT_TRUE(mna_storage_load(&io, &recovered, &rec_slot));
    MNA_ASSERT_EQ_INT(rec_slot, 1u - active);
    MNA_ASSERT_EQ_INT(memcmp(&p1, &recovered, sizeof(p1)), 0);
}

MNA_TEST(test_sysex_roundtrip_bit_identical)
{
    static mna_project_t orig, decoded;
    mna_project_init_default(&orig);
    orig.bpm = 128u;
    orig.chaos = 82u;
    orig.tracks[MNA_TRK_ACID_B].preset = MNA_ACIDB_SCREAM_DIST;

    static uint8_t syx[MNA_SYSEX_MAX_BYTES];
    size_t len = mna_sysex_encode_project(&orig, syx, sizeof(syx));
    MNA_ASSERT_TRUE(len > 100u);
    for (size_t i = 1u; i < len - 1u; ++i) {
        MNA_ASSERT_TRUE((syx[i] & 0x80u) == 0u);
    }

    MNA_ASSERT_TRUE(mna_sysex_decode_project(syx, len, &decoded));
    MNA_ASSERT_EQ_INT(memcmp(&orig, &decoded, sizeof(orig)), 0);
}

int main(void)
{
    MNA_RUN_TEST(test_storage_ab_slots_and_corruption_recovery);
    MNA_RUN_TEST(test_sysex_roundtrip_bit_identical);
    MNA_TEST_SUMMARY();
}
