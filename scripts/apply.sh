#!/usr/bin/env bash
# Downloads the Muse Gadget SDK at the commit the patch is for into <dir> (which must not exist), and adds this to it.
# scripts/apply.sh <dir>
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SDK="$1"
REV=7765e008f105eab11b27c8b041e99f8701c60d64
[ ! -e "$SDK" ] || { echo "$SDK is there already: delete it first" >&2; exit 1; }
git init -q "$SDK"
git -C "$SDK" remote add origin https://github.com/meta/muse-gadget-sdk.git
git -C "$SDK" fetch -q --depth 1 origin "$REV"
git -C "$SDK" -c advice.detachedHead=false checkout -q FETCH_HEAD
SDK="$(cd "$SDK" && pwd)"
git -C "$SDK" apply "$ROOT/patch/muse-gadget-sdk-link-reply-voice.patch"
V="$SDK/esp32/components/muse/reply_voice"
mkdir -p "$V"
cp "$ROOT"/component/* "$V/"
cp "$SDK/esp32/components/muse/fonts/LICENSE-noto-cjk.txt" "$V/"   # the added characters' too: scripts/licenses.py looks beside them
"$ROOT/scripts/fetch_decoder.sh" "$V/pvmp3"
