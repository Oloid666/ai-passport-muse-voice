# Quick check: can my board talk with Muse? · 我的板子行不行，快速排查

[中文在下面](#中文)

For **ESP32-C3** boards first, and **ESP32-S3 XiaoZhi (小智)** boards along the way. Five minutes, and nothing here writes to the board.

**What we have really run:** one C3 (FoloToy AI Passport, this repo's firmware) and one S3 (M5Stack StackChan, the official SDK). **Everything else on this page is read from source code, not tried on a board.**

## 1. The short answer

| Your board | Answer |
|---|---|
| **FoloToy AI Passport** | Yes. Use [FLASH.md](FLASH.md). |
| **Another C3**, 8 MB flash, I2S mic and speaker, colour screen | Maybe. It needs its own board file; **don't flash our files**. Go to step 2. |
| **C3 with a black-and-white OLED** | Hard: the whole screen has to be redrawn. |
| **C3 with 4 MB flash** | Not as it is: the app alone is about 3.2 MB. |
| **S3 with PSRAM** | Start with the [official Muse SDK](https://github.com/meta/muse-gadget-sdk), not this repo. [See S3](#4-esp32-s3-xiaozhi-boards). |
| **4G only, no Wi-Fi in its firmware** | No: the SDK has no 4G. |

## 2. Look before you touch it (read-only)

You need `pip install esptool` (version 5; version 4 writes `flash_id` and so on) and the board's [serial port](FLASH.md#0-before-you-start--開始之前). If it doesn't connect, hold **BOOT**, press **RESET**, let go of **BOOT**.

```sh
esptool -p PORT flash-id
```

```sh
esptool -p PORT get-security-info
```

| Look for | Good | Stop |
|---|---|---|
| `Chip type` | `ESP32-C3` or `ESP32-S3` | anything else: this page isn't for it |
| `Detected flash size` | `8MB` or more | `4MB` |
| `Features` (S3) | `Embedded PSRAM 8MB` | no PSRAM: memory is as tight as on a C3 |
| `Secure Boot` | `Disabled` | `Enabled`: it won't start firmware that isn't the maker's |
| `Flash Encryption` | `Disabled` | `Enabled`: a backup is unreadable elsewhere, and plain files won't start |

Then check with the maker's page or your eyes: an **I2S mic and speaker** (an ES8311 chip is the easiest, it's what ours has), a **button**, and a **colour screen** with a known driver (ST7789 is ours).

Trust the flash size that `esptool` reports over the one in a shop page or in XiaoZhi's code: most XiaoZhi boards don't state theirs there.

## 3. ESP32-C3 XiaoZhi boards

> 🔴 **The XiaoZhi firmware of five C3 boards blows a one-way fuse at start-up** (`ESP_EFUSE_VDD_SPI_AS_GPIO`). XiaoZhi's own comment says it permanently damages boards it isn't made for. **Never try their firmware on another board "to see if it works".**

Names are the folders in XiaoZhi's [`main/boards`](https://github.com/78/xiaozhi-esp32/tree/main/main/boards).

| Board | Screen | Its XiaoZhi firmware blows the fuse | To run Muse with voice |
|---|---|---|---|
| `folotoy/ai-passport` | 240×320 colour | no | **works, this repo** |
| `lckfb/szpi-esp32c3` | 320×240 colour | no | **the likeliest next one**: same codec and screen driver as ours, 8 MB. Needs a board file |
| `surfer-c3-1.14tft` | 240×135 colour | 🔴 yes | board file; small screen |
| `magiclick/c3`, `magiclick/c3-v2` | 128×128 colour | 🔴 yes | board file; very small screen |
| `kevin/c3` | none | 🔴 yes | board file; no screen for captions or pairing |
| `xmini/c3` | 128×64 black-and-white | 🔴 yes | redraw the whole screen |
| `xmini/c3-v3` | 128×64 black-and-white | no | redraw the whole screen |
| `xmini/c3-4g` | 128×64 black-and-white | no | no: 4G only |
| `espressif/esp-hi` | 160×80 colour | no | no: 4 MB flash |

`xmini` has three versions with **different pins**. Find out which one you have before anything else.

On a C3 the last question is always memory, and only the board can answer it. With Muse connected and idle, you want about **62 KB free with a 46 KB piece in it** (ours); a reply won't start below about **53 KB**. How it fits, and what to copy: [OTHER-C3.md](OTHER-C3.md).

## 4. ESP32-S3 XiaoZhi boards

Memory is rarely the problem here. The question is whether the official SDK already knows your board.

- **It does (30 of them)**: build the official SDK with the config below.
- **It doesn't, but every part is one the SDK already drives (70)**: someone has to write one board file and one config. The SDK explains how: [Adding a device](https://github.com/meta/muse-gadget-sdk/blob/main/esp32/devices/AGENTS.md).
- **A screen or sound driver is missing (13)**: that, plus bringing the driver over.
- **Black-and-white, e-paper or LED-matrix screen (12)**: the screen has to be redrawn.
- **Not as it is (6)**: 4G only, or 4 MB flash.

**About the voice.** On our one S3 board the official SDK's hold-to-talk replies came as captions, not speech, and live voice calls weren't open to our account (28 December 2026). Yours may differ. **The files in this repo's releases are for a C3 and won't start on an S3.**

<details>
<summary>Already in the official SDK: board → config</summary>

| XiaoZhi's name | Config in `esp32/devices/` (after `sdkconfig.`) |
|---|---|
| `alientek/atk-dnesp32s3-box` | `muse-atk-dnesp32s3-box` |
| `alientek/atk-dnesp32s3-box2-wifi` | `muse-atk-dnesp32s3-box2` |
| `dfrobot/df-k10` | `muse-dfrobot-unihiker-k10` |
| `espressif/esp-vocat` | `muse-esp-vocat-1-2` |
| `espressif/esp32-s3-box-3` | `muse-espressif-box-3` |
| `freenove-esp32s3-display-2.8-lcd` | `muse-fnk0104b` |
| `m5stack/atom-echos3r` | `muse-m5stack-voices3r` |
| `m5stack/atoms3-echo-base` | `muse-m5stack-atoms3` |
| `m5stack/cardputer` | `muse-m5stack-cardputer-v11` |
| `m5stack/cardputer-adv` | `muse-m5stack-cardputer-adv` |
| `m5stack/core-s3` | `muse-m5stack-cores3` |
| `m5stack/stackchan` | `muse-m5stack-stackchan` |
| `m5stack/stick-s3` | `muse-m5stack-sticks3` |
| `m5stack/stopwatch` | `muse-m5stack-stopwatch` |
| `seeed/xiao-esp32s3-respeaker-xvf3800` | `seeed-respeaker-xvf3800` |
| `sensecap-watcher` | `muse-sensecap-watcher` |
| `waveshare/esp32-s3-epaper-1.54` (esp32-s3-epaper-1.54-v2) | `waveshare-s3-epaper-154` |
| `waveshare/esp32-s3-rlcd-4.2` | `muse-waveshare-s3-rlcd42` |
| `waveshare/esp32-s3-touch-amoled-1.43c` | `muse-waveshare-s3-143c` |
| `waveshare/esp32-s3-touch-amoled-1.75` | `muse-waveshare-s3-175` |
| `waveshare/esp32-s3-touch-amoled-1.75` (esp32-s3-touch-amoled-1.75c) | `muse-waveshare-s3-175c` |
| `waveshare/esp32-s3-touch-amoled-1.8` | `muse-waveshare-s3-18` |
| `waveshare/esp32-s3-touch-amoled-2.06` | `muse-waveshare-s3-206` |
| `waveshare/esp32-s3-touch-amoled-2.16` | `muse-waveshare-s3-216` |
| `waveshare/esp32-s3-touch-lcd-1.46` | `muse-waveshare-s3-146` |
| `waveshare/esp32-s3-touch-lcd-1.85b` | `muse-waveshare-s3-185b` |
| `waveshare/esp32-s3-touch-lcd-1.85c` | `muse-waveshare-s3-185c` |
| `waveshare/esp32-s3-touch-lcd-3.49-v2` | `muse-waveshare-s3-lcd349` |
| `waveshare/esp32-s3-touch-lcd-3.5` | `muse-waveshare-s3-lcd-35` |
| `xorigin/aipi-lite` | `muse-aipi` |

</details>

<details>
<summary>No new driver needed, but no board file yet</summary>

`alientek/atk-dnesp32s3`, `alientek/atk-dnesp32s3-box0`, `alientek/atk-dnesp32s3-box2-4g`, `alientek/atk-dnesp32s3-box3`, `bread-compact-wifi-lcd`, `bread-compact-wifi-s3cam`, `chd/chd-esp32s3-box`, `chd/chd-esp32s3-eye`, `cyberai/cyber-vocat-v2.0`, `cyberai/cyber-vocat-v2.1`, `dfrobot/df-s3-ai-cam`, `doit-s3-aibox`, `du-chatx`, `electron-bot`, `espressif/esp-sparkbot`, `espressif/esp32-s3-box`, `espressif/esp32-s3-korvo-2-v3.0`, `genjutech-s3-1.54tft`, `kevin/sp-v4-dev`, `labplus/ledong-v2`, `labplus/mpython-v3`, `lc-s3-wifi-1.54tft`, `lceda-course-examples/eda-super-bear`, `lceda-course-examples/eda-tv-pro`, `lckfb/szpi-esp32s3`, `lilygo/t-cameraplus-s3` (lilygo-t-cameraplus-s3), `lilygo/t-display-s3-pro-mvsrlora`, `m5stack/atoms3r-cam-m12-echo-base`, `m5stack/atoms3r-echo-base`, `m5stack/atoms3r-echo-pyramid`, `m5stack/chain-captain`, `magiclick/2p4`, `magiclick/2p5`, `minsi-k08-dual`, `movecall/cuican-esp32s3`, `movecall/moji-esp32s3`, `nologo/xingzhi-abs-2.0`, `nologo/xingzhi-cube-0.85tft-wifi`, `nologo/xingzhi-cube-1.54tft-ml307`, `nologo/xingzhi-cube-1.54tft-wifi`, `nologo/xingzhi-metal-1.54-wifi`, `nulllab-ai-vox-v3`, `ostb-2st-wifi-double-mic-en`, `otto-robot`, `quandong/esp32-s3-spi-2.8`, `quandong/esp32-s3-spi-4.0`, `rymcu/bigsmart`, `seeed/xiao-esp32s3-respeaker-xvf3800` (xiao-esp32s3-respeaker-flex-circular-48k), `spotpear/sp-esp32-s3-1.28-box`, `spotpear/sp-esp32-s3-1.54-muma`, `taiji-pi-s3`, `waveshare/esp32-s3-audio-board`, `waveshare/esp32-s3-cam` (esp32-s3-cam-2), `waveshare/esp32-s3-lcd-0.85`, `waveshare/esp32-s3-touch-amoled-1.32`, `waveshare/esp32-s3-touch-amoled-1.8-v2`, `waveshare/esp32-s3-touch-lcd-1.54`, `waveshare/esp32-s3-touch-lcd-1.83`, `waveshare/esp32-s3-touch-lcd-1.85`, `waveshare/esp32-s3-touch-lcd-3.49`, `waveshare/esp32-s3-touch-lcd-3.5b`, `waveshare/esp32-s3-touch-lcd-4.3c`, `waveshare/esp32-s3-touch-lcd-4b`, `waveshare/esp32-s3-touch-lcd-7c`, `wksmart/wk-quadruped-robot`, `yunliao-s3`, `zhengchen/1.54tft-ml307`, `zhengchen/1.54tft-wifi`, `zhengchen/cam`, `zhengchen/cam-ml307`

Easiest to begin with, because all the pins we could compare match an official board: `ostb-2st-wifi-double-mic-en` (→ `muse-vn-s3-183`), `quandong/esp32-s3-spi-2.8` (→ `muse-fnk0104b`), `alientek/atk-dnesp32s3-box2-4g` (→ `muse-atk-dnesp32s3-box2`, on Wi-Fi). Matching pins don't make it the same board.

</details>

<details>
<summary>The harder ones</summary>

**Missing a driver:** `alientek/atk-dnesp32s3m-wifi`, `espressif/esp32-s3-box-lite`, `espressif/esp32-s3-lcd-ev-board` (esp-s3-lcd-ev-board-1p4), `espressif/esp32-s3-lcd-ev-board-2`, `jiuchuan-s3`, `kevin/yuying-313lcd`, `lcdwiki-es3c35p`, `lilygo/t-circle-s3`, `lilygo/t-circle-s3-v11`, `mixgo-nova`, `quandong/esp32-s3-qspi-3.5`, `waveshare/esp32-s3-touch-rlcd-4.2b`, `waveshare/esp32-s3-touch-rlcd-4.2c`

**Screen to redraw:** `bread-compact-ml307`, `bread-compact-wifi`, `hu-087`, `kevin/box-2`, `lceda-course-examples/eda-robot-pro`, `maza-ai/esp32-s3`, `nologo/xingzhi-cube-0.96oled-ml307`, `nologo/xingzhi-cube-0.96oled-wifi`, `waveshare/esp32-s3-epaper-3.97`, `waveshare/esp32-s3-rgb-matrix`, `wksmart/wk-esp32s3-dev`, `zectrix/zectrix-s3-epaper-4.2`

**Not as it is:** `alientek/atk-dnesp32s3m-4g`, `bread-compact-nt26`, `espressif/esp32-s3-korvo-2-v3.0-rndis`, `guition/jc4827w543` (guition-jc4827w543), `nologo/xingzhi-cube-0.85tft-ml307`, `waveshare/esp32-s3-epaper-1.54` (esp32-s3-epaper-1.54-v1)

</details>

## 5. It's running, but…

| What you see | Most likely | Do this |
|---|---|---|
| Doesn't start, or restarts over and over | file for another chip or board, or written to the wrong address | write your backup back; then read the first lines of the serial log |
| Starts, screen black | backlight pin, or the wrong screen driver | compare with XiaoZhi's `config.h` for **your version** |
| Colours inverted, picture shifted or mirrored | screen settings | invert, offset and mirror settings in the board file |
| No sound at all | amplifier's enable pin, or mic and speaker data pins swapped | play a test tone before trying Muse |
| `Open Muse app` | your Muse is asleep | say something to it in the app |
| `CAN'T KEEP UP` | the recording goes up slower than you talk | press and say it again; try another network |
| **Captions, no voice** | on a C3: memory. The log says `text only: free …, largest …` | send us both numbers; ways to free memory are in [OTHER-C3.md](OTHER-C3.md#a-copy-this-first) |
| Captions, no voice, on an S3 with the official SDK | that's how ours behaved too | see [About the voice](#4-esp32-s3-xiaozhi-boards) |
| Connection drops when a reply starts | no unbroken block for the encrypted data | look at `largest`, not at the free total |

More for the AI Passport: [FLASH.md, "If something goes wrong"](FLASH.md#if-something-goes-wrong--遇到問題).

## 6. Before you write anything

1. **Back up the whole chip**, and check that the file is as big as the flash (8 MB = 8,388,608 bytes, 16 MB = 16,777,216). It holds Wi-Fi passwords and keys: never upload it.

   ```sh
   esptool -p PORT read-flash 0 ALL backup.bin
   ```

2. **Never write eFuses.** There is no undo, and a backup doesn't help.
3. Ask before each write: which file, to which address.

## Let your AI do the checking

```text
Read CHECK-BOARD.md and OTHER-C3.md in https://github.com/Oloid666/ai-passport-muse-voice
My board is ______ (chip ____, flash ____, PSRAM ____, screen ____).
Go through CHECK-BOARD.md step by step with read-only commands only.
Tell me: can it run Muse, what is missing, and what you are not sure of.
Most of that page is read from source code, not tested, so don't promise it works.
No writes, no erase, no eFuse.
```

Got further, or stuck? [Fill in a board report](https://github.com/Oloid666/ai-passport-muse-voice/issues/new?template=board-report.yml). We can't support every board, but it helps the next person.

<sub>Read on 28 December 2026 from XiaoZhi (`1fd830ad`) and the Muse Gadget SDK (`e1f35d6e`). Both change often; check there if your board isn't listed.</sub>

---

## 中文

主要給 **ESP32-C3**，**ESP32-S3 的小智板子**也一起整理。五分鐘，照著做**不會改到板子**。

**我們真的跑過的只有兩塊**：一塊 C3（FoloToy AI Passport，用這裡的韌體）、一塊 S3（M5Stack StackChan，用官方 SDK）。**其他都是看程式碼判斷，沒有上機試過。**

### 1. 先看答案

| 你的板子 | 答案 |
|---|---|
| **FoloToy AI Passport** | 可以，照 [FLASH.md](FLASH.md) |
| **別的 C3**：8 MB flash、I2S 麥克風和喇叭、彩色螢幕 | 有機會，但要另外寫板子檔，**不要直接燒我們的檔案**。看第 2 步 |
| **C3，黑白 OLED 小螢幕** | 難，整個畫面要重做 |
| **C3，4 MB flash** | 直接用不行，光程式就約 3.2 MB |
| **S3，有 PSRAM** | 從[官方 Muse SDK](https://github.com/meta/muse-gadget-sdk) 開始，不是用這裡的。看第 4 節 |
| **只走 4G、韌體沒有 Wi-Fi** | 不行，SDK 沒有 4G |

### 2. 動手前先看（只讀，不寫）

先裝 `pip install esptool`（第 5 版；第 4 版要寫成 `flash_id` 這種底線），再找出板子的[序列埠](FLASH.md#0-before-you-start--開始之前)。連不上：按住 **BOOT**，按一下 **RESET**，再放開 **BOOT**。

```sh
esptool -p PORT flash-id
```

```sh
esptool -p PORT get-security-info
```

| 看哪一行 | 可以往下 | 先停 |
|---|---|---|
| `Chip type` | `ESP32-C3` 或 `ESP32-S3` | 其他晶片：這頁不適用 |
| `Detected flash size` | `8MB` 以上 | `4MB` |
| `Features`（S3） | `Embedded PSRAM 8MB` | 沒有 PSRAM：記憶體跟 C3 一樣緊 |
| `Secure Boot` | `Disabled` | `Enabled`：不是原廠的韌體開不了機 |
| `Flash Encryption` | `Disabled` | `Enabled`：備份拿到別處讀不了，一般的檔案也開不了機 |

再看規格或實物：**I2S 麥克風和喇叭**（ES8311 最省事，我們就是這顆）、**一顆按鍵**、**彩色螢幕**（我們是 ST7789）。

flash 大小以 `esptool` 讀到的為準。商品頁不一定對，小智的程式裡多半也沒寫。

### 3. ESP32-C3 的小智板子

> 🔴 **有五款 C3，它的小智韌體一開機就會燒掉一個改不回來的保險絲**（`ESP_EFUSE_VDD_SPI_AS_GPIO`）。小智自己的註解寫：會永久弄壞不相容的板子。**不要把這幾款的韌體拿去別的板子「試試看」。**

名字是小智 [`main/boards`](https://github.com/78/xiaozhi-esp32/tree/main/main/boards) 裡的資料夾。

| 板子 | 螢幕 | 它的小智韌體會燒保險絲 | 要讓 Muse 出聲 |
|---|---|---|---|
| `folotoy/ai-passport` | 240×320 彩色 | 不會 | **可以，就是這裡** |
| `lckfb/szpi-esp32c3`（立創實戰派） | 320×240 彩色 | 不會 | **下一塊最有機會**：聲音晶片、螢幕驅動跟我們一樣，8 MB。要寫板子檔 |
| `surfer-c3-1.14tft` | 240×135 彩色 | 🔴 會 | 要寫板子檔，螢幕小 |
| `magiclick/c3`、`magiclick/c3-v2` | 128×128 彩色 | 🔴 會 | 要寫板子檔，螢幕很小 |
| `kevin/c3` | 沒有 | 🔴 會 | 要寫板子檔，沒螢幕看字幕和配對 |
| `xmini/c3` | 128×64 黑白 | 🔴 會 | 畫面整個重做 |
| `xmini/c3-v3` | 128×64 黑白 | 不會 | 畫面整個重做 |
| `xmini/c3-4g` | 128×64 黑白 | 不會 | 不行，只走 4G |
| `espressif/esp-hi` | 160×80 彩色 | 不會 | 不行，flash 只有 4 MB |

`xmini` 有三版，**腳位不一樣**，先弄清楚你是哪一版。

C3 最後都卡在記憶體，只有上機量才知道。連上 Muse、待機時，我們這張空 **62 KB，其中最大一整塊 46 KB**；低於約 **53 KB** 就不會開始念。怎麼放得下、哪些可以照抄：[OTHER-C3.md](OTHER-C3.md#繁體中文摘要)。

### 4. ESP32-S3 的小智板子

S3 通常不是卡記憶體，要看官方 SDK 認不認得你的板子。名單在上面英文第 4 節，點開就看得到。

- **官方已經有（30 款）**：用官方 SDK 和表裡的設定名來編。
- **零件官方都會用，只差板子檔（70 款）**：要寫一個板子檔和一份設定，官方有教：[Adding a device](https://github.com/meta/muse-gadget-sdk/blob/main/esp32/devices/AGENTS.md)。
- **缺螢幕或聲音驅動（13 款）**：除了上面那些，還要搬驅動。
- **黑白、電子紙、LED 點矩陣（12 款）**：畫面要重做。
- **直接用不行（6 款）**：只走 4G，或 flash 只有 4 MB。

**關於聲音**：我們那塊 S3 用官方 SDK，按住講話後**只有字幕、沒有聲音**，即時語音通話也還沒開放給我們的帳號（2026-12-28）。你的不一定一樣。**這裡 Release 的檔案是 C3 用的，燒到 S3 開不了機。**

### 5. 跑起來了，但是……

| 看到什麼 | 最可能是 | 先做這個 |
|---|---|---|
| 開不了機，或一直重開 | 檔案是別的晶片或板子的，或寫錯位址 | 把備份寫回去，再看序列埠最前面幾行 |
| 有開機，螢幕全黑 | 背光腳位，或螢幕驅動不對 | 跟小智**你那一版**的 `config.h` 對照 |
| 顏色相反、畫面偏掉或左右相反 | 螢幕設定 | 改板子檔裡的反色、位移、鏡像 |
| 完全沒聲音 | 放大器的開關腳，或麥克風、喇叭的資料腳接反 | 先播一個測試音，再試 Muse |
| `Open Muse app` | Muse 睡著了 | 到 App 跟它說句話 |
| `CAN'T KEEP UP` | 錄音上傳得比你講得慢 | 再按一次重講，或換個網路 |
| **有字幕、沒聲音** | C3：記憶體不夠。紀錄會寫 `text only: free …, largest …` | 把兩個數字回報給我們；省記憶體的設定看 [OTHER-C3.md](OTHER-C3.md#a-copy-this-first) |
| S3 用官方 SDK，有字幕、沒聲音 | 我們的也是這樣 | 看第 4 節「關於聲音」 |
| 一開始念就斷線 | 沒有夠大的一整塊記憶體給加密連線 | 看 `largest`，不要只看總共剩多少 |

AI Passport 的問題看 [FLASH.md「遇到問題」](FLASH.md#if-something-goes-wrong--遇到問題)。

### 6. 寫入之前

1. **整片備份**，確認檔案跟 flash 一樣大（8 MB＝8,388,608 bytes，16 MB＝16,777,216）。裡面有 Wi-Fi 密碼和金鑰，不要上傳。

   ```sh
   esptool -p PORT read-flash 0 ALL backup.bin
   ```

2. **絕對不要寫 eFuse**。改不回來，有備份也沒用。
3. 每次寫入前先問清楚：哪個檔、寫到哪個位址。

### 叫你的 AI 幫你查

```text
請讀 https://github.com/Oloid666/ai-passport-muse-voice 的 CHECK-BOARD.md 和 OTHER-C3.md。
我的板子是＿＿＿（晶片＿＿、flash＿＿、PSRAM＿＿、螢幕＿＿）。
照 CHECK-BOARD.md 一步一步幫我查，只能用唯讀的指令。
告訴我：能不能跑 Muse、缺什麼、你不確定什麼。
那頁大部分是看程式碼判斷、沒上機試過，不要跟我保證一定行。
不要寫入、不要清除、不要碰 eFuse。
```

做成了或卡住了，都可以[填板子回報](https://github.com/Oloid666/ai-passport-muse-voice/issues/new?template=board-report.yml)。沒辦法每塊都支援，但能幫到下一個人。
