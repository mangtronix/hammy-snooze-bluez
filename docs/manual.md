# Hammy Snooze Bluez: manual

A gentle lofi lullaby keyboard for the M-VAVE FM-1. A hamster (or a chicken, a
bunny or a kitty) sleeps on a pink screen while a soft band plays; the low
keys play jazz chords and the high keys play notes that always fit. It is
firmware for the FM-1, and the same code plays in a browser.

![The first preset, nap time](img/asleep.png) ![Playing: notes and hearts float up](img/playing.png) ![The midnight bluez preset](img/preset-midnight-bluez.png)

It starts quiet, with the PLAY button slowly pulsing green: press PLAY to
start the band. Hold one of the low twelve keys for a chord, and play the high
keys over it.

## Controls

The second column is the computer keyboard, in the browser.

| FM-1 | Computer | What it does |
|---|---|---|
| Low 12 keys (F3 to E4) | `z s x d c f v b h n j m` | A jazz chord on that root, gently strummed |
| High 15 keys (F4 to G5) | `q 2 w 3 e 4 r t 6 y 7 u i 9 o` | A note, moved by up to two semitones to fit the chord |
| PRESETS knob | | Preset: everything at once |
| ALGORITHM knob | | Dream: the band's four-bar chord loop |
| SELECT knob | Up / Down | Sound of the note keys: music box, dream pulse, e-piano |
| KNOB1 | | Tempo, 40 to 100 beats a minute, one at a time |
| KNOB2 | | Beats: the drums' level, 0 to 10 |
| KNOB3 | | Keys: the accompaniment's level (bass, electric piano, twinkle), 0 to 10 |
| KNOB4 | | Blanket: how muffled everything is, 0 to 10 |
| ENV, LFO, EDIT, GLO | | Who is asleep: hamster, chicken, bunny, kitty |
| SEL | K | The key: shows it; SEL again changes major / minor; a chord key then sets it |
| ARP | | Next look for the screen |
| FX | | Next effect |
| PLAY | Space | Band on / off. The button pulses green while it is off, and stays green while it plays |
| OCT- / OCT+ | `-` `=` | Note keys an octave down / up |
| HOME | Esc | Back to the first preset and C major |
| MASTER | | Volume |

In the browser, drag a knob up or down, or use the scroll wheel. Shift-click
or right-click holds a key or button down until you click it again. The
computer keyboard works once you have clicked the panel, and is laid out like
a piano in two rows: `z` to `m` with the black keys above them, then `q` to `o`.

A MIDI keyboard on the FM-1's TRS MIDI input plays too: notes below middle C
choose chords, the rest play notes.

## Chords

Each of the low twelve keys plays the chord whose root is that key. In C
major, where it starts, the white keys are the chords of the key and the
black keys are the blue ones, from outside it. The table is for C major; see
Key for the others.

| Key | Computer | Chord | Key | Computer | Chord |
|---|---|---|---|---|---|
| F | `z` | Fmaj9 | F# | `s` | F#m7b5 |
| G | `x` | G13 | G# | `d` | Abmaj7 |
| A | `c` | Am9 | A# | `f` | Bb9 |
| B | `v` | Bm7b5 | C# | `h` | Db9 |
| C | `b` | Cmaj9 | D# | `j` | Ebmaj7 |
| D | `n` | Dm9 | | | |
| E | `m` | Em7 | | | |

When you play a chord the band follows you: the bass and the note keys move to
your chord, and the band stops playing its own chords so yours are the only
ones. It keeps following to the end of the next bar after your last chord,
then goes back to its own loop.

**What comes next.** When the band is about to change chord by itself, the
coming chord shows small beside the current one (`Cmaj9 >Am9`) and pulses
lightly with the beat, and that chord's key light blinks, dimmer than the lit ones. It hides
while the band is following you.

With the band stopped, the same place suggests a chord to play next, blinking
once a second. After a chord of the dream's loop it is the loop's next chord.
After any other chord it is the way back into the loop: the loop chord a fifth
below the one you played (as G goes to C), else the one a semitone below, else
a tone or a semitone above, else the loop's first chord. In C major's lullaby
(Cmaj9 Am9 Dm9 G13): Em7 suggests Am9, Bb9 suggests Am9, Fmaj9 suggests G13,
F#m7b5 suggests G13.

**Key lights.** The chord keys are dark except the chord sounding now, which
is lit, and the one coming next, which blinks. In the note keys, the lit
keys are the notes that belong to the chord (its root bright, the others
dimmer) and play as they are; an unlit key plays the nearest note that fits.

## Key

Everything starts in C major. To change the key:

1. Press SEL. The screen shows the key in place of the chord, and the chord
   keys go dark except the key's own note.
2. To change between major and minor, press SEL again.
3. Press one of the low twelve keys: its note is the new key.

The band carries on in the new key, and every chord key now plays that key's
chord on its note (in A minor the A key is Am9 and the F key is Fmaj7). If no
chord key is pressed the choice closes after five seconds; a change to major
or minor made with SEL is kept. HOME goes back to C major. The key is not
remembered after power-off.

In a minor key the chords are, on C: Cm9, Dbmaj7, Dm7b5, Ebmaj9, Em7b5, Fm9,
F#m7b5, G7b9, Abmaj7, Am7b5, Bb9, Bdim7.

![Choosing the key](img/key.png)

## Dreams

The ALGORITHM knob chooses the loop of four chords, one a bar, that the band
plays when nobody is choosing chords.

| Dream | Bar 1 | Bar 2 | Bar 3 | Bar 4 |
|---|---|---|---|---|
| lullaby | Cmaj9 | Am9 | Dm9 | G13 |
| bluez | Cmaj9 | Bb9 | Abmaj7 | G13 |
| moonlight | Fmaj9 | Em7 | Dm9 | Cmaj9 |
| stardust | Dm9 | Db9 | Cmaj9 | Am9 |

Those are the loops in C major; another key moves them. In a minor key the
loops are, on C: lullaby Cm9 Abmaj7 Fm9 G7b9; bluez Cm9 Bb9 Abmaj7 G7b9;
moonlight Fm9 Bb9 Ebmaj9 Cm9; stardust Dm7b5 G7b9 Cm9 Abmaj7.

## Looks

The ARP button steps through four looks of the same scene.

![classic](img/look-0-classic.png) ![plush](img/look-1-plush.png) ![bubblegum](img/look-2-bubblegum.png) ![midnight](img/look-3-midnight.png)

## Characters

ENV, LFO, EDIT and GLO choose who is asleep. Each keeps its own fur in every
look except bubblegum, where everyone is white. A preset does not change the
character. The character and the look are remembered from one start to the
next (in the FM-1's flash, or in your browser).

![hamster (ENV)](img/hamster-plush.png) ![chicken (LFO)](img/chicken-plush.png) ![bunny (EDIT)](img/bunny-plush.png) ![kitty (GLO)](img/kitty-plush.png)

## Effects

The FX button steps through five effects.

| Effect | What it does |
|---|---|
| soft echo | The notes come back three quarters of a beat later, each repeat duller |
| dream echo | The same echo with louder repeats that last longer |
| chorus | Two slowly drifting copies of the notes, one on each side, with a light echo |
| wobbly tape | Soft echo, with the pitch drifting five times as far as usual |
| no effect | No echo, no chorus, no drift |

## Presets

The PRESETS knob changes everything at once and goes round. Turn any other
control afterwards to adjust from there.

| Preset | Dream | Tempo | Note sound | Look | Effect | Beats | Keys | Blanket |
|---|---|---|---|---|---|---|---|---|
| nap time | lullaby | 74 | music box | classic | soft echo | 7 | 7 | 4 |
| midnight bluez | bluez | 68 | e-piano | midnight | dream echo | 7 | 7 | 6 |
| bubble bath | moonlight | 82 | dream pulse | bubblegum | chorus | 6 | 7 | 2 |
| tucked in | stardust | 66 | music box | plush | wobbly tape | 5 | 6 | 7 |
| star gazing | lullaby | 70 | music box | midnight | dream echo | 1 | 4 | 3 |
