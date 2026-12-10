#include "mna_hal.h"
#include "mna/engine.h"
#include <SDL.h>
#include <emscripten.h>

static mna_engine_t g_engine;
static SDL_Window *g_win = NULL;
static SDL_Renderer *g_ren = NULL;
static SDL_Texture *g_tex = NULL;

static void web_audio_cb(float *out_lr, uint32_t frames, void *user)
{
    mna_engine_process((mna_engine_t *)user, out_lr, frames);
}

static void web_frame(void)
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_KEYDOWN) {
            SDL_PauseAudioDevice(2, 0);
        }
    }
    uint16_t *fb = mna_hal_display_framebuffer();
    SDL_UpdateTexture(g_tex, NULL, fb, (int)(MNA_DISP_W * sizeof(uint16_t)));
    SDL_RenderClear(g_ren);
    SDL_RenderCopy(g_ren, g_tex, NULL, NULL);
    SDL_RenderPresent(g_ren);
}

int main(void)
{
    mna_engine_init(&g_engine, 44100u);
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
    g_win = SDL_CreateWindow("MOONACID Web", 0, 0, 240, 240, 0);
    g_ren = SDL_CreateRenderer(g_win, -1, 0);
    g_tex = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_RGB565,
                              SDL_TEXTUREACCESS_STREAMING, MNA_DISP_W, MNA_DISP_H);

    uint16_t *fb = mna_hal_display_framebuffer();
    for (uint32_t y = 0; y < MNA_DISP_H; ++y) {
        for (uint32_t x = 0; x < MNA_DISP_W; ++x) {
            fb[y * MNA_DISP_W + x] = (x > 20 && x < 220 && y > 90 && y < 150) ? 0x07E0u : 0x0841u;
        }
    }

    mna_hal_audio_start(web_audio_cb, 44100u, 512u, &g_engine);
    emscripten_set_main_loop(web_frame, 60, 1);
    return 0;
}
