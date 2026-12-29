# For AI coding agents

Firmware for the FoloToy AI Passport (ESP32-C3) that says Muse's replies aloud. It isn't a whole firmware: it's one patch and one component on top of Meta's Muse Gadget SDK, which `scripts/apply.sh` downloads at a fixed commit. The person you work for may not be a programmer: say what you'll change before you change it, in plain words. A small change they asked for needs no second yes; installing anything or touching the card does.

To install a ready-made firmware instead of changing it, follow `FLASH.md`.

## On another ESP32-C3 board

To find out whether a board can run this at all, go through `CHECK-BOARD.md` first (read-only commands, and a list of XiaoZhi
C3 and S3 boards). If the person has a different C3 board (a XiaoZhi/小智 board, say), then read `OTHER-C3.md`: it is the
direction, with the memory budget, what is board-independent, and what to measure. Before any code, answer three things
for their board: **can it run this** (mic, speaker, ≥4 MB flash, a button, and enough contiguous heap for a reply),
**what's missing**, and **what you're not sure of** — then discuss the changes. Only the pins, button, screen and battery
gauge should change (one board file plus `sdkconfig.voice`); keep the audio and memory handling as they are. **Never touch
eFuses** (some boards' stock firmware blows a one-way fuse at boot), back up the whole chip first, and ask before any write.
We have only run this on the AI Passport and do not support boards one by one.

## Never

- **Never write to or erase the card (`write-flash`, `erase-flash`) without asking.** Say which file goes to which address and what it wipes, and wait for a yes. Every time.
- **An update is only `app-0x20000.bin` to `0x20000`.** `merged-0x0.bin` wipes the pairing and the token. A card still on FoloToy's firmware is a first install: go by `FLASH.md` from its step 1, backup first.
- **Never handle secrets.** The SDK token (`mgst_…`) and Wi-Fi passwords go in no file, command, build, log or chat; the person types them in a terminal you can't read. `backup.bin` holds both and the card's own key: don't open, upload or commit it.
- **Don't change the SDK only in `work/`.** That folder is thrown away. See "Making a change".
- A log has the Wi-Fi's name and Muse's replies in it: show it to nobody else without asking.

## The files

| File | What it does |
|---|---|
| `sdkconfig.voice` | Settings on top of the SDK's own for this board: the option that turns this on, caption font, memory. Most changes need only this |
| `patch/muse-gadget-sdk-link-reply-voice.patch` | The changes to ten files of the SDK: asks for a spoken reply, keeps the caption with the speech, reconnects when memory is in pieces, starts the battery gauge, more characters in captions, a list of the saved Wi-Fi networks in the menu |
| `component/muse_reply_voice.c` | Asks for each message's MP3, buffers it, hands it to the player; decides when there's memory enough |
| `component/muse_tidy.c` | Keeps the free memory in one piece over reconnects |
| `component/muse_mp3s.cpp`, `muse_pvmp3.cpp` | MP3 to 16 kHz samples. The decoder itself is downloaded |
| `component/muse_font_tc_more_16.c`, `muse_text_han.h` | 500 characters the SDK's font lacks, written by `scripts/gen_more_font.sh`; Simplified characters to show as Traditional |
| `scripts/build.sh` | Builds and packs `build/out/` |
| `scripts/apply.sh`, `fetch_decoder.sh` | Download the SDK and the decoder, apply the patch, copy `component/` in |
| `scripts/licenses.py` | Writes the licenses of all that is in the image |
| `test/run.sh` | All tests; no card needed |
| `README.md`, `README.zh-TW.md` | The same text in two languages: change both. They quote some numbers from the code |

SDK paths below start at `work/muse-gadget-sdk/esp32/`, which is there after `scripts/apply.sh work/muse-gadget-sdk`.

## To change X, look at Y

| To change | Where |
|---|---|
| Volume to begin with | `sdkconfig.voice`: add `CONFIG_MUSE_DEFAULT_VOLUME=40` (0 to 100; the SDK's default is 70) |
| Speaker on or off to begin with | SDK `components/muse/muse_settings.c`: `.speaker_on` in the defaults |
| Caption language | `sdkconfig.voice`: `CONFIG_MUSE_CJK_FONT_NOTO_TC=y` is Traditional Chinese and kana. For Simplified, put `CONFIG_MUSE_CJK_FONT_NOTO=y` in its place, not beside it. All CJK and Korean, plainer: neither of the two |
| Characters in captions | More: the list in `scripts/gen_more_font.sh`, then run it (about 140 bytes of flash each). A character neither font has shows as 〓. Signs shown as others (① as `(1)`): `STAND_INS` and `numbered()` in SDK `components/muse/muse_text.c` |
| Battery gauge | `gauge_wake()` in SDK `components/muse/boards/board_ai_passport.c`. It starts the gauge and never writes the cell's profile: that one is for one exact battery. Without a profile the percentage is estimated from the voltage: the table in `volts_pct()`, and `CW_SMOOTH`, same file |
| How long the text waits for the speech | `TEXT_HOLD_US` in SDK `components/muse/muse_chat_link.c` (added by the patch; microseconds). `test/test_chat_link.py` and step 3 of both READMEs go by it too. The speech usually starts about 1 second after the text is ready: with a shorter wait the text often comes first. Not `TEXT_HOLD_S` in `muse_chat_session.cpp`: this board has no use for that |
| How long Muse has to answer at all | `REPLY_TIMEOUT_US`, same file (the SDK's own) |
| How long to wait for the speech before giving up | `FIRST_AUDIO_US`, `STALL_US`, `TRIES`, `RETRY_US` in `component/muse_reply_voice.c` |
| Buffer | `RING` (a power of two), and how much is in before it starts: `PREBUFFER`, `ENOUGH`, `MORE_US`, `LATEST_US`, same file. Bigger rides out a slower network, but leaves the connection less: with 16 KB, 8 KB less was left while it spoke |
| Memory needed before it speaks | `KEEP_FREE` (bytes left in all) and `RECORD` (there must be room for two of these once decoder and buffer are taken), same file. Lower risks losing the connection halfway; higher means more replies in text only |
| Caption speed | `CAP_MS_PER_BYTE`, `CAP_PAUSE_MS`, same file; for text without speech, `READ_CHARS_PER_S` in `muse_chat_link.c` |
| When it reconnects to mend memory | `QUIET_US`, `TRIES`, `WAKE_MS` in `component/muse_tidy.c` |
| The character on the screen | Follow SDK `tools/muse/AVATAR_RECIPE.md`; it goes in SDK `components/muse/avatar/muse_pixel.c`. git ignores that file, so it never gets into the patch: keep a copy outside `work/`. The default one is Meta's, and not under the Apache License |
| Version number | `VOICE_BUILD` in `component/muse_tidy.c`, shown only in the log: add one for each build that goes on a card. Leave the SDK's `version.txt` alone: Muse's server is told it |
| Which voice speaks | Not here. Muse's server chooses |

**Volume, speaker and other settings are saved on the card.** A new default shows only on a card where that one was never changed, as after a first install.

## Making a change

**In `sdkconfig.voice`:** edit it and build. Nothing else; it's read again each time.

**In `component/`:** edit it there, then copy it into the SDK, or the build and the tests will use the old one without a word:

```sh
cp component/* work/muse-gadget-sdk/esp32/components/muse/reply_voice/
```

**In the SDK:** edit it under `work/muse-gadget-sdk/`, then write the patch again:

```sh
git -C work/muse-gadget-sdk diff > patch/muse-gadget-sdk-link-reply-voice.patch
```

Don't edit the patch by hand. Keep what you add inside `#if CONFIG_MUSE_LINK_REPLY_VOICE`, so that with it off the SDK stays as it was (the battery gauge and the signs in captions are the two exceptions). A new file goes in `component/`: `git diff` leaves it out of the patch. If you change an eleventh file, add it to the list in `NOTICE`.

After any change to a number, search for the old one in `test/`, `README.md`, `README.zh-TW.md` and `FLASH.md`, also written another way (2 seconds, 2 s, 2000000, 1.9 s in a test).

No git repository here (a downloaded ZIP)? Copy the folder first, so that you can show the person a diff.

Before you finish, prove that it can be made from nothing. Only when the patch and `component/` hold all your changes: delete `work/muse-gadget-sdk` (`work/cJSON` can stay), then run `apply.sh`, the tests and, with ESP-IDF, the build. Without ESP-IDF, stop after the tests and say that it was never built.

## Test (no card, no ESP-IDF)

Needs git, gcc, g++, python3 and the network. Once:

```sh
scripts/apply.sh work/muse-gadget-sdk
git clone -q --depth 1 -b v1.7.19 https://github.com/DaveGamble/cJSON work/cJSON
```

Then, each time (1 to 2 minutes):

```sh
CJSON_SOURCE_DIR="$PWD/work/cJSON" test/run.sh work/muse-gadget-sdk
```

Passed: it exits with 0. You'll see `ring ok: …`, `reply voice ok`, then Python's `OK` seven times. Lines like `text only` or `HTTP 404` on the way are the tests' own. On Linux it has been run many times; on Windows use WSL2. The tests don't read `sdkconfig.voice`: only a build checks that.

Failed: it stops there and exits with another number. The reason may be a C `Assertion … failed` above Python's own `FAILED`.

If a test fails because it expects the old number, tell the person, and change the test only when the new number is what they asked for. Never change a test just to make it pass.

## Build

ESP-IDF **6.0.3** exactly. On a Mac or Linux, once (a download of about 2.5 GB, some 8 GB of disk; ask first). On Windows do it inside WSL2; nobody has tried that yet.

```sh
git clone --depth 1 -b v6.0.3 --recursive --shallow-submodules https://github.com/espressif/esp-idf.git ~/esp-idf-v6.0.3
~/esp-idf-v6.0.3/install.sh esp32c3
```

Then, in each new terminal:

```sh
. ~/esp-idf-v6.0.3/export.sh
scripts/build.sh
```

A minute or two on a recent Mac, longer the first time. Passed: the last line is `done: …/build/out`, which has 9 files. The app must fit in 0x3E0000 bytes; the build stops if it doesn't.

Check that a setting took: `grep CONFIG_MUSE_DEFAULT_VOLUME build/sdkconfig`. A misspelt one is dropped with only a warning.

`TEST=1` and `TEST=2` make firmware that spoils its own memory. Not for use.

## What this board can bear

- 160 MHz, one core, no floating-point unit, **no PSRAM**. All of Wi-Fi, TLS, Bluetooth, screen and speech share about 60 KB of free memory.
- Each encrypted record that comes in needs **8,365 bytes in one piece**. If there's none, the connection drops in the middle of a reply. So the largest free piece matters as much as the total.
- Idle and connected, on test builds: free about 60,000, largest 38,912. After a bad reconnect largest was 15,360: then the decoder takes that piece and none is left for a record, so replies are text only until the card has mended it.
- To start speaking it wants about 53 KB free, one piece of 14 KB for the decoder, and then still room for two records. While it speaks with this 8 KB buffer, 19 to 21 KB was left at the lowest.
- Every KB you take, static or on a stack, comes out of that. Prefer `const` data (it stays in flash), no big arrays on a stack, nothing kept while idle.

Before and after a change that uses memory, compare these lines of the log, on the same card and Wi-Fi:

| Line | Look at |
|---|---|
| `board: CW2017 config 0x.. at boot, 0x00 now: … mV, …%` | The battery gauge, once a start, within about 10 seconds. A voltage of 3,000 to 4,250 mV. The first percentage is the gauge's own; `not written, so by voltage` means the screen shows the estimate, given as `shown` |
| `muse_tidy: connected: free …, largest …` | Both, a few seconds after connecting. It ends in `voice build …`: check that it's yours |
| `link.heartbeat: hb … int=60K/38K min=…` | Free and largest, then the least since the start; every few seconds |
| `muse_reply_voice: done: … least free …, … allocations failed` | The least while speaking; 0 failed, 0 gaps, 0 bad |
| `muse_reply_voice: came in: … B before it spoke, then …` | How fast it came. On a good connection: over 7,000 B before it spoke, 15,000 or more in each of the next 3 s. Far less, and gaps are the network's doing, not your change's |

## Then on the card

Ask first (see "Never"). Flash the app as in `FLASH.md`, "Updating", and read the log at 115200 with `python3 -m serial.tools.miniterm PORT 115200`; opening it restarts the card. The log's good order for one reply:

1. `muse_tidy: connected: …`
2. hold OK, talk, let go: `muse_chat_link: reply after …`
3. `muse_reply_voice: asking for the speech: ring …`, then `speaking … ms after the text` (1,000 to 1,700 on a good connection)
4. `muse_reply_voice: done: …`

`text only: … no room to say it and keep Link up` once after a reconnect is as it should be; again and again on a card left alone for a minute, or with largest near 38,912, it's bad. Also bad: `alloc(8365 bytes) failed` and `control WebSocket disconnected` (the connection dropped), `cut off`, a restart. Try a short reply, a long one, one stopped with OK, and one with Speaker off.

When you report, keep apart what you tested on the computer, what you built, and what you tried on the card. Say plainly what you did not do.
