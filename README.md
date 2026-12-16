# Hammy Snooze Bluez

A lofi lullaby keyboard with a sleeping hamster, for the M-VAVE FM-1 pocket
synthesizer. **[Play it in your browser](https://mangtronix.github.io/hammy-snooze-bluez/)**:
no FM-1 needed.

![A hamster asleep](docs/img/asleep.png) ![Notes and hearts float up while you play](docs/img/playing.png) ![The bunny, in the plush look](docs/img/bunny-plush.png) ![The midnight look](docs/img/preset-midnight-bluez.png)

- The low keys play jazz chords. Hold one and the band follows you.
- The high keys always fit the chord, so nothing sounds wrong.
- A soft band plays underneath, at 40 to 100 beats a minute.
- A hamster, a chicken, a bunny or a kitty sleeps through all of it.

Press PLAY, hold a chord with one hand, and wander over the high keys with the
other. Everything else is in the [manual](docs/manual.md).

## On an FM-1

**[Install the 0.1 beta](https://mangtronix.github.io/hammy-snooze-bluez/install/)**
over USB, from Chrome or Edge on a computer. It replaces the firmware on your
FM-1, and what that firmware saved may be lost. The same page puts M-VAVE's own
firmware back.

Tested on one FM-1, going to and from M-VAVE's V15 and RemoteFM1. Not tested
yet: FM-1s with the older flash chip, and MIDI on the TRS input.

## Build it

```bash
git clone --recursive https://github.com/mangtronix/hammy-snooze-bluez.git
```

| Command | What it does | Needs |
|---|---|---|
| `make venv` | Sets up Python for the builds | Python 3.11 or newer |
| `make test` | Checks the core, then runs the firmware in a simulator | A C compiler |
| `make serve` | Builds the website and serves it at <http://localhost:8017> | [Emscripten](https://emscripten.org/) |
| `make release` | Builds the numbered package for the installer, `app/build/hammy-VERSION.fwsc` | The same as `make firmware` |
| `make firmware` | Builds the FM-1 package, `app/build/hammy.fwsc` | The JieLi toolchain: see [fm1-base](https://github.com/charlesvestal/fm1-base) |
| `make mac` | Plays Hammy in a window on a Mac | SDL2 (`brew install sdl2`) |
| `make mac-device` | The same, with an FM-1 running [RemoteFM1](https://github.com/Quixotic7/RemoteFM1) as the panel | SDL2 |

How it works inside is in [docs/design.md](docs/design.md).

## Licence

[MPL-2.0](LICENSE). You can use it, change it and build on it; if you give out
a changed version of these files, share your changes to them under the same
licence. Hammy is built on fm1-base by Charles Vestal and felucca-bsp by Leo
Kuroshita: see [CREDITS.md](CREDITS.md).

Not made or endorsed by M-VAVE.
