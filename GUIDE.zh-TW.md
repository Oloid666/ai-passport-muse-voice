# ESP32 裝 Muse 卡住了？

[English](GUIDE.md) · **繁體中文**

**第一次玩？[純新手向，從這頁慢慢來](START.zh-TW.md)。**

燒不進去、配對不了、連不上、沒聲音、聲音慢，照著查。要丟給 AI 的話，先看[AI 常在哪裡出錯](#7-交給你的-ai)，那裡有一段可以直接貼。

## 先看這三個

官方回報裡，新手會碰到的問題大致就這三類，依則數排：配對、連線、聲音。

### App 找不到、加不進去

先查這三項：SDK 金鑰**先送進板子**了沒、Muse App 的 **Allow community devices** 開了沒、Wi-Fi 是不是 **2.4 GHz**。還是不行看[第 3 節](#3-配對)。

### `CAN'T REACH MUSE`

先查 **Muse 是不是睡著了**：打開手機的 Muse App 跟它說句話，等它回你，再回板子試一次。

還是不行：Wi-Fi 是不是要先在網頁登入（旅館、公司）？換手機熱點試試。其他原因看[第 4 節](#4-連線)。

### 有字，沒聲音

官方 SDK 按住講話的回覆本來就只有字，所以**沒聲音很正常**，不是壞掉。想測喇叭：有觸控設定頁的板子，到 Settings 的 Developer 頁按 **Test tone**。聲音要自己加，做法看[第 5 節](#5-聲音)。

**按了 Test tone 也沒聲音**：看音量和靜音，再確認韌體是不是給你這一塊板子的，型號差一個字母也不行。

---

**資料從哪來**：我們看過[官方 SDK](https://github.com/meta/muse-gadget-sdk) 全部 153 則問題回報的標題（2026-12-31），挑約 30 則看了內文重點，再翻過約 20 個社群專案的說明。✅ 是我們自己的板子遇過的（C3 的 AI Passport、S3 的 StackChan）；📄 是別人回報、我們沒試過的。這東西改得很快，找問題之前先更新 SDK 和 Muse App。

## 你卡在哪

| 看到什麼 | 看哪節 |
|---|---|
| 完全沒碰過，不知道這是什麼 | [第一次玩](START.zh-TW.md) |
| 還沒買板子 | [1](#1-買之前) |
| 燒不進去、黑畫面、一直重開 | [2](#2-燒錄) |
| App 找不到、加不進去 | [3](#3-配對) |
| `CAN'T REACH MUSE`、`Open Muse app`、401、502 | [4](#4-連線) |
| 有字沒聲音、聲音很慢 | [5](#5-聲音) |
| 字變方框、聽成別國語言 | [6](#6-小問題) |
| 都不像，不知道卡在哪 | [9，看紀錄](#9-看板子的紀錄) |
| 「直接幫我弄好」 | [7](#7-交給你的-ai) |
| 裝好了，想玩更多 | [8](#8-裝好了想玩更多) |

## 1. 買之前

- **第一次玩，買 SDK 已經支援、有 PSRAM 的 ESP32-S3。** 清單在 [esp32/devices](https://github.com/meta/muse-gadget-sdk/tree/main/esp32/devices)。沒有 PSRAM 的板子（多數 C3、C6）會一直跟記憶體搏鬥。✅
- **差一個字母就是不同板子。** 微雪的 1.75 和 1.75C 聲音晶片接法不同，燒錯會正常開機、看起來都對，就是沒聲音。📄 [rafath11](https://github.com/rafath11/muse-gadget-voice)
- **先確認你能用 Muse**：你的國家要有 App，帳號要能建立 [SDK 金鑰](https://gadgets.muse.ai/settings/sdk-tokens)。有人整台做好才發現不行。📄 [#157](https://github.com/meta/muse-gadget-sdk/issues/157)、[#190](https://github.com/meta/muse-gadget-sdk/issues/190)、[#917](https://github.com/meta/muse-gadget-sdk/issues/917)
- **已經有 FoloToy AI Passport**：用[這個專案](README.zh-TW.md)。**不確定自己的板子**：看 [CHECK-BOARD.md](CHECK-BOARD.md#中文)，五分鐘，只讀不寫。
- 想要每一步都有、連購買連結都有：[JJenglert1/esp32-muse-agent](https://github.com/JJenglert1/esp32-muse-agent)（英文），寫給不會寫程式的人。📄

## 2. 燒錄

1. **先備份整顆晶片。** 有些板子裡有拿不回來的金鑰。備份檔裡有 Wi-Fi 密碼，不要上傳。✅
2. **最簡單的方法**：官方[網頁燒錄](https://meta.github.io/muse-gadget-sdk/)，用電腦的 Chrome 或 Edge。

| 狀況 | 試試看 |
|---|---|
| 找不到連接埠 | 換一條能傳資料的 USB 線，有些線只能充電 |
| 連不上板子 | 按住 **BOOT**，點一下 **RESET**，再放開 **BOOT** 📄 |
| 只寫了 `0x20000`，開不了機 | 那是「更新」，板子上要先有 Muse 韌體。改做完整安裝（清除前先備份） |
| 出現 "This chip is ESP32-…, not …" | 編成別顆晶片的了：`idf.py set-target` 📄 |
| 編譯出錯 | SDK 說明要 ESP-IDF v6.0.3；資料夾路徑不要有空格 📄 |
| 開機後沒動靜，也沒有藍牙 | 板子沒有 PSRAM，卻用了有 PSRAM 的設定。看 [OTHER-C3.md](OTHER-C3.md) 📄 |

## 3. 配對

照順序檢查，多半卡在前三項。

1. **先送金鑰，再用手機。** 配對前要先把 SDK 金鑰送進板子，板子螢幕不一定會提醒你。用複製貼上；顯示 `ok` 只代表格式對。✅
2. **Muse App**：Settings › Devices，打開 Developer mode 和 **Allow community devices**。✅
3. **板子要你按鍵時就按**，等太久會取消（我們的是 60 秒）。✅
4. **只能用 2.4 GHz 的 Wi-Fi**，密碼用貼的。又跳回「Set up Wi-Fi」就是密碼錯，或那個 Wi-Fi 只有 5 GHz。iPhone 熱點要打開**最大化相容性**。✅
5. **以前配對過**：在 Muse App 和手機的藍牙設定都刪掉，板子重開再試。不要從手機的藍牙設定去連它，連了 App 反而找不到。📄 [#99](https://github.com/meta/muse-gadget-sdk/issues/99)
6. **還是不行**：換一支手機。有些手機連上後什麼都不送。📄 [#137](https://github.com/meta/muse-gadget-sdk/issues/137)

## 4. 連線

| 看到什麼 | 多半是 | 怎麼做 |
|---|---|---|
| `Open Muse app` | 多半是還沒配對好 | 先做完[第 3 節](#3-配對)；配對過的話，在 Muse App 跟它說句話 📄 |
| `Can't reach Muse`，或放很久後出現 **502** | Muse 可能睡著了 | 在 Muse App 跟它說句話，等一下 ✅；也有人約 10 分鐘後自己好 📄 [#990](https://github.com/meta/muse-gadget-sdk/issues/990) |
| **401**、"token rejected" | 金鑰錯了、刪掉了，或不被接受 | 做一把新的送進板子，**再重新配對一次**（多數板子按住鍵 5 秒清掉舊的，回 Muse App 重加）。板子設定裡如果有「Device token」，留空 📄 |
| 配對成功，卻一直連不到 | 要先在網頁登入的 Wi-Fi（旅館、公司） | 改用手機熱點 ✅ |
| Wi-Fi 正常，卻馬上出現 `Can't reach Muse's server` | 常常是記憶體：沒有夠大的連續空位 | 更新 SDK；看紀錄裡「最大一塊」，不是看總共剩多少 📄 [#351](https://github.com/meta/muse-gadget-sdk/issues/351)、[#384](https://github.com/meta/muse-gadget-sdk/issues/384) |
| `CAN'T KEEP UP` | 錄音上傳比你講話慢；沒有 PSRAM 的板子也可能是記憶體 | 再講一次、換網路 ✅；C3 看 [OTHER-C3.md](OTHER-C3.md) |

## 5. 聲音

**有字沒聲音**：官方 SDK 按住講話的回覆本來就只有字，聲音要自己加。✅ 如果按了設定裡的 Test tone 也沒聲音：先看音量和靜音，再確認韌體是不是給你這一塊板子的。

**聲音很慢**：通常是等整段做好或下載完才播。兩個改法：一句一句送、收到多少先播多少。

| 你的板子 | 看哪裡 | 需要 |
|---|---|---|
| **C3，沒有 PSRAM** | [這個專案](README.zh-TW.md)：Muse 自己的聲音，邊收邊播，我們測試時文字好了之後 1～1.7 秒開口。只在 AI Passport 上試過 ✅ | 不用電腦、不用付費 API |
| **S3**，用自己的電腦 | [rafath11/muse-gadget-voice](https://github.com/rafath11/muse-gadget-voice)：一句一句念，4.7 秒縮到約 1.2 秒 📄 | 同一個網路裡的電腦 |
| **S3**，用 ElevenLabs | [wupsbr/waveshare-muse-gadget-sdk](https://github.com/wupsbr/waveshare-muse-gadget-sdk)：微雪 1.85C、1.43C、AMOLED 1.8，約 1 秒 📄 | API 金鑰 |
| **S3**，用 OpenAI | [JJenglert1/esp32-muse-agent](https://github.com/JJenglert1/esp32-muse-agent)：一步一步教，AMOLED 1.8 V2 📄 | API 金鑰 |
| **S3**，接了 ElevenLabs 還是沒聲音 | [dep/muse-11labs-s3-175c](https://github.com/dep/muse-11labs-s3-175c)：金鑰、聲音 ID、分段回應、憑證 📄 | API 金鑰 |

秒數是各作者自己量的，量法不同，不要拿來排名。**這個 repo 的檔案是給 C3 的，不要燒進 S3。** 用付費 API 的話，先設花費上限。

## 6. 小問題

- **中文、日文、韓文變方框**：韌體裡沒有字型。自己編官方 SDK 時加 `MUSE_CJK=1`。✅（這個專案的韌體目前還沒有韓文。）
- **聽成別國語言**：有人回報越南文會這樣，還沒解決。📄 [#164](https://github.com/meta/muse-gadget-sdk/issues/164)
- **講話講到一半關機、念到一半螢幕變暗**：SDK 都修過了，更新就好。📄 [#277](https://github.com/meta/muse-gadget-sdk/issues/277)、[#281](https://github.com/meta/muse-gadget-sdk/issues/281)
- **不要給別人**：SDK 金鑰、API 金鑰、整顆備份檔、編進金鑰的韌體檔。外流了就到網站刪掉，重做一把，再重新配對。
- **想拿去賣**：先讀 [Gadget SDK Terms](https://gadgets.muse.ai/sdk-terms)；這個專案只限個人、非商業使用。

## 7. 交給你的 AI

可以，但它常在這幾個地方出錯。整理自我們自己的經驗和別人的紀錄，不是統計。

| 它可能會 | 你要做的 |
|---|---|
| **說「不行」，或叫你多架一台電腦** | 把這頁網址貼給它，再問一次。我們問了 Claude 9 次，它都沒自己找到這個專案，看過之後 9 次都改了答案 |
| **猜錯板子** | 給它板子背面的字和購買頁，要它先說出晶片和設定檔的名字。差一個字母就會沒聲音 |
| **直接清除或寫入** | 先備份。每次寫入前，要它說清楚哪個檔寫到哪個位址，你說好才做 |
| **說「完成了」** | 它看不到螢幕，也聽不到喇叭。你要告訴它實際看到、聽到什麼，一次只改一項 |
| **一直改程式** | 問題常常不在程式。先查最上面那三個，再讓它改 |
| **要你貼金鑰** | 不要貼進對話。自己在終端機或網頁燒錄那頁輸入 |

把這段貼給它：

```text
請讀 https://github.com/Oloid666/ai-passport-muse-voice/blob/main/GUIDE.zh-TW.md
我的板子是 ______（晶片、PSRAM、flash、螢幕），我看到的狀況是 ______。
照對應的那一節檢查，告訴我最可能的原因、你有多確定、第一個該檢查什麼。
先做只讀的檢查。參考最接近我板子的專案，不要燒別顆晶片的檔案。
如果是聲音慢，先量三個時間：文字好了、收到第一段聲音、真的出聲。再改成邊收邊播，先存 0.3～0.5 秒就開始播。
不要叫我把金鑰、API key、Wi-Fi 密碼貼進對話，也不要放進 git。
寫入之前，先教我備份整顆晶片，說清楚哪個檔寫到哪個位址，問過我再做。絕對不要寫 eFuse。
```

## 8. 裝好了，想玩更多

由簡單到難。📄 是官方寫的，我們沒試過。

- **調亮度、音量**：官方[網頁燒錄](https://meta.github.io/muse-gadget-sdk/)那頁的 Device settings，接 USB 就能改。📄
- **讓它開口講話**：看[第 5 節](#5-聲音)。
- **喊「Hey Muse」就能講**：有 PSRAM、有觸控或按鍵選單的板子可以，但要自己編譯，網頁燒錄的版本沒有。開著會比較耗電。[官方說明](https://github.com/meta/muse-gadget-sdk/blob/main/esp32/README.md) 📄
- **換成你自己的 Muse 樣子**：官方還在實驗。[說明](https://github.com/meta/muse-gadget-sdk/blob/main/esp32/docs/avatar-sources.md) 📄
- **接感測器、燈、按鈕**：看官方 [Hack and extend it](https://github.com/meta/muse-gadget-sdk/blob/main/esp32/README.md#hack-and-extend-it)。📄

改之前先留一份現在能用的版本，改壞了才回得去。

## 9. 看板子的紀錄

板子一邊做事，一邊把過程寫成**紀錄（log）**，從 USB 傳到電腦。看不出卡在哪的時候，這個最有用。

**怎麼打開（不用裝軟體）：** 📄 照官方程式寫的，我們還沒拿板子試過這條路。

1. 板子接 USB，用電腦的 Chrome 或 Edge 打開官方[網頁燒錄](https://meta.github.io/muse-gadget-sdk/)，選你的型號。
2. 按 **Connect & install**，選你的板子。這時只是連上，還沒開始裝。
3. 選 **Logs & Console**。**不要按 Install。**
4. 按 **Reset Device**，板子重開，紀錄從頭跑。再做一次出錯的動作，按 **Download Logs** 存檔。

AI Passport 不在官方清單上，照 [FLASH.md](FLASH.md#2-your-sdk-token--填自己的金鑰) 用終端機開。✅

**每行開頭的字母**：I 是一般訊息，W 是警告，E 是錯誤。**W 也要看**，Wi-Fi 連不上、金鑰被拒，官方程式都寫成 W。

| 紀錄裡出現 | 意思 | 怎麼做 |
|---|---|---|
| `control WebSocket connected` | 連上 Muse 了 | 網路和金鑰沒問題，往別處找 |
| `disconnected reason=201` | 找不到那個 Wi-Fi | 名稱對不對、是不是只有 5 GHz、會不會太遠 |
| `disconnected reason=15`、`202`、`204` | 多半是 Wi-Fi 密碼錯；訊號很弱也會這樣 | 重貼密碼，板子拿近一點 |
| `HTTP 401 auth failure` | 金鑰不被接受 | 看[第 4 節](#4-連線) |
| `control WebSocket disconnected`，一直出現 | 跟 Muse 的連線一直斷 | 換手機熱點比較；沒有 PSRAM 的板子也可能是記憶體 |
| `Guru Meditation Error` | 程式當掉了 | 從這行開始，後面整段複製給 AI |
| 開機的那幾行一直重複 | 板子一直重開 | 換 USB 線和插孔，再確認韌體是不是給這塊板子的 |

**貼給別人或 AI 之前，先自己看一遍。** 紀錄裡會有 Wi-Fi 名稱，也可能有你跟 Muse 的對話。金鑰和密碼看到就刪掉。

<sub>社群專案屬於各自的作者。非官方，不是 Meta 做的，也沒有 Meta 背書。</sub>
