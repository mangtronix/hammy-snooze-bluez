/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Michael Ang */
/* Hammy Snooze Bluez: the keys, the band and the sound. Integer maths throughout (see hammy.h). */
#include "hammy/hammy.h"

#include <stdio.h>
#include <string.h>

/* ---- harmony ---------------------------------------------------------------------------------------------------
 * One chord per root, for a major key and for a minor one, written here on C: in C major the white keys' chords
 * belong to the key and the black keys' chords are the blue ones. Any other key (h->key, SEL) is the same table
 * moved up. sfx: the chord's name after its root. iv: the four notes above the root that the chord keys and the
 * band play. mask: the pitch classes the note keys may play over it (bit 0 = the key's own root). */
typedef struct {
    const char *sfx;
    int8_t iv[4];
    uint16_t mask;
} chord_t;

#define PC(a) (1u << (a))
static const chord_t CHORDS[2][HAMMY_NCHORDS] = {
    {   /* major */
        {"maj9", {4, 7, 11, 14}, PC(0) | PC(2) | PC(4) | PC(7) | PC(9) | PC(11)},
        {"9", {4, 7, 10, 14}, PC(1) | PC(3) | PC(5) | PC(7) | PC(8) | PC(10) | PC(11)},
        {"m9", {3, 7, 10, 14}, PC(2) | PC(4) | PC(5) | PC(7) | PC(9) | PC(0)},
        {"maj7", {4, 7, 11, 14}, PC(3) | PC(5) | PC(7) | PC(10) | PC(0) | PC(2)},
        {"m7", {3, 7, 10, 17}, PC(4) | PC(7) | PC(9) | PC(11) | PC(2)},
        {"maj9", {4, 7, 11, 14}, PC(5) | PC(7) | PC(9) | PC(0) | PC(2) | PC(4)},
        {"m7b5", {3, 6, 10, 12}, PC(6) | PC(9) | PC(11) | PC(0) | PC(2) | PC(4)},
        {"13", {4, 10, 14, 21}, PC(7) | PC(9) | PC(11) | PC(2) | PC(4) | PC(5)},
        {"maj7", {4, 7, 11, 14}, PC(8) | PC(10) | PC(0) | PC(3) | PC(5) | PC(7)},
        {"m9", {3, 7, 10, 14}, PC(9) | PC(11) | PC(0) | PC(2) | PC(4) | PC(7)},
        {"9", {4, 7, 10, 14}, PC(10) | PC(0) | PC(2) | PC(5) | PC(7) | PC(8)},
        {"m7b5", {3, 6, 10, 12}, PC(11) | PC(2) | PC(4) | PC(5) | PC(9)},
    },
    {   /* minor: i, iv and v's dominant with their natural-minor neighbours; the rest pass between them */
        {"m9", {3, 7, 10, 14}, PC(0) | PC(2) | PC(3) | PC(5) | PC(7) | PC(10)},
        {"maj7", {4, 7, 11, 14}, PC(1) | PC(5) | PC(8) | PC(0) | PC(3) | PC(7)},
        {"m7b5", {3, 6, 10, 12}, PC(2) | PC(5) | PC(8) | PC(0) | PC(7)},
        {"maj9", {4, 7, 11, 14}, PC(3) | PC(7) | PC(10) | PC(2) | PC(5) | PC(0)},
        {"m7b5", {3, 6, 10, 12}, PC(4) | PC(7) | PC(10) | PC(2) | PC(0) | PC(9)},
        {"m9", {3, 7, 10, 14}, PC(5) | PC(8) | PC(0) | PC(3) | PC(7) | PC(10)},
        {"m7b5", {3, 6, 10, 12}, PC(6) | PC(9) | PC(0) | PC(4) | PC(2) | PC(11)},
        {"7b9", {4, 7, 10, 13}, PC(7) | PC(8) | PC(11) | PC(2) | PC(5) | PC(3)},
        {"maj7", {4, 7, 11, 14}, PC(8) | PC(0) | PC(3) | PC(7) | PC(10) | PC(5)},
        {"m7b5", {3, 6, 10, 12}, PC(9) | PC(0) | PC(3) | PC(7) | PC(2) | PC(5)},
        {"9", {4, 7, 10, 14}, PC(10) | PC(2) | PC(5) | PC(8) | PC(0) | PC(7)},
        {"dim7", {3, 6, 9, 12}, PC(11) | PC(2) | PC(5) | PC(8) | PC(7)},
    },
};

static const char *const ROOTS[12] = {"C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

/* the chord on a root (a pitch class), in the key that is set */
static const chord_t *chord_of(const hammy_t *h, int root)
{
    return &CHORDS[h->minor & 1][(root - h->key + 24) % 12];
}

/* its notes for the note keys, as real pitch classes (bit 0 = C) */
static uint16_t mask_of(const hammy_t *h, int root)
{
    uint32_t m = chord_of(h, root)->mask;
    return (uint16_t)((m << h->key | m >> (12 - h->key)) & 0xFFFu);
}

/* the loops the band plays when nobody chooses chords: four bars each, as semitones above the key's root, for a
 * major key and for a minor one */
static const struct {
    const char *name;
    uint8_t bars[2][4];
} DREAMS[HAMMY_NDREAMS] = {
    {"lullaby", {{0, 9, 2, 7}, {0, 8, 5, 7}}},      /* Cmaj9 Am9 Dm9 G13       / Cm9 Abmaj7 Fm9 G7b9 */
    {"bluez", {{0, 10, 8, 7}, {0, 10, 8, 7}}},      /* Cmaj9 Bb9 Abmaj7 G13    / Cm9 Bb9 Abmaj7 G7b9 */
    {"moonlight", {{5, 4, 2, 0}, {5, 10, 3, 0}}},   /* Fmaj9 Em7 Dm9 Cmaj9     / Fm9 Bb9 Ebmaj9 Cm9 */
    {"stardust", {{2, 1, 0, 9}, {2, 7, 0, 8}}},     /* Dm9 Db9 Cmaj9 Am9       / Dm7b5 G7b9 Cm9 Abmaj7 */
};

/* the dream's chord for a bar, as a root */
static int dream_chord(const hammy_t *h, int bar)
{
    return (DREAMS[h->dream].bars[h->minor & 1][bar & 3] + h->key) % 12;
}

static const char *const SOUNDS[HAMMY_NSOUNDS] = {"music box", "dream pulse", "e-piano"};

/* the effects FX steps through. feedback, wet: the echo (Q15); wobble: how far the tape drifts; chorus: two
 * slowly moving copies of the notes, one a side */
static const struct {
    const char *name;
    int16_t feedback, wet;
    uint8_t wobble, chorus;
} FX[HAMMY_NFX] = {
    {"soft echo", 11500, 10000, 1, 0},
    {"dream echo", 19500, 16000, 1, 0},
    {"chorus", 7000, 6000, 1, 1},
    {"wobbly tape", 11500, 10000, 5, 0},
    {"no effect", 0, 0, 0, 0},
};

/* whole settings at once, on the PRESETS knob; HOME goes back to the first */
static const struct {
    const char *name;
    uint8_t dream, tempo, sound, look, fx, blanket, beat_level, comp_level;
} PRESETS[HAMMY_NPRESETS] = {
    {"nap time", 0, 74, 0, 0, 0, 6, 7, 7},        /* lullaby, music box, classic, soft echo */
    {"midnight bluez", 1, 68, 2, 3, 1, 4, 7, 7},    /* bluez, e-piano, midnight, dream echo */
    {"bubble bath", 2, 82, 1, 2, 2, 8, 6, 7},       /* moonlight, dream pulse, bubblegum, chorus */
    {"tucked in", 3, 66, 0, 1, 3, 3, 5, 6},         /* stardust, music box, plush, wobbly tape */
    {"star gazing", 0, 70, 0, 3, 1, 7, 1, 4},       /* lullaby far away: hardly any drums, a quiet band */
};

static const char *const CHARACTERS[HAMMY_NCHARACTERS] = {"hamster", "chicken", "bunny", "kitty"};
const char *hammy_character_name(int c) { return CHARACTERS[(unsigned)c % HAMMY_NCHARACTERS]; }
const char *hammy_fx_name(int f) { return FX[(unsigned)f % HAMMY_NFX].name; }
const char *hammy_preset_name(int p) { return PRESETS[(unsigned)p % HAMMY_NPRESETS].name; }

const char *hammy_chord_name(const hammy_t *h, int root)
{
    static char name[4][12];        /* a few at once: a caller may print two in one line */
    static unsigned at;
    char *n = name[at++ & 3];
    root = (root % 12 + 12) % 12;
    snprintf(n, sizeof name[0], "%s%s", ROOTS[root], chord_of(h, root)->sfx);
    return n;
}

const char *hammy_key_name(const hammy_t *h)
{
    static char name[2][12];
    static unsigned at;
    char *n = name[at++ & 1];
    snprintf(n, sizeof name[0], "%s %s", ROOTS[h->key % 12], h->minor ? "minor" : "major");
    return n;
}
const char *hammy_dream_name(int d) { return DREAMS[(unsigned)d % HAMMY_NDREAMS].name; }
const char *hammy_sound_name(int s) { return SOUNDS[(unsigned)s % HAMMY_NSOUNDS]; }

int hammy_snap(const hammy_t *h, int note)
{
    static const int8_t TRY[5] = {0, -1, 1, -2, 2};
    uint16_t mask = mask_of(h, h->chord);
    for (int i = 0; i < 5; i++) {
        int n = note + TRY[i];
        if (mask & PC((n + 120) % 12))
            return n;
    }
    return note;
}

/* ---- voices ---------------------------------------------------------------------------------------------------- */
#define TICK 16                                             /* samples per control tick */
#define MS(ms) ((int32_t)((ms) * (HAMMY_RATE / 100) / 10))  /* milliseconds as samples */
/* envelope rates per control tick (2756.25 a second); the floats fold away at compile time */
#define ATK(ms) ((uint16_t)(32767.0 / ((ms) * 2.75625)))
#define TAU(ms) ((uint16_t)(65536.0 - 65536.0 * 1000.0 / ((ms) * 2756.25)))
#define HZ(f) ((uint32_t)((f) * 97391.548))                 /* phase increment per sample */

enum { VS_FREE, VS_WAIT, VS_ATTACK, VS_DECAY, VS_RELEASE };
enum { W_SINE, W_TRI, W_PULSE, W_BELL, W_EP, W_COUNT };

static const struct {
    uint16_t attack, decay, release;
    int32_t sustain, bright;
    uint8_t echo;
} WAVES[W_COUNT] = {
    [W_SINE] = {ATK(8), TAU(1500), TAU(300), 9000, 0, 0},     /* a chord's root */
    [W_TRI] = {ATK(6), TAU(500), TAU(90), 19000, 0, 0},       /* the bass */
    [W_PULSE] = {ATK(12), TAU(500), TAU(180), 14000, 0, 1},   /* a game console's lead */
    [W_BELL] = {ATK(2), TAU(900), TAU(500), 0, 0, 1},         /* a music box */
    [W_EP] = {ATK(3), TAU(1400), TAU(350), 4000, 8000, 1},    /* an electric piano: two-operator FM */
};

/* phase increments of MIDI notes 120..131; lower notes shift right */
static const uint32_t TOP_OCTAVE[12] = {815363807u, 863847862u, 915214929u, 969636441u, 1027294024u, 1088380105u,
                                        1153098554u, 1221665363u, 1294309365u, 1371273005u, 1452813141u, 1539201906u};

static uint32_t note_inc(int note)
{
    if (note < 0) note = 0;
    if (note > 131) note = 131;
    return TOP_OCTAVE[note % 12] >> (10 - note / 12);
}

static uint32_t rnd(hammy_t *h)
{
    h->rng = h->rng * 1664525u + 1013904223u;
    return h->rng >> 8;
}

static hammy_voice_t *voice_new(hammy_t *h)
{
    hammy_voice_t *best = &h->voices[0];
    int32_t best_score = 0x7FFFFFFF;
    for (int i = 0; i < HAMMY_VOICES; i++) {
        hammy_voice_t *v = &h->voices[i];
        if (v->state == VS_FREE)
            return v;
        /* else steal the quietest, a releasing one first */
        int32_t score = v->env + (v->state == VS_RELEASE ? 0 : 40000) + (v->state == VS_WAIT ? 40000 : 0);
        if (score < best_score) {
            best_score = score;
            best = v;
        }
    }
    return best;
}

/* gate: samples until the note lets go by itself, 0: when its key does */
static void note_on(hammy_t *h, int owner, int note, int wave, int level, int32_t wait, int32_t gate, int pan)
{
    hammy_voice_t *v = voice_new(h);
    memset(v, 0, sizeof(*v));
    v->inc = v->einc = note_inc(note);
    v->note = (uint8_t)note;
    v->wave = (uint8_t)wave;
    v->level = level;
    v->wait = wait;
    v->gate = gate;
    v->attack = WAVES[wave].attack;
    v->decay = WAVES[wave].decay;
    v->release = WAVES[wave].release;
    v->sustain = WAVES[wave].sustain;
    v->bright = WAVES[wave].bright;
    v->echo = WAVES[wave].echo;
    v->pan = (int8_t)(pan < -8 ? -8 : pan > 8 ? 8 : pan);
    v->owner = (int16_t)owner;
    v->state = wait > 0 ? VS_WAIT : VS_ATTACK;
}

static void owner_off(hammy_t *h, int owner)
{
    for (int i = 0; i < HAMMY_VOICES; i++) {
        hammy_voice_t *v = &h->voices[i];
        if (v->owner == owner && v->gate == 0 && v->state != VS_FREE)
            v->state = v->state == VS_WAIT ? VS_FREE : VS_RELEASE;
    }
}

/* ---- what the keys do ------------------------------------------------------------------------------------------ */
static void toast(hammy_t *h, const char *what, int value)
{
    if (value >= 0)
        snprintf(h->toast, sizeof h->toast, "%s %d", what, value);
    else
        snprintf(h->toast, sizeof h->toast, "%s", what);
    h->toast_ticks = 14;
    h->dirty++;
}

static void float_up(hammy_t *h, int kind, int x, int colour)
{
    hammy_note_t *n = &h->notes[0];
    for (int i = 0; i < HAMMY_NOTES; i++) {
        if (h->notes[i].kind == 0) {
            n = &h->notes[i];
            break;
        }
        if (h->notes[i].age > n->age)
            n = &h->notes[i];
    }
    n->kind = (int8_t)kind;
    n->colour = (uint8_t)colour;
    n->x = (int16_t)x;
    n->y = 44;
    n->age = 0;
}

static int vel_level(int vel, int level)    /* a gentle keyboard: soft playing is not much quieter */
{
    if (vel <= 0 || vel > 127)
        vel = 90;
    return level * (140 + vel) / 267;
}

/* slot 0..11: the chord key's place (F3 = 0), so the chord sits where the key is */
static void play_chord(hammy_t *h, int owner, int slot, int vel)
{
    int root = HAMMY_KEY0_NOTE + slot;
    const chord_t *c = chord_of(h, root % 12);
    h->chord = root % 12;
    h->lead_bars = 2;
    note_on(h, owner, root - 12, W_SINE, vel_level(vel, 6500), 0, 0, 0);
    for (int i = 0; i < 4; i++) {
        int n = root + c->iv[i];
        if (n > 76)
            n -= 12;
        note_on(h, owner, n, W_EP, vel_level(vel, 7000), MS(28) * (i + 1), 0, -3 + 2 * i);
    }
    h->twitch = 3;
    float_up(h, 2, 22 + slot * 2, slot % 3);
    h->dirty++;
}

static void play_note(hammy_t *h, int owner, int note, int vel)
{
    static const uint8_t WAVE[HAMMY_NSOUNDS] = {W_BELL, W_PULSE, W_EP};
    static const int16_t LEVEL[HAMMY_NSOUNDS] = {12000, 6500, 11000};
    int n = hammy_snap(h, note);
    note_on(h, owner, n, WAVE[h->sound], vel_level(vel, LEVEL[h->sound]), 0, 0, (n - 72) / 3);
    int x = 14 + (n - 60) * 3;
    float_up(h, 1, x < 8 ? 8 : x > 108 ? 108 : x, n % 3);
    h->dirty++;
}

/* SEL, then a chord key: that key's note is the new key (SEL again first: major / minor). Whatever chord is
 * sounding moves with it, so the band carries on in the new key */
static void band_hush(hammy_t *h);
#define KEY_PICK_TICKS 40           /* animation ticks the choice stays open: 5 s */

static void set_key(hammy_t *h, int key, int minor, int done)
{
    h->chord = (h->chord - h->key + key + 12) % 12;
    h->key = key;
    h->minor = minor;
    h->key_pick = done ? 0 : KEY_PICK_TICKS;
    band_hush(h);                   /* the old key's notes stop ringing */
    toast(h, hammy_key_name(h), -1);
}

void hammy_key(hammy_t *h, int k, int down, int vel)
{
    if (k < 0 || k >= HAMMY_NKEYS)
        return;
    uint32_t bit = 1u << k;
    if (down) {
        if (h->keys & bit)
            return;
        h->keys |= bit;
        if (k < HAMMY_CHORD_KEYS && h->key_pick)
            set_key(h, (HAMMY_KEY0_NOTE + k) % 12, h->minor, 1);
        else if (k < HAMMY_CHORD_KEYS)
            play_chord(h, k, k, vel);
        else
            play_note(h, k, HAMMY_KEY0_NOTE + k + 12 * h->octave, vel);
    } else if (h->keys & bit) {
        h->keys &= ~bit;
        owner_off(h, k);
        h->dirty++;
    }
}

void hammy_midi(hammy_t *h, const uint8_t *m, int n)
{
    if (n < 3)
        return;
    int st = m[0] & 0xF0, note = m[1] & 0x7F;
    if (st == 0x90 && m[2] > 0) {
        owner_off(h, 100 + note);
        if (note < 60)
            play_chord(h, 100 + note, (note - HAMMY_KEY0_NOTE + 120) % 12, m[2]);
        else
            play_note(h, 100 + note, note, m[2]);
    } else if (st == 0x80 || st == 0x90) {
        owner_off(h, 100 + note);
    }
}

static void band_hush(hammy_t *h)
{
    for (int i = 0; i < HAMMY_VOICES; i++)
        if (h->voices[i].owner < 0 && h->voices[i].state != VS_FREE)
            h->voices[i].state = h->voices[i].state == VS_WAIT ? VS_FREE : VS_RELEASE;
}

static void preset(hammy_t *h, int p)
{
    h->preset = p;
    h->tempo = PRESETS[p].tempo;
    h->beat_level = PRESETS[p].beat_level;
    h->comp_level = PRESETS[p].comp_level;
    h->blanket = PRESETS[p].blanket;
    h->dream = PRESETS[p].dream;
    h->sound = PRESETS[p].sound;
    h->look = PRESETS[p].look;
    h->fx = PRESETS[p].fx;
    h->octave = 0;
    h->lead_bars = 0;
}

static void defaults(hammy_t *h) { preset(h, 0); }

void hammy_button(hammy_t *h, int b, int down)
{
    if (!down)
        return;
    switch (b) {
    case HAMMY_BTN_PLAY:
        h->playing = !h->playing;
        if (h->playing) {
            h->step = 15;
            h->step_left = 0;
        } else {
            band_hush(h);
        }
        toast(h, h->playing ? "beat on" : "beat off", -1);
        break;
    case HAMMY_BTN_OCTDN:
    case HAMMY_BTN_OCTUP:
        h->octave += b == HAMMY_BTN_OCTUP ? 1 : -1;
        if (h->octave < -1) h->octave = -1;
        if (h->octave > 1) h->octave = 1;
        toast(h, h->octave < 0 ? "notes low" : h->octave > 0 ? "notes high" : "notes middle", -1);
        break;
    case HAMMY_BTN_ENV:
    case HAMMY_BTN_LFO:
    case HAMMY_BTN_EDIT:
    case HAMMY_BTN_GLO:
        h->character = b - HAMMY_BTN_ENV;
        toast(h, CHARACTERS[h->character], -1);
        break;
    case HAMMY_BTN_SEL:             /* the key: the first press shows it, another changes major / minor */
        if (h->key_pick)
            set_key(h, h->key, !h->minor, 0);
        else {
            h->key_pick = KEY_PICK_TICKS;
            h->dirty++;
        }
        break;
    case HAMMY_BTN_ARP:
        h->look = (h->look + 1) % HAMMY_NLOOKS;
        toast(h, hammy_look_name(h->look), -1);
        break;
    case HAMMY_BTN_FX:
        h->fx = (h->fx + 1) % HAMMY_NFX;
        toast(h, FX[h->fx].name, -1);
        break;
    case HAMMY_BTN_HOME:
        set_key(h, 0, 0, 1);        /* C major again */
        defaults(h);
        toast(h, "sweet dreams", -1);
        break;
    default: break;
    }
}

static int turn(int v, int d, int lo, int hi)
{
    v += d;
    return v < lo ? lo : v > hi ? hi : v;
}

void hammy_enc(hammy_t *h, int e, int d)
{
    if (!d)
        return;
    switch (e) {
    case HAMMY_ENC_K1: h->tempo = turn(h->tempo, d, 40, 100); toast(h, "tempo", h->tempo); break;
    case HAMMY_ENC_K2: h->beat_level = turn(h->beat_level, d, 0, 10); toast(h, "beats", h->beat_level); break;
    case HAMMY_ENC_K3: h->comp_level = turn(h->comp_level, d, 0, 10); toast(h, "keys", h->comp_level); break;
    case HAMMY_ENC_K4: h->blanket = turn(h->blanket, d, 0, 10); toast(h, "blanket", 10 - h->blanket); break;
    case HAMMY_ENC_ALGO:
        h->dream = ((h->dream + d) % HAMMY_NDREAMS + HAMMY_NDREAMS) % HAMMY_NDREAMS;
        h->lead_bars = 0;
        toast(h, DREAMS[h->dream].name, -1);
        break;
    case HAMMY_ENC_PRESETS:
        preset(h, ((h->preset + d) % HAMMY_NPRESETS + HAMMY_NPRESETS) % HAMMY_NPRESETS);
        toast(h, PRESETS[h->preset].name, -1);
        break;
    case HAMMY_ENC_SELECT:
        h->sound = ((h->sound + d) % HAMMY_NSOUNDS + HAMMY_NSOUNDS) % HAMMY_NSOUNDS;
        toast(h, SOUNDS[h->sound], -1);
        break;
    default: break;
    }
}

void hammy_master(hammy_t *h, int adc)
{
    if (adc < 0) adc = 0;
    if (adc > 1023) adc = 1023;
    h->volume = adc * 32;
}

void hammy_init(hammy_t *h)
{
    memset(h, 0, sizeof(*h));
    defaults(h);            /* (the beat is off until PLAY) */
    h->volume = 26000;
    h->rng = 0x48414D59u;   /* "HAMY": the band plays the same every time */
    h->chord = dream_chord(h, 0);
    h->step = 15;
    h->bar = -1;
    h->anim_left = HAMMY_RATE / 8;
    h->dirty = 1;
}

/* ---- the band: sixteen swung steps a bar ------------------------------------------------------------------------ */
static const uint8_t KICK[16] = {100, 0, 0, 0, 0, 0, 0, 45, 0, 0, 90, 0, 0, 0, 0, 0};
static const uint8_t SNARE[16] = {0, 0, 0, 0, 90, 0, 0, 0, 0, 0, 0, 0, 95, 0, 0, 30};
static const uint8_t HAT[16] = {55, 0, 35, 0, 55, 0, 35, 25, 55, 0, 35, 0, 55, 0, 40, 0};
/* the music box: which chord note (0..3) on each step, -1 rest; two bars that take turns */
static const int8_t BOX[2][16] = {
    {0, -1, 2, -1, 1, -1, 3, -1, 2, -1, -1, -1, 1, -1, -1, -1},
    {3, -1, 2, -1, -1, -1, 1, -1, 0, -1, 1, -1, 2, -1, -1, -1},
};

static int32_t beat_samples(const hammy_t *h) { return HAMMY_RATE * 60 / h->tempo; }

static int32_t step_samples(const hammy_t *h, int step)
{
    int32_t eighth = beat_samples(h) / 2;
    int32_t first = eighth * 57 / 100;      /* swing */
    return step & 1 ? eighth - first : first;
}

/* With the band stopped: a chord that would follow this one well. In the dream's loop, the loop's next chord.
 * Outside it, the way back in: the loop chord a fifth below (as V goes to I), else a semitone below (the same pull,
 * from the other side), else a tone or a semitone above; failing all of those, the loop's first chord. */
static int suggest(const hammy_t *h, int chord)
{
    static const int8_t WAY[4] = {5, 11, 2, 1};
    for (int i = 0; i < 4; i++)
        if (dream_chord(h, i) == chord)
            return dream_chord(h, i + 1);
    for (int w = 0; w < 4; w++)
        for (int i = 0; i < 4; i++)
            if (dream_chord(h, i) == (chord + WAY[w]) % 12)
                return dream_chord(h, i);
    return dream_chord(h, 0);
}

int hammy_next_blink(const hammy_t *h)
{
    return h->playing ? h->step / 4 & 1 : h->anim / 4 & 1;     /* with the beat; stopped, once a second */
}

int hammy_play_light(const hammy_t *h) { return h->playing || !(h->anim / 8 & 1); }     /* a second lit, a second dim */

int hammy_next_chord(const hammy_t *h)
{
    int led = h->keys & ((1u << HAMMY_CHORD_KEYS) - 1) ? h->lead_bars : h->lead_bars - 1;   /* as band_step will */
    if (h->key_pick)
        return -1;                  /* (the chord keys show the key just now) */
    if (!h->playing) {
        int to = suggest(h, h->chord);
        return to == h->chord ? -1 : to;
    }
    if (led > 0)
        return -1;
    int next = dream_chord(h, h->bar + 1);
    return next == h->chord ? -1 : next;
}

static int humanise(hammy_t *h, int v) { return v * (90 + (int)(rnd(h) % 21)) / 100; }

static void band_step(hammy_t *h)
{
    h->step = (h->step + 1) & 15;
    int s = h->step;
    if (s == 0) {
        h->bar++;
        if (!(h->keys & ((1u << HAMMY_CHORD_KEYS) - 1)) && h->lead_bars > 0)
            h->lead_bars--;
        if (h->lead_bars == 0)
            h->chord = dream_chord(h, h->bar);
    }
    if ((s & 3) == 0)
        h->dirty++;
    int bl = h->beat_level, cl = h->comp_level;
    const chord_t *c = chord_of(h, h->chord);
    int32_t st = step_samples(h, 0) + step_samples(h, 1);   /* two steps */

    if (bl && (KICK[s] || (s == 14 && (h->bar & 3) == 3))) {
        h->kick.env = humanise(h, (KICK[s] ? KICK[s] : 60) * 8 * bl);
        h->kick.pitch = 32767;
        h->kick.phase = 0;
    }
    if (bl && SNARE[s])
        h->snare_env = humanise(h, SNARE[s] * 5 * bl);
    if (bl && HAT[s])
        h->hat_env = humanise(h, HAT[s] * 2 * bl);

    if (cl == 0)
        return;
    int bass = 36 + h->chord;
    if (bass < 40)
        bass += 12;
    if (s == 0)
        note_on(h, -1, bass, W_TRI, 950 * cl, 0, st * 3, 0);
    else if (s == 10)
        note_on(h, -1, bass + ((h->bar & 1) ? 7 : 0), W_TRI, 800 * cl, 0, st * 3 / 2, 0);
    else if (s == 14 && (h->bar & 3) == 3)
        note_on(h, -1, bass + 12, W_TRI, 650 * cl, 0, st / 2, 0);

    /* the band's own chord, unless you are playing them */
    if (s == 0 && h->lead_bars == 0)
        for (int i = 0; i < 4; i++) {
            int n = 53 + (h->chord + 7) % 12 + c->iv[i];
            if (n > 76)
                n -= 12;
            note_on(h, -1, n, W_EP, 380 * cl, MS(35) * i, st * 6, -3 + 2 * i);
        }

    int box = BOX[h->bar & 1][s];
    if (box >= 0) {
        int n = 60 + h->chord + c->iv[box];
        while (n > 86) n -= 12;
        while (n < 69) n += 12;
        note_on(h, -1, n, W_PULSE, humanise(h, 300 * cl), 0, st / 2, box * 3 - 4);
    }
}

/* ---- sound ----------------------------------------------------------------------------------------------------- */
static inline int32_t psin(int32_t x)    /* x: a cycle as -32768..32767; a parabola pair, close to a sine */
{
    int32_t ax = x < 0 ? -x : x;
    return (x * (32768 - ax)) >> 13;
}

static inline int32_t wrap16(int32_t x) { return ((x + 32768) & 0xFFFF) - 32768; }

/* the blanket: one-pole coefficients (Q12) for 600 Hz .. 9.5 kHz */
static const int16_t BLANKET[11] = {336, 441, 569, 741, 927, 1186, 1500, 1844, 2225, 2628, 3038};

static void control_tick(hammy_t *h, int32_t target[HAMMY_VOICES])
{
    if (h->playing) {
        h->step_left -= TICK;
        while (h->step_left <= 0) {
            band_step(h);
            h->step_left += step_samples(h, h->step);
        }
    }
    h->anim_left -= TICK;
    if (h->anim_left <= 0) {
        h->anim_left += HAMMY_RATE / 8;
        h->anim++;
        if (h->toast_ticks > 0)
            h->toast_ticks--;
        if (h->key_pick > 0)
            h->key_pick--;
        if (h->twitch > 0)
            h->twitch--;
        for (int i = 0; i < HAMMY_NOTES; i++) {
            hammy_note_t *n = &h->notes[i];
            if (!n->kind)
                continue;
            n->y -= 2;
            if (++n->age > 14)
                n->kind = 0;
        }
        h->dirty++;
    }

    /* tape wobble: a slow triangle, about a fifth of a percent */
    h->wow_phase += 1100000u;
    int32_t wx = (int32_t)h->wow_phase >> 16;
    h->wow = ((wx < 0 ? -wx : wx) - 16384) >> 7;    /* -128..127 */

    for (int i = 0; i < HAMMY_VOICES; i++) {
        hammy_voice_t *v = &h->voices[i];
        target[i] = 0;
        switch (v->state) {
        case VS_FREE: continue;
        case VS_WAIT:
            v->wait -= TICK;
            if (v->wait <= 0)
                v->state = VS_ATTACK;
            continue;
        case VS_ATTACK:
            v->env += v->attack;
            if (v->env >= 32767) {
                v->env = 32767;
                v->state = VS_DECAY;
            }
            break;
        case VS_DECAY:
            v->env = v->sustain + (int32_t)(((uint32_t)(v->env - v->sustain) * v->decay) >> 16);
            if (v->sustain == 0 && v->env < 24)
                v->state = VS_FREE;
            break;
        default:
            v->env = (int32_t)(((uint32_t)v->env * v->release) >> 16);
            if (v->env < 24)
                v->state = VS_FREE;
            break;
        }
        if (v->gate > 0 && v->state != VS_RELEASE && v->state != VS_FREE) {
            v->gate -= TICK;
            if (v->gate <= 0) {
                v->gate = -1;
                v->state = VS_RELEASE;
            }
        }
        v->einc = v->inc + (uint32_t)(((int32_t)(v->inc >> 12) * h->wow * FX[h->fx].wobble) >> 4);
        target[i] = (v->env * (v->level >> 1)) >> 14;
    }
    h->kick.env = (int32_t)(((uint32_t)h->kick.env * TAU(160)) >> 16);
    h->kick.pitch = (int32_t)(((uint32_t)h->kick.pitch * TAU(22)) >> 16);
    h->snare_env = (int32_t)(((uint32_t)h->snare_env * TAU(75)) >> 16);
    h->hat_env = (int32_t)(((uint32_t)h->hat_env * TAU(22)) >> 16);
}

static inline int32_t soft_clip(int32_t x)
{
    if (x > 20000) x = 20000 + ((x - 20000) >> 1);
    if (x < -20000) x = -20000 + ((x + 20000) >> 1);
    return x > 32767 ? 32767 : x < -32767 ? -32767 : x;
}

void hammy_audio(hammy_t *h, int16_t *out, int frames)
{
    int32_t target[HAMMY_VOICES];
    /* the targets of a tick cut short by the end of the last call: made again from the envelopes */
    for (int i = 0; i < HAMMY_VOICES; i++) {
        const hammy_voice_t *v = &h->voices[i];
        target[i] = v->state > VS_WAIT ? (v->env * (v->level >> 1)) >> 14 : 0;
    }
    while (frames > 0) {
        if (h->tick_left <= 0) {
            control_tick(h, target);
            h->tick_left = TICK;
        }
        int n = frames < h->tick_left ? frames : h->tick_left;
        h->tick_left -= n;
        frames -= n;
        h->clock += (uint64_t)n;
        if (!out)
            continue;   /* time passes; nobody is listening */

        int32_t a = BLANKET[h->blanket];
        int delay = beat_samples(h) * 3 / 16;    /* in the echo line's samples, four of ours each */
        if (delay > HAMMY_ECHO_N - 1)            /* below 61 bpm the line is too short: half of it, still in time */
            delay /= 2;
        int32_t fx_feedback = FX[h->fx].feedback, fx_wet = FX[h->fx].wet;
        int fx_chorus = FX[h->fx].chorus;
        uint32_t kick_inc = HZ(48) + (uint32_t)h->kick.pitch * (HZ(120) >> 15);

        for (int f = 0; f < n; f++) {
            int32_t l = 0, r = 0, send = 0;
            for (int i = 0; i < HAMMY_VOICES; i++) {
                hammy_voice_t *v = &h->voices[i];
                if (v->state <= VS_WAIT)
                    continue;
                v->phase += v->einc;
                int32_t x = (int32_t)v->phase >> 16, w;
                switch (v->wave) {
                case W_TRI: w = (x < 0 ? -x : x) * 2 - 32768; break;
                case W_PULSE: w = x < -16384 ? 24576 : -8192; break;
                case W_BELL: w = (psin(x) * 3 + ((psin(wrap16(x * 3)) * v->env) >> 15)) >> 2; break;
                case W_EP: w = psin(wrap16(x + ((psin(x) * ((v->env * v->bright) >> 15)) >> 15))); break;
                default: w = psin(x); break;
                }
                v->amp += (target[i] - v->amp) >> 5;
                int32_t s = (w * v->amp) >> 15;
                l += (s * (8 - v->pan)) >> 4;
                r += (s * (8 + v->pan)) >> 4;
                if (v->echo)
                    send += s;
            }

            /* drums: a sine that falls, and noise through small filters */
            h->kick.phase += kick_inc;
            int32_t drums = (psin((int32_t)h->kick.phase >> 16) * h->kick.env) >> 15;
            int32_t nz = (int32_t)(rnd(h) & 0xFFFF) - 32768;
            h->sn_lp1 += (nz - h->sn_lp1) >> 2;
            h->sn_lp2 += (h->sn_lp1 - h->sn_lp2) >> 5;
            drums += (((h->sn_lp1 - h->sn_lp2) >> 1) * h->snare_env) >> 14;
            h->hat_lp += (nz - h->hat_lp) >> 1;
            drums += (((nz - h->hat_lp) >> 1) * h->hat_env) >> 15;
            l += drums;
            r += drums;

            /* echo: three quarters of a beat (three eighths below 61 bpm), each repeat duller. The line runs at a quarter of the sample rate
             * (16 KB instead of 64, to fit the FM-1's RAM): what goes in is smoothed and averaged over four samples,
             * what comes out is drawn as straight lines between its samples */
            h->echo_in += ((send >> 1) - h->echo_in) >> 1;
            h->echo_acc += h->echo_in;
            if (++h->echo_phase == 4) {
                int32_t back = h->echo[(h->echo_w - delay) & (HAMMY_ECHO_N - 1)];
                h->echo_lp += (back - h->echo_lp) >> 1;
                int32_t e = (h->echo_acc >> 2) + ((h->echo_lp * fx_feedback) >> 15);
                h->echo[h->echo_w] = (int16_t)(e > 32767 ? 32767 : e < -32767 ? -32767 : e);
                h->echo_w = (h->echo_w + 1) & (HAMMY_ECHO_N - 1);
                h->echo_prev = h->echo_cur;
                h->echo_cur = back;
                h->echo_acc = 0;
                h->echo_phase = 0;
            }
            int32_t d = h->echo_prev + (((h->echo_cur - h->echo_prev) * h->echo_phase) >> 2);
            l += (d * fx_wet) >> 15;
            r += (d * fx_wet) >> 15;

            /* chorus: the notes again from 9 to 16 ms ago, the two sides drifting opposite ways */
            int32_t cs = send >> 1;
            h->chorus[h->chorus_w] = (int16_t)(cs > 32767 ? 32767 : cs < -32767 ? -32767 : cs);
            if (fx_chorus) {
                h->chorus_phase += HZ(0.4);
                int32_t cx = (int32_t)h->chorus_phase >> 16;
                int32_t tri = cx < 0 ? -cx : cx;                         /* 0..32768 */
                for (int side = 0; side < 2; side++) {
                    int32_t pos = (400 << 8) + (((side ? 32768 - tri : tri) * 300) >> 7);   /* samples, Q8 */
                    int i0 = (h->chorus_w - (pos >> 8)) & (HAMMY_CHORUS_N - 1);
                    int32_t s0 = h->chorus[i0], s1 = h->chorus[(i0 - 1) & (HAMMY_CHORUS_N - 1)];
                    int32_t tap = ((s0 + (((s1 - s0) * (pos & 255)) >> 8)) * 5) >> 3;
                    if (side) r += tap;
                    else l += tap;
                }
            }
            h->chorus_w = (h->chorus_w + 1) & (HAMMY_CHORUS_N - 1);

            /* the blanket */
            l = l > 100000 ? 100000 : l < -100000 ? -100000 : l;
            r = r > 100000 ? 100000 : r < -100000 ? -100000 : r;
            h->lp[0] += ((l - h->lp[0]) * a) >> 12;
            h->lp[1] += ((h->lp[0] - h->lp[1]) * a) >> 12;
            h->lp[2] += ((r - h->lp[2]) * a) >> 12;
            h->lp[3] += ((h->lp[2] - h->lp[3]) * a) >> 12;
            l = h->lp[1];
            r = h->lp[3];

            l = (l * 7) >> 2;
            r = (r * 7) >> 2;

            out[0] = (int16_t)((soft_clip(l) * h->volume) >> 15);
            out[1] = (int16_t)((soft_clip(r) * h->volume) >> 15);
            out += 2;
        }
    }
}

/* ---- key lights ------------------------------------------------------------------------------------------------- */
void hammy_leds(const hammy_t *h, uint8_t level[HAMMY_NKEYS])
{
    uint16_t mask = mask_of(h, h->chord);
    int next = hammy_next_chord(h);
    for (int k = 0; k < HAMMY_NKEYS; k++) {
        int pc = (HAMMY_KEY0_NOTE + k) % 12;
        if (h->keys & (1u << k))
            level[k] = 255;
        else if (k < HAMMY_CHORD_KEYS && h->key_pick)   /* choosing the key: its note lit, nothing else */
            level[k] = pc == h->key ? 200 : 0;
        else if (k < HAMMY_CHORD_KEYS)   /* dark, but the chord sounding now (lit) and the one coming next (blinks) */
            level[k] = pc == h->chord ? 200 : pc == next && hammy_next_blink(h) ? 110 : 0;
        else
            level[k] = pc == h->chord ? 200 : mask & PC(pc) ? 110 : 0;   /* the notes to play: the chord's, dimmer, its root bright */
    }
}
