#!/usr/bin/env bash
# Builds the firmware. Needs ESP-IDF 6.0.3 with its export.sh sourced.
# scripts/build.sh              into build/, with replies said
# VOICE=off scripts/build.sh    into build-off/, the SDK's own firmware (with the caption font and the battery gauge started), to compare with
# TEST=1 or TEST=2 scripts/build.sh   into build-test1/ or build-test2/, with its free memory split on purpose (Kconfig,
#                               MUSE_LINK_SPLIT_HEAP). Only for testing: never share it.
# PACK=1 scripts/build.sh       packs what was built last again, without building: the firmware stays the same to the byte
#                               (a new build never is: the time is in it)
# Never put an SDK token in a build: it would be in the image. FLASH.md says how to give it to the board.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SDK="$ROOT/work/muse-gadget-sdk"
B="$ROOT/build"
# Compiled inside the SDK's own project: ESP-IDF leaves the computer's paths out of the image only for files in there.
IDF="$SDK/esp32/build-voice"
[ "${VOICE:-on}" = on ] || { B="$ROOT/build-off"; IDF="$SDK/esp32/build-voice-off"; }
case "${TEST:-}" in
    "") ;;
    [12]) [ "${VOICE:-on}" = on ] || { echo "TEST needs the voice" >&2; exit 1; }
          B="$ROOT/build-test$TEST"; IDF="$SDK/esp32/build-test$TEST" ;;
    *) echo "TEST is 1 or 2" >&2; exit 1 ;;
esac
if [ -n "${PACK:-}" ]; then
    for f in "$IDF/merged-binary.bin" "$IDF/muse-gadget.bin" "$B/sdkconfig"; do
        [ -s "$f" ] || { echo "nothing to pack: $(basename "$f") isn't there. Build first" >&2; exit 1; }
    done
fi
[ -d "$SDK" ] || "$ROOT/scripts/apply.sh" "$SDK"
D="$B/out"
rm -rf "$D"             # an earlier build's can't be taken for this one's
mkdir -p "$B"
if [ -z "${PACK:-}" ]; then
cp "$ROOT/sdkconfig.voice" "$B/sdkconfig.extra"
[ "${VOICE:-on}" = on ] || sed -i.bak '/^CONFIG_MUSE_LINK_REPLY_VOICE=/d' "$B/sdkconfig.extra"
[ -z "${TEST:-}" ] || echo "CONFIG_MUSE_LINK_SPLIT_HEAP=$TEST" >> "$B/sdkconfig.extra"
rm -f "$B/sdkconfig"      # always from the settings files, never from an earlier build
args=(-B "$IDF" -DIDF_TARGET=esp32c3 -DSDKCONFIG="$B/sdkconfig"
      -DSDKCONFIG_DEFAULTS="sdkconfig.defaults;devices/sdkconfig.muse;devices/sdkconfig.muse-ai-passport;$B/sdkconfig.extra")
cd "$SDK/esp32"
idf.py "${args[@]}" build
# The TLS record-length guard (reply_voice/muse_tls_guard.c) must reach the final link, or it is silently
# absent. Prove it did: the map must show the wrapped network read. Only the voice build has it.
if [ "${VOICE:-on}" = on ]; then
    map="$IDF/muse-gadget.map"
    [ -f "$map" ] || { echo "no map to check the TLS guard against: $map" >&2; exit 1; }
    grep -q "__wrap_mbedtls_net_recv" "$map" || { echo "the TLS guard is not linked in (no __wrap_mbedtls_net_recv in the map)" >&2; exit 1; }
fi
fi
! grep -q '^CONFIG_GADGET_SDK_TOKEN="..*"' "$B/sdkconfig" || { echo "an SDK token is in this build: don't share it" >&2; exit 1; }
if [ -z "${PACK:-}" ]; then
idf.py "${args[@]}" size | tee "$B/size.txt"
idf.py "${args[@]}" merge-bin
fi
mkdir -p "$D"
cp "$IDF/merged-binary.bin" "$D/merged-0x0.bin"
cp "$IDF/muse-gadget.bin" "$D/app-0x20000.bin"
# The licenses of all that is in it. Without them there is nothing to share.
python3 "$ROOT/scripts/licenses.py" "$IDF" "$SDK" "$D/THIRD-PARTY-LICENSES.txt" || { rm -rf "$D"; exit 1; }
# No path of this computer may be in what is shared (it names the user). It says how many, never which.
own=(-e /Users/ -e "$ROOT/")
case "${HOME:-}" in /?*) own+=(-e "${HOME%/}/") ;; esac
for f in "$D"/*; do
    n=$( (LC_ALL=C grep -aoF "${own[@]}" "$f" || true) | wc -l | tr -d ' ')
    [ "$n" = 0 ] || { echo "$(basename "$f"): $n paths of this computer are in it: don't share it" >&2; rm -rf "$D"; exit 1; }
done
cp "$ROOT/FLASH.md" "$ROOT/LICENSE" "$ROOT/NOTICE" "$D/"
# The fonts in the image: their license asks for its text to go with them.
cp "$SDK/esp32/components/muse/fonts/LICENSE-noto-cjk.txt" "$SDK/esp32/components/muse/fonts/LICENSE-montserrat.txt" "$D/"
(cd "$D" && (sha256sum ./*.bin 2>/dev/null || shasum -a 256 ./*.bin) > SHA256SUMS)
[ -z "${TEST:-}" ] || echo "a test build: don't share it"
echo "done: $D"
