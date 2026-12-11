#include "mna_hal.h"
#include "mna/engine.h"
#include "mna/ui.h"
#include "mna/storage.h"
#include <SDL.h>
#include <emscripten.h>

static mna_engine_t g_engine;
static mna_ui_t     g_ui;
static SDL_Window  *g_win = NULL;
static SDL_Renderer *g_ren = NULL;
static SDL_Texture  *g_tex = NULL;

static void web_audio_cb(float *out_lr, uint32_t frames, void *user)
{
    mna_engine_process((mna_engine_t *)user, out_lr, frames);
}

EMSCRIPTEN_KEEPALIVE
void mna_web_btn(int btn_id)
{
    mna_ui_on_button(&g_ui, &g_engine, (uint16_t)btn_id, true);
}

EMSCRIPTEN_KEEPALIVE
void mna_web_key(int key_id)
{
    mna_ui_on_key(&g_ui, &g_engine, (uint16_t)key_id, true);
}

EMSCRIPTEN_KEEPALIVE
void mna_web_enc(int enc_id, int delta)
{
    mna_ui_on_encoder(&g_ui, &g_engine, (uint16_t)enc_id, (int16_t)delta);
}

EMSCRIPTEN_KEEPALIVE
void mna_web_set_acidgen(int density, int accent, int slide, int scale)
{
    g_ui.acidgen_cfg.density_pct = (uint8_t)(density < 10 ? 10 : (density > 100 ? 100 : density));
    g_ui.acidgen_cfg.accent_pct  = (uint8_t)(accent < 0 ? 0 : (accent > 100 ? 100 : accent));
    g_ui.acidgen_cfg.slide_pct   = (uint8_t)(slide < 0 ? 0 : (slide > 100 ? 100 : slide));
    g_ui.acidgen_cfg.scale       = (mna_scale_t)((scale >= 0 ? scale : 0) % MNA_SCALE_COUNT);
    g_ui.needs_full_redraw = true;
}

EMSCRIPTEN_KEEPALIVE
void mna_web_set_randmix(int ch, int pct)
{
    if (ch < 0 || ch >= (int)MNA_CH_COUNT) return;
    g_ui.rand_mix_pct[ch] = (uint8_t)(pct < 0 ? 0 : (pct > 100 ? 100 : pct));
    g_ui.needs_full_redraw = true;
}

EMSCRIPTEN_KEEPALIVE
int mna_web_get_sysex_max(void)
{
    return (int)MNA_SYSEX_MAX_BYTES;
}

EMSCRIPTEN_KEEPALIVE
int mna_web_export_sysex(uint8_t *dst, int max_len)
{
    return (int)mna_sysex_encode_project(&g_engine.project, dst, (size_t)max_len);
}

EMSCRIPTEN_KEEPALIVE
int mna_web_import_sysex(const uint8_t *src, int len)
{
    mna_project_t loaded;
    if (!mna_sysex_decode_project(src, (size_t)len, &loaded)) return 0;
    g_engine.project = loaded;
    mna_cmd_t cmd = { .type = MNA_CMD_SYNC_PROJECT, .fval = 0.0f, .uval = 0u };
    mna_engine_post_cmd(&g_engine, &cmd);
    g_ui.needs_full_redraw = true;
    return 1;
}

static void web_frame(void)
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_KEYDOWN) {
            SDL_PauseAudioDevice(2, 0);
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_SPACE) {
                mna_ui_on_button(&g_ui, &g_engine, 0u, true);
            }
        }
    }
    mna_ui_tick(&g_ui, 33u);
    mna_ui_render(&g_ui, &g_engine);
    if (g_ui.gfx.dirty) {
        uint16_t *fb = mna_hal_display_framebuffer();
        SDL_UpdateTexture(g_tex, NULL, fb, (int)(MNA_DISP_W * sizeof(uint16_t)));
        SDL_RenderClear(g_ren);
        SDL_RenderCopy(g_ren, g_tex, NULL, NULL);
        SDL_RenderPresent(g_ren);
        mna_gfx_clear_dirty(&g_ui.gfx);
    }
}

int main(void)
{
    mna_engine_init(&g_engine, 44100u);
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
    g_win = SDL_CreateWindow("MOONACID Web", 0, 0, 240, 240, 0);
    g_ren = SDL_CreateRenderer(g_win, -1, 0);
    g_tex = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_RGB565,
                              SDL_TEXTUREACCESS_STREAMING, MNA_DISP_W, MNA_DISP_H);

    mna_ui_init(&g_ui, mna_hal_display_framebuffer());
    mna_hal_audio_start(web_audio_cb, 44100u, 512u, &g_engine);
    emscripten_set_main_loop(web_frame, 30, 1);
    return 0;
}
