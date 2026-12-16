/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Michael Ang */
/* Hammy Snooze Bluez: checks without a device or a speaker.
 *   test_hammy            run the checks
 *   test_hammy OUTDIR     also write screens (PPM) and half a minute of music (hammy.wav) to look at and hear */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hammy/hammy.h"

static int fails;
#define CHECK(cond, ...) \
    do { \
        if (!(cond)) { \
            fails++; \
            printf("FAIL %s:%d: ", __FILE__, __LINE__); \
            printf(__VA_ARGS__); \
            printf("\n"); \
        } \
    } while (0)

static hammy_t h, h2;
static uint16_t lcd[240 * 240];
static int16_t buf[HAMMY_RATE * 2];   /* a second, stereo */

static void save_ppm(const char *dir, const char *name)
{
    char p[600];
    snprintf(p, sizeof p, "%s/%s.ppm", dir, name);
    hammy_draw(&h, lcd);
    FILE *f = fopen(p, "wb");
    if (!f)
        return;
    fprintf(f, "P6 240 240 255\n");
    for (int i = 0; i < 240 * 240; i++) {
        uint16_t v = lcd[i];
        unsigned char c[3] = {(unsigned char)((v >> 11) << 3), (unsigned char)(((v >> 5) & 63) << 2),
                              (unsigned char)((v & 31) << 3)};
        fwrite(c, 1, 3, f);
    }
    fclose(f);
}

static void put32(FILE *f, uint32_t v) { fputc(v & 255, f), fputc((v >> 8) & 255, f), fputc((v >> 16) & 255, f), fputc(v >> 24, f); }

static FILE *wav_open(const char *dir, int seconds)
{
    char p[600];
    snprintf(p, sizeof p, "%s/hammy.wav", dir);
    FILE *f = fopen(p, "wb");
    if (!f)
        return NULL;
    uint32_t bytes = (uint32_t)seconds * HAMMY_RATE * 4;
    fwrite("RIFF", 1, 4, f), put32(f, 36 + bytes), fwrite("WAVEfmt ", 1, 8, f), put32(f, 16);
    put32(f, 1 | 2 << 16), put32(f, HAMMY_RATE), put32(f, HAMMY_RATE * 4), put32(f, 4 | 16 << 16);
    fwrite("data", 1, 4, f), put32(f, bytes);
    return f;
}

/* what a player might do in second `sec` */
static void play(hammy_t *t, int sec)
{
    switch (sec) {
    case 9: hammy_key(t, 4, 1, 80); break;                             /* A: Am9 */
    case 10: hammy_key(t, 19, 1, 90); break;                           /* C5 */
    case 11: hammy_key(t, 19, 0, 0), hammy_key(t, 23, 1, 70); break;   /* E5 */
    case 12: hammy_key(t, 4, 0, 0), hammy_key(t, 23, 0, 0), hammy_key(t, 0, 1, 80); break;   /* F: Fmaj9 */
    case 13: hammy_key(t, 26, 1, 100), hammy_key(t, 21, 1, 60); break;
    case 14: hammy_key(t, 26, 0, 0), hammy_key(t, 21, 0, 0), hammy_key(t, 0, 0, 0); break;
    case 15: hammy_key(t, 5, 1, 80); break;                            /* Bb: Bb9, a blue one */
    case 16: hammy_key(t, 17, 1, 90); break;
    case 17: hammy_key(t, 5, 0, 0), hammy_key(t, 17, 0, 0); break;
    default: break;
    }
}

/* a start with the beat on, as after PLAY (a start is stopped) */
static void start(hammy_t *h)
{
    hammy_init(h);
    h->playing = 1;
}

static uint8_t leds_k[HAMMY_NKEYS];

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : NULL;

    /* the band plays by itself: sound on both sides, never slammed against the limit, no offset */
    start(&h);
    start(&h2);
    {   /* a start is quiet: no beat until PLAY */
        hammy_t q;
        hammy_init(&q);
        hammy_audio(&q, buf, HAMMY_RATE);
        long sum = 0;
        for (int i = 0; i < HAMMY_RATE * 2; i++)
            sum += abs(buf[i]);
        CHECK(!q.playing && q.bar < 0 && sum == 0, "a start is not quiet (playing %d, bar %d, sound %ld)", q.playing, q.bar, sum);
        hammy_button(&q, HAMMY_BTN_PLAY, 1);
        hammy_audio(&q, buf, HAMMY_RATE);
        CHECK(q.playing && q.bar == 0, "PLAY did not start the beat");
    }
    CHECK(h.chord == 0 && h.playing, "starts on Cmaj9");
    FILE *wav = dir ? wav_open(dir, 30) : NULL;
    long clipped = 0, peak = 0;
    double sum2[2] = {0, 0}, dc[2] = {0, 0};
    uint32_t hash = 2166136261u, hash2 = 2166136261u;
    for (int sec = 0; sec < 30; sec++) {
        play(&h, sec);
        hammy_audio(&h, buf, HAMMY_RATE);
        for (int i = 0; i < HAMMY_RATE * 2; i++) {
            int v = buf[i];
            if (abs(v) > peak) peak = abs(v);
            if (abs(v) >= 32000) clipped++;
            sum2[i & 1] += (double)v * v;
            dc[i & 1] += v;
            hash = (hash ^ (uint16_t)v) * 16777619u;
        }
        if (wav)
            fwrite(buf, 4, HAMMY_RATE, wav);
        if (dir && sec == 2) save_ppm(dir, "asleep");
        if (dir && sec == 10) save_ppm(dir, "playing");
        if (dir && sec == 15) save_ppm(dir, "blue-chord");
        /* the same playing again, asked for in odd-sized pieces: the same sound */
        play(&h2, sec);
        for (int done = 0; done < HAMMY_RATE;) {
            int n = 1 + (done * 7 + sec) % 500;
            if (n > HAMMY_RATE - done)
                n = HAMMY_RATE - done;
            hammy_audio(&h2, buf, n);
            for (int i = 0; i < n * 2; i++)
                hash2 = (hash2 ^ (uint16_t)buf[i]) * 16777619u;
            done += n;
        }
    }
    if (wav)
        fclose(wav);
    double n = 30.0 * HAMMY_RATE;
    double rms_l = sum2[0] / n, rms_r = sum2[1] / n;
    printf("audio: peak %ld, clipped samples %ld, mean square L %.0f R %.0f, offset L %.1f R %.1f, hash %08x\n", peak,
           clipped, rms_l, rms_r, dc[0] / n, dc[1] / n, (unsigned)hash);
    CHECK(rms_l > 250.0 * 250.0 && rms_r > 250.0 * 250.0, "too quiet");
    CHECK(rms_l < 9000.0 * 9000.0 && rms_r < 9000.0 * 9000.0, "too loud for a lullaby");
    CHECK(clipped == 0, "%ld samples at the limit", clipped);
    CHECK(dc[0] / n > -40 && dc[0] / n < 40 && dc[1] / n > -40 && dc[1] / n < 40, "offset");
    CHECK(hash == hash2, "the sound depends on how it is asked for (%08x / %08x)", (unsigned)hash, (unsigned)hash2);
    CHECK(h.bar >= 8, "the band stopped (bar %d)", h.bar);

    /* chord keys choose the chord; the band follows to the end of the next bar, then goes back to its own loop */
    start(&h);
    hammy_audio(&h, NULL, HAMMY_RATE);
    CHECK(hammy_next_chord(&h) == 9, "next chord at the start is %d, not Am9", hammy_next_chord(&h));
    uint8_t blink[2][HAMMY_NKEYS];
    hammy_leds(&h, blink[0]);
    hammy_audio(&h, NULL, HAMMY_RATE * 60 / 74);    /* a beat later */
    hammy_leds(&h, blink[1]);
    CHECK(blink[0][4] != blink[1][4] && blink[0][4] < 160 && blink[1][4] < 160, "the next chord's key (A) does not blink, dimmer than lit");
    CHECK(blink[0][7] >= 160 && blink[1][7] >= 160, "the chord sounding (C) is not lit");
    for (int k = 0; k < HAMMY_CHORD_KEYS; k++)
        CHECK(k == 4 || k == 7 || (!blink[0][k] && !blink[1][k]), "chord key %d is not dark", k);
    CHECK(blink[0][19] >= 160, "the chord's root (C5) is not bright");
    CHECK(blink[0][21] > 0 && blink[0][21] < 160 && blink[0][23] > 0 && blink[0][23] < 160, "the chord's other notes (D5, E5) are not dimmer than its root");
    hammy_key(&h, 5, 1, 90);    /* Bb3 */
    CHECK(hammy_next_chord(&h) < 0, "a chord you hold has no next chord");
    CHECK(!strcmp(hammy_chord_name(&h, h.chord), "Bb9"), "Bb key gave %s", hammy_chord_name(&h, h.chord));
    hammy_key(&h, 5, 0, 0);
    int bar = h.bar;
    while (h.bar < bar + 1)
        hammy_audio(&h, NULL, 441);
    CHECK(h.chord == 10, "the band left your chord at once");
    while (h.bar < bar + 2)
        hammy_audio(&h, NULL, 441);
    CHECK(h.chord != 10, "the band never went back to its own chords");

    /* note keys always land in the chord's notes, and a note already in it is left alone */
    for (int c = 0; c < HAMMY_NCHORDS; c++) {
        h.chord = c;
        uint8_t leds[HAMMY_NKEYS];
        hammy_leds(&h, leds);
        for (int k = HAMMY_CHORD_KEYS; k < HAMMY_NKEYS; k++) {
            int note = HAMMY_KEY0_NOTE + k, got = hammy_snap(&h, note);
            int kk = got - HAMMY_KEY0_NOTE;
            CHECK(abs(got - note) <= 2, "%s: note %d moved to %d", hammy_chord_name(&h, c), note, got);
            if (kk >= HAMMY_CHORD_KEYS && kk < HAMMY_NKEYS)
                CHECK(leds[kk] > 0, "%s: note %d went to %d, which is not lit", hammy_chord_name(&h, c), note, got);
            if (leds[k] > 0)
                CHECK(got == note, "%s: lit note %d moved", hammy_chord_name(&h, c), note);
        }
    }

    /* knobs stay in range; PLAY stops and starts the beat; HOME tidies up */
    start(&h);
    for (int e = 0; e < 7; e++) {
        hammy_enc(&h, e, 100);
        hammy_enc(&h, e, -1000);
        hammy_enc(&h, e, 3);
    }
    CHECK(h.tempo >= 40 && h.tempo <= 100 && h.blanket >= 0 && h.blanket <= 10 &&
          h.beat_level >= 0 && h.beat_level <= 10 && h.comp_level >= 0 && h.comp_level <= 10 && h.dream >= 0 && h.dream < HAMMY_NDREAMS && h.sound >= 0 &&
          h.sound < HAMMY_NSOUNDS, "a knob left its range");
    hammy_button(&h, HAMMY_BTN_PLAY, 1);
    bar = h.bar;
    int step = h.step;
    hammy_audio(&h, buf, HAMMY_RATE);
    CHECK(!h.playing && h.bar == bar && h.step == step, "PLAY did not stop the beat");
    hammy_button(&h, HAMMY_BTN_PLAY, 1);
    hammy_button(&h, HAMMY_BTN_HOME, 1);
    hammy_audio(&h, buf, HAMMY_RATE);
    CHECK(h.playing && h.tempo == 74, "PLAY and HOME");
    if (dir) save_ppm(dir, "toast");
    for (int look = 0; look < HAMMY_NLOOKS; look++) {   /* every look draws, and SEL steps through them all */
        char name[40];
        CHECK(h.look == look, "SEL went to look %d, not %d", h.look, look);
        hammy_key(&h, 14, 1, 90);
        hammy_audio(&h, NULL, HAMMY_RATE * 3);
        hammy_key(&h, 14, 0, 0);
        hammy_key(&h, 16, 1, 90), hammy_key(&h, 3, 1, 90);
        hammy_audio(&h, NULL, HAMMY_RATE / 2);
        hammy_key(&h, 16, 0, 0), hammy_key(&h, 3, 0, 0);
        snprintf(name, sizeof name, "look-%d-%s", look, hammy_look_name(look));
        if (dir) save_ppm(dir, name);
        else hammy_draw(&h, lcd);
        hammy_button(&h, HAMMY_BTN_ARP, 1);
        hammy_audio(&h, NULL, HAMMY_RATE * 2);
    }
    CHECK(h.look == 0, "SEL did not come back round");

    /* ENV, LFO, EDIT and GLO choose who is asleep; every animal draws in every look */
    for (int who = 0; who < HAMMY_NCHARACTERS; who++) {
        char name[40];
        hammy_button(&h, HAMMY_BTN_ENV + who, 1);
        CHECK(h.character == who, "button %d chose animal %d", HAMMY_BTN_ENV + who, h.character);
        for (int look = 0; look < HAMMY_NLOOKS; look++) {
            hammy_audio(&h, NULL, HAMMY_RATE * 2);
            snprintf(name, sizeof name, "%s-%s", hammy_character_name(who), hammy_look_name(look));
            if (dir) save_ppm(dir, name);
            else hammy_draw(&h, lcd);
            hammy_button(&h, HAMMY_BTN_ARP, 1);
        }
    }
    hammy_button(&h, HAMMY_BTN_ENV, 1);

    /* SEL shows the key; SEL again is major / minor; a chord key then sets the key, and the band moves with it */
    start(&h);
    hammy_audio(&h, NULL, HAMMY_RATE);
    CHECK(!strcmp(hammy_key_name(&h), "C major") && !strcmp(hammy_chord_name(&h, h.chord), "Cmaj9"), "starts in %s", hammy_key_name(&h));
    hammy_button(&h, HAMMY_BTN_SEL, 1);
    hammy_leds(&h, leds_k);
    CHECK(h.key_pick > 0 && leds_k[7] >= 160, "SEL does not show the key on its chord key");
    for (int k = 0; k < HAMMY_CHORD_KEYS; k++)
        CHECK(k == 7 || !leds_k[k], "choosing the key: chord key %d is lit", k);
    if (dir) save_ppm(dir, "key");
    else hammy_draw(&h, lcd);
    hammy_button(&h, HAMMY_BTN_SEL, 1);
    CHECK(h.minor && h.key_pick > 0 && !strcmp(hammy_key_name(&h), "C minor"), "SEL twice is not minor");
    hammy_key(&h, 4, 1, 100);       /* A */
    hammy_key(&h, 4, 0, 0);
    CHECK(h.key == 9 && h.minor && !h.key_pick && !strcmp(hammy_chord_name(&h, h.chord), "Am9"),
          "the A key gave %s, chord %s", hammy_key_name(&h), hammy_chord_name(&h, h.chord));
    hammy_audio(&h, NULL, HAMMY_RATE * 12);
    CHECK(h.lead_bars == 0, "choosing a key counted as playing a chord");
    for (int c = 0; c < 12; c++) {  /* in A minor too every note key lands on a lit note, for every chord */
        h.chord = c;
        hammy_leds(&h, leds_k);
        for (int k = HAMMY_CHORD_KEYS; k < HAMMY_NKEYS; k++) {
            int note = HAMMY_KEY0_NOTE + k, got = hammy_snap(&h, note), kk = got - HAMMY_KEY0_NOTE;
            CHECK(abs(got - note) <= 2, "%s: note %d moved to %d", hammy_chord_name(&h, c), note, got);
            if (kk >= HAMMY_CHORD_KEYS && kk < HAMMY_NKEYS)
                CHECK(leds_k[kk] > 0, "%s: note %d went to %d, which is not lit", hammy_chord_name(&h, c), note, got);
        }
        CHECK(leds_k[HAMMY_CHORD_KEYS + (c + 7) % 12] > 0, "%s: its root is not a note to play", hammy_chord_name(&h, c));
    }
    hammy_key(&h, 0, 1, 100);       /* the F key is a chord again: F in A minor */
    hammy_key(&h, 0, 0, 0);
    CHECK(!strcmp(hammy_chord_name(&h, h.chord), "Fmaj7"), "F in A minor gave %s", hammy_chord_name(&h, h.chord));
    hammy_button(&h, HAMMY_BTN_SEL, 1);
    hammy_audio(&h, NULL, HAMMY_RATE * 6);
    CHECK(!h.key_pick, "the key choice did not close by itself");
    hammy_button(&h, HAMMY_BTN_HOME, 1);
    CHECK(h.key == 0 && !h.minor, "HOME did not go back to C major");

    /* PLAY's light: a slow pulse while stopped (a second lit, a second dim), steady while the band plays */
    {
        hammy_t p;
        int on = 0, turns = 0, was;
        hammy_init(&p);
        was = hammy_play_light(&p);
        CHECK(was, "PLAY is not lit at the start");
        for (int i = 0; i < 80; i++) {            /* 8 s */
            hammy_audio(&p, NULL, HAMMY_RATE / 10);
            on += hammy_play_light(&p);
            turns += hammy_play_light(&p) != was;
            was = hammy_play_light(&p);
        }
        CHECK(on > 35 && on < 45 && turns >= 7 && turns <= 8, "stopped: PLAY is lit %d of 80, %d turns", on, turns);
        hammy_button(&p, HAMMY_BTN_PLAY, 1);
        hammy_button(&p, HAMMY_BTN_PLAY, 0);
        for (int i = 0; i < 40; i++) {
            hammy_audio(&p, NULL, HAMMY_RATE / 10);
            CHECK(hammy_play_light(&p), "PLAY's light is not steady while the band plays");
        }
    }

    /* stopped: a next chord is suggested and its key blinks; a chord outside the loop finds its way back in */
    hammy_init(&h);
    CHECK(hammy_next_chord(&h) == 9, "stopped on Cmaj9 suggests %d, not Am9", hammy_next_chord(&h));
    static const struct { int key, chord, next; } WAYS[] = {
        {4, 9, 2},      /* Am9, in the loop: Dm9 */
        {2, 7, 0},      /* G13, in the loop: Cmaj9 */
        {11, 4, 9},     /* Em7: a fifth down, Am9 */
        {5, 10, 9},     /* Bb9: a semitone down, Am9 */
        {0, 5, 7},      /* Fmaj9: a tone up, G13 */
        {1, 6, 7},      /* F#m7b5: a semitone up, G13 */
        {8, 1, 0},      /* Db9: a semitone down, Cmaj9 */
    };
    for (unsigned i = 0; i < sizeof WAYS / sizeof WAYS[0]; i++) {
        hammy_key(&h, WAYS[i].key, 1, 100);
        hammy_key(&h, WAYS[i].key, 0, 0);
        CHECK(h.chord == WAYS[i].chord && hammy_next_chord(&h) == WAYS[i].next, "stopped, after %s: suggests %d, not %d",
              hammy_chord_name(&h, h.chord), hammy_next_chord(&h), WAYS[i].next);
    }
    {
        int on = 0, off = 0;        /* after Db9 the C key blinks, about once a second */
        for (int i = 0; i < 16; i++) {
            hammy_audio(&h, NULL, HAMMY_RATE / 8);
            hammy_leds(&h, leds_k);
            on += leds_k[7] > 0;
            off += leds_k[7] == 0;
        }
        CHECK(on >= 6 && off >= 6, "stopped: the suggested chord's key does not blink (%d on, %d off)", on, off);
        CHECK(!h.playing && h.bar < 0, "suggesting a chord started the band");
    }

    /* every effect sounds without hitting the limit, and FX steps through them all */
    for (int fx = 0; fx < HAMMY_NFX; fx++) {
        CHECK(h.fx == fx, "FX went to effect %d, not %d", h.fx, fx);
        long top = 0, sum = 0;
        for (int sec = 0; sec < 6; sec++) {
            if (sec == 1) hammy_key(&h, 2, 1, 110), hammy_key(&h, 21, 1, 110), hammy_key(&h, 24, 1, 110);
            if (sec == 3) hammy_key(&h, 2, 0, 0), hammy_key(&h, 21, 0, 0), hammy_key(&h, 24, 0, 0);
            hammy_audio(&h, buf, HAMMY_RATE);
            for (int i = 0; i < HAMMY_RATE * 2; i++) {
                if (abs(buf[i]) > top) top = abs(buf[i]);
                sum += abs(buf[i]);
            }
        }
        printf("effect %d %-12s peak %ld, mean %ld\n", fx, hammy_fx_name(fx), top, sum / (HAMMY_RATE * 12));
        CHECK(top < 32000 && sum / (HAMMY_RATE * 12) > 300, "%s: peak %ld", hammy_fx_name(fx), top);
        hammy_button(&h, HAMMY_BTN_FX, 1);
    }
    CHECK(h.fx == 0, "FX did not come back round");

    /* beats (K2) and keys (K3) are separate: each alone still sounds, both at 0 leave silence */
    long level[3];
    for (int which = 0; which < 3; which++) {
        start(&h);
        hammy_enc(&h, which == 0 ? HAMMY_ENC_K3 : HAMMY_ENC_K2, -20);    /* 0: drums only, 1: accompaniment only */
        if (which == 2)
            hammy_enc(&h, HAMMY_ENC_K3, -20);
        hammy_audio(&h, buf, HAMMY_RATE);
        hammy_audio(&h, buf, HAMMY_RATE);
        level[which] = 0;
        for (int i = 0; i < HAMMY_RATE * 2; i++)
            level[which] += abs(buf[i]);
        level[which] /= HAMMY_RATE * 2;
    }
    printf("drums alone %ld, accompaniment alone %ld, neither %ld\n", level[0], level[1], level[2]);
    CHECK(level[0] > 100 && level[1] > 100 && level[2] < 5, "beats and keys are not separate");
    start(&h);

    /* the PRESETS knob changes everything at once; HOME is the first preset again */
    hammy_enc(&h, HAMMY_ENC_PRESETS, 1);
    CHECK(h.preset == 1 && !strcmp(hammy_preset_name(1), "midnight bluez") && h.tempo == 68 &&
          !strcmp(hammy_look_name(h.look), "midnight") && !strcmp(hammy_fx_name(h.fx), "dream echo") &&
          !strcmp(hammy_dream_name(h.dream), "bluez") && !strcmp(hammy_sound_name(h.sound), "e-piano"), "preset 1");
    if (dir) save_ppm(dir, "preset-midnight-bluez");
    hammy_enc(&h, HAMMY_ENC_PRESETS, -2);
    CHECK(h.preset == HAMMY_NPRESETS - 1, "the PRESETS knob does not wrap round");
    hammy_button(&h, HAMMY_BTN_HOME, 1);
    CHECK(h.preset == 0 && h.tempo == 74 && h.look == 0 && h.fx == 0, "HOME is not the first preset");

    /* the screen moves (he breathes) and every key lights when held */
    uint32_t dirty = h.dirty;
    hammy_audio(&h, NULL, HAMMY_RATE);
    CHECK(h.dirty != dirty, "nothing moves");
    hammy_midi(&h, (const uint8_t[]){0x90, 45, 100}, 3);   /* A2 on an outside keyboard: Am9 */
    CHECK(h.chord == 9, "MIDI A2 gave %s", hammy_chord_name(&h, h.chord));
    hammy_midi(&h, (const uint8_t[]){0x80, 45, 0}, 3);
    hammy_key(&h, 20, 1, 100);
    uint8_t leds[HAMMY_NKEYS];
    hammy_leds(&h, leds);
    CHECK(leds[20] == 255, "a held key is not lit");

    printf(fails ? "hammy: %d check(s) failed\n" : "hammy: all checks passed\n", fails);
    return fails ? 1 : 0;
}
