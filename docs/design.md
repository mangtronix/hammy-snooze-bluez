# How Hammy is made

## Goals

- Sound like a sleepy video game: low-key jazz chords over a lofi beat, a
  lullaby rather than a performance.
- A gentle keyboard: nothing a beginner plays should sound wrong, and it
  should already sound good with no hands on it.
- Pink and cute, with the hamster as the whole screen.

## Parts

| Part | Where | What it is |
|---|---|---|
| Core | `hammy/src/hammy.c`, `hammy/include/hammy/hammy.h` | Keys, harmony, the band, the sound. Plain C99, no hardware, integers only |
| Screen | `hammy/src/draw.c`, `hammy/src/gfx.c` | The picture and the words, as a 240x240 frame |
| Firmware | `app/` | The core on fm1-base: the FM-1, the simulator and the browser |
| Mac version | `mac/` | A window, or an FM-1 running RemoteFM1 as the panel |
| Website | `app/page/`, `tools/site.py` | The pink FM-1, the diagram of the controls and the credits, put on fm1-base's browser page |
| Checks | `hammy/tests/test_hammy.c`, `app/tests/basic.txt` | Run by `make test`; the first, given a folder, also writes the screens and 30 s of music |

A host feeds the core panel events (`hammy_key`, `hammy_button`, `hammy_enc`,
`hammy_master`, `hammy_midi`) and asks it for the screen (`hammy_draw`), the key lights (`hammy_leds`) and sound
(`hammy_audio`). The sound call is the only clock: the beat and the animation
advance by the samples asked for, so the same playing always gives the same
sound, whatever the block size.

## Harmony

- There are twelve chords, one for each root, for a major key and twelve for a
  minor one, moved to the key that is chosen. Each has four
  notes above its root, which the chord keys and the band play, and a set of
  notes the note keys may play over it.
- A chord key plays the root an octave down and the four notes above the key,
  each 28 ms after the last, as a soft roll.
- A note key looks for a note that fits: the key itself, then one semitone
  down, one up, two down, two up.
- Playing a chord sets a counter to two. It counts down at each bar line while
  no chord key is held; at zero the band takes its dream's chord for that bar.

## The band

A bar is sixteen steps, swung: the first of each pair takes 57 % of the
eighth note.

| Voice | What it plays |
|---|---|
| Kick | Steps 1, 8 (quiet) and 11; a pickup before every fourth bar ends |
| Snare | Beats 2 and 4, with a ghost note at the end of the bar |
| Hat | Eighth notes, with one extra ghost |
| Bass | The root on beat 1, the root or fifth later in the bar, an octave pickup every fourth bar |
| Electric piano | The chord on beat 1, only while the band leads |
| Twinkle | A two-bar pattern of the chord's notes, high and quiet |

Every level is varied by up to 10 % so the band does not sound like a machine.
K2 scales the three drums; K3 scales the bass, the electric piano and the
twinkle.

## Sound

- **Voices.** 32 voices, each one oscillator with an envelope: a near-sine
  (chord roots), a triangle (bass), a 25 % pulse (the twinkle and the dream
  pulse sound), a bell with a third harmonic that fades (music box),
  and a two-operator FM electric piano whose brightness follows its envelope.
- **Envelopes** run every 16 samples; each voice's level is smoothed sample by
  sample, so nothing clicks.
- **Drums** are a falling sine (kick) and noise through small filters (snare,
  hat).
- **Tape drift.** Every pitch follows a slow triangle wave, about 0.2 % each
  way; wobbly tape makes it 1 %.
- **Echo.** One delay line, three quarters of a beat long (three eighths
  below 61 beats a minute, where the line is too short for more), fed by the notes
  only (not the drums or the bass), with a filter in its feedback. The line
  runs at a quarter of the sample rate, so that it is
  16 KB and not 64: what goes in is smoothed and averaged four samples at a
  time, and what comes out is joined by straight lines. The repeats lose
  everything above about 5 kHz, which suits them.
- **Chorus.** Two taps on a short delay, 9 to 16 ms back, moving opposite
  ways, one to each side.
- **Blanket.** Two one-pole low-pass filters a side, from 9.5 kHz at 0 on
  the knob to 600 Hz at 10.
- **Output.** A soft clip from about 60 % of full scale, then MASTER.

All of it is 32-bit integer arithmetic: no floats and no 64-bit multiplies,
which have a known fault on the FM-1's processor.

## Screen

- The picture is drawn on a 120x120 canvas and doubled, so it reads as a game
  sprite; the words (Terminus) and the beat hearts go on top at full size.
- Every sleeper is the same round loaf of ellipses: a body and a head
  outlined together, a tummy, a muzzle, paws. The animals differ in what is
  added: round ears, long ears, pointed ears with whiskers, stripes and a
  tail, or a comb, a beak, wings and orange feet; and in their fur. Ellipses are half a pixel larger than their radii so
  their ends are flat runs, and outlines are the same shape nudged every way,
  so no line breaks or sticks out by one pixel.
- A look is a palette plus a few choices: flat or three-tone shading, plain
  or dotted (ordered dither), polka dots or a sky that fades through dots,
  a blanket or a nightcap.
- Animation runs at 8 frames a second from the sound clock: breathing over
  3.5 s, three z's that drift up and grow, stars that take turns twinkling,
  an ear that twitches on a chord, and notes and hearts that float up from
  what is played.

## Firmware

`app/app.c` is the adapter to fm1-base. The core is single-threaded, so the main loop does everything:
input, the screen, the key lights, and the sound, which is made ahead into a
ring that the audio interrupt only reads (12 ms ahead normally, 58 ms before
a redraw). The screen is drawn whole and only the rows that changed are sent.

The build reports RAM of 64.7 KB out of 96 KB for data, and 144 KB of the
336 KB pool (the screen canvas and the picture's small canvas). With the echo
at full rate the data would not have fitted.

## Checks

`test_hammy` checks that the band plays on both sides without reaching the
limit or drifting off centre, that the same playing gives the same sound in
any block size, that the band follows a chord and returns, that the next
chord is announced and its key blinks, that every note key lands on a lit
note for every chord, that every knob stays in range, that beats and keys are
separate, and that every animal, look, effect and preset works. The firmware
runs a script in fm1-base's simulator: boot, a chord, each control, no gaps in
the sound.

## Not done yet

- **Timing on the FM-1 is not measured.** It runs there and was judged good
  by ear and eye; drawing against sound has no numbers yet.
- **Only the character and the look are kept.** Everything else starts as
  the first preset.
