#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Michael Ang
"""Make Hammy's website (build/site) from fm1-base's browser emulator (app/build/emu, tools/build.py --web): the pink
FM-1, the diagram of the controls, the credits, and the fonts served from the site itself.

Usage: tools/site.py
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
put("The FM-1's screen. Its text is read out: see Screen Reader, below the panel",
    "The FM-1's screen: who is asleep, the chord now and the one coming next")
put("</main>\n", "</main>\n" + (PAGE / "footer.html").read_text())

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
(SITE / ".nojekyll").write_text("")
size = sum(f.stat().st_size for f in SITE.rglob("*") if f.is_file())
print(f"site     {SITE}  ({size // 1024} KB)")
