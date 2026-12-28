#!/usr/bin/env bash
# The tests that need no board: test/run.sh <an SDK that scripts/apply.sh has patched>. gcc, g++ and python3.
set -euo pipefail
H="$(cd "$(dirname "$0")" && pwd)"
E32="$(cd "$1/esp32" && pwd)"
V="$E32/components/muse/reply_voice"
T="$(mktemp -d)"
trap 'rm -rf "$T"' EXIT
SAN="-O1 -g -fsanitize=address,undefined -fno-sanitize=shift -fno-sanitize-recover=undefined"
g++ $SAN -Wall -Wextra -I"$V" "$H/tone.cpp" "$V/muse_mp3s.cpp" -o "$T/tone"
"$T/tone"
pids=()
for f in "$V"/pvmp3/*.cpp; do g++ $SAN -w -I"$V/pvmp3" -c "$f" -o "$T/$(basename "$f").o" & pids+=($!); done
for p in "${pids[@]}"; do wait "$p"; done
g++ $SAN -Wall -Wextra -I"$V" -c "$V/muse_mp3s.cpp" -o "$T/a.o"
g++ $SAN -w -I"$V" -I"$V/pvmp3" -c "$V/muse_pvmp3.cpp" -o "$T/b.o"
gcc $SAN -Wall -Wextra -Werror -include "$E32/tests/host_compat.h" -I"$H/stub" -I"$V" -c "$V/muse_reply_voice.c" -o "$T/c.o"
gcc $SAN -Wall -Wextra -I"$H/stub" -I"$V" -c "$H/test_reply_voice.c" -o "$T/d.o"
g++ $SAN "$T"/*.o -lpthread -lm -o "$T/voice"
gcc $SAN -Wall -Wextra -include "$E32/tests/host_compat.h" -I"$H/stub" -I"$V" "$H/test_ring.c" -lpthread -o "$T/ring"
"$T/ring"
gcc $SAN -Wall -Wextra -Werror -DMUSE_TLS_GUARD_HOST -I"$V" "$H/test_tls_guard.c" "$V/muse_tls_guard.c" -o "$T/tls_guard"
"$T/tls_guard"
"$T/voice" "$E32/components/muse/test_reply.mp3" > "$T/log" || { cat "$T/log"; exit 1; }
tail -1 "$T/log"
python3 "$H/test_licenses.py"
MUSE_SDK="$1" python3 "$H/test_tidy.py"
MUSE_SDK="$1" python3 "$H/test_wake_wait.py"
MUSE_SDK="$1" python3 "$H/test_chat_link.py"
MUSE_SDK="$1" python3 "$H/test_asleep.py"
MUSE_SDK="$1" python3 "$H/test_battery.py"
MUSE_SDK="$1" python3 "$H/test_captions.py"
