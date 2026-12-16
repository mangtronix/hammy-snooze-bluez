/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Michael Ang */
/* Hammy Snooze Bluez: the screen. The picture is drawn small (120x120) and enlarged, so it looks like a
 * game sprite; the words and the beat hearts go on top at full size (Terminus, gfx.c).
 *
 * There are several looks (h->look) of the same scene: each is a palette, a canvas size, a way of shading and a
 * few props. */
#include <stdio.h>
#include <string.h>

#include "hammy/hammy.h"
#include "hammy/gfx.h"

typedef struct {
    const char *name;
    uint8_t n;                      /* canvas size: 120 (2x pixels) */
    uint8_t shade;                  /* 0 flat, 1 three tones, 2 three tones dithered */
    uint8_t sky;                    /* 0 polka dots, 1 dithered fade from sky to sky2 */
    uint8_t blanket, cap;           /* props */
    uint8_t mono;                   /* one colour family: every animal keeps the look's own fur */
    uint16_t sky1, sky2, dot, star, moon;
    uint16_t rug, rug_hi, bed, bed_lo, bed_line;
    uint16_t fur_hi, fur, fur_lo, line, cream, cream_lo, ear, blush, nose;
    uint16_t z, z_fade, heart, heart_off, text, title, title_shadow;
    uint16_t prop, prop2;           /* blanket / cap and its stripe / trim */
    uint16_t note[3];
} look_t;

#define C(r, g, b) RGB565(r, g, b)
static const look_t LOOKS[HAMMY_NLOOKS] = {
    {   /* the first one: flat colours, brown outline */
        .name = "classic", .n = 120, .shade = 0, .sky = 0,
        .sky1 = C(255, 214, 228), .sky2 = C(255, 214, 228), .dot = C(255, 230, 240), .star = C(255, 255, 255),
        .moon = C(255, 244, 180), .rug = C(247, 170, 196), .rug_hi = C(255, 192, 214), .bed = C(255, 250, 252),
        .bed_lo = C(255, 250, 252), .bed_line = C(214, 140, 184),
        .fur_hi = C(246, 190, 122), .fur = C(246, 190, 122), .fur_lo = C(246, 190, 122), .line = C(150, 92, 58),
        .cream = C(255, 244, 226), .cream_lo = C(255, 244, 226), .ear = C(255, 160, 180), .blush = C(255, 150, 170),
        .nose = C(232, 96, 128), .z = C(150, 90, 200), .z_fade = C(214, 170, 232), .heart = C(255, 90, 140),
        .heart_off = C(255, 206, 222), .text = C(120, 50, 96), .title = C(200, 60, 120), .title_shadow = C(255, 255, 255),
        .note = {C(110, 160, 250), C(180, 110, 225), C(255, 255, 255)},
    },
    {   /* soft light from the top left, a fading sky, tucked under a striped blanket */
        .name = "plush", .n = 120, .shade = 2, .sky = 1, .blanket = 1,
        .sky1 = C(255, 226, 236), .sky2 = C(255, 190, 214), .dot = C(255, 240, 246), .star = C(255, 255, 255),
        .moon = C(255, 246, 196), .rug = C(240, 150, 186), .rug_hi = C(252, 180, 208), .bed = C(255, 252, 254),
        .bed_lo = C(238, 214, 236), .bed_line = C(190, 120, 170),
        .fur_hi = C(255, 222, 160), .fur = C(244, 184, 116), .fur_lo = C(214, 140, 96), .line = C(134, 70, 70),
        .cream = C(255, 248, 234), .cream_lo = C(246, 222, 206), .ear = C(255, 150, 176), .blush = C(255, 138, 164),
        .nose = C(226, 84, 120), .z = C(140, 96, 210), .z_fade = C(206, 176, 236), .heart = C(255, 84, 136),
        .heart_off = C(250, 190, 214), .text = C(112, 44, 92), .title = C(196, 54, 116), .title_shadow = C(255, 255, 255),
        .prop = C(186, 170, 244), .prop2 = C(232, 224, 255),
        .note = {C(104, 156, 250), C(176, 104, 224), C(255, 255, 255)},
    },
    {   /* four pinks and nothing else, shaded with dots: a pink handheld's screen */
        .name = "bubblegum", .n = 120, .shade = 2, .sky = 1, .mono = 1,
        .sky1 = C(250, 170, 200), .sky2 = C(214, 84, 140), .dot = C(255, 236, 242), .star = C(255, 236, 242),
        .moon = C(255, 236, 242), .rug = C(214, 84, 140), .rug_hi = C(250, 170, 200), .bed = C(255, 236, 242),
        .bed_lo = C(250, 170, 200), .bed_line = C(92, 30, 70),
        .fur_hi = C(255, 236, 242), .fur = C(255, 236, 242), .fur_lo = C(250, 170, 200), .line = C(92, 30, 70),
        .cream = C(255, 236, 242), .cream_lo = C(255, 236, 242), .ear = C(214, 84, 140), .blush = C(250, 170, 200),
        .nose = C(214, 84, 140), .z = C(92, 30, 70), .z_fade = C(255, 236, 242), .heart = C(92, 30, 70),
        .heart_off = C(250, 170, 200), .text = C(255, 236, 242), .title = C(92, 30, 70), .title_shadow = C(250, 170, 200),
        .note = {C(255, 236, 242), C(92, 30, 70), C(255, 236, 242)},
    },
    {   /* night: a plum sky, a glowing hamster in a nightcap */
        .name = "midnight", .n = 120, .shade = 2, .sky = 1, .cap = 1,
        .sky1 = C(52, 28, 84), .sky2 = C(136, 60, 128), .dot = C(96, 60, 130), .star = C(255, 236, 246),
        .moon = C(255, 232, 190), .rug = C(110, 46, 104), .rug_hi = C(170, 80, 150), .bed = C(250, 214, 236),
        .bed_lo = C(196, 140, 200), .bed_line = C(64, 28, 80),
        .fur_hi = C(255, 226, 170), .fur = C(240, 176, 122), .fur_lo = C(176, 108, 124), .line = C(64, 28, 70),
        .cream = C(255, 244, 232), .cream_lo = C(224, 190, 214), .ear = C(255, 140, 176), .blush = C(255, 128, 164),
        .nose = C(232, 90, 130), .z = C(255, 190, 226), .z_fade = C(170, 110, 180), .heart = C(255, 110, 170),
        .heart_off = C(150, 70, 136), .text = C(255, 214, 232), .title = C(255, 170, 210), .title_shadow = C(40, 20, 64),
        .prop = C(255, 120, 170), .prop2 = C(255, 244, 250),
        .note = {C(150, 200, 255), C(255, 170, 220), C(255, 255, 255)},
    },
};

const char *hammy_look_name(int look) { return LOOKS[(unsigned)look % HAMMY_NLOOKS].name; }

/* ---- the small canvas ---- */
#ifndef HAMMY_BIG
#define HAMMY_BIG                       /* the firmware puts the big buffer in its pool (firmware/hammy) */
#endif
static uint16_t cv[120 * 120] HAMMY_BIG;
static const look_t *L;
static int N;                           /* canvas size */
#define S(v) ((v) * N / 120)            /* a length or a place given for the 120 canvas */

static const uint8_t BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

static void px(int x, int y, uint16_t c)
{
    if (x >= 0 && x < N && y >= 0 && y < N)
        cv[y * N + x] = c;
}

static void box(int x, int y, int w, int h, uint16_t c)
{
    for (int yy = y; yy < y + h; yy++)
        for (int xx = x; xx < x + w; xx++)
            px(xx, yy, c);
}

/* a filled ellipse in up to three tones, lit from the top left */
static void ell3(int cx, int cy, int rx, int ry, uint16_t hi, uint16_t mid, uint16_t lo)
{
    /* radii half a pixel larger than asked: the ends are then flat runs, not single pixels sticking out */
    int32_t rx2 = (2 * rx + 1) * (2 * rx + 1), ry2 = (2 * ry + 1) * (2 * ry + 1);
    if (rx < 1 || ry < 1)
        return;
    for (int dy = -ry; dy <= ry; dy++)
        for (int dx = -rx; dx <= rx; dx++) {
            if (4 * dx * dx * ry2 + 4 * dy * dy * rx2 > rx2 * ry2)
                continue;
            int v = -(dx * 45) / rx - (dy * 75) / ry;
            if (L->shade == 2)
                v += (BAYER[(cy + dy) & 3][(cx + dx) & 3] - 8) * 2;
            px(cx + dx, cy + dy, !L->shade ? mid : v > 44 ? hi : v < -36 ? lo : mid);
        }
}

static void ell(int cx, int cy, int rx, int ry, uint16_t c) { ell3(cx, cy, rx, ry, c, c, c); }

/* an outline t pixels thick around an ellipse that is filled afterwards: the same shape nudged every way, so the
 * line never breaks where the curve is shallow */
static void ring(int cx, int cy, int rx, int ry, int t, uint16_t c)
{
    for (int oy = -t; oy <= t; oy++)
        for (int ox = -t; ox <= t; ox++)
            if ((ox < 0 ? -ox : ox) + (oy < 0 ? -oy : oy) <= t)
                ell(cx + ox, cy + oy, rx, ry, c);
}

static void sprite(int x, int y, const char *const *rows, int n, uint16_t c)
{
    for (int r = 0; r < n; r++)
        for (int i = 0; rows[r][i]; i++)
            if (rows[r][i] == '#')
                px(x + i, y + r, c);
}

static const char *const NOTE[] = {"..##.", "..#.#", "..#..", "..#..", "###..", "###.."};
static const char *const HEART[] = {".#...#.", "###.###", "#######", ".#####.", "..###..", "...#..."};
static const char *const STAR[] = {".#.", "###", ".#."};

static void letter_z(int x, int y, int n, uint16_t c)
{
    for (int i = 0; i < n; i++) {
        px(x + i, y, c);
        px(x + i, y + n - 1, c);
        px(x + n - 1 - i, y + i, c);
    }
}

/* the sky's colour at a place: plain, or fading to sky2 through dots (the top stays clear for the title) */
static uint16_t sky_at(int x, int y)
{
    int top = S(14), floor = S(100);
    return L->sky == 1 && y > top && (y - top) * 17 / (floor - top) > BAYER[y & 3][x & 3] ? L->sky2 : L->sky1;
}

static void sky(const hammy_t *h)
{
    int floor = S(100);
    for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++)
            cv[y * N + x] = sky_at(x, y);
    if (L->sky == 0) {
        for (int y = 6; y < 98; y += 16)
            for (int x = 6 + (y / 16 & 1) * 8; x < N; x += 16)
                box(x, y, 2, 2, L->dot);
    }

    /* a moon, and stars that take turns twinkling */
    ell(S(20), S(27), S(9), S(9), L->moon);
    for (int dy = -S(8); dy <= S(8); dy++)     /* bite the crescent out with whatever sky is there */
        for (int dx = -S(8); dx <= S(8); dx++)
            if (dx * dx + dy * dy <= S(8) * S(8))
                px(S(24) + dx, S(24) + dy, sky_at(S(24) + dx, S(24) + dy));
    static const uint8_t STARS[8][2] = {{40, 20}, {8, 46}, {66, 16}, {112, 60}, {100, 22}, {52, 34}, {84, 30}, {30, 58}};
    for (int i = 0; i < (L->cap ? 8 : 6); i++) {
        if ((h->anim / 6 + (uint32_t)i) % 3 == 0)
            sprite(S(STARS[i][0]) - 1, S(STARS[i][1]) - 1, STAR, 3, L->star);
        else
            px(S(STARS[i][0]), S(STARS[i][1]), L->star);
    }

    box(0, floor, N, N - floor, L->rug);
    box(0, floor, N, 1, L->rug_hi);
    ring(N / 2, S(93), S(47), S(8), 1, L->bed_line);
    ell3(N / 2, S(93), S(47), S(8), L->bed, L->bed, L->bed_lo);
}

/* a triangle, point up: an ear */
static void tri(int ax, int ay, int hgt, int half, uint16_t c)
{
    for (int i = 0; i <= hgt; i++) {
        int w = i * half / hgt;
        box(ax - w, ay + i, 2 * w + 1, 1, c);
    }
}

static void tri_ring(int ax, int ay, int hgt, int half, uint16_t c)
{
    tri(ax, ay - 1, hgt, half, c), tri(ax, ay + 1, hgt, half, c), tri(ax - 1, ay, hgt, half, c), tri(ax + 1, ay, hgt, half, c);
}

/* the four sleepers are one round loaf with different ears, faces, feet and fur */
enum { HAMSTER, CHICKEN, BUNNY, KITTY };

static void critter(const hammy_t *h)
{
    int who = h->character;
    int phase = (int)(h->anim % 28);
    int b = phase < 14 ? phase / 5 : (27 - phase) / 5;   /* breath: 0..2 */
    int f = -b;                                          /* the face rides on it */
    int twitch = h->twitch & 1;
    int cx = N / 2;

    /* fur: the look's own for the hamster (and always in a look of one colour), else the animal's */
    static const uint16_t FUR[4][3] = {
        {0, 0, 0},
        {C(255, 244, 170), C(255, 222, 96), C(236, 176, 64)},       /* chick yellow */
        {C(255, 255, 255), C(250, 242, 246), C(224, 206, 226)},     /* bunny white */
        {C(238, 232, 244), C(204, 196, 220), C(160, 150, 190)},     /* kitty grey */
    };
    int own = who != HAMSTER && !L->mono;
    uint16_t hi = own ? FUR[who][0] : L->fur_hi, mid = own ? FUR[who][1] : L->fur, lo = own ? FUR[who][2] : L->fur_lo;
    uint16_t beak = L->mono ? L->ear : C(255, 150, 60), comb = L->mono ? L->ear : C(240, 80, 100);
    int hy = S(67) + f;

    /* what sticks out behind the head comes first, so the head covers its roots */
    if (who == HAMSTER) {
        for (int s = -1; s <= 1; s += 2) {
            int ey = S(51) + f - (s < 0 ? twitch : 0);
            ring(cx + s * S(19), ey, S(6), S(6), 1, L->line);
            ell3(cx + s * S(19), ey, S(6), S(6), hi, mid, lo);
            ell(cx + s * S(19), ey, S(3), S(3), L->ear);
        }
    } else if (who == BUNNY) {      /* long ears, the right one bent a little outward */
        for (int s = -1; s <= 1; s += 2) {
            int ex = cx + s * 11 + (s > 0 ? 3 : 0), ey = 38 + f - (s < 0 ? twitch : 0);
            ring(ex, ey, 5, 15, 1, L->line);
            ell3(ex, ey, 5, 15, hi, mid, lo);
            ell(ex, ey + 1, 2, 11, L->ear);
        }
    } else if (who == KITTY) {      /* pointed ears, and a tail curled round on the cushion */
        for (int s = -1; s <= 1; s += 2) {
            int ex = cx + s * 17, ey = 41 + f - (s < 0 ? twitch : 0);
            tri_ring(ex, ey, 14, 9, L->line);
            tri(ex, ey, 14, 9, mid);
            tri(ex, ey + 5, 8, 4, L->ear);
        }
        ring(cx + 31, 86, 8, 5, 1, L->line);
        ell3(cx + 31, 86, 8, 5, hi, mid, lo);
    } else {                        /* a chick's comb: three bumps */
        for (int k = -1; k <= 1; k++) {
            ring(cx + k * 5, 47 + f - (k == 0) * 2 - (k == 0 ? twitch : 0), 3, 3, 1, L->line);
            ell(cx + k * 5, 47 + f - (k == 0) * 2 - (k == 0 ? twitch : 0), 3, 3, comb);
        }
    }

    /* one round loaf: a body and a head, outlined together */
    int by = S(79) - b / 2, bry = S(15) + b / 2;
    ring(cx, by, S(32), bry, 1, L->line);
    ring(cx, hy, S(25), S(19), 1, L->line);
    ell3(cx, by, S(32), bry, mid, mid, lo);
    ell3(cx, hy, S(25), S(19), hi, mid, mid);

    if (who == CHICKEN) {           /* folded wings instead of a pale tummy */
        for (int s = -1; s <= 1; s += 2) {
            ring(cx + s * 24, by + 1, 6, 8, 1, L->line);
            ell3(cx + s * 24, by + 1, 6, 8, mid, mid, lo);
        }
    } else {
        ell3(cx, S(86), S(19), S(8), L->cream, L->cream, L->cream_lo);     /* tummy */
        ell3(cx, S(74) + f, S(14), S(10), L->cream, L->cream, L->cream);   /* muzzle */
    }
    if (who == KITTY) {             /* tabby stripes on the brow, and whiskers */
        for (int k = -1; k <= 1; k++)
            box(cx + k * 5, hy - 18 + (k != 0), 2, 5 - (k != 0), lo);
        for (int s = -1; s <= 1; s += 2)
            for (int k = 0; k < 7; k++) {
                px(cx + s * (16 + k), 71 + f - k / 3, L->line);
                px(cx + s * (16 + k), 75 + f + k / 4, L->line);
            }
    }

    /* eyes shut: two little smiles */
    for (int s = -1; s <= 1; s += 2) {
        int ex = cx + s * S(10), ey = S(66) + f;
        px(ex - 3, ey, L->line), px(ex - 2, ey + 1, L->line), px(ex - 1, ey + 2, L->line), px(ex, ey + 2, L->line);
        px(ex + 1, ey + 2, L->line), px(ex + 2, ey + 1, L->line), px(ex + 3, ey, L->line);
        ell(cx + s * S(15), S(73) + f, S(4), S(2), L->blush);
    }
    int my = S(73) + f;
    if (who == CHICKEN) {           /* a beak */
        box(cx - 4, my - 2, 8, 1, L->line);
        for (int i = 0; i < 4; i++) {
            box(cx - 4 + i, my - 1 + i, 8 - 2 * i, 1, beak);
            px(cx - 5 + i, my - 1 + i, L->line), px(cx + 4 - i, my - 1 + i, L->line);
        }
        box(cx - 1, my + 3, 2, 1, L->line);
    } else {
        box(cx - 1, my - 2, 2, 1, L->nose);
        px(cx - 3, my, L->line), px(cx - 2, my + 1, L->line), px(cx - 1, my + 1, L->line), px(cx, my, L->line);
        px(cx + 1, my + 1, L->line), px(cx + 2, my + 1, L->line), px(cx + 3, my, L->line);
    }

    if (L->blanket) {   /* tucked in: stripes over the tummy, a turned-down edge */
        int top = S(83), rx = S(39), ry = S(12), cy = S(88);
        for (int y = top; y <= cy + ry; y++)
            for (int x = cx - rx; x <= cx + rx; x++) {
                int dx = x - cx, dy = y - cy;
                if (dx * dx * ry * ry + dy * dy * rx * rx > rx * rx * ry * ry)
                    continue;
                int edge = (dx * dx * ry * ry + dy * dy * rx * rx) * 10 > rx * rx * ry * ry * 9;
                px(x, y, edge ? L->line : y < top + 3 ? L->prop2 : (x + y) / 3 & 1 ? L->prop : L->prop2);
            }
        box(cx - rx + 2, top, rx * 2 - 3, 1, L->line);
        box(cx - rx + 3, top + 3, rx * 2 - 5, 1, L->prop);
    }

    for (int s = -1; s <= 1; s += 2) {   /* paws (a chick's feet), tucked in or holding the blanket */
        int py = L->blanket ? S(84) : S(90);
        ring(cx + s * S(9), py, S(4), S(3), 1, L->line);
        ell(cx + s * S(9), py, S(4), S(3), who == CHICKEN ? beak : L->cream);
    }

    if (L->cap) {   /* a nightcap that flops to the left, with a bobble */
        int base = S(50) + f;
        for (int i = 0; i < 16; i++) {
            int w = 22 - i - i / 3, x0 = cx - 11 - i + i * i / 20, y = base - i + (i > 11 ? (i - 11) * 2 : 0);
            if (w < 2)
                w = 2;
            box(x0 - 1, y - 1, w + 2, 3, L->line);
        }
        for (int i = 0; i < 16; i++) {
            int w = 22 - i - i / 3, x0 = cx - 11 - i + i * i / 20, y = base - i + (i > 11 ? (i - 11) * 2 : 0);
            if (w < 2)
                w = 2;
            box(x0, y, w, 1, i < 3 ? L->prop2 : L->prop);
        }
        ell(cx - 20, base - 7, 4, 4, L->line);
        ell(cx - 20, base - 7, 3, 3, L->prop2);
    }

    /* z z z, drifting up and growing */
    for (int i = 0; i < 3; i++) {
        int p = (int)((h->anim + (uint32_t)i * 9) % 27);
        int size = p < 9 ? 3 : p < 18 ? 5 : 7;
        letter_z(S(88 + p * 2 / 3) + ((p / 3) & 1), S(46 - p * 5 / 4) + f, size, p > 22 ? L->z_fade : L->z);
    }
}

/* colour a with `of_b` quarters of colour b mixed in */
static uint16_t mix(uint16_t a, uint16_t b, int of_b)
{
    int r = ((a >> 11) * (4 - of_b) + (b >> 11) * of_b) / 4;
    int g = (((a >> 5) & 63) * (4 - of_b) + ((b >> 5) & 63) * of_b) / 4;
    int bl = ((a & 31) * (4 - of_b) + (b & 31) * of_b) / 4;
    return (uint16_t)(r << 11 | g << 5 | bl);
}

void hammy_draw(const hammy_t *h, uint16_t *lcd)
{
    L = &LOOKS[(unsigned)h->look % HAMMY_NLOOKS];
    N = L->n;
    sky(h);
    critter(h);

    /* what you play floats up as notes and hearts */
    for (int i = 0; i < HAMMY_NOTES; i++) {
        const hammy_note_t *n = &h->notes[i];
        int x = S(n->x) + ((n->age >> 1) & 1), y = S(n->y);
        if (n->kind == 1)
            sprite(x, y, NOTE, 6, L->note[n->colour % 3]);
        else if (n->kind == 2)
            sprite(x, y, HEART, 6, L->heart);
    }

    int scale = GFX_W / N;
    for (int y = 0; y < GFX_H; y++)
        for (int x = 0; x < GFX_W; x++)
            lcd[y * GFX_W + x] = cv[(y / scale) * N + x / scale];

    /* four hearts count the beat */
    for (int i = 0; i < 4; i++) {
        uint16_t c = h->playing && h->step / 4 == i ? L->heart : L->heart_off;
        for (int r = 0; r < 6; r++)
            for (int k = 0; HEART[r][k]; k++)
                if (HEART[r][k] == '#')
                    gfx_rect(lcd, 166 + i * 18 + k * 2, 222 + r * 2, 2, 2, c);
    }

    gfx_text_center(lcd, FONT_SMALL, 1, 121, 6, "Hammy Snooze Bluez", L->title_shadow);
    gfx_text_center(lcd, FONT_SMALL, 1, 120, 5, "Hammy Snooze Bluez", L->title);

    if (h->key_pick) {   /* choosing the key: it takes the chord's place */
        gfx_text(lcd, FONT_LARGE, 1, 10, 205, hammy_key_name(h), L->text);
        gfx_text(lcd, FONT_SMALL, 1, 232 - gfx_text_width(FONT_SMALL, 1, "key"), 203, "key", L->text);
        return;
    }
    int after = 10 + gfx_text(lcd, FONT_LARGE, 1, 10, 205, hammy_chord_name(h, h->chord), L->text);
    int next = hammy_next_chord(h);
    if (next >= 0) {   /* the chord coming at the next bar, blinking lightly with the beat */
        char soon[16];
        snprintf(soon, sizeof soon, ">%s", hammy_chord_name(h, next));
        gfx_text(lcd, FONT_SMALL, 1, after + 5, 219, soon, mix(L->text, L->rug, hammy_next_blink(h) ? 1 : 2));
    }
    char line[32];
    if (h->toast_ticks > 0)
        snprintf(line, sizeof line, "%s", h->toast);
    else
        snprintf(line, sizeof line, "%s %d", hammy_dream_name(h->dream), h->tempo);
    gfx_text(lcd, FONT_SMALL, 1, 232 - gfx_text_width(FONT_SMALL, 1, line), 203, line, L->text);
}
