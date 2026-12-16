#!/usr/bin/env bash
# Build the Mac version, build/hammy-mac. Needs SDL2 (brew install sdl2); uses libusb when it is installed.
set -euo pipefail
cd "$(dirname "$0")/.."
command -v sdl2-config >/dev/null || { echo "SDL2 not found: brew install sdl2"; exit 1; }
[[ -d third_party/remotefm1 ]] || tools/fetch-remotefm1.sh
RFM=third_party/remotefm1

mkdir -p build/gen
python3 tools/bdf2c.py fonts/terminus/ter-u16b.bdf ter16 build/gen/font_ter16.h
python3 tools/bdf2c.py fonts/terminus/ter-u32b.bdf ter32 build/gen/font_ter32.h

usb=(-DRFM_NO_LIBUSB=1)
for p in /opt/homebrew /usr/local; do
  [[ -f $p/include/libusb-1.0/libusb.h ]] && usb=("-I$p/include/libusb-1.0" "-L$p/lib" -lusb-1.0) && break
done

src=()
for f in codec screen tiles_ref panel session fake audio macos/coremidi macos/usb macos/host; do
  src+=("$RFM/host/src/$f.c")
done
# shellcheck disable=SC2046
"${CC:-cc}" -std=gnu99 -O2 -g -w -o build/hammy-mac \
  -Ihammy/include -Ibuild/gen -I$RFM/host/include -I$RFM/proto -I$RFM/firmware/src -I$RFM/host/src/macos \
  $(sdl2-config --cflags) \
  mac/main.c mac/midi_mac.c hammy/src/hammy.c hammy/src/draw.c hammy/src/gfx.c "${src[@]}" \
  $(sdl2-config --libs) "${usb[@]}" -framework CoreMIDI -framework CoreFoundation -lm
