#!/usr/bin/env bash
# Downloads the MP3 decoder (OpenCORE's, in esphome-libs/micro-mp3 at a fixed commit; Apache-2.0) into <dir>, one channel only.
# scripts/fetch_decoder.sh <dir>
set -euo pipefail
OUT="$1"
REV=4a209b429288898ed52c7e2ea532528d8b434f1a
T="$(mktemp -d)"
trap 'rm -rf "$T"' EXIT
git init -q "$T"
git -C "$T" remote add origin https://github.com/esphome-libs/micro-mp3.git
git -C "$T" sparse-checkout set --no-cone '/src/opencore-mp3dec/*' /LICENSE /NOTICE
git -C "$T" fetch -q --depth 1 --filter=blob:none origin "$REV"
git -C "$T" checkout -q FETCH_HEAD
rm -rf "$OUT"
mkdir -p "$(dirname "$OUT")"
cp -r "$T/src/opencore-mp3dec" "$OUT"
cp "$T/LICENSE" "$T/NOTICE" "$OUT/"
# One channel: 12,316 bytes of state in place of 21,404. muse_pvmp3.cpp turns stereo frames away before they get here.
sed -i.bak -E 's/^(#define CHAN +)2.*/\11/; s/^(#define RIGHT +)1.*/\10/' "$OUT/pvmp3_dec_defs.h"
rm "$OUT/pvmp3_dec_defs.h.bak"
[ "$(grep -cE '^#define (CHAN +1|RIGHT +0)$' "$OUT/pvmp3_dec_defs.h")" = 2 ] || { echo "the one-channel change didn't apply" >&2; exit 1; }
