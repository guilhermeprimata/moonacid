#include "mna_hal.h"
#include <SDL.h>
#include <emscripten.h>
#include <string.h>

static uint16_t g_fb[MNA_DISP_W * MNA_DISP_H];
static mna_audio_cb_t g_audio_cb = NULL;
static void *g_audio_user = NULL;
static uint32_t g_sample_rate = 44100u;
static SDL_AudioDeviceID g_sdl_dev = 0;

static void web_audio_cb(void *userdata, Uint8 *stream, int len)
{
    (void)userdata;
    uint32_t frames = (uint32_t)len / (sizeof(float) * 2u);
    float *out = (float *)stream;
    if (g_audio_cb) {
        g_audio_cb(out, frames, g_audio_user);
    } else {
        memset(out, 0, (size_t)len);
    }
}

bool mna_hal_audio_start(mna_audio_cb_t cb, uint32_t sample_rate,
                         uint32_t block_size, void *user)
{
    g_audio_cb = cb;
    g_audio_user = user;
    g_sample_rate = sample_rate ? sample_rate : 44100u;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return false;

    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = (int)g_sample_rate;
    want.format = AUDIO_F32SYS;
    want.channels = 2;
    want.samples = (Uint16)(block_size >= 256u ? block_size : 512u);
    want.callback = web_audio_cb;
    g_sdl_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (g_sdl_dev == 0) return false;
    g_sample_rate = (uint32_t)have.freq;
    SDL_PauseAudioDevice(g_sdl_dev, 0);
    return true;
}

void mna_hal_audio_stop(void)
{
    if (g_sdl_dev) {
        SDL_CloseAudioDevice(g_sdl_dev);
        g_sdl_dev = 0;
    }
}

uint32_t mna_hal_audio_sample_rate(void) { return g_sample_rate; }
bool mna_hal_input_poll(mna_input_event_t *out_evt) { (void)out_evt; return false; }
void mna_hal_led_set(uint16_t led_id, uint8_t r, uint8_t g, uint8_t b)
{ (void)led_id; (void)r; (void)g; (void)b; }
uint16_t *mna_hal_display_framebuffer(void) { return g_fb; }
void mna_hal_display_flush_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{ (void)x; (void)y; (void)w; (void)h; }
bool mna_hal_midi_send(mna_midi_port_t port, const uint8_t *data, size_t len)
{ (void)port; (void)data; (void)len; return true; }
size_t mna_hal_midi_recv(mna_midi_port_t port, uint8_t *buf, size_t max_len)
{ (void)port; (void)buf; (void)max_len; return 0u; }
size_t mna_hal_storage_sector_size(void) { return 4096u; }
size_t mna_hal_storage_slot_count(void) { return 2u; }
bool mna_hal_storage_read(uint32_t slot, uint32_t offset, void *dst, size_t len)
{ (void)slot; (void)offset; (void)dst; (void)len; return false; }
bool mna_hal_storage_erase_slot(uint32_t slot) { (void)slot; return false; }
bool mna_hal_storage_write(uint32_t slot, uint32_t offset, const void *src, size_t len)
{ (void)slot; (void)offset; (void)src; (void)len; return false; }
uint32_t mna_hal_time_us(void) { return (uint32_t)(emscripten_get_now() * 1000.0); }
uint32_t mna_hal_cycles_now(void) { return mna_hal_time_us(); }
uint8_t  mna_hal_cpu_load_pct(void) { return 0u; }
