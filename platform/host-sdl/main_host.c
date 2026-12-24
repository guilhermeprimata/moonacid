/* MOONACID v2.0 — Desktop Host Simulator (SDL2 / Native Win32) */
#include "mna_hal.h"
#include "mna/engine.h"
#include "mna/ui.h"
#include <stdio.h>
#include <string.h>

#if defined(MNA_USE_SDL2)
#include <SDL.h>
#elif defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

static mna_engine_t g_engine;
static mna_ui_t     g_ui;

static void host_audio_cb(float *out_lr, uint32_t frames, void *user)
{
    mna_engine_process((mna_engine_t *)user, out_lr, frames);
}

static void host_ui_step_render(uint16_t *fb)
{
    (void)fb;
    mna_ui_render(&g_ui, &g_engine);
    if (g_ui.gfx.dirty) {
        mna_hal_display_flush_rect(g_ui.gfx.dx0, g_ui.gfx.dy0,
                                   (uint16_t)(g_ui.gfx.dx1 - g_ui.gfx.dx0),
                                   (uint16_t)(g_ui.gfx.dy1 - g_ui.gfx.dy0));
        mna_gfx_clear_dirty(&g_ui.gfx);
    }
}

#if defined(MNA_USE_SDL2)
static void handle_sdl_key(SDL_Keycode sym, bool down)
{
    if (sym == SDLK_SPACE)     { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_OCT_PLUS, down); return; }
    if (sym == SDLK_BACKSPACE) { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_OCT_MINUS, down); return; }
    if (sym == SDLK_HOME)      { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_HOME, down); return; }
    if (sym == SDLK_F1)        { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_FX, down); return; }
    if (sym == SDLK_F2)        { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_SEL, down); return; }
    if (sym == SDLK_F3)        { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_ENV, down); return; }
    if (sym == SDLK_F4)        { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_LFO, down); return; }
    if (sym == SDLK_F5)        { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_EDIT, down); return; }
    if (sym == SDLK_g)         { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_GLO, down); return; }
    if (sym == SDLK_r)         { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_REC, down); return; }
    if (sym == SDLK_F6)        { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_SAVE, down); return; }
    if (sym == SDLK_F7)        { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_ARP, down); return; }
    if (sym == SDLK_F8)        { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_SEQ, down); return; }
    if (sym == SDLK_F9)        { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_PLAY, down); return; }
    if (sym >= SDLK_1 && sym <= SDLK_8) { mna_ui_on_key(&g_ui, &g_engine, (uint16_t)(sym - SDLK_1), down); return; }
    if (!down) return;
    if (sym == SDLK_RIGHT)      mna_ui_on_encoder(&g_ui, &g_engine, MNA_ENC_SELECT, 1);
    else if (sym == SDLK_LEFT)  mna_ui_on_encoder(&g_ui, &g_engine, MNA_ENC_SELECT, -1);
    else if (sym == SDLK_UP)    mna_ui_on_encoder(&g_ui, &g_engine, MNA_ENC_K1, 1);
    else if (sym == SDLK_DOWN)  mna_ui_on_encoder(&g_ui, &g_engine, MNA_ENC_K1, -1);
    else if (sym == SDLK_q)     mna_ui_on_encoder(&g_ui, &g_engine, MNA_ENC_ALGORITHM, -1);
    else if (sym == SDLK_w)     mna_ui_on_encoder(&g_ui, &g_engine, MNA_ENC_ALGORITHM, 1);
    else if (sym == SDLK_a)     mna_ui_on_encoder(&g_ui, &g_engine, MNA_ENC_PRESETS, -1);
    else if (sym == SDLK_s)     mna_ui_on_encoder(&g_ui, &g_engine, MNA_ENC_PRESETS, 1);
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    mna_engine_init(&g_engine, MNA_DEFAULT_SAMPLE_RATE);

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *win = SDL_CreateWindow(
        "MOONACID v2.0 Host Simulator (240x240)",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        480, 480, SDL_WINDOW_SHOWN);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB565,
                                         SDL_TEXTUREACCESS_STREAMING,
                                         MNA_DISP_W, MNA_DISP_H);

    uint16_t *fb = mna_hal_display_framebuffer();
    mna_ui_init(&g_ui, fb);
    host_ui_step_render(fb);
    mna_hal_audio_start(host_audio_cb, MNA_DEFAULT_SAMPLE_RATE, 256u, &g_engine);

    bool running = true;
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            else if (e.type == SDL_KEYDOWN && !e.key.repeat) handle_sdl_key(e.key.keysym.sym, true);
            else if (e.type == SDL_KEYUP) handle_sdl_key(e.key.keysym.sym, false);
        }
        mna_ui_service(&g_ui, &g_engine, 16u);
        host_ui_step_render(fb);
        SDL_UpdateTexture(tex, NULL, fb, (int)(MNA_DISP_W * sizeof(uint16_t)));
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, NULL);
        SDL_RenderPresent(ren);
        SDL_Delay(16);
    }

    mna_hal_audio_stop();
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}

#elif defined(_WIN32)
typedef struct {
    BITMAPINFOHEADER bmiHeader;
    DWORD            masks[3];
} rgb565_bmi_t;

static volatile bool g_running = true;

static void handle_win_key(WPARAM wp, bool down)
{
    if (wp == VK_SPACE) { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_OCT_PLUS, down); return; }
    if (wp == VK_BACK)  { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_OCT_MINUS, down); return; }
    if (wp == VK_HOME)  { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_HOME, down); return; }
    if (wp == VK_F1)    { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_FX, down); return; }
    if (wp == VK_F2)    { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_SEL, down); return; }
    if (wp == VK_F3)    { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_ENV, down); return; }
    if (wp == VK_F4)    { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_LFO, down); return; }
    if (wp == VK_F5)    { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_EDIT, down); return; }
    if (wp == 'G')      { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_GLO, down); return; }
    if (wp == 'R')      { mna_ui_on_button(&g_ui, &g_engine, MNA_BTN_REC, down); return; }
    if (wp >= '1' && wp <= '8') { mna_ui_on_key(&g_ui, &g_engine, (uint16_t)(wp - '1'), down); return; }
    if (!down) return;
    if (wp == VK_RIGHT) mna_ui_on_encoder(&g_ui, &g_engine, MNA_ENC_SELECT, 1);
    else if (wp == VK_LEFT) mna_ui_on_encoder(&g_ui, &g_engine, MNA_ENC_SELECT, -1);
    else if (wp == VK_UP)   mna_ui_on_encoder(&g_ui, &g_engine, MNA_ENC_K1, 1);
    else if (wp == VK_DOWN) mna_ui_on_encoder(&g_ui, &g_engine, MNA_ENC_K1, -1);
}

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_DESTROY || msg == WM_CLOSE) { g_running = false; PostQuitMessage(0); return 0; }
    if (msg == WM_KEYDOWN) { if ((lp & (1L << 30)) == 0) handle_win_key(wp, true); return 0; }
    if (msg == WM_KEYUP)   { handle_win_key(wp, false); return 0; }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    mna_engine_init(&g_engine, MNA_DEFAULT_SAMPLE_RATE);

    WNDCLASSA wc = {0};
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.lpszClassName = "MoonacidHost";
    RegisterClassA(&wc);

    RECT rc = {0, 0, 480, 480};
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    HWND hwnd = CreateWindowA("MoonacidHost", "MOONACID v2.0 Host Simulator (240x240)",
                              WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                              CW_USEDEFAULT, CW_USEDEFAULT,
                              rc.right - rc.left, rc.bottom - rc.top,
                              NULL, NULL, wc.hInstance, NULL);

    uint16_t *fb = mna_hal_display_framebuffer();
    mna_ui_init(&g_ui, fb);
    host_ui_step_render(fb);
    mna_hal_audio_start(host_audio_cb, MNA_DEFAULT_SAMPLE_RATE, 256u, &g_engine);

    rgb565_bmi_t bmi;
    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = MNA_DISP_W;
    bmi.bmiHeader.biHeight = -(LONG)MNA_DISP_H;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 16;
    bmi.bmiHeader.biCompression = BI_BITFIELDS;
    bmi.masks[0] = 0xF800;
    bmi.masks[1] = 0x07E0;
    bmi.masks[2] = 0x001F;

    HDC hdc = GetDC(hwnd);
    MSG msg;
    while (g_running) {
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        mna_ui_service(&g_ui, &g_engine, 16u);
        host_ui_step_render(fb);
        StretchDIBits(hdc, 0, 0, 480, 480, 0, 0, MNA_DISP_W, MNA_DISP_H,
                      fb, (BITMAPINFO *)&bmi, DIB_RGB_COLORS, SRCCOPY);
        Sleep(16);
    }
    ReleaseDC(hwnd, hdc);
    mna_hal_audio_stop();
    return 0;
}
#else
int main(void)
{
    mna_engine_init(&g_engine, MNA_DEFAULT_SAMPLE_RATE);
    mna_ui_init(&g_ui, mna_hal_display_framebuffer());
    host_ui_step_render(mna_hal_display_framebuffer());
    printf("MOONACID v2.0 headless host initialized.\n");
    return 0;
}
#endif
