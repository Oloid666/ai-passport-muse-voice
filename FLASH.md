# Flashing · 燒錄

> Custom firmware can leave a card that doesn't start and may void its warranty. At your own risk. This replaces FoloToy's firmware and screens until you restore your backup.
> 自製韌體可能讓卡片不能開機，也可能失去保固，請自行承擔風險。裝了以後 FoloToy 原廠的韌體和畫面會被換掉，要靠備份才回得去。

## 0. Before you start · 開始之前

You need Python, a USB-C cable that carries data, your SDK token (see step 2; get it before you erase anything) and esptool:
需要 Python、一條能傳資料的 USB-C 線、你的 SDK 金鑰（看第 2 步；先拿到，再清除卡片），還有 esptool：

```sh
py -m pip install esptool         # Windows (PowerShell)
python3 -m pip install esptool    # macOS, Linux
```

"externally-managed-environment"? Run `python3 -m venv ~/esptool-env`, then `. ~/esptool-env/bin/activate`, and install again. In a new terminal window, run the `activate` line again first.
出現 `externally-managed-environment`：先跑 `python3 -m venv ~/esptool-env`，再跑 `. ~/esptool-env/bin/activate`，然後重裝一次。之後每開一個新的終端機視窗，都要先跑那行 `activate`。

If `esptool` isn't found afterwards, write `py -m esptool` (Windows) or `python3 -m esptool` in its place. The commands here are esptool 5's; older versions spell `read-flash` as `read_flash`, and so on.
裝完如果找不到 `esptool` 這個指令，把它換成 `py -m esptool`（Windows）或 `python3 -m esptool`。這裡是 esptool 5 的寫法；舊版要把 `read-flash` 寫成 `read_flash`，其他指令也一樣。

Put the firmware's files (`merged-0x0.bin`, `app-0x20000.bin`, `SHA256SUMS`) in one folder, and open a terminal there: the commands below read and write files in it. (Windows 11: right-click in the folder > Open in Terminal. macOS, Linux: type `cd `, drag the folder into the terminal window, press Enter.) Check the download first:
把韌體的檔案（`merged-0x0.bin`、`app-0x20000.bin`、`SHA256SUMS`）放在同一個資料夾，在那裡開終端機，下面的指令都在那個資料夾讀檔、存檔。（Windows 11：在資料夾裡按右鍵 → 在終端機中開啟。macOS、Linux：打 `cd ` 再空一格，把資料夾拖進終端機視窗，按 Enter。）先核對下載的檔案：

- Windows (PowerShell): `Get-FileHash *.bin`, then `type SHA256SUMS`: the same long codes, capitals or not. 兩邊的長碼要一樣，大小寫不用管。
- macOS: `shasum -a 256 -c SHA256SUMS`: two lines ending in `OK`. 要有兩行 `OK`。
- Linux: `sha256sum -c SHA256SUMS`: the same. 一樣。

`PORT` below is the card's serial port. Plug the card in, then look it up:
下面的 `PORT` 是卡片的序列埠。把卡片接上電腦後這樣查：

- Windows: Device Manager > Ports (COM & LPT), a name like `COM5`. 裝置管理員 → 連接埠（COM 和 LPT），像 `COM5`。
- macOS: `ls /dev/cu.usbmodem*`
- Linux: `ls /dev/ttyACM*`

Nothing there? Try another cable: many only charge. If the card is switched off, press a button on it.
找不到的話先換一條線，很多線只能充電。卡片如果是關機的，按一下它的按鍵。

`Permission denied` on Linux: run `sudo usermod -aG dialout $USER`, then log out and in. "Port busy": close whatever else has the port open, such as a serial terminal or a flashing web page.
Linux 出現 `Permission denied`：跑 `sudo usermod -aG dialout $USER`，登出再登入。說序列埠被占用：把其他開著它的程式關掉，例如序列埠終端機、燒錄網頁。

## 1. First time: back up, erase, flash · 第一次：備份、清除、燒錄

**Back up first.** The card's own firmware keeps a key in flash that belongs to this one card and can't be downloaded again.
**一定要先備份。** 原廠韌體在卡片裡放了這張卡專屬的金鑰，網路上載不回來。

```sh
esptool --chip esp32c3 -p PORT read-flash 0 0x800000 backup.bin
```

It takes a while. Don't unplug the card until it's done.
要等一陣子，跑完之前不要拔線。

**Never run this line again once the new firmware is on.** It writes over `backup.bin` without asking, and your way back is gone.
**裝了新韌體以後，不要再跑這一行。** 它不會問就直接蓋掉 `backup.bin`，那就回不去了。

`backup.bin` must be exactly **8,388,608 bytes**. Check it before going on:
`backup.bin` 必須正好 **8,388,608 bytes**。往下做之前先檢查：

- Windows (PowerShell): `(Get-Item backup.bin).Length`
- macOS, Linux: `wc -c backup.bin`

A different size: don't go on, back up again. The file holds your Wi-Fi password and the card's key: keep it private, keep a second copy, and never put it in git or upload it.
大小不對就不要往下做，重新備份。這個檔裡有你的 Wi-Fi 密碼和卡片的金鑰：不要給別人，另外留一份，不要放進 git、不要上傳。

Then erase and flash. Erasing is needed because the two firmwares lay out their settings differently. It wipes the whole card, so only go on with the backup checked and copied.
接著清除、燒錄。一定要清除，因為兩種韌體存設定的格式不同。這會把整張卡清空，備份檢查過、也另外存了一份，才往下做。

```sh
esptool --chip esp32c3 -p PORT erase-flash
esptool --chip esp32c3 -p PORT write-flash 0x0 merged-0x0.bin
```

In between, the card has nothing on it, so its screen may stay dark: that's normal. If the second line fails, run it again.
The card restarts by itself, and Muse's screen should come up. If it doesn't, see "If something goes wrong" below.
兩行之間，卡片是空的，螢幕可能不亮，這是正常的。第二行失敗就再跑一次。寫完卡片會自己重開機，螢幕應該出現 Muse 的畫面。沒有的話看下面「遇到問題」。

## 2. Your SDK token · 填自己的金鑰

Make one at [gadgets.muse.ai](https://gadgets.muse.ai/settings/sdk-tokens). Then open a serial terminal; one came with esptool:
到 [gadgets.muse.ai](https://gadgets.muse.ai/settings/sdk-tokens) 建一個。接著開序列埠終端機，裝 esptool 時已經一起裝好了：

```sh
py -m serial.tools.miniterm PORT 115200         # Windows
python3 -m serial.tools.miniterm PORT 115200    # macOS, Linux
```

The card restarts when the terminal opens, and its log runs by. Type or paste this line, with the `>` at the start and your own token, then press Enter. What you type **isn't shown**; that's normal.
終端機一打開，卡片會重開機，畫面上一直跑它的紀錄。貼上或打這一行，開頭的 `>` 要有，後面換成你自己的金鑰，再按 Enter。你打的字**不會顯示**，這是正常的。

```
>sdk_token=mgst_…
```

Somewhere in the log it answers `@sdk_token ok`, and it restarts. `@sdk_token error invalid`: the token wasn't copied whole. No answer: send the line again. Close the terminal with **Ctrl+]**.
紀錄裡會出現 `@sdk_token ok`，然後卡片自己重開機。出現 `@sdk_token error invalid` 是金鑰沒複製完整；沒有回應就再送一次。離開終端機按 **Ctrl+]**。

With another terminal program, set it to end lines with LF or CR+LF. The card ignores a line that ends in CR alone, which is what some browser terminals send.
用別的終端機程式的話，換行要設成 LF 或 CR+LF。只送 CR 的話卡片不會理你，有些網頁版終端機就是這樣。

The token stays on the card: never put it in a file, a build, an issue or a chat with an AI. A token changed later needs pairing again: **Reset pairing** in the menu, then step 3.
金鑰只存在卡片上，不要寫進檔案、編譯、issue，也不要貼給 AI。之後如果換金鑰，要重新配對：選單的 **Reset pairing**，再做一次第 3 步。

## 3. Pair · 配對

**The token first (step 2), the phone after.** A card without a token can't be paired, and its screen doesn't say so.
**先送金鑰（第 2 步），再用手機配對。** 沒有金鑰配不起來，螢幕也不會說。

In the Muse app, turn on **Allow community devices** under **Settings > Devices > Developer mode**, then **Settings > Devices > Add Device**. The app lists the card as `MuseGadget-XXXXXX`; until it's paired, the card's screen shows that name or its last characters. Press OK (the bottom button on the card's right edge) when the screen says **Press**, **ok button**. Its Wi-Fi is 2.4 GHz only; for an iPhone's hotspot, turn on **Maximize Compatibility**.
在 Muse App 的 **Settings > Devices > Developer mode** 打開 **Allow community devices**，再到 **Settings > Devices > Add Device** 新增。App 裡的名字是 `MuseGadget-XXXXXX`；還沒配對時，卡片螢幕上會顯示這個名字或最後幾個字，照著選。螢幕出現 **Press**、**ok button** 時按 OK（右邊最下面那顆）。只支援 2.4 GHz 的 Wi-Fi；用 iPhone 熱點的話，要打開「最大化相容性」。

If the app says it's done, but after a restart the card asks to be set up again, pair it once more. That happened to us once; we don't know why, and the second time it stayed.
App 說配對完成，但卡片重開後又變回還沒配對：再配一次就好。我們遇過一次，原因沒查，第二次就正常了。

Then hold OK, talk, let go. No sound: press DOWN for the menu and check **Speaker** is on and **Volume** isn't 0.
然後按住 OK 講話、放開。沒聲音的話，按 DOWN 開選單，確認 **Speaker** 開著、**Volume** 不是 0。

## More than one Wi-Fi · 多個 Wi-Fi

The card remembers up to 8 networks, by itself: after a restart or a lost connection it tries the last one, then the strongest saved one nearby. A ninth pushes out the one unused for longest. The menu's **Wi-Fi** lists the saved ones: choose one and press OK to change to it. Wi-Fi on and off is at the end of the list. (The list is new in this version.) **Reset pairing** clears every saved network along with the pairing.
卡片最多記 8 個 Wi-Fi，重開機或斷線時自己挑：先試上次用的，沒有就連附近訊號最強、記過的那個。存第 9 個時，最久沒用的會被擠掉。選單的 **Wi-Fi** 會列出記過的，選一個按 OK 就換過去；開和關在清單最後面。（清單是這一版新加的。）**Reset pairing** 會把配對和存過的 Wi-Fi 全部清掉。

The first network comes from the Muse app, in step 3. Once paired, the app can't add another: this firmware refuses a second setup until **Reset pairing**. Add one in either of these ways instead; the pairing stays.
第一個 Wi-Fi 是第 3 步用 Muse App 設的。配對完就不能再用 App 加：這個韌體要先 **Reset pairing** 才接受重新設定。要加的話用下面兩種方法，配對不會動到。

**Over USB (the simpler one).** Open the same terminal as in step 2 and send these lines one at a time, with your own network's name and password. As before, what you type isn't shown.
**用 USB 線（比較簡單）。** 開第 2 步那個終端機，一行一行送，換成你自己的 Wi-Fi 名稱和密碼。一樣，打的字不會顯示。

```
>wifi.ssid=NETWORK NAME
>wifi.pass=PASSWORD
>wifi.connect=
```

- No password on that network: leave out the `wifi.pass` line. 沒有密碼的網路：不要送 `wifi.pass` 那行。
- Each line is answered in the log, ending in `-> ok`. The password isn't in the log, but the network's name is. 每行在紀錄裡都有回應，結尾是 `-> ok`。紀錄不會印密碼，但會印 Wi-Fi 名稱。
- The card then leaves its Wi-Fi and tries the new one. **It's saved even if that fails**, so you can add a network that isn't nearby; the card goes back to a saved one that is. 接著卡片會離開現在的 Wi-Fi，去試新的。**連不上也會存**，所以人不在那裡也能先加；卡片會再連回附近記過的。
- `-> ok` doesn't mean the password is right. Mistyped it? Send all three lines again: the new password replaces the old one. `-> ok` 不代表密碼是對的。打錯就三行重送一次，新密碼會蓋掉舊的。
- To forget one: `>wifi.forget=NETWORK NAME`. **Without a name it forgets them all.** 刪掉一個：`>wifi.forget=Wi-Fi 名稱`。**後面沒寫名稱，會全部刪掉。**
- Type the password yourself, in a window an AI assistant can't see. 密碼自己打，不要讓 AI 助理看到那個視窗。

**Over Bluetooth.** This needs Chrome on a computer or an Android phone, and the SDK's page [`ble_setup.html`](https://github.com/meta/muse-gadget-sdk/blob/7765e00/esp32/tools/muse/ble_setup.html). **We haven't got this way to work**: on a Mac, the box for the pairing code never came up. From the page's own instructions, on a computer:
**用藍牙。** 要用電腦或 Android 手機的 Chrome，還有官方 SDK 的網頁 [`ble_setup.html`](https://github.com/meta/muse-gadget-sdk/blob/7765e00/esp32/tools/muse/ble_setup.html)。**這個方法我們沒有成功過**：在 Mac 上試，輸入配對碼的視窗沒有跳出來。下面是照網頁自己的說明寫的，用電腦做：

1. Download the page. In its folder run `python3 -m http.server 8000 --bind 127.0.0.1` (Windows: `py` for `python3`), then open `http://localhost:8000/ble_setup.html` in Chrome. 下載那個網頁，在它的資料夾跑這行（Windows 把 `python3` 換成 `py`），再用 Chrome 開 `http://localhost:8000/ble_setup.html`。
2. On the card: DOWN for the menu, turn on **Phone setup**. It takes changes for 10 minutes. 卡片按 DOWN 開選單，打開 **Phone setup**，10 分鐘內有效。
3. On the page: **Connect**, choose the card, type the 6-digit code on its screen. 網頁按 **Connect**，選卡片，輸入卡片螢幕上的 6 位數字。
4. Fill in the network's name and password, then **Join**. Don't press **Forget all networks**. 填 Wi-Fi 名稱和密碼，按 **Join**。不要按 **Forget all networks**。

On an iPhone, Safari has no Web Bluetooth; the page says to use the Bluefy browser. The page must also be opened over `https` or from `localhost`, and on a phone `localhost` is the phone itself, so it has to be on an `https` site first. We haven't tried this either.
iPhone 的 Safari 不支援網頁藍牙，官方網頁寫要改用 Bluefy 瀏覽器。網頁也必須用 `https` 或 `localhost` 開；手機上的 `localhost` 是手機自己，不是你的電腦，所以要先把網頁放到 `https` 網站上。這個我們也沒試過。

This section is from the SDK's source. The USB lines, sent by a small script, added an iPhone's hotspot on test builds, one of them of this version; not yet tried on the release build.
這一節是照 SDK 原始碼寫的。USB 的三行在測試版上用小程式送過（包含這一版的測試版），加 iPhone 熱點成功；發佈版還沒試。

## If something goes wrong · 遇到問題

**It says `Open Muse app`.** Your Muse is asleep, and only the app can wake it. Open the Muse app and say something to it; the card keeps trying, connects by itself and shows **Ready** again. For about the first half minute it may still say **Ready**, while OK gives `CAN'T REACH MUSE` (the log says `upgrade rejected: status 502`): do the same. No need to restart it or flash again.
**螢幕顯示 `Open Muse app`。** Muse 睡著了，只有 App 能叫醒它。打開 Muse App 跟它說句話，卡片會一直自己重試，連上後變回 **Ready**。剛睡著的前半分鐘左右，螢幕可能還是 **Ready**，按 OK 卻出現 `CAN'T REACH MUSE`（紀錄裡是 `upgrade rejected: status 502`），做法一樣。不用重開，也不用重燒。

**It was paired, but it's always `CAN'T REACH MUSE`.** The Wi-Fi may be one that asks you to sign in on a web page first, as in hotels and offices. The card can't do that. Use a phone's hotspot instead: add it over USB (see "More than one Wi-Fi"), or choose **Reset pairing** in the menu and pair again on the hotspot. Reset pairing also clears every saved network.
**配對成功，卻一直 `CAN'T REACH MUSE`。** 這個 Wi-Fi 可能要先在網頁登入，像旅館、公司的那種，卡片沒辦法登入。改用手機熱點：用 USB 加一個（看「多個 Wi-Fi」），或在選單選 **Reset pairing**，用熱點重新配對。Reset pairing 也會清掉所有存過的 Wi-Fi。

**It doesn't respond.** Unplug the USB cable and plug it back in. The card has a battery, so that may not restart it; this does, from the computer:
**按了沒反應。** 拔掉 USB 線再插上。卡片裡有電池，拔線不一定會重開；從電腦下這個指令可以讓它重開：

```sh
esptool --chip esp32c3 -p PORT run
```

**A file went to the wrong address.** The card may not start, but it can be written again. These are worked out from how the flash is laid out; we haven't tried them:
**檔案寫錯位址。** 卡片可能開不了機，重寫就好。下面是照 flash 的配置推的，我們沒試過：

- `app-0x20000.bin` on a card that still had FoloToy's firmware: the card most likely won't start. **Don't erase yet.** In this order:
  還是 FoloToy 原廠韌體的卡片，直接燒了 `app-0x20000.bin`：很可能開不了機。**先不要清除**，照這個順序：
  1. **Back up now**, as in step 1, even if you never did before: the card's own key is probably still there. If you already have a `backup.bin` from before, keep that one and skip this. **先備份**，照第 1 步的做法。之前沒備份也要做：卡片專屬的金鑰很可能還在。如果之前已經有 `backup.bin`，留著那份，跳過這步。
  2. Check that the file is 8,388,608 bytes, and copy it somewhere safe. 確認檔案是 8,388,608 bytes，另外存一份。
  3. **Only then** erase, and write `merged-0x0.bin` to `0x0`. Go on with steps 2 and 3 of this page. **最後才**清除，把 `merged-0x0.bin` 寫到 `0x0`，再做這頁的第 2、3 步。

  A backup made this late keeps the key, but FoloToy's program in it is already damaged: to go back you would also need FoloToy's own firmware. 這時才做的備份能留住金鑰，但裡面的原廠程式已經壞了；想回原廠，還要另外找 FoloToy 的韌體。
- `merged-0x0.bin` at `0x20000`: write `app-0x20000.bin` to `0x20000`. Pairing and token stay. 把 `app-0x20000.bin` 寫到 `0x20000`，配對和金鑰還在。
- `app-0x20000.bin` at `0x0`: erase, write `merged-0x0.bin` to `0x0`, then steps 2 and 3 again. 清除，把 `merged-0x0.bin` 寫到 `0x0`，再做一次第 2、3 步。

**The app doesn't finish adding the card.** The card's screen doesn't say why. Check these:
**App 加不進去、卡在一半。** 卡片螢幕不會說原因，照這幾項查：

- **The token.** The screen never says one is missing. Do step 2 again: copy the token afresh and paste the whole line, don't type it. `@sdk_token ok` only means it has the right form, not that it's the right token. **金鑰**：沒送金鑰，螢幕也不會提。重做第 2 步：重新複製、整行貼上，不要用手打。`@sdk_token ok` 只代表格式對，不代表金鑰是對的。
- **The Wi-Fi.** Back at **Set up Wi-Fi** after **Connecting**: the password was wrong, or the network is 5 GHz only. Try again; a wrong password isn't kept. **Wi-Fi**：顯示 **Connecting** 後又回到 **Set up Wi-Fi**，是密碼錯，或那個 Wi-Fi 只有 5 GHz。直接重試就好，錯的密碼不會存下來。
- **The button.** When **Press** comes up, press OK within 60 seconds. Too late: start again from the app. **按鍵**：出現 **Press** 後要在 60 秒內按 OK，過了就從 App 重來。
- **"Couldn't connect" right away.** Check for `@sdk_token ok` first. If the phone paired with this card before, remove it in the Muse app and in the phone's Bluetooth settings, restart the card and add it again. (A guess: we haven't seen this on this card.) **App 馬上說「Couldn't connect」**：先確認有看到 `@sdk_token ok`。手機以前配對過這張卡的話，在 Muse App 和手機的藍牙設定都刪掉，卡片重開後再加一次。（這是猜的，沒在這張卡上重現過。）
- **Allow community devices** is on in the app. App 裡的 **Allow community devices** 有打開。
- The power went off halfway: just pair again. 配對到一半斷電：重新配對就好。

**Every reply is "Sorry, I ran into a problem while responding."** Turn **Speaker** off in the menu and try again. If that helps, Muse's voice is probably off on Meta's side; leave **Speaker** off for now.
**每則回覆都是「Sorry, I ran into a problem while responding」。** 到選單把 **Speaker** 關掉再試。這樣就好了，多半是 Meta 那邊停了聲音，先關著用。

**`MUSE DIDN'T TAKE IT` every time.** Muse's server refused the recording. Check that typing to Muse in the app works, then try with **Speaker** off. If it still fails, please open an issue here with the log line that has the HTTP number.
**每次都出現 `MUSE DIDN'T TAKE IT`。** 是 Muse 伺服器不收這段錄音。先確認在 App 打字有回覆，再把 **Speaker** 關掉試一次。還是不行，請在這裡開 issue，附上紀錄裡有 HTTP 數字的那一行。

**Recording stops while you're still holding OK.** The buttons share one line, and a weak contact can look like letting go. Press firmly and try again. The SDK has a fix (#957) that is newer than this version.
**還按著 OK，錄音就自己停了。** 三顆鍵共用一條線，接觸不良會被當成放開。按緊一點再試。官方 SDK 已有修正（#957），比這一版新，這裡還沒包含。

**The voice breaks up, or stops halfway.** Most likely the internet connection: data comes too slowly or not at all, and the card holds only about half a second of speech. The whole reply is in the Muse app. Try again later, or on another network, such as a phone's hotspot. If it happens every time on a connection that is otherwise good, please open an issue with the log lines `done:` or `the speech stopped coming`, and `came in:`.
**聲音斷斷續續，或念到一半停了。** 多半是網路：資料來得太慢或沒來，而卡片只存得下約半秒的聲音。完整的回覆看 Muse App。等一下再試，或換一個網路，例如手機熱點。網路明明很好、卻每次都這樣，請開 issue，附上紀錄裡的 `done:` 或 `the speech stopped coming`，還有 `came in:` 那幾行。

**A reply is text only.** Check **Speaker** and **Volume** in the menu. Otherwise Muse's server sent no speech, or the card's free memory is in pieces too small for speech (`text only: … no room to say it and keep Link up` in the log). Leave it alone for about a minute: it usually mends that by itself. Then try again.
**回覆只有文字。** 先看選單的 **Speaker** 和 **Volume**。都沒問題的話，是 Muse 伺服器沒給聲音，或卡片的記憶體碎了、放不下聲音（紀錄裡是 `text only: … no room to say it and keep Link up`）。放著約一分鐘不用，它通常會自己修好，再講一句試試。

## Updating · 之後更新

**Only for a card that already runs this firmware or the Muse Gadget SDK's own.** Still on FoloToy's firmware? Start at step 1. Writing only `0x20000` there will most likely leave a card that doesn't start. (From the SDK's own firmware should work too; we haven't tried it.)
**只有已經裝過這個韌體、或官方 Muse 韌體的卡片，才能這樣更新。** 還是 FoloToy 原廠韌體的，要從第 1 步做起；只燒 `0x20000` 很可能開不了機。（從官方 Muse 韌體直接更新，照理可以，我們沒試過。）

Only the app, at `0x20000`: pairing and token stay. Never write `merged-0x0.bin` again, which wipes them.
只燒 `0x20000` 的 app 檔，配對和金鑰會留著。不要再燒 `merged-0x0.bin`，那會把它們清掉。

```sh
esptool --chip esp32c3 -p PORT write-flash 0x20000 app-0x20000.bin
```

**From v0.1.0 to v0.2.0**, in order:
**從 v0.1.0 更新到 v0.2.0**，照順序：

1. Download v0.2.0's files into a **new folder**, so that they can't be mixed up with v0.1.0's: the names are the same. Check them against `SHA256SUMS` (see "Before you start"). 把 v0.2.0 的檔案下載到**新的資料夾**：檔名跟 v0.1.0 一樣，放一起會弄混。照「開始之前」用 `SHA256SUMS` 核對。
2. Keep the `backup.bin` you made the first time. Don't make another over it: what's on the card now is Muse, not FoloToy's firmware. 第一次做的 `backup.bin` 留著，不要重做一份蓋掉它：現在卡片裡是 Muse，不是 FoloToy 原廠韌體。
3. Plug the card in, close anything else using the port, and run the line above. Don't erase. 接上卡片，關掉其他佔用序列埠的程式，跑上面那一行。不要清除。
4. The card restarts and connects by itself: no token, no pairing, and your saved Wi-Fi is still there. If the screen doesn't change, unplug the cable and plug it back in, or use the `run` line in "If something goes wrong". 卡片會自己重開、自己連上：不用再填金鑰、不用再配對，存過的 Wi-Fi 也還在。畫面沒變的話，拔掉線再插上，或用「遇到問題」裡 `run` 那一行。
5. To see that it worked: press DOWN for the menu and open **Wi-Fi**. It now lists your saved networks. 確認有更新到：按 DOWN 開選單，進 **Wi-Fi**，會列出存過的網路。

Failed halfway? Run the line again. To go back to v0.1.0, write v0.1.0's `app-0x20000.bin` to `0x20000` the same way; that should keep the pairing too, but we haven't tried it.
寫到一半失敗，就再跑一次同一行。想退回 v0.1.0，用一樣的方法把 v0.1.0 的 `app-0x20000.bin` 寫到 `0x20000`；照理配對也會留著，但我們沒試過。

## Going back · 還原

Write your backup over the whole flash. The card is then as it was when you backed it up; Muse's pairing and token are gone with it.
把備份整片寫回去，卡片就回到備份當時的樣子；Muse 的配對和金鑰也會一起消失。

Check that the file is still 8,388,608 bytes first. No need to erase. Don't unplug the card until it's done; if it fails, run it again.
先確認檔案還是 8,388,608 bytes。不用先清除。跑完之前不要拔線，失敗就再跑一次。

```sh
esptool --chip esp32c3 -p PORT write-flash 0x0 backup.bin
```
