#include "mna_hal.h"
#include <string.h>

static uint16_t g_fb[MNA_DISP_W * MNA_DISP_H];
static uint32_t g_sample_rate = 44118u;
static uint32_t g_time_us = 0u;

#define TEST_SECTOR_SIZE 4096u
#define TEST_SLOT_SECTORS 16u
#define TEST_SLOT_BYTES (TEST_SECTOR_SIZE * TEST_SLOT_SECTORS)
#define TEST_SLOTS 2u
static uint8_t g_storage[TEST_SLOTS][TEST_SLOT_BYTES];

bool mna_hal_audio_start(mna_audio_cb_t cb, uint32_t sample_rate,
                         uint32_t block_size, void *user)
{
    (void)cb; (void)block_size; (void)user;
    g_sample_rate = sample_rate ? sample_rate : 44118u;
    return true;
}

void mna_hal_audio_stop(void) {}
uint32_t mna_hal_audio_sample_rate(void) { return g_sample_rate; }

bool mna_hal_input_poll(mna_input_event_t *out_evt)
{
    (void)out_evt;
    return false;
}

void mna_hal_led_set(uint16_t led_id, uint8_t r, uint8_t g, uint8_t b)
{
    (void)led_id; (void)r; (void)g; (void)b;
}

uint16_t *mna_hal_display_framebuffer(void) { return g_fb; }
void mna_hal_display_flush_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    (void)x; (void)y; (void)w; (void)h;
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

size_t mna_hal_storage_sector_size(void) { return TEST_SECTOR_SIZE; }
size_t mna_hal_storage_slot_count(void) { return TEST_SLOTS; }

bool mna_hal_storage_read(uint32_t slot, uint32_t offset, void *dst, size_t len)
{
    if (slot >= TEST_SLOTS || !dst || offset + len > TEST_SLOT_BYTES) {
        return false;
    }
    memcpy(dst, &g_storage[slot][offset], len);
    return true;
}

bool mna_hal_storage_erase_slot(uint32_t slot)
{
    if (slot >= TEST_SLOTS) {
        return false;
    }
    memset(g_storage[slot], 0xFF, TEST_SLOT_BYTES);
    return true;
}

bool mna_hal_storage_write(uint32_t slot, uint32_t offset, const void *src, size_t len)
{
    if (slot >= TEST_SLOTS || !src || offset + len > TEST_SLOT_BYTES) {
        return false;
    }
    for (size_t i = 0; i < len; ++i) {
        g_storage[slot][offset + i] &= ((const uint8_t *)src)[i];
    }
    return true;
}

uint32_t mna_hal_time_us(void) { g_time_us += 100u; return g_time_us; }
uint32_t mna_hal_cycles_now(void) { return g_time_us; }
uint8_t  mna_hal_cpu_load_pct(void) { return 0u; }
