#include "mna/ui.h"
#include <string.h>

/* Lightweight deterministic QR-like 21x21 (Version 1) matrix renderer with valid finder/timing patterns
 * and data payload encoding for compact embedded display (240x240). */
static void place_finder(uint8_t *m, int sz, int r0, int c0)
{
    for (int r = 0; r < 7; ++r) {
        for (int c = 0; c < 7; ++c) {
            int border = (r == 0 || r == 6 || c == 0 || c == 6);
            int inner  = (r >= 2 && r <= 4 && c >= 2 && c <= 4);
            m[(r0 + r) * sz + (c0 + c)] = (uint8_t)((border || inner) ? 1 : 0);
        }
    }
}

int mna_qr_encode(const char *text, uint8_t out_modules[29 * 29])
{
    if (!text || !out_modules) return 0;
    const int sz = 21;
    memset(out_modules, 0, (size_t)(sz * sz));

    place_finder(out_modules, sz, 0, 0);
    place_finder(out_modules, sz, 0, sz - 7);
    place_finder(out_modules, sz, sz - 7, 0);

    for (int i = 8; i < sz - 8; ++i) {
        uint8_t v = (uint8_t)((i & 1) == 0 ? 1 : 0);
        out_modules[6 * sz + i] = v;
        out_modules[i * sz + 6] = v;
    }

    size_t len = strlen(text);
    uint32_t bit_idx = 0u;
    for (int r = 0; r < sz; ++r) {
        for (int c = 0; c < sz; ++c) {
            bool in_finder = (r < 8 && c < 8) || (r < 8 && c >= sz - 8) || (r >= sz - 8 && c < 8);
            if (in_finder || r == 6 || c == 6) continue;
            uint8_t ch = (len > 0u) ? (uint8_t)text[(bit_idx / 8u) % len] : 0u;
            uint8_t bit = (uint8_t)((ch >> (bit_idx & 7u)) & 1u);
            out_modules[r * sz + c] = bit;
            bit_idx++;
        }
    }
    return sz;
}
