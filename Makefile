# Hammy Snooze Bluez. `make help` lists the targets.
.PHONY: help venv base test shots serve site firmware release mac-build mac mac-device mac-test clean
PORT ?= 8017
VERSION ?= 0.2
FWPY := $(CURDIR)/tools/fwpython
CC ?= cc

help: ## This list
	@grep -hE '^[a-z-]+:.*##' $(MAKEFILE_LIST) | sed 's/:.*## /\t/' | expand -t 12

venv: ## Make .venv with what the builds need (Pillow)
	python3 -m venv .venv
	.venv/bin/pip install -r requirements.txt

base: ## Fetch fm1-base and felucca-bsp at their pinned commits
	git submodule update --init --recursive

test: ## Check the core, then run the firmware in fm1-base's simulator
	mkdir -p build/gen app/build/test
	python3 tools/bdf2c.py fonts/terminus/ter-u16b.bdf ter16 build/gen/font_ter16.h
	python3 tools/bdf2c.py fonts/terminus/ter-u32b.bdf ter32 build/gen/font_ter32.h
	$(CC) -std=c99 -O1 -g -Wall -Wextra -fsanitize=address,undefined -Ihammy/include -Ibuild/gen \
		-o build/test_hammy hammy/tests/test_hammy.c hammy/src/hammy.c hammy/src/draw.c hammy/src/gfx.c -lm
	build/test_hammy
	cd base && $(FWPY) tools/build.py $(CURDIR)/app --host
	app/build/host/hammy_host app/tests/basic.txt app/build/test

site: ## Build the website: Hammy playable in the browser (build/site; needs emcc)
	@command -v emcc >/dev/null || { echo "emcc not found: install Emscripten (brew install emscripten)"; exit 1; }
	cd base && $(FWPY) tools/build.py $(CURDIR)/app --web
	$(FWPY) tools/site.py $(if $(wildcard app/build/hammy-$(VERSION).fwsc),$(VERSION))

serve: site ## Build the website and serve it on this computer only
	python3 -m http.server $(PORT) --bind 127.0.0.1 --directory build/site

firmware: ## Build the FM-1 package (app/build/hammy.fwsc; needs the JieLi toolchain, see fm1-base's README)
	cd base && $(FWPY) tools/build.py $(CURDIR)/app

release: ## Build the FM-1 package of VERSION (app/build/hammy-VERSION.fwsc); make site then adds the installer
	cd base && $(FWPY) tools/build.py $(CURDIR)/app --release $(VERSION)

shots: test ## Write the screens and 30 s of the music to build/shots
	mkdir -p build/shots
	build/test_hammy build/shots

mac-build:
	mac/build.sh

mac: mac-build ## Play Hammy in a window on a Mac (z-m chords, q-o notes, Space the band)
	build/hammy-mac

mac-device: mac-build ## The same, with an FM-1 running RemoteFM1 as the panel
	build/hammy-mac --device

mac-test: mac-build ## Check the Mac version against RemoteFM1's pretend FM-1
	build/hammy-mac --fake-test

clean: ## Remove everything built
	rm -rf build app/build app/web
