#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Michael Ang
# PUBLISHES: puts build/site (make site) on the gh-pages branch of this repository's origin, replacing the site that is
# there. The branch holds only the generated site. Asks first.
set -e
cd "$(dirname "$0")/.."
[ -f build/site/index.html ] || { echo "no build/site: run make site"; exit 1; }
[ -z "$(git status --porcelain)" ] || { echo "commit your changes first: the site must match its source"; exit 1; }
URL="$(git remote get-url origin)"
SHA="$(git rev-parse --short HEAD)"
NAME="$(git config user.name)" MAIL="$(git config user.email)"
git fetch -q origin main
[ "$(git rev-parse origin/main)" = "$(git rev-parse HEAD)" ] || { echo "push main first: the site links to its source"; exit 1; }
printf 'Publish the site of %s to %s? [y/N] ' "$SHA" "$URL"
read -r yes
[ "$yes" = y ] || exit 1
T="$(mktemp -d)"
trap 'rm -rf "$T"' EXIT
cp -R build/site/. "$T"
cd "$T"
git init -q -b gh-pages
git config user.name "$NAME"
git config user.email "$MAIL"
git add -A
git commit -q -m "Site from $SHA"
git push -f "$URL" gh-pages
