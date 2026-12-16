/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Michael Ang */
/* Hammy Snooze Bluez on fm1-base: the adapter between the core (hammy/, plain C99, hardware-free) and fm1-base's
 * platform. Part of the unity build (device/unity.c, host/plat_host.c), after the platform: gfx.c's canvas (cv_px)
 * and lcd_* are in scope.
 *
 * The core is single-threaded (hammy.h), so everything that touches it runs in the main loop: input, MIDI in, the
 * screen, the LEDs, and the audio too, made ahead into a ring that the audio interrupt (app_render) only reads. */
#include "hammy/hammy.h"

static hammy_t hm;

/* Felucca's matrix ids (the core's HAMMY_BTN_*, HAMMY_ENC_*) from fm1-base's printed-label ids (plat.h B_*, EN_*) */
static int btn_id(uint32_t b) { return (int)((b + 2u) % (uint32_t)NB); }   /* B_FX 0 -> 2 .. B_OCTUP 13 -> 1 */
static const uint8_t ENC_ID[NE] = {HAMMY_ENC_SELECT, HAMMY_ENC_ALGO, HAMMY_ENC_PRESETS, HAMMY_ENC_K1, HAMMY_ENC_K2,
                                   HAMMY_ENC_K3, HAMMY_ENC_K4};

/* ------------------------------------------------------------------ audio --- */
#define OUT_RING 4096u                    /* frames, a power of two: 93 ms */
#define AHEAD 512u                        /* frames kept made ahead: 11.6 ms */
#define AHEAD_DRAW 2560u                  /* before a redraw: 58 ms, as the screen holds up the main loop */
static int16_t out_ring[OUT_RING * 2];
static volatile uint32_t made, played;    /* frames written (main loop) and read (audio interrupt), free-running */
static volatile uint32_t underruns;

static void audio_fill(uint32_t ahead)
{
    while (made - played + 256u <= ahead) {
        uint32_t at = made & (OUT_RING - 1u);
        hammy_audio(&hm, &out_ring[at * 2u], 256);   /* 256 divides OUT_RING: a block never wraps */
        made += 256u;
    }
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, r = played, have = made - r;
    (void)master_q12;                     /* MASTER is the core's own volume (hammy_master), as on the Mac */
    for (i = 0; i < n; i++) {
        int32_t s0 = 0, s1 = 0;
        if (i < have) {
            uint32_t at = (r + i) & (OUT_RING - 1u);
            s0 = out_ring[at * 2u] * 256; /* 16-bit to the render's 24-bit */
            s1 = out_ring[at * 2u + 1u] * 256;
        }
        lr[2 * i] = s0;
        lr[2 * i + 1] = s1;
    }
    if (have < n && r)                    /* (before the first frame made any: the start, not a gap) */
        underruns++;
    played = r + (have < n ? have : n);
}

void app_panic(void)
{
    played = made;                        /* what was made ahead is dropped */
}

/* ------------------------------------------------------------------- init --- */
/* what is remembered from one start to the next: who is asleep, and in which look */
static uint8_t kept[5] = {'H', 'S', 2, 0, 0};   /* magic, version, the character, the look (version 1: no look) */

static void state_load(void)
{
    uint8_t b[5] = {0};
    int n = plat_store_load(OBJ_STATE, b, sizeof b);
    if (n >= 4 && b[0] == 'H' && b[1] == 'S' && b[3] < HAMMY_NCHARACTERS &&
        ((b[2] == 1 && n == 4) || (b[2] == 2 && n == 5 && b[4] < HAMMY_NLOOKS))) {
        kept[3] = b[3];
        kept[4] = b[2] == 2 ? b[4] : 0;
    }
    hm.character = kept[3];
    hm.look = kept[4];
}

static void audio_fill(uint32_t ahead);

static void state_keep(void)
{
    if (hm.character == kept[3] && hm.look == kept[4])
        return;
    kept[3] = (uint8_t)hm.character;
    kept[4] = (uint8_t)hm.look;
    audio_fill(OUT_RING - 256u);          /* a flash write stops everything for a moment: all the sound ahead we can */
    plat_store_save(OBJ_STATE, kept, sizeof kept);
}

void app_init(void)
{
    hammy_init(&hm);
    state_load();
    hammy_master(&hm, (int)(plat_master() >> 2));
}

/* ------------------------------------------------------------------ input --- */
static struct {
    uint32_t keys, btn, master;
    uint8_t touched;                      /* something was played or turned since the last redraw */
} in;

static void midi_in(void)
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint8_t m[3] = {(uint8_t)(pkt >> 8), (uint8_t)(pkt >> 16 & 0x7Fu), (uint8_t)(pkt >> 24 & 0x7Fu)};
        uint8_t hi = m[0] & 0xF0u;
        if (m[0] < 0x80u || m[0] >= 0xF0u)  /* channel messages only (clock, SysEx and the rest left out) */
            continue;
        hammy_midi(&hm, m, hi == 0xC0u || hi == 0xD0u ? 2 : 3);
        in.touched = 1;
    }
}

static void input(void)
{
    uint32_t keys = plat_keys(), btn = plat_buttons(), master = plat_master() >> 2, k;
    for (k = 0; k < NKEYS; k++)
        if ((keys ^ in.keys) >> k & 1u) {
            hammy_key(&hm, (int)k, (int)(keys >> k & 1u), 0);
            in.touched = 1;
        }
    for (k = 0; k < NB; k++)
        if ((btn ^ in.btn) >> k & 1u) {
            hammy_button(&hm, btn_id(k), (int)(btn >> k & 1u));
            in.touched = 1;
        }
    for (k = 0; k < NE; k++) {
        int32_t d = plat_enc((int)k);
        if (d) {
            hammy_enc(&hm, ENC_ID[k], (int)d);
            in.touched = 1;
        }
    }
    if (master + 2u < in.master || master > in.master + 2u || (master == 0u) != (in.master == 0u)) {
        in.master = master;               /* (a step of 2 is the pot's noise) */
        hammy_master(&hm, (int)master);
    }
    in.keys = keys;
    in.btn = btn;
    midi_in();
    audio_fill(AHEAD);
}

void app_input_only(void) { input(); }

/* ----------------------------------------------------------------- lights --- */
/* the core's per-key levels (0 off .. 255 lit) on the FM-1's three: lit, mid and the dim glow */
static void lights(void)
{
    uint8_t lv[HAMMY_NKEYS];
    uint32_t k, lit = 0, mid = 0, dim = 0;
    hammy_leds(&hm, lv);
    for (k = 0; k < NKEYS; k++) {
        if (lv[k] >= 160u)
            lit |= 1u << k;
        else if (lv[k] >= 50u)            /* the chord's notes, and the chord coming next when it blinks (110) */
            mid |= 1u << k;
        else if (lv[k])
            dim |= 1u << k;
    }
    /* buttons: a held one lit, the rest glowing. PLAY uses its green LED, never the red one, which means recording on
     * other gear: steady while the band plays, a slow pulse while it waits */
    k = ((1u << NB) - 1u) & ~(1u << B_PLAY);
    plat_lights((in.btn & k) | (hammy_play_light(&hm) || in.btn >> B_PLAY & 1u ? LED_PLAY_GREEN : 0u), lit,
                k | LED_PLAY_GREEN, dim, 1);
    plat_lights_mid(0, mid);
}

/* ----------------------------------------------------------------- screen --- */
/* hammy_draw paints the whole frame in the host's byte order; only the rows that changed since the last frame
 * are swapped to the panel's order and sent */
static uint32_t row_sum[240];

static void redraw(void)
{
    uint32_t y, y0 = 240u;
    lcd_sync();                           /* the last transfer may still read cv_px */
    hammy_draw(&hm, cv_px);
    for (y = 0; y <= 240u; y++) {
        int changed = 0;
        if (y < 240u) {
            const uint16_t *p = &cv_px[y * 240u];
            uint32_t s = 2166136261u, x;
            for (x = 0; x < 240u; x++)
                s = (s ^ p[x]) * 16777619u;
            changed = s != row_sum[y];
            row_sum[y] = s;
        }
        if (changed && y0 == 240u)
            y0 = y;
        if (!changed && y0 < 240u) {      /* rows y0 .. y-1 changed: one transfer */
            uint32_t i;
            for (i = y0 * 240u; i < y * 240u; i++)
                cv_px[i] = (uint16_t)(cv_px[i] >> 8 | cv_px[i] << 8);
            lcd_blit(0, y0, 240, y - y0, &cv_px[y0 * 240u]);
            y0 = 240u;
        }
    }
}

void app_say(const char *a, const char *b)
{
    (void)a;                              /* the platform's few messages (an update's) draw their own screens */
    (void)b;
}

void app_ui_init(void)
{
    uint32_t y;
    for (y = 0; y < 240u; y++)
        row_sum[y] = 0;                   /* everything sent once */
    lcd_fill(0, 0, 240, 240, 0);
    hm.dirty++;
}

/* The sleeper moves 8 times a second in the core; sending that many frames would starve the sound on the FM-1's
 * slow screen (about 82 ms a whole frame), so the animation alone is shown 4 times a second. Anything played or
 * turned is shown at once. */
#define ANIM_MS 250u

void app_frame(void)
{
    static uint32_t drawn = 0xFFFFFFFFu, drawn_at;
    input();
    if (hm.dirty != drawn && (in.touched || plat_ms() - drawn_at >= ANIM_MS)) {
        drawn = hm.dirty;
        drawn_at = plat_ms();
        in.touched = 0;
        audio_fill(AHEAD_DRAW);
        redraw();
        lights();
        state_keep();
        audio_fill(AHEAD);
    }
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "chord"))
        *got = hm.chord;
    else if (!strcmp(what, "preset"))
        *got = hm.preset;
    else if (!strcmp(what, "fx"))
        *got = hm.fx;
    else if (!strcmp(what, "look"))
        *got = hm.look;
    else if (!strcmp(what, "character"))
        *got = hm.character;
    else if (!strcmp(what, "key"))
        *got = hm.key;
    else if (!strcmp(what, "minor"))
        *got = hm.minor;
    else if (!strcmp(what, "key_pick"))
        *got = hm.key_pick > 0;
    else if (!strcmp(what, "playing"))
        *got = hm.playing;
    else if (!strcmp(what, "play_light"))
        *got = hammy_play_light(&hm);
    else if (!strcmp(what, "bars"))
        *got = hm.bar;
    else if (!strcmp(what, "underruns"))
        *got = (int)underruns;
    else
        return 0;
    return 1;
}
#endif
