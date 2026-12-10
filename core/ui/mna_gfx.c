#include "mna/ui.h"
#include <string.h>

void mna_gfx_init(mna_gfx_t *g, uint16_t *fb)
{
    if (!g) return;
    g->fb = fb;
    g->dirty = false;
    g->dx0 = g->dy0 = MNA_UI_W;
    g->dx1 = g->dy1 = 0u;
}

void mna_gfx_mark_dirty(mna_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    if (!g || w == 0u || h == 0u) return;
    uint16_t x1 = (uint16_t)(x + w);
    uint16_t y1 = (uint16_t)(y + h);
    if (x1 > MNA_UI_W) x1 = MNA_UI_W;
    if (y1 > MNA_UI_H) y1 = MNA_UI_H;
    if (x >= x1 || y >= y1) return;

    if (!g->dirty) {
        g->dirty = true;
        g->dx0 = x; g->dy0 = y;
        g->dx1 = x1; g->dy1 = y1;
    } else {
        if (x < g->dx0) g->dx0 = x;
        if (y < g->dy0) g->dy0 = y;
        if (x1 > g->dx1) g->dx1 = x1;
        if (y1 > g->dy1) g->dy1 = y1;
    }
}

void mna_gfx_clear_dirty(mna_gfx_t *g)
{
    if (!g) return;
    g->dirty = false;
    g->dx0 = g->dy0 = MNA_UI_W;
    g->dx1 = g->dy1 = 0u;
}

void mna_gfx_fill_rect(mna_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (!g || !g->fb || w == 0u || h == 0u) return;
    uint16_t x1 = (uint16_t)(x + w);
    uint16_t y1 = (uint16_t)(y + h);
    if (x1 > MNA_UI_W) x1 = MNA_UI_W;
    if (y1 > MNA_UI_H) y1 = MNA_UI_H;
    if (x >= x1 || y >= y1) return;

    for (uint16_t py = y; py < y1; ++py) {
        uint16_t *row = &g->fb[py * MNA_UI_W];
        for (uint16_t px = x; px < x1; ++px) {
            row[px] = color;
        }
    }
    mna_gfx_mark_dirty(g, x, y, (uint16_t)(x1 - x), (uint16_t)(y1 - y));
}

void mna_gfx_draw_rect(mna_gfx_t *g, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (w == 0u || h == 0u) return;
    mna_gfx_fill_rect(g, x, y, w, 1u, color);
    mna_gfx_fill_rect(g, x, (uint16_t)(y + h - 1u), w, 1u, color);
    mna_gfx_fill_rect(g, x, y, 1u, h, color);
    mna_gfx_fill_rect(g, (uint16_t)(x + w - 1u), y, 1u, h, color);
}

void mna_gfx_draw_qr(mna_gfx_t *g, uint16_t x, uint16_t y, uint8_t scale, const char *text)
{
    if (!g || !text || scale == 0u) return;
    uint8_t mods[29 * 29];
    int size = mna_qr_encode(text, mods);
    if (size <= 0) return;

    mna_gfx_fill_rect(g, x, y, (uint16_t)((size + 2) * scale), (uint16_t)((size + 2) * scale), 0xFFFFu);
    for (int r = 0; r < size; ++r) {
        for (int c = 0; c < size; ++c) {
            if (mods[r * size + c]) {
                mna_gfx_fill_rect(g, (uint16_t)(x + (c + 1) * scale),
                                  (uint16_t)(y + (r + 1) * scale), scale, scale, 0x0000u);
            }
        }
    }
}
