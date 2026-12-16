# Credits and licences

Hammy Snooze Bluez is by Michael Ang, written with Claude (Anthropic). Its own
code, pictures and sounds are under the Mozilla Public License 2.0 (`LICENSE`).
The pictures are drawn and the sounds are made by the code: there are no
samples.

| Part | By | Licence |
|---|---|---|
| [fm1-base](https://github.com/charlesvestal/fm1-base), the platform, simulator and browser page (`base/`, commit `317cb86`, unchanged; the website restyles its page) | Charles Vestal, with code by Leo Kuroshita and Chris Farrell | MPL-2.0 |
| [felucca-bsp](https://github.com/hugelton/felucca-bsp), the FM-1's hardware support (`base/bsp/`, commit `5b0879b`, unchanged) | Leo Kuroshita, Hügelton Instruments, and contributors | MPL-2.0 |
| [Terminus](https://terminus-font.sourceforge.net/), the words on the screen (`fonts/terminus/`) | Dimitar Toshkov Zhekov | SIL OFL 1.1 |
| [Barlow Semi Condensed](https://github.com/jpt/barlow), the website's font and fm1-base's | The Barlow Project Authors | SIL OFL 1.1 |
| [Emscripten](https://emscripten.org/)'s runtime and musl, in the website's `app.wasm` | The Emscripten authors; Rich Felker and others | MIT |

[RemoteFM1](https://github.com/Quixotic7/RemoteFM1) by Quixotic7 (host library GPL-3.0, protocol MPL-2.0) is
not in this repository. `make mac` downloads it and builds it into the Mac
version, so a copy of that program falls under the GPL-3.0.

The source of everything in the website and the firmware is in
<https://github.com/mangtronix/hammy-snooze-bluez> and its submodules.

M-VAVE and FM-1 are names of their owners. Hammy is not made or endorsed by
M-VAVE.
