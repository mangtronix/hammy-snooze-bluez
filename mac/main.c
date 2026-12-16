/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Michael Ang */
/* hammy-mac: Hammy Snooze Bluez on the Mac.
 *
 *   hammy-mac                 a window with the FM-1's screen and 27 lit keys; play from the computer keyboard or the
 *                            mouse; sound from the Mac
 *   hammy-mac --device        also drive a real FM-1 running RemoteFM1 (USB or Bluetooth MIDI) as the panel: its keys,
 *                            knobs and buttons play, its screen and key lights show the hamster, and its TRS MIDI in
 *                            plays too
 *   hammy-mac --fake-test     no window: a session against libremotefm1's fake unit; press a chord key on it and check
 *                            the chord, the screen and the key lights
 *
 * Computer keys: z s x d c f v b h n j m = the twelve chord keys (F3..E4); q 2 w 3 e 4 r t 6 y 7 u i 9 o = the note
 * keys (F4..G5). Space = PLAY (beat on / off); Tab = HOME (back to the start); ` = ALGORITHM knob (next dream);
 * Left / Right = SELECT (the note keys' sound); Up / Down = K1 (tempo); [ ] = K2 (beats: the drums); ; ' = K3 (keys:
 * the accompaniment); , . = K4 (blanket); - / = = octave of the note keys; 1 = ARP (next
 * pixel-art look); Return = SEL (the key: again for major / minor, then a chord key); 5 = FX (next effect); 8 0 = PRESETS knob; F1 F2 F3 F4 = ENV LFO EDIT GLO
 * (hamster, chicken, bunny, kitty).
 * Mouse: click a key to play it; shift-click or right-click holds it, a click on a held key lets it go, Backspace
 * lets them all go. A MIDI keyboard plugged into the Mac plays too (below middle C: chords).
 */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "midi_mac.h"
#include "hammy/hammy.h"
#include "rfm/fake.h"
#include "rfm/macos.h"
#include "rfm/session.h"

/* ---- the FM-1 LED matrix (felucca-bsp boards/fm1/fm1_input.h FM1_KEYMAP): key id 14 + k at (row, column); an LED
 * plane's byte per column has bit `row` set for that key. */
static const int8_t KEYMAP[6][11] = {
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {5, 11, 4, 10, 3, 9, 2, 8, -1, -1, -1},
    {34, 35, 36, 37, 38, 40, 39, 13, 7, 6, 12},
    {23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33},
    {0, 1, 15, 14, 17, 16, 19, 18, 20, 21, 22},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
};

static void leds_to_planes(const uint8_t level[HAMMY_NKEYS], int play, rfm_leds_t *l)
{
    memset(l, 0, sizeof(*l));
    if (play)                         /* PLAY's green LED: steady while the band plays, a slow pulse while it waits */
        l->flags |= RFM_LEDS_F_PLAY_GREEN;
    for (int r = 0; r < 6; r++)
        for (int c = 0; c < 11; c++) {
            int id = KEYMAP[r][c];
            if (id < 14 || id > 40)
                continue;
            uint8_t v = level[id - 14];
            uint8_t bit = (uint8_t)(1u << r);
            if (v >= 176) l->lit[c] |= bit;
            else if (v >= 96) l->mid[c] |= bit;
            else if (v >= 40) l->dim[c] |= bit;
            else if (v > 0) l->faint[c] |= bit;
        }
}

/* ---- shared state ---- */
typedef struct {
    hammy_t h;
    hammy_t seen;                     /* a copy to draw from, so drawing never keeps the sound waiting */
    SDL_mutex *lock;
    uint16_t lcd[240 * 240];          /* host order, for the window */
    uint16_t lcd_be[240 * 240];       /* big-endian, for RemoteFM1 */
    uint8_t leds[HAMMY_NKEYS];
    uint32_t drawn;                   /* h.dirty when last drawn */
    int mouse_key;                    /* key held by the mouse, -1 none */
    unsigned char latched[HAMMY_NKEYS];
    rfm_session_t *s;
    rfm_mac_t *mac;
    int verbose;
} app_t;

static uint32_t now_ms(void) { return SDL_GetTicks(); }

/* redraw when something changed; push to the unit. The lock is held only for the copy: the sound thread needs it
 * every few milliseconds, and a late buffer is a click. */
static void refresh(app_t *a)
{
    SDL_LockMutex(a->lock);
    int changed = a->h.dirty != a->drawn;
    if (changed)
        a->seen = a->h;
    SDL_UnlockMutex(a->lock);
    if (!changed)
        return;
    a->drawn = a->seen.dirty;
    hammy_draw(&a->seen, a->lcd);
    hammy_leds(&a->seen, a->leds);
    for (int i = 0; i < 240 * 240; i++)
        a->lcd_be[i] = (uint16_t)((a->lcd[i] >> 8) | (a->lcd[i] << 8));
    if (a->s) {
        rfm_leds_t l;
        leds_to_planes(a->leds, hammy_play_light(&a->seen), &l);
        rfm_session_set_frame(a->s, a->lcd_be);
        rfm_session_set_leds(a->s, &l);
    }
}

/* ---- session callbacks (called on the main thread from pump / poll) ---- */
static void on_event(void *ctx, const rfm_event_t *ev)
{
    app_t *a = ctx;
    SDL_LockMutex(a->lock);
    switch (ev->type) {
    case RFM_EV_KEY: hammy_key(&a->h, ev->index, ev->value, ev->vel); break;
    case RFM_EV_BUTTON: hammy_button(&a->h, ev->index, ev->value); break;
    case RFM_EV_ENC: hammy_enc(&a->h, ev->index, ev->value); break;
    case RFM_EV_MASTER: hammy_master(&a->h, ev->value); break;
    default: break;
    }
    SDL_UnlockMutex(a->lock);
}

/* a keyboard plugged into the Mac (CoreMIDI's thread) */
static void on_mac_midi(void *ctx, const uint8_t *m, int n)
{
    app_t *a = ctx;
    SDL_LockMutex(a->lock);
    hammy_midi(&a->h, m, n);
    SDL_UnlockMutex(a->lock);
}

/* the FM-1's TRS MIDI in */
static void on_midi_in(void *ctx, const uint8_t *m, uint32_t n)
{
    app_t *a = ctx;
    SDL_LockMutex(a->lock);
    for (uint32_t i = 0; i < n;) {
        uint8_t st = m[i];
        if (st < 0x80 || (st >= 0xF0 && st < 0xF8)) {   /* stray data or system common: not for us */
            i++;
            continue;
        }
        uint32_t len = st >= 0xF8 ? 1 : ((st & 0xF0) == 0xC0 || (st & 0xF0) == 0xD0) ? 2 : 3;
        if (i + len > n)
            break;
        hammy_midi(&a->h, m + i, (int)len);
        i += len;
    }
    SDL_UnlockMutex(a->lock);
}

static void on_state(void *ctx, int state, const char *why)
{
    (void)ctx;
    fprintf(stderr, "remote: %s%s%s\n", rfm_session_state_name(state), why ? ": " : "", why ? why : "");
}

static void on_rescan(void *ctx)
{
    app_t *a = ctx;
    if (a->mac)
        rfm_mac_rescan(a->mac);
}

static void on_log(void *ctx, const char *msg)
{
    app_t *a = ctx;
    if (a->verbose)
        fprintf(stderr, "remote: %s\n", msg);
}

static rfm_session_t *new_session(app_t *a)
{
    rfm_session_cfg_t cfg;
    rfm_session_cfg_default(&cfg);
    cfg.host_name = "hammy-mac";
    rfm_session_cb_t cb = {0};
    cb.ctx = a;
    cb.event = on_event;
    cb.state = on_state;
    cb.rescan = on_rescan;
    cb.log = on_log;
    cb.midi_in = on_midi_in;
    return rfm_session_new(&cfg, &cb);
}

/* ---- audio ---- */
static void audio_cb(void *ud, Uint8 *stream, int len)
{
    app_t *a = ud;
    SDL_LockMutex(a->lock);
    hammy_audio(&a->h, (int16_t *)stream, len / 4);
    SDL_UnlockMutex(a->lock);
}

/* ---- the fake-unit self test ---- */
typedef struct {
    rfm_fake_t *fake;
    uint32_t now;
} fake_link_t;

static int fake_write(void *ctx, const uint8_t *p, uint32_t n)
{
    fake_link_t *f = ctx;
    rfm_fake_rx_sx(f->fake, p, n, f->now);
    return 0;
}

static int fake_test(app_t *a)
{
    rfm_fake_cfg_t fc;
    rfm_fake_cfg_default(&fc);
    fake_link_t fl = {rfm_fake_new(&fc), 0};
    a->s = new_session(a);
    int link = rfm_session_add_link(a->s, RFM_LINK_SX, fake_write, &fl, "fake");
    uint8_t buf[65536];
    int pressed = 0;
    for (fl.now = 0; fl.now < 6000; fl.now++) {
        rfm_fake_poll(fl.fake, fl.now);
        uint32_t n = rfm_fake_take_sx(fl.fake, buf, sizeof buf);
        if (n)
            rfm_session_rx(a->s, link, buf, n, fl.now);
        rfm_session_poll(a->s, fl.now);
        if (fl.now < 2500)
            hammy_audio(&a->h, NULL, HAMMY_RATE / 1000);   /* time passes, then stands still so the unit catches up */
        refresh(a);
        if (!pressed && rfm_session_state(a->s) == RFM_S_ACTIVE && fl.now > 500) {
            rfm_fake_key(fl.fake, 5, 1);    /* Bb3: the Bb9 chord */
            pressed = 1;
        }
    }
    const rfm_leds_t *ul = rfm_fake_leds(fl.fake);
    rfm_leds_t want;
    leds_to_planes(a->leds, hammy_play_light(&a->seen), &want);
    int chord = !strcmp(hammy_chord_name(&a->h, a->h.chord), "Bb9");
    int screen = memcmp(rfm_fake_panel(fl.fake), a->lcd_be, sizeof a->lcd_be) == 0;
    int leds = ul && rfm_leds_equal(ul, &want);
    int lit = 0;
    for (int c = 0; c < 11; c++)
        lit += __builtin_popcount(want.lit[c]);
    int ok = pressed && chord && screen && leds && lit > 1;   /* the held chord key and the notes to play */
    printf("fake test: session %s, key %s, chord %s, screen %s, LEDs %s (%d lit)\n",
           rfm_session_state_name(rfm_session_state(a->s)), pressed ? "pressed" : "NOT pressed",
           chord ? "Bb9" : "WRONG", screen ? "matches" : "DIFFERS", leds ? "match" : "DIFFER", lit);
    rfm_session_free(a->s);
    rfm_fake_free(fl.fake);
    return ok ? 0 : 1;
}

/* ---- the window ---- */
#define SCALE 2
#define LCD_X 20
#define LCD_Y 20
#define KB_Y (LCD_Y + 240 * SCALE + 24)
#define WHITE_W 30
#define WHITE_H 110
#define WIN_W (LCD_X * 2 + 240 * SCALE)
#define WIN_H (KB_Y + WHITE_H + 40)

/* FM-1 keys F3..G5: 16 white, 11 black */
static int key_is_black(int k) { int pc = (HAMMY_KEY0_NOTE + k) % 12; return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10; }

static int key_white_index(int k)
{
    int w = 0;
    for (int i = 0; i < k; i++)
        if (!key_is_black(i))
            w++;
    return w;
}

static SDL_Rect key_rect(int k)
{
    int kb_x = (WIN_W - 16 * WHITE_W) / 2;
    int w = key_white_index(k);
    if (key_is_black(k))
        return (SDL_Rect){kb_x + w * WHITE_W - 9, KB_Y, 18, WHITE_H * 6 / 10};
    return (SDL_Rect){kb_x + w * WHITE_W, KB_Y, WHITE_W - 2, WHITE_H};
}

static int key_at(int x, int y)
{
    for (int pass = 0; pass < 2; pass++)   /* black keys first: they sit on top */
        for (int k = 0; k < HAMMY_NKEYS; k++) {
            if (key_is_black(k) != (pass == 0))
                continue;
            SDL_Rect r = key_rect(k);
            if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h)
                return k;
        }
    return -1;
}

static void draw_window(app_t *a, SDL_Renderer *ren, SDL_Texture *tex)
{
    SDL_SetRenderDrawColor(ren, 92, 44, 74, 255);
    SDL_RenderClear(ren);
    SDL_UpdateTexture(tex, NULL, a->lcd, 240 * 2);
    SDL_Rect dst = {LCD_X, LCD_Y, 240 * SCALE, 240 * SCALE};
    SDL_RenderCopy(ren, tex, NULL, &dst);
    for (int pass = 0; pass < 2; pass++)
        for (int k = 0; k < HAMMY_NKEYS; k++) {
            if (key_is_black(k) != (pass == 1))
                continue;
            SDL_Rect r = key_rect(k);
            int base = key_is_black(k) ? 60 : 235;
            int v = a->leds[k];   /* the key's LED as a pink glow */
            SDL_SetRenderDrawColor(ren, (Uint8)(base + (255 - base) * v / 255), (Uint8)(base + (110 - base) * v / 255),
                                   (Uint8)(base + (170 - base) * v / 255), 255);
            SDL_RenderFillRect(ren, &r);
        }
    SDL_RenderPresent(ren);
}

/* computer key -> FM-1 key, or -1 */
static int computer_key(SDL_Keycode k)
{
    static const char *const CHORDS = "zsxdcfvbhnjm";       /* F3..E4 */
    static const char *const NOTES = "q2w3e4rt6y7ui9o";     /* F4..G5 */
    if (k > 0 && k < 128) {
        const char *p = strchr(CHORDS, (int)k);
        if (p) return (int)(p - CHORDS);
        p = strchr(NOTES, (int)k);
        if (p) return HAMMY_CHORD_KEYS + (int)(p - NOTES);
    }
    return -1;
}

int main(int argc, char **argv)
{
    static app_t a;
    int device = 0, fake = 0;
    const char *port = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--device")) device = 1;
        else if (!strcmp(argv[i], "--fake-test")) fake = 1;
        else if (!strcmp(argv[i], "--port") && i + 1 < argc) port = argv[++i];
        else if (!strcmp(argv[i], "-v")) a.verbose = 1;
        else {
            fprintf(stderr, "usage: hammy-mac [--device [--port NAME]] [--fake-test] [-v]\n");
            return 2;
        }
    }
    hammy_init(&a.h);
    char kept_path[1024] = "";        /* who is asleep and in which look, kept from one run to the next */
    int kept = 0, kept_look = 0;
    if (!fake && getenv("HOME")) {
        char dir[900];
        snprintf(dir, sizeof dir, "%s/Library/Application Support/fm1hammy", getenv("HOME"));
        mkdir(dir, 0755);
        snprintf(kept_path, sizeof kept_path, "%s/character.txt", dir);
        FILE *f = fopen(kept_path, "r");
        if (f) {
            int n = fscanf(f, "%d %d", &kept, &kept_look);
            if (n < 1 || kept < 0 || kept >= HAMMY_NCHARACTERS)
                kept = 0;
            if (n < 2 || kept_look < 0 || kept_look >= HAMMY_NLOOKS)
                kept_look = 0;
            fclose(f);
        }
        a.h.character = kept;
        a.h.look = kept_look;
    }
    a.drawn = a.h.dirty - 1;
    a.mouse_key = -1;
    if (SDL_Init(fake ? 0 : SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
        return 1;
    }
    a.lock = SDL_CreateMutex();
    if (fake) {
        int r = fake_test(&a);
        SDL_Quit();
        return r;
    }

    if (device) {
        char err[256] = "";
        rfm_mac_cfg_t mc = {0};
        mc.allow_devices = 1;
        mc.port_filter = port;
        mc.use_midi = 1;
        mc.use_bulk = 1;
        a.s = new_session(&a);
        a.mac = rfm_mac_new(&mc, err, sizeof err);
        if (!a.mac) {
            fprintf(stderr, "remote: %s\n", err);
            return 1;
        }
        rfm_mac_attach(a.mac, a.s);
        fprintf(stderr, "remote: looking for an FM-1 running RemoteFM1...\n");
    }

    midi_mac_t *kbd = midi_mac_open(on_mac_midi, &a);
    fprintf(stderr, "midi: %s\n", kbd && midi_mac_names(kbd)[0] ? midi_mac_names(kbd) : "no keyboard found (plug one in any time)");

    SDL_Window *win = SDL_CreateWindow("Hammy Snooze Bluez   z-m chords   q-o notes   Space beat   ` dream",
                                       SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WIN_W, WIN_H, SDL_WINDOW_ALLOW_HIGHDPI);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_RenderSetLogicalSize(ren, WIN_W, WIN_H);
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, 240, 240);
    SDL_AudioSpec want = {0}, have;
    want.freq = HAMMY_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 512;
    want.callback = audio_cb;
    want.userdata = &a;
    SDL_AudioDeviceID dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (dev)
        SDL_PauseAudioDevice(dev, 0);
    else
        fprintf(stderr, "audio: %s\n", SDL_GetError());

    int held_key[512];
    for (int i = 0; i < 512; i++) held_key[i] = -1;
    int running = 1;
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            SDL_LockMutex(a.lock);
            switch (e.type) {
            case SDL_QUIT: running = 0; break;
            case SDL_KEYDOWN:
            case SDL_KEYUP: {
                int down = e.type == SDL_KEYDOWN;
                SDL_Keycode kc = e.key.keysym.sym;
                if (down && e.key.repeat) break;
                if (kc == SDLK_ESCAPE && down) { running = 0; break; }
                if (kc == SDLK_BACKSPACE && down) {      /* let go of every latched key */
                    for (int k = 0; k < HAMMY_NKEYS; k++)
                        if (a.latched[k]) { a.latched[k] = 0; hammy_key(&a.h, k, 0, 0); }
                    break;
                }
                if (kc == SDLK_TAB) { hammy_button(&a.h, HAMMY_BTN_HOME, down); break; }
                if (kc == SDLK_SPACE) { hammy_button(&a.h, HAMMY_BTN_PLAY, down); break; }
                if (kc >= SDLK_F1 && kc <= SDLK_F4) { hammy_button(&a.h, HAMMY_BTN_ENV + (int)(kc - SDLK_F1), down); break; }
                if (kc == SDLK_1) { hammy_button(&a.h, HAMMY_BTN_ARP, down); break; }
                if (kc == SDLK_RETURN) { hammy_button(&a.h, HAMMY_BTN_SEL, down); break; }
                if (kc == SDLK_5) { hammy_button(&a.h, HAMMY_BTN_FX, down); break; }
                if (kc == SDLK_MINUS) { hammy_button(&a.h, HAMMY_BTN_OCTDN, down); break; }
                if (kc == SDLK_EQUALS) { hammy_button(&a.h, HAMMY_BTN_OCTUP, down); break; }
                if (down) {
                    static const struct { SDL_Keycode kc; int enc, d; } KNOBS[] = {
                        {SDLK_BACKQUOTE, HAMMY_ENC_ALGO, 1}, {SDLK_LEFT, HAMMY_ENC_SELECT, -1}, {SDLK_RIGHT, HAMMY_ENC_SELECT, 1},
                        {SDLK_DOWN, HAMMY_ENC_K1, -1}, {SDLK_UP, HAMMY_ENC_K1, 1}, {SDLK_LEFTBRACKET, HAMMY_ENC_K2, -1},
                        {SDLK_RIGHTBRACKET, HAMMY_ENC_K2, 1}, {SDLK_SEMICOLON, HAMMY_ENC_K3, -1}, {SDLK_QUOTE, HAMMY_ENC_K3, 1},
                        {SDLK_COMMA, HAMMY_ENC_K4, -1}, {SDLK_PERIOD, HAMMY_ENC_K4, 1},
                        {SDLK_8, HAMMY_ENC_PRESETS, -1}, {SDLK_0, HAMMY_ENC_PRESETS, 1},
                    };
                    int knob = 0;
                    for (unsigned i = 0; i < sizeof KNOBS / sizeof KNOBS[0]; i++)
                        if (kc == KNOBS[i].kc) { hammy_enc(&a.h, KNOBS[i].enc, KNOBS[i].d); knob = 1; }
                    if (knob) break;
                }
                int sc = e.key.keysym.scancode;
                if (sc < 0 || sc >= 512) break;
                if (down) {
                    int k = computer_key(kc);
                    if (k >= 0) {
                        held_key[sc] = k;
                        hammy_key(&a.h, k, 1, 90);
                    }
                } else if (held_key[sc] >= 0) {
                    hammy_key(&a.h, held_key[sc], 0, 0);
                    held_key[sc] = -1;
                }
                break;
            }
            case SDL_MOUSEBUTTONDOWN: {
                int k = key_at(e.button.x, e.button.y);
                if (k < 0) break;
                int latch = e.button.button == SDL_BUTTON_RIGHT || (SDL_GetModState() & KMOD_SHIFT);
                if (a.latched[k]) {
                    a.latched[k] = 0;
                    hammy_key(&a.h, k, 0, 0);
                } else if (latch) {
                    a.latched[k] = 1;
                    hammy_key(&a.h, k, 1, 90);
                } else if (e.button.button == SDL_BUTTON_LEFT) {
                    a.mouse_key = k;
                    hammy_key(&a.h, k, 1, 90);
                }
                break;
            }
            case SDL_MOUSEBUTTONUP:
                if (e.button.button == SDL_BUTTON_LEFT && a.mouse_key >= 0) {
                    hammy_key(&a.h, a.mouse_key, 0, 0);
                    a.mouse_key = -1;
                }
                break;
            default: break;
            }
            SDL_UnlockMutex(a.lock);
        }
        if (a.mac) {
            rfm_mac_pump(a.mac, now_ms());
            rfm_session_poll(a.s, now_ms());
        }
        if (!dev) {
            SDL_LockMutex(a.lock);
            hammy_audio(&a.h, NULL, HAMMY_RATE / 60);   /* no sound card: he still breathes */
            SDL_UnlockMutex(a.lock);
        }
        refresh(&a);
        if (kept_path[0] && (a.seen.character != kept || a.seen.look != kept_look)) {
            FILE *f = fopen(kept_path, "w");
            kept = a.seen.character;
            kept_look = a.seen.look;
            if (f) {
                fprintf(f, "%d %d\n", kept, kept_look);
                fclose(f);
            }
        }
        draw_window(&a, ren, tex);
    }
    if (a.s) {
        uint32_t t0 = now_ms();
        rfm_session_stop(a.s, t0);
        while (now_ms() - t0 < 400 && rfm_session_state(a.s) != RFM_S_STOPPED) {
            rfm_mac_pump(a.mac, now_ms());
            rfm_session_poll(a.s, now_ms());
            SDL_Delay(5);
        }
        rfm_mac_free(a.mac);
        rfm_session_free(a.s);
    }
    midi_mac_close(kbd);
    if (dev)
        SDL_CloseAudioDevice(dev);
    SDL_Quit();
    return 0;
}
