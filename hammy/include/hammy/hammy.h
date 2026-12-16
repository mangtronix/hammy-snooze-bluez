/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Michael Ang */
/* Hammy Snooze Bluez: a gentle lofi lullaby keyboard for the FM-1. A hamster sleeps on a pink screen while a soft
 * beat plays; the low keys play jazz chords, the high keys play notes that always fit the chord.
 *
 * Hardware-free: a host feeds panel events and asks for the screen, the key LEDs and audio.
 * Integer maths only (no floats, no 64-bit multiplies), so it can move to FM-1 firmware later.
 *
 * Threading: one thread at a time per hammy_t (the host serialises). */
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HAMMY_RATE 44100
#define HAMMY_NKEYS 27              /* FM-1 note keys: 0 = F3 (MIDI 53) .. 26 = G5 */
#define HAMMY_KEY0_NOTE 53
#define HAMMY_CHORD_KEYS 12         /* keys 0..11 (F3..E4) play chords; keys 12..26 (F4..G5) play notes */
#define HAMMY_VOICES 32
#define HAMMY_ECHO_N 8192           /* the echo line, at a quarter of the sample rate: 743 ms, 16 KB */
#define HAMMY_NCHORDS 12
#define HAMMY_NDREAMS 4
#define HAMMY_NSOUNDS 3
#define HAMMY_NLOOKS 4
#define HAMMY_NFX 5
#define HAMMY_NCHARACTERS 4          /* hamster, chicken, bunny, kitty */
#define HAMMY_NPRESETS 5
#define HAMMY_CHORUS_N 2048
#define HAMMY_NOTES 6               /* floating notes on the screen */

/* panel ids, as on the FM-1 (felucca-bsp boards/fm1/fm1_input.h) */
enum { HAMMY_BTN_OCTDN = 0, HAMMY_BTN_OCTUP = 1, HAMMY_BTN_FX = 2, HAMMY_BTN_SEL = 3, HAMMY_BTN_ENV = 4, HAMMY_BTN_LFO = 5,
       HAMMY_BTN_EDIT = 6, HAMMY_BTN_GLO = 7, HAMMY_BTN_HOME = 8, HAMMY_BTN_ARP = 10, HAMMY_BTN_PLAY = 12 };
enum { HAMMY_ENC_SELECT = 0, HAMMY_ENC_ALGO = 1, HAMMY_ENC_K1 = 2, HAMMY_ENC_K2 = 3, HAMMY_ENC_K3 = 4, HAMMY_ENC_K4 = 5,
       HAMMY_ENC_PRESETS = 6 };

typedef struct {
    uint32_t phase, inc, einc;      /* einc: inc with the tape wobble */
    int32_t wait;                   /* samples before it starts (a strummed chord) */
    int32_t gate;                   /* samples until it lets go by itself; < 0: held by a key */
    int32_t env, amp, level, sustain;   /* Q15 */
    int32_t bright;
    uint16_t attack, decay, release;
    uint8_t state, wave, note, echo;
    int8_t pan;                     /* -8 left .. 8 right */
    int16_t owner;                  /* key 0..26, 100 + MIDI note, -1: the band */
} hammy_voice_t;

typedef struct {
    uint32_t phase;
    int32_t env, pitch;
} hammy_kick_t;

typedef struct {
    int8_t kind;                    /* 0 free, 1 note, 2 heart */
    uint8_t colour;
    int16_t x, y, age;
} hammy_note_t;

typedef struct {
    /* what you set */
    int tempo;                      /* 40..100 bpm */
    int beat_level;                 /* 0..10: the drums */
    int comp_level;                 /* 0..10: the accompaniment (bass, electric piano, twinkle) */
    int blanket;                    /* 0 (muffled) .. 10 (open) */
    int dream;                      /* which chord loop the band plays */
    int sound;                      /* the note keys' sound */
    int octave;                     /* note keys, -1..1 */
    int key, minor;                 /* the key: its root 0..11 (C = 0), major 0 / minor 1. SEL, then a chord key */
    int key_pick;                   /* > 0: SEL was pressed, the next chord key chooses the key (animation ticks left) */
    int playing;                    /* the beat: off at the start, PLAY turns it on (its light is red while off) */
    int look;                       /* which pixel-art look the screen has (SEL steps through them) */
    int character;                  /* who is asleep: ENV hamster, LFO chicken, EDIT bunny, GLO kitty. A host keeps it and
                                     * the look from one start to the next: it sets them after hammy_init and saves them
                                     * when they change */
    int fx;                         /* which effect is on (FX steps through them) */
    int preset;                     /* the preset last chosen with the PRESETS knob */
    int32_t volume;                 /* Q15 */

    /* harmony */
    int chord;                      /* the chord sounding now, 0..11 (its root's pitch class) */
    int lead_bars;                  /* > 0: you chose the chord; the band follows it for this many more bar lines */
    uint32_t keys;                  /* keys held (bit k) */

    /* the band */
    int step, bar;                  /* step 0..15 in the bar; bars played */
    int32_t step_left;              /* samples to the next step */
    int started;
    uint64_t clock;                 /* frames of audio made so far: the only clock */
    int tick_left;

    /* sound */
    hammy_voice_t voices[HAMMY_VOICES];
    hammy_kick_t kick;
    int32_t snare_env, hat_env, sn_lp1, sn_lp2, hat_lp;
    int32_t wow;
    uint32_t wow_phase;
    uint32_t rng;
    int32_t lp[4];                  /* the blanket: two poles a side */
    int32_t echo_lp, echo_in, echo_acc, echo_prev, echo_cur;
    int echo_phase;
    int echo_w;
    int16_t echo[HAMMY_ECHO_N];
    int16_t chorus[HAMMY_CHORUS_N];
    int chorus_w;
    uint32_t chorus_phase;

    /* screen */
    uint32_t dirty;                 /* bumped when the screen or LEDs should change */
    uint32_t anim;                  /* animation ticks (8 a second) */
    int32_t anim_left;
    int toast_ticks;                /* > 0: toast is on screen */
    char toast[24];
    hammy_note_t notes[HAMMY_NOTES];
    int twitch;                     /* > 0: an ear twitches */
} hammy_t;

void hammy_init(hammy_t *h);

/* panel input */
void hammy_key(hammy_t *h, int k, int down, int vel);    /* vel 1..127, 0: default */
void hammy_button(hammy_t *h, int b, int down);
void hammy_enc(hammy_t *h, int e, int detents);
void hammy_master(hammy_t *h, int adc);                  /* 0..1023 */
/* external MIDI, one whole channel message: notes below middle C choose chords, the rest play notes */
void hammy_midi(hammy_t *h, const uint8_t *msg, int n);

/* output */
void hammy_draw(const hammy_t *h, uint16_t *lcd);        /* 240x240 RGB565, host byte order */
void hammy_leds(const hammy_t *h, uint8_t level[HAMMY_NKEYS]);   /* 0 off .. 255 lit */
int hammy_play_light(const hammy_t *h);                  /* PLAY's green light: 1 lit, 0 dim; steady while the band
                                                          * plays, a slow pulse while it waits for PLAY */
/* Makes sound and advances the clock (the beat and the animation run from here): call it steadily, with stereo NULL
 * to advance time without wanting the samples. */
void hammy_audio(hammy_t *h, int16_t *stereo, int frames);

/* for the screen and the tests */
const char *hammy_chord_name(const hammy_t *h, int root);   /* the chord on that root in the key set: "Am9" */
const char *hammy_key_name(const hammy_t *h);               /* "C major" */
const char *hammy_dream_name(int dream);
const char *hammy_sound_name(int sound);
const char *hammy_look_name(int look);
const char *hammy_fx_name(int fx);
const char *hammy_character_name(int character);
const char *hammy_preset_name(int preset);
/* the chord the band will change to at the next bar line, or -1 when it will stay (or the beat is off) */
int hammy_next_chord(const hammy_t *h);
int hammy_next_blink(const hammy_t *h);     /* 1 / 0: the phase of the next chord's blink */
int hammy_snap(const hammy_t *h, int note);              /* the note a note key would really play now */

#ifdef __cplusplus
}
#endif
