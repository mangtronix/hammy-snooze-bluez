/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Michael Ang */
/* Minimal drawing into a 240x240 RGB565 frame (host byte order). */
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GFX_W 240
#define GFX_H 240

#define RGB565(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

typedef enum { FONT_SMALL, FONT_LARGE } gfx_font_t;   /* Terminus 8x16 bold, 16x32 bold */

void gfx_clear(uint16_t *fb, uint16_t c);
void gfx_rect(uint16_t *fb, int x, int y, int w, int h, uint16_t c);
void gfx_frame(uint16_t *fb, int x, int y, int w, int h, uint16_t c);   /* 1 px outline */
/* Draw text (bytes 32..126; 0x7F draws a degree sign) at an integer scale.
 * Returns the width drawn. */
int gfx_text(uint16_t *fb, gfx_font_t f, int scale, int x, int y, const char *s, uint16_t c);
int gfx_text_width(gfx_font_t f, int scale, const char *s);
int gfx_text_height(gfx_font_t f, int scale);
/* Centered on x. */
void gfx_text_center(uint16_t *fb, gfx_font_t f, int scale, int cx, int y, const char *s, uint16_t c);

#ifdef __cplusplus
}
#endif
