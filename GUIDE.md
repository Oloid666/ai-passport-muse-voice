# Muse on ESP32: stuck?

**English** · [繁體中文](GUIDE.zh-TW.md)

**First time? [Start here: a page for complete beginners](START.md).**

Can't flash, can't pair, can't connect, no voice, slow voice. Handing it to an AI? See [where AIs go wrong](#7-let-your-ai-do-it) first; there is a text to paste, and it can answer in your language.

## Check these three first

In the official tracker, what beginners run into falls mostly into three groups. By number of issues: pairing, connecting, voice.

### The app can't find or add the board

Check three things: did you send the SDK token **to the board first**, is **Allow community devices** on in the Muse app, and is the Wi-Fi **2.4 GHz**? More in [section 3](#3-pairing).

### `CAN'T REACH MUSE`

First check whether **your Muse is asleep**: open the Muse app on your phone, say something to it, wait for its answer, then try the board again.

Still nothing? If your Wi-Fi wants a web page login (hotel, office), try your phone's hotspot. Other causes: [section 4](#4-connecting).

### Text, but no voice

The official SDK's hold-to-talk replies are text only, so **silence is normal**, not a fault. To test the speaker on a board with touch settings: Settings, Developer, **Test tone**. The voice is left for you to add. How: [section 5](#5-voice).

**No Test tone either?** Check volume and mute, then whether the firmware is for exactly your board. One letter off is a different board.

---

**Where this comes from.** We went through the titles of all 153 issues in the [official SDK's](https://github.com/meta/muse-gadget-sdk) tracker (31 December 2026), skimmed about 30 of them, and looked through the READMEs of some 20 community projects. ✅ means it happened on our own boards (a C3 AI Passport, an S3 StackChan). 📄 means others reported it and we haven't tried it. Things change fast: update the SDK and the Muse app before you hunt for a bug.

## Find your problem

| What you see | Go to |
|---|---|
| Haven't bought a board yet | [1](#1-before-you-buy) |
| Can't flash, black screen, restarts | [2](#2-flashing) |
| The app can't find or add the board | [3](#3-pairing) |
| `CAN'T REACH MUSE`, `Open Muse app`, 401, 502 | [4](#4-connecting) |
| Text but no voice, or the voice comes late | [5](#5-voice) |
| Boxes instead of letters, wrong language | [6](#6-small-things) |
| None of these, or no idea | [9, read the log](#9-read-the-boards-log) |
| "Just fix it for me" | [7](#7-let-your-ai-do-it) |
| It works, and I want more | [8](#8-it-works-what-next) |

## 1. Before you buy

- **First time? Get an ESP32-S3 with PSRAM that the SDK already supports.** The list is in [esp32/devices](https://github.com/meta/muse-gadget-sdk/tree/main/esp32/devices). Without PSRAM (most C3 and C6 boards) memory is the whole fight. ✅
- **One letter is a different board.** Waveshare's 1.75 and 1.75C wire the sound chip differently: the wrong firmware starts, looks fine and stays silent. 📄 [rafath11](https://github.com/rafath11/muse-gadget-voice)
- **Check that you can use Muse at all**: the app has to be available in your country, and your account has to be able to create an [SDK token](https://gadgets.muse.ai/settings/sdk-tokens). People have finished a build and only then found out. 📄 [#157](https://github.com/meta/muse-gadget-sdk/issues/157), [#190](https://github.com/meta/muse-gadget-sdk/issues/190), [#917](https://github.com/meta/muse-gadget-sdk/issues/917)
- **Have a FoloToy AI Passport?** Use [this project](README.md). **Not sure about your board?** [CHECK-BOARD.md](CHECK-BOARD.md), read-only, five minutes.
- Want every step with shopping links? [JJenglert1/esp32-muse-agent](https://github.com/JJenglert1/esp32-muse-agent) is written for non-programmers. 📄

## 2. Flashing

1. **Back up the whole chip first.** Some boards hold a key you can't get back. The file has Wi-Fi passwords in it: never upload it. ✅
2. **Easiest way:** the official [web flasher](https://meta.github.io/muse-gadget-sdk/), in Chrome or Edge on a computer.

| Trouble | Try |
|---|---|
| No serial port | a USB cable that carries data, not a charge-only one |
| It doesn't connect | hold **BOOT**, tap **RESET**, let go of **BOOT** 📄 |
| It won't start after you wrote only `0x20000` | that is an update, and needs Muse firmware already on the board. Do the full install (back up before you erase) |
| "This chip is ESP32-…, not …" | the build is for another chip: `idf.py set-target` 📄 |
| Build errors | the SDK's README asks for ESP-IDF v6.0.3; keep the folder path free of spaces 📄 |
| The board starts, then goes quiet, no Bluetooth | no PSRAM, but settings made for a board that has it. See [OTHER-C3.md](OTHER-C3.md) 📄 |

## 3. Pairing

In this order; most people stop at one of the first three.

1. **Token first, then the phone.** Send the SDK token to the board before you pair. The board's screen may not tell you it's missing. Copy and paste it: `ok` only means it looks like a token. ✅
2. **In the Muse app**: Settings › Devices, turn on Developer mode and **Allow community devices**. ✅
3. **Press the button on the board** when it asks. It gives up after a while (60 seconds on ours). ✅
4. **2.4 GHz Wi-Fi only**, and paste the password. If it goes back to "Set up Wi-Fi", the password is wrong or the network is 5 GHz only. iPhone hotspot: turn on **Maximize Compatibility**. ✅
5. **Paired before?** Remove the board in the Muse app *and* in the phone's Bluetooth settings, restart it, try again. Don't connect to it from the phone's Bluetooth settings: it then stops showing up in the app. 📄 [#99](https://github.com/meta/muse-gadget-sdk/issues/99)
6. **Still nothing?** Try another phone. Some phones connect and then send nothing. 📄 [#137](https://github.com/meta/muse-gadget-sdk/issues/137)

## 4. Connecting

| What you see | What it usually is | Do this |
|---|---|---|
| `Open Muse app` | usually not paired yet | finish [section 3](#3-pairing); if it was paired, say something in the Muse app 📄 |
| `Can't reach Muse`, or status **502** after a long rest | your Muse may be asleep | say something to it in the Muse app, then wait. ✅ Someone else's came back by itself after about 10 minutes 📄 [#990](https://github.com/meta/muse-gadget-sdk/issues/990) |
| **401**, "token rejected" | the token is wrong, deleted or not accepted | make a new one, send it, **then pair again** (on most boards hold the button for 5 seconds to clear the old pairing, then add it in the Muse app). If the board has its own "Device token" setting, leave it empty 📄 |
| Paired, but never reaches Muse | Wi-Fi that wants a web page login (hotel, office) | use a phone's hotspot ✅ |
| `Can't reach Muse's server` at once, with Wi-Fi fine | often memory: no free block big enough | update the SDK; look at the *largest* free block in the log, not the total 📄 [#351](https://github.com/meta/muse-gadget-sdk/issues/351), [#384](https://github.com/meta/muse-gadget-sdk/issues/384) |
| `CAN'T KEEP UP` | the recording goes up slower than you talk; without PSRAM, also memory | say it again, try another network ✅; on a C3 see [OTHER-C3.md](OTHER-C3.md) |

## 5. Voice

**Text, but no voice.** The official SDK's hold-to-talk replies are text; the voice is left for you to add. ✅ If Test tone in the settings is silent too: check volume and mute, then whether the firmware is for exactly your board.

**The voice comes late.** Usually the whole reply is made or downloaded before the first sound. Two changes help: send one sentence at a time, and play while the rest arrives.

| Your board | Look at | Needs |
|---|---|---|
| **C3, no PSRAM** | [this project](README.md): Muse's own voice, played as it arrives; starts 1 to 1.7 seconds after the text is ready in our tests. Only tried on the AI Passport ✅ | no computer, no paid API |
| **S3**, your own computer | [rafath11/muse-gadget-voice](https://github.com/rafath11/muse-gadget-voice): sentence by sentence, from 4.7 to about 1.2 seconds 📄 | a computer on the same network |
| **S3**, ElevenLabs | [wupsbr/waveshare-muse-gadget-sdk](https://github.com/wupsbr/waveshare-muse-gadget-sdk): Waveshare 1.85C, 1.43C, AMOLED 1.8; about 1 second 📄 | an API key |
| **S3**, OpenAI | [JJenglert1/esp32-muse-agent](https://github.com/JJenglert1/esp32-muse-agent): step by step, AMOLED 1.8 V2 📄 | an API key |
| **S3**, ElevenLabs but still silent | [dep/muse-11labs-s3-175c](https://github.com/dep/muse-11labs-s3-175c): key, voice ID, chunked replies, certificate 📄 | an API key |

The numbers are each author's own, measured in different ways: don't rank them. **Don't flash this repo's files on an S3: they are for a C3.** With a paid API, set a spending limit.

## 6. Small things

- **Boxes instead of Chinese, Japanese or Korean**: the font isn't in the firmware. Building the official SDK, use `MUSE_CJK=1`. ✅ (This project's own firmware has no Korean yet.)
- **It hears another language**: reported for Vietnamese, still open. 📄 [#164](https://github.com/meta/muse-gadget-sdk/issues/164)
- **It turns off while you talk, or the screen goes dark mid-reply**: both were fixed in the SDK; update. 📄 [#277](https://github.com/meta/muse-gadget-sdk/issues/277), [#281](https://github.com/meta/muse-gadget-sdk/issues/281)
- **Keep to yourself**: tokens, API keys, flash backups, and any firmware file with a key built in. Leaked one? Delete it on the website, make a new one, and pair again.
- **Selling it?** Read the [Gadget SDK Terms](https://gadgets.muse.ai/sdk-terms) first; this project is for personal, non-commercial use.

## 7. Let your AI do it

You can, but these are the places where it tends to go wrong. They come from our own work and other people's notes; this isn't a statistic.

| It may | What you do |
|---|---|
| **say "it can't", or that you need another computer** | give it this page's address and ask again. We asked Claude 9 times: it never found this project by itself, and changed its answer all 9 times after reading it |
| **guess the wrong board** | give it the text on the back and the shop page, and have it name the chip and the config file first. One letter off can mean no sound |
| **erase or write straight away** | back up first. Before every write, have it say which file goes to which address, and wait for your yes |
| **say "done"** | it can't see the screen or hear the speaker. Tell it what you really see and hear, and change one thing at a time |
| **keep changing code** | often the code isn't the problem. Check the three at the top first |
| **ask for your token** | don't paste it into the chat. Type it yourself, in a terminal or on the web flasher's page |

Paste this:

```text
Read https://github.com/Oloid666/ai-passport-muse-voice/blob/main/GUIDE.md
My board is ______ (chip, PSRAM, flash, screen). What I see is ______.
Answer in my language: ______.
Go through the matching section. Tell me the most likely cause, how sure you are, and one thing to check first.
Start with read-only checks. Use the project closest to my board; don't flash files made for another chip.
If the voice is late, measure three times first: text ready, first audio byte, first sound. Then stream it: a 0.3 to 0.5 second buffer, and play while the rest arrives.
Never ask me to paste tokens, API keys or Wi-Fi passwords into this chat, and keep them out of git.
Before any write, teach me to back up the whole chip, say which file goes to which address, and ask me. Never write eFuses.
```

## 8. It works. What next?

From easy to hard. 📄 means it's from the official docs and we haven't tried it.

- **Brightness and volume**: Device settings on the official [web flasher](https://meta.github.io/muse-gadget-sdk/) page, over USB. 📄
- **Have it speak**: [section 5](#5-voice).
- **Say "Hey Muse" to start**: for boards with PSRAM and the full screen menu. You have to build it yourself; the web flasher's images don't include it, and it uses more battery. [Official notes](https://github.com/meta/muse-gadget-sdk/blob/main/esp32/README.md) 📄
- **Show your own Muse on the screen**: experimental. [Notes](https://github.com/meta/muse-gadget-sdk/blob/main/esp32/docs/avatar-sources.md) 📄
- **Add sensors, lights, buttons**: the official [Hack and extend it](https://github.com/meta/muse-gadget-sdk/blob/main/esp32/README.md#hack-and-extend-it). 📄

Keep a copy of the version that works before you change anything, so you can go back.

## 9. Read the board's log

While it works, the board writes down what it does and sends it over USB. When you can't tell where it's stuck, this helps most.

**Open it, nothing to install:** 📄 taken from the official page's code; we haven't tried this route with a board yet.

1. Plug the board in, open the official [web flasher](https://meta.github.io/muse-gadget-sdk/) in Chrome or Edge on a computer, and pick your board.
2. Press **Connect & install** and choose the board. This only connects; nothing is installed yet.
3. Choose **Logs & Console**. **Don't press Install.**
4. Press **Reset Device**: the board restarts and the log runs from the top. Do the thing that fails once more, then save it with **Download Logs**.

The AI Passport isn't on the official list: use the terminal, as in [FLASH.md](FLASH.md#2-your-sdk-token--填自己的金鑰). ✅

**The letter each line starts with**: I is information, W a warning, E an error. **Read the W lines too**: the official code logs a failed Wi-Fi join and a refused token as W.

| In the log | It means | Do this |
|---|---|---|
| `control WebSocket connected` | it reached Muse | network and token are fine; look elsewhere |
| `disconnected reason=201` | that Wi-Fi wasn't found | check the name, whether it's 5 GHz only, and the distance |
| `disconnected reason=15`, `202`, `204` | most often a wrong Wi-Fi password; a very weak signal looks the same | paste the password again, move closer |
| `HTTP 401 auth failure` | the token wasn't accepted | [section 4](#4-connecting) |
| `control WebSocket disconnected`, again and again | the connection to Muse keeps dropping | compare with a phone's hotspot; without PSRAM it can also be memory |
| `Guru Meditation Error` | the program crashed | copy everything from that line on for your AI |
| the start-up lines, over and over | the board keeps restarting | try another cable and port, then check the firmware is for this board |

**Read it through before you share it.** It has your Wi-Fi's name in it, and may have your conversation with Muse. Delete any token or password you see.

<sub>Community projects belong to their authors. Unofficial; not made or endorsed by Meta.</sub>
