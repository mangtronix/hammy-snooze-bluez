/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Michael Ang */
/* Words and rectangles on a 240x240 frame, in Terminus (tools/bdf2c.py makes the two font headers). */
#include "hammy/gfx.h"

#include <string.h>

#include "font_ter16.h"
#include "font_ter32.h"

typedef struct {
    int w, h, bpr;
    const uint8_t *data;
} font_desc_t;

static const font_desc_t FONTS[] = {
    {FONT_TER16_W, FONT_TER16_H, (FONT_TER16_W + 7) / 8, font_ter16_data},
    {FONT_TER32_W, FONT_TER32_H, (FONT_TER32_W + 7) / 8, font_ter32_data},
};

void gfx_clear(uint16_t *fb, uint16_t c)
{
    for (int i = 0; i < GFX_W * GFX_H; i++)
        fb[i] = c;
}

void gfx_rect(uint16_t *fb, int x, int y, int w, int h, uint16_t c)
{
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y;
    int x1 = x + w > GFX_W ? GFX_W : x + w, y1 = y + h > GFX_H ? GFX_H : y + h;
    for (int yy = y0; yy < y1; yy++)
        for (int xx = x0; xx < x1; xx++)
            fb[yy * GFX_W + xx] = c;
}

void gfx_frame(uint16_t *fb, int x, int y, int w, int h, uint16_t c)
{
    gfx_rect(fb, x, y, w, 1, c);
    gfx_rect(fb, x, y + h - 1, w, 1, c);
    gfx_rect(fb, x, y, 1, h, c);
    gfx_rect(fb, x + w - 1, y, 1, h, c);
}

static int glyph_slot(unsigned char ch)
{
    if (ch == 0x7F)
        return 95;
    if (ch < 32 || ch > 126)
        return '?' - 32;
    return ch - 32;
}

int gfx_text(uint16_t *fb, gfx_font_t f, int scale, int x, int y, const char *s, uint16_t c)
{
    const font_desc_t *fd = &FONTS[f];
    int x0 = x;
    for (; *s; s++) {
        const uint8_t *g = fd->data + glyph_slot((unsigned char)*s) * fd->h * fd->bpr;
        for (int r = 0; r < fd->h; r++)
            for (int col = 0; col < fd->w; col++)
                if (g[r * fd->bpr + col / 8] & (0x80 >> (col % 8)))
                    gfx_rect(fb, x + col * scale, y + r * scale, scale, scale, c);
        x += fd->w * scale;
    }
    return x - x0;
}

int gfx_text_width(gfx_font_t f, int scale, const char *s) { return (int)strlen(s) * FONTS[f].w * scale; }

int gfx_text_height(gfx_font_t f, int scale) { return FONTS[f].h * scale; }

void gfx_text_center(uint16_t *fb, gfx_font_t f, int scale, int cx, int y, const char *s, uint16_t c)
{
    gfx_text(fb, f, scale, cx - gfx_text_width(f, scale, s) / 2, y, s, c);
}
