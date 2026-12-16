#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Michael Ang
"""Make Hammy's website (build/site) from fm1-base's browser emulator (app/build/emu, tools/build.py --web): the pink
FM-1, the diagram of the controls, the credits, and the fonts served from the site itself.

Usage: tools/site.py [VERSION: with the installer of app/build/hammy-VERSION.fwsc]
"""
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EMU, PAGE, SITE = ROOT / "app/build/emu", ROOT / "app/page", ROOT / "build/site"
BARLOW = ROOT / "base/assets/fonts"
URL = "https://mangtronix.github.io/hammy-snooze-bluez/"
TITLE = "Hammy Snooze Bluez"
ABOUT = "A lofi lullaby keyboard with a sleeping hamster. Play it here, in the browser."

html = (EMU / "index.html").read_text()


def put(old, new):
    """old, which must be on fm1-base's page exactly once, becomes new"""
    global html
    if html.count(old) != 1:
        sys.exit(f"site.py: {old[:70]!r} is not on the page exactly once: has fm1-base's page changed?")
    html = html.replace(old, new)


# no fonts from Google: fm1-base's own Barlow Semi Condensed, from fonts/ (fonts.css)
html, n = re.subn(r'<link rel="(?:preconnect|stylesheet)" href="https://fonts\.[^>]*>\n', "", html)
if n != 3:
    sys.exit(f"site.py: {n} Google Fonts links on the page, not 3: has fm1-base's page changed?")
put("<title>HAMMY in the browser</title>", f"<title>{TITLE}</title>")
put('content="HAMMY for the M-VAVE FM-1, in the browser: the same code the FM-1 runs."', f'content="{ABOUT}"')
put("<h1>HAMMY</h1>", f"<h1>{TITLE}</h1>\n  <p>A lofi lullaby keyboard</p>")
put("</head>", f"""<meta property="og:title" content="{TITLE}">
<meta property="og:description" content="{ABOUT}">
<meta property="og:image" content="{URL}hammy.png">
<meta property="og:url" content="{URL}">
<link rel="icon" href="hammy.png">
<style>
{(PAGE / "fonts.css").read_text()}{(PAGE / "pink.css").read_text()}</style>
</head>""")
# fm1-base's Screen Reader box stays hidden (its script needs it there): Hammy's firmware tells a reader nothing
put('<details class="speak"', (PAGE / "controls.html").read_text() + '<details class="speak" hidden')
# under the panel only Mute stays: no load figure, shortcuts switch or factory reset (the script needs them there), and
# "On." / "Off." is for screen readers
put('<span id="status" role="status">', '<span id="status" role="status" class="sr">')
put('<label class="keys">', '<label class="keys" hidden>')
put('<span class="cpu" id="cpu">', '<span class="cpu" id="cpu" hidden>')
put('<button id="reset" type="button" aria', '<button id="reset" type="button" hidden aria')
put("if (prefs.shortcuts === false) shortcuts.checked = false;\n", "")
# Hammy's names on the knobs and buttons
put("const knobs = panel.knobs, buttons = panel.buttonsByLabel, keys = panel.keys;\n",
    "const knobs = panel.knobs, buttons = panel.buttonsByLabel, keys = panel.keys;\n" + (PAGE / "labels.js").read_text())
# PLAY lights green, as on the FM-1 (pink.css)
put("function drawLights(b, k, db = 0, dk = 0) {",
    'Object.values(buttons).find((b) => b.bit === BTN.PLAY).g.classList.add("play");\n'
    "function drawLights(b, k, db = 0, dk = 0) {")
# the computer keyboard: two rows of a piano from F, as in mac/main.c (z s x d c ... the chords, q 2 w 3 e ... the notes)
put(""""qwertyui".split("").forEach((c, i) => KEYMAP["Key" + c.toUpperCase()] = { key: WHITE_K[i] });
"asdfghjk".split("").forEach((c, i) => KEYMAP["Key" + c.toUpperCase()] = { key: WHITE_K[8 + i] });
"1234567890".split("").forEach((c, i) => KEYMAP["Digit" + c] = { key: BLACK_K[i] });
KEYMAP.Minus = { key: BLACK_K[10] };
Object.assign(KEYMAP, { KeyP: { btn: BTN.PLAY }, KeyO: { btn: BTN.REC }, Escape: { btn: BTN.HOME }, \
KeyZ: { btn: BTN["OCT-"] }, KeyX: { btn: BTN["OCT+"] } });
""", """[..."zxcvbnmqwertyuio"].forEach((c, i) => KEYMAP["Key" + c.toUpperCase()] = { key: WHITE_K[i] });
[..."sdfhj"].forEach((c, i) => KEYMAP["Key" + c.toUpperCase()] = { key: BLACK_K[i] });
[..."234679"].forEach((c, i) => KEYMAP["Digit" + c] = { key: BLACK_K[5 + i] });
Object.assign(KEYMAP, { Space: { btn: BTN.PLAY }, KeyK: { btn: BTN.SEL }, Escape: { btn: BTN.HOME }, \
Minus: { btn: BTN["OCT-"] }, Equal: { btn: BTN["OCT+"] } });
""")
# a quick click or tap lasts as long as a quick key press (50 ms), or the firmware can miss it
put('    btnHeldBy.set("p" + e.pointerId, b.bit);\n',
    '    btnHeldBy.set("p" + e.pointerId, b.bit);\n    downAt.set("p" + e.pointerId, performance.now());\n')
put('    keyHeldBy.set("p" + e.pointerId, i);\n',
    '    keyHeldBy.set("p" + e.pointerId, i);\n    downAt.set("p" + e.pointerId, performance.now());\n')
put("""  const id = "p" + e.pointerId;
  if (btnHeldBy.delete(id)) syncButtons();
  if (keyHeldBy.delete(id)) syncKeys();
""", """  letGo("p" + e.pointerId);
""")
# Space is PLAY after a click; on a control reached with Tab it presses that control, as everywhere
put('c.hit.addEventListener("pointerdown", () => { c.pointerAt = performance.now(); });',
    'c.hit.addEventListener("pointerdown", () => { c.pointerAt = performance.now(); c.clicked = true; });')
put("""    if ((e.key !== " " && e.key !== "Enter") || e.metaKey || e.ctrlKey || e.altKey) return;
    e.preventDefault(); e.stopPropagation();""", """    if ((e.key !== " " && e.key !== "Enter") || e.metaKey || e.ctrlKey || e.altKey) return;
    if (e.key === " " && c.clicked) return;
    e.preventDefault(); e.stopPropagation();""")
put("""  c.hit.addEventListener("blur", () => {
    let b = false""", """  c.hit.addEventListener("blur", () => {
    c.clicked = false;
    let b = false""")
put("The FM-1's screen. Its text is read out: see Screen Reader, below the panel",
    "The FM-1's screen: who is asleep, the chord now and the one coming next")
foot = (PAGE / "footer.html").read_text()
VERSION = sys.argv[1] if len(sys.argv) > 1 else None
if VERSION:
    foot = foot.replace("running here in your browser.\n", "running here in your browser.\n"
                        '    <a href="install/">Install it on an FM-1</a> (beta) ·\n', 1)
put("</main>\n", "</main>\n" + foot)

shutil.rmtree(SITE, ignore_errors=True)
(SITE / "fonts").mkdir(parents=True)
(SITE / "licenses").mkdir()
(SITE / "index.html").write_text(html)
for f in ("app.js", "app.wasm", "app_worklet.js", "worklet.js"):
    shutil.copyfile(EMU / f, SITE / f)
shutil.copytree(EMU / "parts", SITE / "parts")
shutil.copyfile(ROOT / "docs/img/asleep.png", SITE / "hammy.png")
for w in ("Medium", "SemiBold", "Bold"):
    shutil.copyfile(BARLOW / f"BarlowSemiCondensed-{w}.ttf", SITE / f"fonts/BarlowSemiCondensed-{w}.ttf")
shutil.copyfile(ROOT / "LICENSE", SITE / "licenses/MPL-2.0.txt")
shutil.copyfile(BARLOW / "Barlow-OFL.txt", SITE / "licenses/Barlow-OFL.txt")
shutil.copyfile(ROOT / "fonts/terminus/Terminus-LICENSE.txt", SITE / "licenses/Terminus-OFL.txt")
shutil.copyfile(ROOT / "CREDITS.md", SITE / "licenses/CREDITS.md")
# Emscripten's runtime and musl are compiled into app.wasm: their notices go with it
em = Path(subprocess.run(["em-config", "EMSCRIPTEN_ROOT"], capture_output=True, text=True, check=True).stdout.strip())
shutil.copyfile(em / "LICENSE", SITE / "licenses/Emscripten.txt")
shutil.copyfile(em / "system/lib/libc/musl/COPYRIGHT", SITE / "licenses/musl.txt")
if VERSION:
    import installer
    installer.make(SITE, VERSION)
shutil.copytree(ROOT / "app/web/words", SITE / "words")      # the link the firmware gives a screen reader
(SITE / ".nojekyll").write_text("")
size = sum(f.stat().st_size for f in SITE.rglob("*") if f.is_file())
print(f"site     {SITE}  ({size // 1024} KB)")
