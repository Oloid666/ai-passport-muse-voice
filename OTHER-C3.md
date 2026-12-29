# Can an ESP32-C3 without PSRAM talk with Muse? Yes: here's how it fits

Yes. An **ESP32-C3 has no PSRAM**, and a voice assistant — speech in, an answer, **text-to-speech**
out — usually looks like it "doesn't have enough memory" on one. Ask an AI about this card running the
stock **Muse Gadget SDK** and it will tell you the replies only come up as **text** (we asked Claude on
28 December 2026) — which is the right answer for the stock firmware. This project adds the **voice**:
the card still runs the Muse Gadget SDK, but now it answers **out loud** — Muse's server makes the
speech, and the card streams and plays it as it arrives, on an ESP32-C3 with **no PSRAM**. The card is
the FoloToy AI Passport (ESP32-C3, 8 MB flash, no PSRAM). If you have a **XiaoZhi (小智) C3** board, or
another C3 with a mic and a speaker, the same approach may fit — but **we have only run this on the AI
Passport, and we don't support boards one by one.**

**Learn it yourself, or let your AI learn it.** Two ways to read this page:

- **On your own** — read [How it fits](#how-it-fits-on-a-chip-with-no-psram) →
  [Three ways to give it a voice](#three-ways-to-give-it-a-voice) → [Go deeper](#b-go-deeper), get the
  idea, then make the change.
- **With an AI** — jump straight to [Paste this to your AI](#paste-this-to-your-ai); it will read this
  page, `AGENTS.md`, and the files to change.

Either way it comes down to three things:

1. **Copy it** — ready-made code and settings your AI can turn into a working build fast.
   → [Memory: copy it first](#a-copy-this-first)
2. **What's already proven** (on one card) — things an AI will tell you the stock firmware can't do,
   done here on a real C3. → [How it fits](#how-it-fits-on-a-chip-with-no-psram)
3. **Where to dig next** — open problems for you and your AI. → [Go deeper](#b-go-deeper)

## How it fits on a chip with no PSRAM

It fits because nothing big is ever held in memory at once. Four things do the work:

- **The audio streams — it is never held whole.** The reply's MP3 is played as it arrives, through a
  small *ring buffer* (a fixed, reused scrap of memory), so a long reply never piles up in RAM.
- **Memory is kept in one piece.** A big free *total* is not enough on its own: the encrypted
  connection to Muse needs one *contiguous* block (unbroken, not scattered) for every chunk it
  receives. Free memory breaks into small pieces after a reconnect, so the firmware quietly reconnects
  while nothing is playing, which pulls one contiguous block back.
- **It won't dig its own grave.** Before it starts speaking it checks that enough memory will be left;
  if not, it shows the reply as **text** rather than start and then drop the connection mid-sentence.
- **Everything else is kept small on purpose.** Each task's working memory (its *stack*) is trimmed,
  features the board doesn't use are switched off, buffers are as small as they can be, and constant
  data such as fonts and tables lives in flash, not RAM.

## Three ways to give it a voice

There is more than one way to get a spoken reply onto the card. This project ships the first one; the
other two we have run on the same card, but their code is not in this repo.

| Way | How | Trade-off |
|---|---|---|
| **1. The official voice** (what this project uses) | Ask Muse's server for the speech and play it as it arrives. No other computer. | The speech comes down the connection the card already has to Muse, so there is no second TLS session to pay for. But that connection borrows ~21–23 KB more while speech comes in, and the MP3 has to be decoded on the card, so it is still the most memory-tight; and it depends on that server staying available. |
| **2. Your own computer or phone** | A computer on your network runs any voice engine and sends the audio over the LAN; or a phone app makes the speech and sends it over Bluetooth (others have done this — e.g. FalkoWing/muse-passport; we haven't tried this path). | You choose the voice, and the card can use a lighter link — a 58-second reply played without a gap on our card over LAN. But the computer or phone has to be there (same network for the LAN; in Bluetooth range for the phone). |
| **3. The chip synthesises it** | No server for the voice — the card makes the speech itself. | Only a small, integer-math model is light enough; we ran one on the card *alongside* Muse (on hardware). To study it, see the open-source **[sanoTTS](https://github.com/Ampixa/sanoTTS)** (MIT); ours is rewritten from it. Others have done on-chip Chinese TTS on a C3 too — this isn't the first. |

Two things are the same for all three: **the listening and the thinking are still Muse on the
network — none of this is offline.** And **using someone else's voice needs their permission first.**

![Three ways to give the card a voice. One, in this repo: Muse's server sends Muse's own voice. Two, not in this repo: your computer or phone sends any voice you may use. Three, not in this repo: the chip makes the speech itself with a tiny voice model. Listening and thinking are always Muse, online.](images/three-ways-en.png)

On the third way: running Muse *and* its own on-chip Mandarin voice on the same C3 at once — we
haven't found a second project doing exactly that. If you have one, please prove us wrong; we'd love
to learn the tricks. (On-chip speech by itself is nothing new on a C3 — others did it before us, and
theirs sounds better. That engine is not in this repo.)

## What changes for a new board, and what doesn't

The **audio and the memory handling do not depend on the board** — keep them unchanged. What you
change for a new board is the **pins, the button, the screen, and the battery gauge**: one board file
plus one config, the way this SDK already expects one file per board.

| The move | Where it lives (keep as-is) |
|---|---|
| Stream the MP3 through a small ring; never hold the whole clip | `component/muse_reply_voice.c` |
| Refuse to start speaking unless enough memory will remain (else text only) | `component/muse_reply_voice.c` |
| Reconnect to pull free memory back into one contiguous block | `component/muse_tidy.c` |
| Keep buffers bounded — don't enlarge the TLS or Wi-Fi buffers; never run as an access point | `sdkconfig.voice` |
| Keep constant data (fonts, tables) in flash, not RAM | `component/`, coding rules |

## Will your board fit?

In a hurry? [CHECK-BOARD.md](CHECK-BOARD.md) is the five-minute version: read-only commands, and a list of XiaoZhi C3 and S3 boards.

Maybe — we've only run this on the AI Passport, so we can't promise. If your board has a mic, a
speaker, ≥4 MB flash and a button, the audio path can work. The one thing only measuring can answer is
memory. Check this first:

| You need | Why |
|---|---|
| **8 MB flash** | the app is ~3.2 MB; 4 MB is very tight (single app, no over-the-air slot) |
| **I2S microphone and speaker** | the same ES8311 codec as ours is easiest |
| **One button** | hold to talk |
| **A colour screen** | a small black-and-white screen means redrawing the UI — the largest job |

After your board's own footprint, can a reply still hold its working memory *and* a single contiguous
block for each encrypted chunk? Measure the least-free heap during a reply, and the largest free block
right after a reconnect. If either can't clear a chunk, be honest and keep it text-only — don't ship a
build that drops the connection on every reply.

## The numbers: our card, measure your own

These are measured on a real AI Passport, on our public builds (v0.1.0, v0.2.0 and the test builds between them),
or are constants in the source.
**A different board must be measured again.**

| | Value | Source |
|---|---|---|
| Free heap, idle and connected | ~62 KB | measured |
| Largest free block, idle | ~46 KB | measured (idle, overnight); a memory-split test build showed ~38.9 KB |
| Heap a reply uses while it plays | ~44 KB = ~8 KB ring + ~14 KB decoder + ~21–23 KB the connection borrows | source + measured |
| Won't start speaking unless this would remain | ~30 KB, once the decoder and ring are taken | source (`KEEP_FREE`) |
| So: free heap needed to start speaking | ~53 KB = 30 KB `KEEP_FREE` + ~14.3 KB decoder + ~8.2 KB ring | source |
| Contiguous block each encrypted chunk needs | ~8.4 KB (the chunk's own size; the framework allocates one per chunk — not a setting of ours) | measured |
| App size / flash layout | ~3.2 MB app; 8 MB holds two app slots, 4 MB only one and tightly | measured |

## Memory: copy it, then go deeper

Two levels. Level A is the handful of settings you can copy almost as-is. Level B is how to take it
further on your own board.

### A. Copy this first

These are the memory lines of `sdkconfig.voice`. Each is a setting, not code. The Wi-Fi lines you can
copy as they are; the stack lines you should measure on your own board first (see the warning under
the table).

| Line | Why | Roughly saved |
|---|---|---|
| `CONFIG_ESP_WIFI_SOFTAP_SUPPORT=n` | The card is never an access point | not measured on its own |
| `CONFIG_ESP_WIFI_STATIC_RX_BUFFER_NUM=3` | Two fewer always-held receive buffers; the dynamic ones grow on demand | ~3.2 KB (2 × ~1.6 KB, per the IDF docs) |
| `CONFIG_ESP_WIFI_RX_BA_WIN=3` | Block-ack window sized to match those buffers | not measured on its own |
| `CONFIG_LV_DRAW_THREAD_STACK_SIZE=3584` | Drawing thread's stack, trimmed to what it uses | not measured on its own — it has run in every release, but its own leftover was never measured separately, so measure before trusting this one |
| `CONFIG_ESP_TIMER_TASK_STACK_SIZE=3072` | Timer task, mostly unused when measured | ~0.5 KB (from the IDF default 3584) |
| `CONFIG_LWIP_TCPIP_TASK_STACK_SIZE=2560` | Network task, mostly unused when measured | not measured on its own |
| `CONFIG_FREERTOS_IDLE_TASK_STACKSIZE=768` | Idle task | ~0.75 KB (from the IDF default 1536) |
| `CONFIG_ESP_SYSTEM_EVENT_QUEUE_SIZE=16` | Shorter event queue | not measured on its own |

**The stack numbers are what *our* card, with *this* SDK, had left unused when we measured.** A
different board or SDK leaves different amounts. **Measure yours first — copying a stack that is too
small crashes the task.**

### B. Go deeper

1. **How to measure.** On the card: `heap_caps_get_free_size` (free total right now),
   `heap_caps_get_largest_free_block` (the largest single contiguous block right now),
   `heap_caps_get_minimum_free_size` (the lowest the free total has reached *since boot* — so reboot,
   then do one reply, to pin the dip on speaking), and `uxTaskGetStackHighWaterMark(task)` for each
   task's never-used stack. **On ESP-IDF that last value is already in bytes** (its `StackType_t` is
   one byte) — unlike plain FreeRTOS, which returns words, so do **not** multiply by 4. (Stack sizes
   you pass to `xTaskCreate` are in bytes on ESP-IDF too.)
2. **Order.** Measure a baseline → change **one** thing → measure again on the same card and Wi-Fi →
   keep it only if free and largest are no worse and the task still has headroom; otherwise put it back.
3. **The bottom lines.** Each incoming encrypted chunk needs **one contiguous block of about 8.4 KB**
   — don't let the largest free block fall near that while connected. Keep the "won't start speaking"
   gate (`KEEP_FREE`, ~30 KB) so a reply never begins without room to finish. On the **bigger** tasks
   leave roughly 1.5 KB above the measured high-water mark; a tiny task like idle (768 B here) is
   judged by its own measured leftover, not by that rule.
4. **What didn't pay off.** A bigger ring buffer (16 KB) left **8 KB *less* free** while speaking —
   net worse, so it stays at 8 KB. (Other, larger savings we've written about were measured on a
   different, non-public build — don't carry those numbers over as if they were this one's.)
5. **Still open, if you want to dig in.** Can you predict *before* it happens that the next moment
   will run short, and warn instead of dropping? Can the screen's drawing buffer shrink further
   without artefacts? Can several small tasks be merged into one to save the per-stack overhead? Can
   the decoder's block be kept and reused across replies instead of freed and taken again? Can the
   memory fragmentation after a reconnect be avoided rather than mended afterward?

## Three rules, every time (safety)

1. **Back up the whole chip first** — a full-size image — before you write anything. Keep it off the
   internet; it can hold Wi-Fi passwords and the device's own keys.
2. **Ask a human before every write** (flash, erase, config to the device). Say which file goes to
   which address and what it overwrites.
3. **Never touch eFuses.** Some boards' stock firmware blows a one-way fuse at boot that permanently
   damages an incompatible board. This firmware writes no eFuse, and neither should your changes.

## Paste this to your AI

```text
Please read OTHER-C3.md and AGENTS.md in https://github.com/Oloid666/ai-passport-muse-voice
My board is ______. This has only worked on the FoloToy AI Passport; don't assume mine works too.
First tell me whether it can run this, what it's missing, and what you're not sure of.
Then let's discuss the changes. Don't touch any eFuse.
Before any write, teach me to back up the whole chip first, and ask me.
```

If the AI says it can't open the GitHub page (it may hit a rate limit), paste the raw-file links
instead: <https://raw.githubusercontent.com/Oloid666/ai-passport-muse-voice/main/OTHER-C3.md> and
<https://raw.githubusercontent.com/Oloid666/ai-passport-muse-voice/main/AGENTS.md>. If that still
fails, paste the whole page's text into the chat.

## Made it work?

Or got stuck? [Fill in a board report](https://github.com/Oloid666/ai-passport-muse-voice/issues/new?template=board-report.yml):
the board's name, how much heap is free when idle, and where it stopped. We'll list what works; we
can't support every board. A ⭐ helps
the next person whose AI said no find this.

---

## 繁體中文摘要

**ESP32-C3 沒有 PSRAM，跑語音助理一般看起來「記憶體不夠」。** 問這張卡裝官方 Muse Gadget SDK，AI 會說回覆只會顯示文字（12/28 實問 Claude）——那是官方版的正確答案。這個專案把**聲音**加上去：卡片一樣跑官方 SDK，但會**念出來**，聲音是 Muse 伺服器合成的，卡片邊收邊播，晶片沒有 PSRAM。卡片是 FoloToy AI Passport（ESP32-C3、8 MB flash、沒有 PSRAM）。有小智（XiaoZhi）C3 或別的 C3 也許能照做，但**只在這塊卡實測過，其他板子沒試過，也不逐塊支援。**

**你可以自己學，也可以叫你的 AI 學。** 兩種讀法：**自己摸**——先看「怎麼放得下」→「聲音三條路」→「往下鑽」，懂了再動手；**有 AI**——直接跳到「Paste this to your AI」，它會讀這頁、`AGENTS.md` 和要改的檔。歸結成三件事：①**照著做**（現成的程式和設定，叫 AI 快速做出來）②**已經打通的**（AI 說官方做不到的，我們在一張真 C3 上做到了）③**往下鑽**（還沒解的題目，給你和你的 AI 繼續研究）。

- **放得下的關鍵**：聲音邊收邊播、不整段放進記憶體；加密連線每一筆需要一整塊**連續約 8.4 KB**，所以空位碎掉時趁沒人用重新連線把它拼回來；真的不夠就只出字，不硬念到斷線；其餘靠縮小各程式工作空間（stack）、關掉用不到的功能、常數資料放 flash。
- **聲音有三條路**：①官方聲音（本專案用的，不用另一台電腦，記憶體最吃緊）②自己的電腦或手機（電腦跑語音引擎經區網送，或手機 App 合成經藍牙送——別人做到了，例如 FalkoWing/muse-passport，我們沒試過這條；聲音自己選，卡片比較省記憶體）③晶片自己合成（要很小的整數模型，可以從開源的 [sanoTTS](https://github.com/Ampixa/sanoTTS) 研究起）。②③的程式沒放在這裡。聽懂和想答案都還是網路上的 Muse，不是離線；用別人的聲音要先取得同意。關於第三條：一邊跑 Muse、一邊自己在晶片上念中文，我們還沒看到第二個，有的話拜託打臉我們；只在晶片上做語音別人早就有、而且比較好聽，那版引擎不在這個 repo。

![讓卡片開口的三條路。第一條，在這個 repo：Muse 的伺服器送來 Muse 自己的聲音。第二條，不在這個 repo：你自己的電腦或手機，送你能合法用的聲音。第三條，不在這個 repo：晶片用很小的聲音模型自己合成。聽懂和想答案，三條路都靠網路上的 Muse。](images/three-ways-zh.png)

- **哪些不用改**：聲音和記憶體那部分跟板子無關；要換的是腳位、按鍵、螢幕、電量。
- **先看你的板子**：8 MB flash（程式約 3.2 MB，4 MB 很擠）、I2S 麥克風和喇叭（跟我們一樣 ES8311 最省事）、一顆按鍵、彩色螢幕（黑白小螢幕要重做畫面，工作最大）。夠不夠記憶體只能上機量。
- **量記憶體**：`heap_caps_get_free_size`（現在剩多少）、`heap_caps_get_largest_free_block`（最大一整塊）、`heap_caps_get_minimum_free_size`（**開機以來**最低，不是這次最低）、`uxTaskGetStackHighWaterMark`（每個 task 沒用到的 stack；**在 ESP-IDF 已經是 bytes，不要再乘 4**，跟原版 FreeRTOS 的 words 不一樣）。大 task 留約 1.5 KB 餘裕，像 IDLE 這種小的照量到的剩量看。
- **安全三句**：先把整片晶片備份起來、每次寫入前先問人、絕不碰 eFuse（有些板子的原廠韌體開機會燒一個改不回來的保險絲，會永久弄壞不相容的板子）。
- 數字是我們這張卡的，換板子要重量：待機約 62 KB；要有約 53 KB 空著才開始念（留給連線 30 KB＋解碼器約 14.3 KB＋緩衝約 8.2 KB）；念的時候約用 44 KB。聲音走原本那條連線，不用再開第二條。

**複製這段貼給你的 AI**（要能上網的）：

```text
請讀 https://github.com/Oloid666/ai-passport-muse-voice 的 OTHER-C3.md 和 AGENTS.md。
我的板子是＿＿＿。它只在 FoloToy AI Passport 上成功過，不要假設我的也行。
先告訴我：能不能跑、缺什麼、你不確定什麼。然後再跟我討論怎麼改。
不要碰 eFuse。任何寫入之前，先教我備份整片，並問過我。
```

AI 打不開連結的話，改貼原始檔：<https://raw.githubusercontent.com/Oloid666/ai-passport-muse-voice/main/OTHER-C3.md>。做成了、或卡住了，都可以[填板子回報](https://github.com/Oloid666/ai-passport-muse-voice/issues/new?template=board-report.yml)；不保證每塊都能幫。
