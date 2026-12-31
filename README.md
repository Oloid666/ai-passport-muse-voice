# Muse talks out loud on an ESP32-C3 with no PSRAM (FoloToy AI Passport)

[繁體中文](README.zh-TW.md)

The [FoloToy AI Passport](https://ai-passport.folotoy.cn/) is a small wearable card with an ESP32-C3 in it. Meta's Muse Gadget SDK already runs on it: hold OK, talk, and Muse's reply comes up **as text**.

This adds one thing: the reply **spoken aloud, in Muse's own voice**. No computer in between: the card asks Muse's server for the speech and plays it as it arrives.

**Which board?**
- **FoloToy AI Passport** — flash a ready-made build and talk to Muse. Start at [FLASH.md](FLASH.md).
- **Another ESP32-C3 board** — how it fits and where the limits are, for you and your AI. See [OTHER-C3.md](OTHER-C3.md). We've only run this on the AI Passport, and we don't support boards one by one.
- **Not sure about yours, or it's an ESP32-S3 XiaoZhi (小智)?** — a five-minute, read-only check: [CHECK-BOARD.md](CHECK-BOARD.md).
- **Complete beginner, nothing bought yet?** — [START.md](START.md): five steps, no code.
- **Stuck? No voice, `CAN'T REACH MUSE`, pairing fails** (any ESP32, S3 included) — [GUIDE.md](GUIDE.md), or hand that page to your AI.

![Two drawings side by side. Left: an ocean labelled ESP32-S3 plus external RAM, 8,630 KB, an estimate, about 22 times this card. Right: a bathtub filled to the brim, labelled ESP32-C3, no PSRAM, 385 KB. Meta's official firmware of December 16 takes 380 KB of it and leaves 5 KB, not enough to talk.](images/ocean-bathtub-en.png)

An ESP32-S3 board with external RAM has roughly 8,630 KB of memory (an estimate). This card's ESP32-C3 has 385 KB and no PSRAM. The SDK's official firmware of 16 December 2026 used about 380 KB of that: 5 KB was left once it had connected, too little to talk. Meta has since merged fixes for connecting and talking, so today's official firmware does better.

There are probably 100 million or more ESP32-C3 chips out there (our rough guess; [Espressif reports 1.5 billion+ chips across all models](https://www.espressif.com/en/company/about-espressif)). That's why this is worth trying, not a promise that they'll all work: we've only run it on this one card, and a board also needs a microphone, a speaker and enough flash.

![The same bathtub before and after. Before, with the official firmware of December 16: 380 KB used, 5 KB free. Now, with this repo: 323 KB used, 62 KB free. Three steps: play as it arrives, switch off extras, keep one big gap.](images/how-it-fits-en.png)

With this firmware, about 62 KB is free once connected, so about 323 KB is in use (measured on one card). To start speaking it needs about 53 KB free: 5 KB was nowhere near, 62 KB is enough. Three things make the voice fit:

1. **Play as it arrives.** The whole reply is never stored.
2. **Switch off extras** that this card doesn't use.
3. **Keep one big gap.** The secure connection needs about 8.4 KB in one piece; lots of little gaps don't help.

**Status: v0.2.0, the second release.** Tried on one card so far. Coming from v0.1.0? See [FLASH.md, "Updating"](FLASH.md#updating--之後更新): one file, no new pairing.

## How this started

On 16 December I put the official firmware on this card and pressed the button. Red text: `CAN'T REACH MUSE`. The docs are plain about it too: this card can't hold its own voice session, so replies are text.

I have zero years of software experience. I took that personally.

So an AI and I went through the memory piece by piece. Ten days later, the changes that let this card connect and talk ([#913](https://github.com/meta/muse-gadget-sdk/pull/913), [#930](https://github.com/meta/muse-gadget-sdk/pull/930)) had been merged into Meta's SDK ([all of them so far](https://github.com/meta/muse-gadget-sdk/pulls?q=is%3Apr+author%3AOloid666+is%3Amerged)). Speaking the reply aloud is my own addition. It isn't in the official SDK, so it lives here.

## Five things to know first

1. **Unofficial, for personal and non-commercial use, with your own SDK token.** Not made, endorsed or supported by Meta or FoloToy; the [Gadget SDK Terms](https://gadgets.muse.ai/sdk-terms) apply to your token. Muse is a trademark of Meta. Please don't ask them for help with it.
2. **The voice uses a Muse endpoint that the SDK's own ESP32 firmware doesn't use** (`GET /api/voice/tts-stream`; the SDK's Linux client has it). We don't know whether Meta minds. It could turn the voice off, or suspend tokens that use it. If that worries you, turn **Speaker** off in the menu: the card then asks for text only, as the SDK's firmware does. Speaker is on to begin with, so do that before you first talk to it.

   The voice has been off before and may go off again at any time. If it goes, replies are usually just text. Once, in October 2026, spoken replies failed altogether ("Sorry, I ran into a problem while responding"): if you see that every time, turn **Speaker** off in the menu, and replies come as text again.
3. **Don't sell, advertise or publicly offer a card with your token on it.** Before you pass a card on, erase it (`erase-flash`): Reset pairing is not enough to be sure the token is gone.
4. **It replaces the card's own firmware and screens.** FoloToy's characters, features and screens are gone once this is installed; the screen shows Muse's character. The only way back to exactly what you had is the backup you make first (see "Going back").
5. **Custom firmware is at your own risk.** It can leave a card that doesn't start and may void its warranty.

## What happens to your data

This project has no server and adds no reporting of its own. What the card sends goes to Muse, as with the SDK's own firmware:

- **Recordings**, made while you hold OK, go to your Muse over your own account's connection. The spoken reply comes back the same way.
- **Your SDK token** goes to the Muse app, encrypted, when you pair. That's how the SDK works.
- **About the card**: when it connects, its model, firmware version, the name of the Wi-Fi it's on and why it last restarted; after a crash, a short report. Muse can also ask for its battery level and recent connection problems, and a problem report can include the card's recent log.
- **Wi-Fi passwords** are stored on the card, and this firmware doesn't send them on. They, the token and the pairing aren't encrypted there: someone who has the card and a USB cable can read them out. Your `backup.bin` can hold passwords and keys too.

What Muse does with what it gets is up to Meta.

## What you need

- A FoloToy AI Passport.
- A USB-C cable that **carries data** (with a charge-only cable the computer doesn't see the card).
- A computer (Windows, Mac or Linux) with [Python](https://www.python.org/downloads/).
- The Muse app and a Muse account on your phone, and your own SDK token (make one at [gadgets.muse.ai](https://gadgets.muse.ai/settings/sdk-tokens), under the [Gadget SDK Terms](https://gadgets.muse.ai/sdk-terms)). **Get the token first, before you erase anything.** Some accounts are told "SDK tokens aren't available for your account yet"; we know no way round that.
- 2.4 GHz Wi-Fi. The card can't join 5 GHz. To use a phone's hotspot, see "[Out and about](#out-and-about-a-phones-hotspot-a-second-wi-fi)".

## Install in three steps

The commands are in [FLASH.md](FLASH.md). In outline:

1. **Back up, then flash.** Save everything on the card to one 8 MB file, check its size, then write this firmware. Take the firmware from this repository's Releases, or build it (below).
2. **Give it your token and pair it.** Send your SDK token to the card, then add the card in the Muse app.
3. **Talk.** Hold OK (the bottom button on the right edge), speak, let go. The reply's text comes up as it starts to talk, 1 to 1.7 seconds after the text is ready in our tests; if the speech takes more than about 2 seconds, the text comes first. Press OK while it talks to cut in.

No sound? Press DOWN to open the menu and check that **Speaker** is on and **Volume** isn't 0.

It says **Open Muse app**, or OK gives `CAN'T REACH MUSE`? Most likely your Muse is asleep, and the card isn't allowed to wake it: say something to it in the Muse app, and the card connects by itself. If the card doesn't respond, unplug the USB cable and plug it back in. More in FLASH.md, "If something goes wrong".

**Updating later** means writing one file to `0x20000`. That's only for a card that already has this firmware or the SDK's own; one still on FoloToy's firmware most likely won't start after it. See FLASH.md, "Updating".

## Out and about: a phone's hotspot, a second Wi-Fi

The card remembers 8 networks and picks one it can reach by itself. Set up your home Wi-Fi first, then add your phone's hotspot, and you won't need to change anything when you go out.

1. The hotspot has to be on **2.4 GHz**. iPhone: Settings → Personal Hotspot → turn on Maximize Compatibility.
2. Once paired, the Muse app can't add a second network. Add it from a computer over USB: three lines, in [FLASH.md, "More than one Wi-Fi"](FLASH.md#more-than-one-wi-fi--多個-wi-fi). The pairing stays. So **do it before you leave home**.
3. When you're out, turn the hotspot on and wait for the card to connect. On an iPhone, stay on the Personal Hotspot page until it has.
4. To choose one yourself: press DOWN for the menu, choose **Wi-Fi**, then the network, and press OK. If it can't be joined, the card goes back to the one before. If it joins but there's no internet there, choose another. (New in this version. On our card it took 3 to 6 seconds to be back with Muse, and with the chosen hotspot switched off, about 12.)

**Don't use Reset pairing to change Wi-Fi**: it clears the pairing and every saved network.

We tried an iPhone's hotspot with 3 replies, and all were played to the end; see "[Figures](#figures)".

## Rather not type commands? Paste this to an AI

If your AI assistant can run commands on your computer (Claude Code or Muse Code, say), download this repository, put the firmware files from Releases in its folder, open the assistant there and paste the whole block below. It is there so the assistant **doesn't flash anything without asking and never handles your secrets**.

```text
Please install the firmware in this folder (ai-passport-muse-voice) on my FoloToy AI Passport (ESP32-C3).
Follow FLASH.md in this folder, and keep to these rules:

1. Before any command that erases or writes the card (erase-flash, write-flash), tell me
   which file goes to which address and what it wipes. Run it only after I answer "yes". Ask every time.
2. First of all, back up the whole 8 MB: read-flash 0 0x800000.
   If a backup.bin is there already, stop and ask me: read-flash writes over it without asking.
   Then check the file's size: it must be exactly 8,388,608 bytes. If it isn't, stop there.
3. The backup holds my Wi-Fi password and a key that belongs to this one card.
   Don't upload it anywhere, don't put it in git, don't open its contents.
   Just tell me where it is, and remind me to keep a second copy.
4. Don't ask me for my SDK token (it starts with mgst_) or my Wi-Fi password,
   and don't put either in any file, command, setting or this conversation.
   At the token step, show me how to open the serial terminal in a window of my own, where you
   can't read what I type, and paste the line there myself.
   I set up Wi-Fi myself on my phone.
5. First time: merged-0x0.bin to 0x0. Later updates: only app-0x20000.bin to 0x20000, never merged again.
   If the card still runs FoloToy's firmware, it is the first time: never write only 0x20000 to it.
   Check downloaded files against SHA256SUMS first.
6. If the serial port isn't found, a command fails, or anything differs from FLASH.md, stop and tell me.
   Don't try other ways on your own.
7. At the end, tell me where the backup is, its size, which file went to which address,
   and the command that restores the card.
```

### Want it changed? Paste this instead

An AI that can write files and run commands can change the firmware too. [AGENTS.md](AGENTS.md) tells it where things are, how to test, and what this card can bear. Open it in this folder, put your wish in the first line, and paste:

```text
Please change this firmware (ai-passport-muse-voice, for my FoloToy AI Passport): MY WISH HERE

Read AGENTS.md first and keep to it. Before you change anything, tell me in plain words what you'll
change, in which file, and what could get worse. Then make the change and run the tests.
Ask me before you install anything on my computer. Build it if ESP-IDF 6.0.3 is there or I say yes to it.
Don't write to the card until I say yes to that very command. Don't ask for my SDK token or Wi-Fi password.
At the end, tell me what you tested and what you didn't.
```

Wishes that work:

- "Start at 40% volume, for a card set up from scratch."
- "Show the text at once; don't wait for the voice."
- "Captions in Simplified Chinese instead of Traditional."

A changed build is your own: we haven't tried it. Keep your backup.

## Going back

Write your backup back over the whole flash and the card is as it was when you backed it up (FoloToy's firmware, your old settings):

```sh
esptool --chip esp32c3 -p PORT write-flash 0x0 backup.bin
```

So **make the backup first and keep it**. Without one, all that's left is reinstalling FoloToy's firmware with FoloToy's own tools, and the settings and the card's own key that were on it may not come back. Restoring also removes Muse's pairing and token: to use this again, install it again.

Writing a backup back is how esptool is meant to be used, and the SDK's own notes say the same; this project hasn't itself restored a card yet.

## Known limits

- The voice is the one Muse's server sends. It can't be changed here.
- Memory is the limit: speech needs about 53 KB free to start, in big enough pieces. After some reconnects the free memory is in small pieces: then a reply is text only, so that the connection isn't lost. Leave the card alone for about a minute and it usually mends that by itself; while you keep talking to it, it can't. The log says `text only: free …`.
- The speech is only as steady as your internet connection. On a poor one it has gaps, or stops halfway; then read the rest in the Muse app. In our tests of v0.1.0 on home Wi-Fi, fifteen long replies (up to 51 seconds) played to the end, one of them with 0.7 seconds of silence in it. The same evening our internet connection began to lose about half of what was sent, and one reply stopped after 6 seconds. Your question can fail to get through too (`CAN'T KEEP UP`): try again.
- The connection to Muse can drop now and then, even while the card does nothing: 8 times in 7 hours when we left a test build of this version alone overnight. It came back by itself each time, within 8 seconds.
- While it talks, other data on the same connection waits for it.
- No speech from the server (poor network, say): that reply is text. If Meta turns the voice off, see point 2 at the top.
- If the server changes the form of its message ids, one reply is text and the next is said again.
- Only tried on the FoloToy AI Passport, not on other ESP32-C3 boards.
- Captions have Traditional Chinese and Japanese kana; for Simplified see `sdkconfig.voice`. Traditional characters that are still missing, and Korean, show as 〓. ① shows as `(1)`, ● as `*`. When Muse writes your question in Simplified, the caption shows it in Traditional, now and then with the wrong one of two characters (頭發 for 頭髮). The voice is not affected. (New in this version, with 500 more characters. We've seen the signs, the new characters and 〓 on the card. The change from Simplified has only been tested on a computer: Muse wrote no Simplified while we were trying the card.)
- The battery level always read 0% before, at least on our card. The card's battery gauge was asleep, and this version starts it. On our card it then gave the right voltage but no percentage: it had never been told which battery it's on. So where that's missing, the level is **estimated from the voltage**: too high while it charges, up to 10 or 20% off in between, and slow to follow (about 1% a reading). Just after you unplug the card it drops by a few percent, then goes down slowly: on ours, 90% when unplugged, 84% after 5 minutes, 79% after half an hour. We haven't measured how long a charge lasts. The card doesn't switch itself off when the battery is low.
- Muse sometimes answers twice: a line first ("let me check"), the rest a while later. There's a pause between the two, and when the second comes too late the card shows and says nothing of it: see the Muse app. The SDK's own firmware is the same.
- After stopping a reply with OK, wait a second or two before talking. Pressing again at once can fail with `CAN'T REACH MUSE` or `CAN'T KEEP UP`; then press again.
- Long replies may be shortened, as in the SDK's own firmware; the Muse app has the whole conversation.

## Figures

On a FoloToy AI Passport. The part that plays the speech is the same in both versions. KB here is 1,000 bytes.

| | v0.1.0 | v0.2.0 |
|---|---|---|
| Text ready to speech | 1.0–1.4 s | 1.1–1.6 s |
| Gaps | 0 in 14 replies | 1 in 15 replies (0.04 s, on the hotspot) |
| Free memory, idle | about 62 KB | about 62 KB |
| Least free while talking | 21.5 KB | 19.4 KB; 12.6 KB when switching Wi-Fi in the middle of a reply |
| Measured on | 2026-12-27, home Wi-Fi, 14 replies, the longest 47.3 s | 2026-12-28, home Wi-Fi (10 replies) and a phone's hotspot (5), the longest 84.4 s |

**A second run of v0.1.0, right after a fresh install the same evening**: all five long replies played to the end and no connection was lost, but one of 51 seconds had 0.7 seconds of silence in it. The link between our computer and the card had slowed down just then. We can't tell whether that was the Wi-Fi or the card itself.

**On a phone's hotspot** (iPhone; measured on a test build before v0.1.0; 3 replies only, so a rough guide):

| | Phone's hotspot |
|---|---|
| Played to the end | all 3, the longest 49.7 s |
| Gaps, lost connections | 0, 0 |
| Text ready to speech | about 1 second (the releases wait about 0.4 s longer, to have more in hand) |
| End of your question to Muse's text | about 4 seconds |

## For the curious

### Build it

ESP-IDF 6.0.3, with its `export.sh` sourced:

```sh
scripts/build.sh              # build/out/
VOICE=off scripts/build.sh    # build-off/out/: the same without this, to compare
```

The voice feature includes a small safeguard that makes the connection to Muse more robust; it is built in and needs no setting, and your installed ESP-IDF is not changed. (The `VOICE=off` build, being the SDK's own firmware, does not have it.)

The script downloads the SDK at commit `7765e00`, applies the patch and downloads the decoder. It keeps the SDK in `work/muse-gadget-sdk`: delete that folder to build again after changing the patch or the component. Don't build your token in: an image with a token in it can't be shared. The build stops if a path of your computer is in the image. The tests need no card, only gcc, g++, python3, cJSON's source and the SDK that a build has put in `work/`:

```sh
CJSON_SOURCE_DIR=<cJSON> test/run.sh work/muse-gadget-sdk
```

### How it works

- `patch/` — 855 lines added to ten files of the SDK, nearly all under two new options, `CONFIG_MUSE_LINK_REPLY_VOICE` and `CONFIG_MUSE_MENU_WIFI_PICK` (the Wi-Fi list). Both off (the default), the SDK is as it was, but for the battery gauge and the signs in captions.
- `sdkconfig.voice` — turns it on, and makes room for it with ESP-IDF settings: no access-point mode, 3 always-held Wi-Fi receive buffers, smaller stacks where measuring showed room. Each one with what it saves, and what it takes on another ESP32-C3 board: [OTHER-C3.md](OTHER-C3.md).
- A voice note asks for a `voice` reply instead of a `text` one. As each message of the reply is finished, its speech is asked for by message id.
- `component/muse_reply_voice.c` — a ring of 8 KB, about half a second, in blocks of 1 KB that go to the RTC memory first, between the network and the player. The server sends faster than it plays, so the ring fills and the connection waits. It starts to talk once 6 KB is in and 0.2 s has passed, 0.7 s after the first 4 KB at the latest. Before it asks for speech it checks that the connection still has room for two of its 8,365-byte records beside it; if not, that reply is text.
- `component/muse_tidy.c` — some reconnects leave the free memory in pieces too small for speech: those made while the request that wakes Muse's VM is still open. So the card waits for that request to end before it connects again, 8 seconds at most. When the memory is in pieces all the same and nothing goes on for a minute, the card connects once more (three times at most until it is good again).
- `component/muse_mp3s.cpp`, `muse_pvmp3.cpp` — MP3 to the card's 16 kHz, a frame at a time, 24 kHz resampled with a filter. The decoder is OpenCORE's, from [micro-mp3](https://github.com/esphome-libs/micro-mp3), cut to one channel (which is what the server sends).
- The caption follows the speech. Too little memory, or no speech from the server: the reply is text.

## License

The character on the screen is Meta's. It isn't covered by this project's license, and we haven't been given permission for it. If its owner asks, we'll take it out.

Everything else we wrote is Apache-2.0, as the SDK. [NOTICE](NOTICE) lists what it's built on.

## Did it talk?

A ⭐ helps the next person whose AI said no find this. Videos go up on [YouTube](https://www.youtube.com/@Oloid1664).
