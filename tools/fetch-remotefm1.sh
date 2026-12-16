#!/usr/bin/env bash
# Fetch RemoteFM1 at its pinned commit into third_party/remotefm1, for the Mac version only.
# Usage: tools/fetch-remotefm1.sh [a clone to copy from; default: GitHub]
set -euo pipefail
cd "$(dirname "$0")/.."
PIN=3c11686e7ec671e5f39c6c30eeddf458767f0705
SRC="${1:-https://github.com/Quixotic7/RemoteFM1.git}"
DIR=third_party/remotefm1
[[ -d "$DIR/.git" ]] || git clone --quiet "$SRC" "$DIR"
git -C "$DIR" -c advice.detachedHead=false checkout --quiet "$PIN"
