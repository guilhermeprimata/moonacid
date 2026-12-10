#include "mna_hal.h"
#include <stdio.h>
#include <string.h>

#if defined(MNA_USE_SDL2)
#include <SDL.h>
#elif defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#endif

static uint16_t g_fb[MNA_DISP_W * MNA_DISP_H];
static mna_audio_cb_t g_audio_cb = NULL;
static void *g_audio_user = NULL;
static uint32_t g_sample_rate = 44118u;
static uint8_t g_cpu_load = 0u;

#define HOST_EVT_CAP 64u
static mna_input_event_t g_evts[HOST_EVT_CAP];
static uint32_t g_evt_head = 0u;
static uint32_t g_evt_tail = 0u;

void mna_host_push_event(mna_input_type_t type, uint16_t code, int16_t value)
{
    uint32_t next = (g_evt_head + 1u) % HOST_EVT_CAP;
    if (next == g_evt_tail) {
        return;
    }
    g_evts[g_evt_head].type = type;
    g_evts[g_evt_head].code = code;
    g_evts[g_evt_head].value = value;
    g_evts[g_evt_head].time_us = mna_hal_time_us();
    g_evt_head = next;
}

#if defined(MNA_USE_SDL2)
static SDL_AudioDeviceID g_sdl_dev = 0;

static void sdl_audio_callback(void *userdata, Uint8 *stream, int len)
{
    (void)userdata;
    uint32_t frames = (uint32_t)len / (sizeof(float) * 2u);
    float *out = (float *)stream;
    if (g_audio_cb) {
        uint64_t t0 = SDL_GetPerformanceCounter();
        g_audio_cb(out, frames, g_audio_user);
        uint64_t t1 = SDL_GetPerformanceCounter();
        double elapsed_s = (double)(t1 - t0) / (double)SDL_GetPerformanceFrequency();
        double budget_s = (double)frames / (double)g_sample_rate;
        double pct = (budget_s > 0.0) ? (elapsed_s / budget_s) * 100.0 : 0.0;
        if (pct > 255.0) pct = 255.0;
        g_cpu_load = (uint8_t)pct;
    } else {
        memset(out, 0, (size_t)len);
    }
}

bool mna_hal_audio_start(mna_audio_cb_t cb, uint32_t sample_rate,
                         uint32_t block_size, void *user)
{
    g_audio_cb = cb;
    g_audio_user = user;
    g_sample_rate = sample_rate ? sample_rate : 44118u;

    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        return false;
    }
    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = (int)g_sample_rate;
    want.format = AUDIO_F32SYS;
    want.channels = 2;
    want.samples = (Uint16)(block_size >= 128u ? block_size : 256u);
    want.callback = sdl_audio_callback;
    g_sdl_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (g_sdl_dev == 0) {
        return false;
    }
    g_sample_rate = (uint32_t)have.freq;
    SDL_PauseAudioDevice(g_sdl_dev, 0);
    return true;
}

void mna_hal_audio_stop(void)
{
    if (g_sdl_dev != 0) {
        SDL_CloseAudioDevice(g_sdl_dev);
        g_sdl_dev = 0;
    }
}

uint32_t mna_hal_time_us(void)
{
    return (uint32_t)(SDL_GetTicks() * 1000u);
}

#elif defined(_WIN32)
#define WIN_NUM_BUFS 4
#define WIN_BUF_FRAMES 512
static HWAVEOUT g_hwo = NULL;
static WAVEHDR  g_whdr[WIN_NUM_BUFS];
static int16_t  g_pcm_buf[WIN_NUM_BUFS][WIN_BUF_FRAMES * 2];
static float    g_flt_buf[WIN_BUF_FRAMES * 2];
static volatile LONG g_audio_running = 0;
static HANDLE g_audio_thread = NULL;
static HANDLE g_audio_event = NULL;
static LARGE_INTEGER g_qpc_freq;

static void fill_win_buffer(WAVEHDR *hdr, int16_t *dst)
{
    if (g_audio_cb) {
        LARGE_INTEGER t0, t1;
        QueryPerformanceCounter(&t0);
        g_audio_cb(g_flt_buf, WIN_BUF_FRAMES, g_audio_user);
        QueryPerformanceCounter(&t1);
        double elapsed_s = (double)(t1.QuadPart - t0.QuadPart) / (double)g_qpc_freq.QuadPart;
        double budget_s = (double)WIN_BUF_FRAMES / (double)g_sample_rate;
        double pct = (budget_s > 0.0) ? (elapsed_s / budget_s) * 100.0 : 0.0;
        if (pct > 255.0) pct = 255.0;
        g_cpu_load = (uint8_t)pct;

        for (int i = 0; i < WIN_BUF_FRAMES * 2; ++i) {
            float s = g_flt_buf[i];
            if (s > 1.0f) s = 1.0f;
            if (s < -1.0f) s = -1.0f;
            dst[i] = (int16_t)(s * 32767.0f);
        }
    } else {
        memset(dst, 0, sizeof(g_pcm_buf[0]));
    }
    waveOutWrite(g_hwo, hdr, sizeof(WAVEHDR));
}

static DWORD WINAPI win_audio_thread(LPVOID param)
{
    (void)param;
    while (InterlockedCompareExchange(&g_audio_running, 1, 1) == 1) {
        WaitForSingleObject(g_audio_event, 20);
        if (InterlockedCompareExchange(&g_audio_running, 1, 1) != 1) break;
        for (int b = 0; b < WIN_NUM_BUFS; ++b) {
            if (g_whdr[b].dwFlags & WHDR_DONE) {
                fill_win_buffer(&g_whdr[b], g_pcm_buf[b]);
            }
        }
    }
    return 0;
}

bool mna_hal_audio_start(mna_audio_cb_t cb, uint32_t sample_rate,
                         uint32_t block_size, void *user)
{
    (void)block_size;
    QueryPerformanceFrequency(&g_qpc_freq);
    g_audio_cb = cb;
    g_audio_user = user;
    g_sample_rate = sample_rate ? sample_rate : 44118u;

    WAVEFORMATEX wfx;
    memset(&wfx, 0, sizeof(wfx));
    wfx.wFormatTag = WAVE_FORMAT_PCM;
    wfx.nChannels = 2;
    wfx.nSamplesPerSec = g_sample_rate;
    wfx.wBitsPerSample = 16;
    wfx.nBlockAlign = 4;
    wfx.nAvgBytesPerSec = g_sample_rate * 4u;

    g_audio_event = CreateEventA(NULL, FALSE, FALSE, NULL);
    if (waveOutOpen(&g_hwo, WAVE_MAPPER, &wfx, (DWORD_PTR)g_audio_event, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
        CloseHandle(g_audio_event);
        g_audio_event = NULL;
        return false;
    }
    InterlockedExchange(&g_audio_running, 1);
    for (int b = 0; b < WIN_NUM_BUFS; ++b) {
        memset(&g_whdr[b], 0, sizeof(WAVEHDR));
        g_whdr[b].lpData = (LPSTR)g_pcm_buf[b];
        g_whdr[b].dwBufferLength = sizeof(g_pcm_buf[b]);
        waveOutPrepareHeader(g_hwo, &g_whdr[b], sizeof(WAVEHDR));
        fill_win_buffer(&g_whdr[b], g_pcm_buf[b]);
    }
    g_audio_thread = CreateThread(NULL, 0, win_audio_thread, NULL, 0, NULL);
    return true;
}

void mna_hal_audio_stop(void)
{
    if (g_hwo) {
        InterlockedExchange(&g_audio_running, 0);
        if (g_audio_event) SetEvent(g_audio_event);
        if (g_audio_thread) {
            WaitForSingleObject(g_audio_thread, 1000);
            CloseHandle(g_audio_thread);
            g_audio_thread = NULL;
        }
        waveOutReset(g_hwo);
        for (int b = 0; b < WIN_NUM_BUFS; ++b) {
            waveOutUnprepareHeader(g_hwo, &g_whdr[b], sizeof(WAVEHDR));
        }
        waveOutClose(g_hwo);
        g_hwo = NULL;
        if (g_audio_event) {
            CloseHandle(g_audio_event);
            g_audio_event = NULL;
        }
    }
}

uint32_t mna_hal_time_us(void)
{
    LARGE_INTEGER now;
    if (g_qpc_freq.QuadPart == 0) QueryPerformanceFrequency(&g_qpc_freq);
    QueryPerformanceCounter(&now);
    return (uint32_t)((now.QuadPart * 1000000LL) / g_qpc_freq.QuadPart);
}
#else
bool mna_hal_audio_start(mna_audio_cb_t cb, uint32_t sample_rate,
                         uint32_t block_size, void *user)
{
    (void)cb; (void)block_size; (void)user;
    g_sample_rate = sample_rate ? sample_rate : 44118u;
    return true;
}
void mna_hal_audio_stop(void) {}
uint32_t mna_hal_time_us(void) { return 0u; }
#endif

uint32_t mna_hal_audio_sample_rate(void) { return g_sample_rate; }

bool mna_hal_input_poll(mna_input_event_t *out_evt)
{
    if (!out_evt || g_evt_head == g_evt_tail) {
        return false;
    }
    *out_evt = g_evts[g_evt_tail];
    g_evt_tail = (g_evt_tail + 1u) % HOST_EVT_CAP;
    return true;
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

#define HOST_SLOT_BYTES (64u * 1024u)
static uint8_t g_host_flash[2][HOST_SLOT_BYTES];
size_t mna_hal_storage_sector_size(void) { return 4096u; }
size_t mna_hal_storage_slot_count(void) { return 2u; }
bool mna_hal_storage_read(uint32_t slot, uint32_t offset, void *dst, size_t len)
{
    if (slot >= 2u || !dst || offset + len > HOST_SLOT_BYTES) return false;
    memcpy(dst, &g_host_flash[slot][offset], len);
    return true;
}
bool mna_hal_storage_erase_slot(uint32_t slot)
{
    if (slot >= 2u) return false;
    memset(g_host_flash[slot], 0xFF, HOST_SLOT_BYTES);
    return true;
}
bool mna_hal_storage_write(uint32_t slot, uint32_t offset, const void *src, size_t len)
{
    if (slot >= 2u || !src || offset + len > HOST_SLOT_BYTES) return false;
    memcpy(&g_host_flash[slot][offset], src, len);
    return true;
}

uint32_t mna_hal_cycles_now(void) { return mna_hal_time_us(); }
uint8_t  mna_hal_cpu_load_pct(void) { return g_cpu_load; }
