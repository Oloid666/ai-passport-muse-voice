# That little gadget that answers you? You can build one

**English** · [繁體中文](START.zh-TW.md)

**For complete beginners**: never touched a circuit board, never written code? Start here.

Hold it, ask something, let go, and the answer pops up on its screen.

No soldering, and no code to write. This page first explains how it works, then helps you make one. In a hurry? Jump to the [five steps](#build-it-in-five-steps).

## What is an ESP32?

**A tiny computer chip that can use Wi-Fi**, about the size of a fingernail. It's cheap and needs little power, and many smart bulbs and plugs have this kind of chip inside.

A bare chip isn't much use, so people buy a **development board**: chip, screen, microphone, speaker and USB port, already wired together. Our example is a round one with an ESP32-S3.

![A round gadget: the front is a touch screen, with a small key on the side. Inside, the ESP32-S3 has a processor, 512 KB of memory and Wi-Fi; the board adds 8 MB of PSRAM and 16 MB of Flash](images/start-inside-en.png)

### Processor: follows the program, step by step

It works to a very fast beat: up to 240 MHz, or 240 million ticks a second. The ESP32-S3 has two cores. Like two people, they can do two things at once.

**So how does it know you pressed the key?** The chip has many pins, and it can tell whether the voltage on one is high or low.

![Released, the pin is at 3.3 volts and the chip reads 1. Held, it is at 0 volts and reads 0. The official program looks 100 times a second](images/start-key-en.png)

Released is 1, held is 0. The program keeps looking. When 1 turns into 0 it starts recording; back to 1, it stops.

In the end, everything in a computer is made of these 0s and 1s. One of them is a **bit**; eight together are a **byte**. KB, MB and GB just count bytes, each about a thousand times the one before.

### Memory (RAM): like a desk

What you're using lies spread out on top. It's quick to reach, and cleared when the power goes. The ESP32-S3 has only 512 KB of its own; a phone with 8 GB has about sixteen thousand times as much.

![Bars drawn to scale: the desk is 512 KB, one full screen picture takes 424 KB, one second of sound 31 KB, 3,000 letters of text 3 KB](images/start-desk-en.png)

Text is small, pictures are big. One picture nearly fills the desk, so the board adds a larger one, called **PSRAM**. It's slower, but much bigger.

### Storage (Flash): like a drawer

Slower than the desk, but it keeps things without power. The program lives here. That's why it's still the same gadget after you unplug it.

![Source code is compiled into a firmware file, which is flashed into the board's Flash](images/start-firmware-en.png)

The chip can't read what people write, so it's first translated into numbers the chip understands. That's **compiling**. The result is called **firmware**, and putting it into the board is called **flashing**.

The translating has been done for you. All you'll do is the last step: flashing.

### Screen: a lot of tiny lights

![A round screen, enlarged into pixels: 466 across, 466 down, 2 bytes each, 424 KB in all, sent in four strips](images/start-screen-en.png)

Each square is a **pixel**, and each has a color to remember. This screen is an AMOLED: every pixel makes its own light, and black means off. So dark pictures use less power.

**Try the math:** 466 × 466 × 2 = 434,312 bytes. Divide by 1,024 and you get the 424 KB above.

### Wi-Fi: data over radio

Radio is a bit like waves on water. How many times it goes up and down each second is its **frequency**. 2.4 GHz means 2.4 billion times a second.

![2.4 GHz waves are longer and much is left after a wall; 5 GHz waves are shorter, faster, but walls stop them. The ESP32-S3 only hears 2.4 GHz](images/start-wifi-en.png)

The ESP32-S3 only hears 2.4 GHz. So it may not see a Wi-Fi network your phone uses happily. Remember this one: many people get stuck here the first time.

## A closer look: the circuit board (PCB)

That green board is a **PCB**, a printed circuit board. It does two jobs: it holds the parts in place, and it joins them with copper, so there's no tangle of wires.

![Drawing of a circuit board: Wi-Fi module, antenna, USB port, regulator, audio chip, microphone, keys, screen plug, pins. Below, cut from the side: white print, green coat, copper, fiberglass](images/start-pcb-en.png)

This is only a drawing. Every board is laid out differently, and some aren't green. On yours, find the biggest metal lid and the USB port first, then work outwards.

**If you connect things later:** USB brings in 5 volts, but the chip runs on 3.3. Putting 5 volts straight on a pin can burn the chip.

### Wi-Fi module: the chip plus what it needs

The chip alone can't go online. It also needs Flash, an antenna and a few small parts. Makers put these together on one small piece, a **module**, ready to solder on. Very small gadgets sometimes use the bare chip instead.

![A Wi-Fi module without its lid: antenna, ESP32-S3, Flash, crystal. Below, the name ESP32-S3-WROOM-1-N16R8 taken apart](images/start-module-en.png)

**The name is the spec sheet.** N16R8 means 16 MB of Flash and 8 MB of PSRAM. No R usually means no PSRAM. Before you buy, this is the quickest place to look.

### Which chips are there? S3, C3, C6…

ESP32 isn't one chip. It's a family.

![The ESP32 family: cores, speed, Wi-Fi band and PSRAM for the classic ESP32, S3, C3, C6, C5 and P4](images/start-chips-en.png)

- **S3**: two cores, and it can have PSRAM. Most officially supported boards use it. Make it your first.
- **C3**: cheap and small, but no PSRAM, so everything squeezes into 400 KB. It can be done; it's just much harder. [Our project](README.md) gets a C3 to talk.
- **C5**: hears 5 GHz. The supported one is a development board with only a light and keys, so you can't talk to it yet.

**When you buy, read the whole name.** ESP32, ESP32-S3 and ESP32-C3 are three different chips, and a program for one won't run on another.

## How can something this small answer me?

**It isn't the one thinking. Muse is, online.** Muse is Meta's AI assistant; most people use it in a phone app.

![You talk, the gadget turns sound into numbers and sends them to Muse, Muse sends text back, and the gadget shows it. Below, a wave measured 16,000 times a second](images/start-flow-en.png)

1. You hold the key and talk. The microphone picks up the moving air, and the board writes it down as numbers.
2. The ESP32 sends the numbers to Muse over Wi-Fi.
3. Muse understands, works out an answer, and sends text back.
4. The ESP32 draws the text on the screen.

### How sound becomes numbers

Sound is air shaking. Measure how high the wave is, write it down, and do it again a moment later. That's **sampling**. The more often you measure, the closer you get to the real sound.

The official program measures 16,000 times a second. Why that number? A wave has a high and a low, so you need at least two measurements to catch it. With 16,000 you can record sounds up to 8,000 shakes a second, which is enough for speech. Music CDs record higher notes and measure 44,100 times.

**Try the math:** each measurement takes 2 bytes, so one second is 32,000. Even a completely empty 512 KB desk holds only about 16 seconds.

### Can someone listen in on the way?

Before it's sent, everything is **encrypted**: scrambled with math so that only the other end can undo it. Anyone who catches it in between sees nonsense.

The board also checks the other side's **certificate**, a bit like an ID card, to be sure it's really talking to Muse's server.

### Why not put the AI in the board?

It doesn't fit. A 4 GB language model counts as a small one, and that's already 500 times the 8 MB of PSRAM.

So the work is split: **the board listens and shows, big computers online do the thinking.** Many AI apps on your phone work the same way.

Knowing who does what tells you where to look when something breaks: **screen dark or key does nothing, check the board; won't connect or won't answer, check the network and Muse.**

## Don't get something? Ask an AI

**Muse itself will do**, and it's on your phone already. Paste this to it:

```text
It's my first time, and I want to build a Muse gadget by following this page:
https://github.com/Oloid666/ai-passport-muse-voice/blob/main/START.md
When I'm stuck, use:
https://github.com/Oloid666/ai-passport-muse-voice/blob/main/GUIDE.md
I'm at step ___ and I see ______.
Teach me one action at a time and say why I'm doing it. Wait until I tell you what I see, then the next.
Don't ask me to paste my token or a password. Before erasing or writing the board, ask whether I've backed it up.
```

### Why an AI gets things wrong

![The sentence is "It's so hot, I'd like"; the AI guesses the next word: water 46%, tea 31%, coffee 18%, soup 1%. Made-up numbers](images/start-nextword-en.png)

It writes by guessing, again and again, which word most likely comes next. It picks what **sounds right**, which isn't always what **is right**. So when it's wrong, it sounds just as sure.

The more clues you give, the better it guesses:

- **Say exactly what you see.** "It doesn't work" leaves it guessing. "The screen says CAN'T REACH MUSE, and I'm on my phone's hotspot" gives it something to look up.
- **Send photos.** Both sides of the board, and the screen. First check that no token or password is in the picture.
- **Ask how it knows.** "Did you look that up, or is it a guess? How can I check it myself?"
- **Change one thing at a time.** Change three, and you won't know which one fixed it.

**If you want to change the code later** and you have ChatGPT (Codex), Claude (Claude Code) or Antigravity, they'll be more accurate. They can see the files on your computer and check their own changes.

## Build it, in five steps

**What does it cost?** Boards start at about $30. (The $22 StickS3 works too, but the first install is harder.)

**Can I break it?** If you install the wrong program, installing again usually fixes it. Back up first and you can relax.

**Does it talk?** Installed from the official page, holding the key gets you an answer in text. That build also has no Chinese, Japanese or Korean font. Having it speak, or adding a font, is something for later.

### 1. Don't buy yet. See if you can use Muse

Install the Muse app on your phone and say something to it. Then, on a computer, open [this page](https://gadgets.muse.ai/settings/sdk-tokens) and create a **token**. It works like a password and tells Muse this gadget is yours. Don't give it to anyone, and don't paste it to an AI. Copy it right away and keep it somewhere only you can see; you need it in step 3.

✔ The app answers, and you have a token. If either fails, don't buy yet: some countries and accounts can't use it.

### 2. Pick a board

Look for these four:

| Look for | Why |
|---|---|
| ESP32-**S3** | Most officially supported boards use it, so answers are easier to find |
| **PSRAM** | The bigger desk, often 8 MB, written R8 in the name. Sound, network and screen all need room at once |
| Microphone and speaker | Some boards only have a screen, and you can't talk to those |
| On the [official installer's](https://meta.github.io/muse-gadget-sdk/) list | Then you can install from the browser, with no code |

Three that have all four:

| You want | Model | About | Hold this to talk |
|---|---|---|---|
| Cheap and tiny (**harder first install**: you have to paste in some code before the computer can find it. For a first gadget, pick one of the other two) | M5Stack StickS3 | $22 | the key on the front |
| Round, with a touch screen | Waveshare ESP32-S3-Touch-AMOLED-1.75 | $30 | the small lower key on the right (BOOT) |
| A bigger screen for your desk | Espressif ESP32-S3-BOX-3 | $50 | the BOOT key |

You also need a USB cable that **carries data**. Some only charge.

✔ The model is exactly the one on the list. One letter off is a different board: the 1.75 and 1.75C look alike, but you talk with a different key.

### 3. Put Muse on it

Open the [official installer](https://meta.github.io/muse-gadget-sdk/) in Chrome or Edge on a computer, and plug in the board:

1. Paste the token from step 1 and choose the model.
2. Tick **Back up flash before installing**, press **Choose folder**, and pick one that doesn't sync to the cloud.
3. Press **Connect & install** and choose your board in the window that pops up. Nothing in it? Try another USB cable first. Still nothing: hold BOOT while you plug in USB (not on the StickS3).
4. When it asks about **Erase**, agree only once you're sure the backup is done.

The backup takes a few minutes. Don't unplug anything until it says **Done**. The page sends the token to the board for you.

✔ The board restarts by itself, and its screen shows setup.

### 4. Pair it with your phone

In the Muse app, turn on **Allow community devices** under **Settings › Devices › Developer mode**. Back in Devices, tap **+** at the top right, choose the name that starts with `MuseGadget-`, then do what the board's screen says. It waits for you to press a key; after 60 seconds you have to start again.

Choose a 2.4 GHz Wi-Fi network, for the reason above. If your home has two names, it's usually the one without "5G".

✔ The board says it's connected.

### 5. Say your first words

Hold the talk key, say "Hello", let go. Use English for now: Chinese, Japanese and Korean answers would show up as boxes. To fix that you build the firmware yourself; see [section 6 of the guide](GUIDE.md#6-small-things).

✔ An answer appears. It's yours. What you just said turned into numbers and took a trip across the internet.

## Stuck?

That's normal. The board can tell you what's wrong.

![Example log: I is information, W a warning, E an error; in brackets, milliseconds since it started](images/start-log-en.png)

While it works, it writes a **log** and sends it over USB. Find the moment you got stuck and look at the **W** and **E** lines around it. The cause is often an earlier line; later ones just follow from it.

### How to open it

Nothing new to install. The official installer page can show it.

![Four steps to open the log: plug in and open the official page, press Connect & install, choose Logs & Console and not Install, press Reset Device](images/start-openlog-en.png)

Step 3 matters most: choose **Logs & Console**, not Install. Looking at the log doesn't change the board.

Paste the W and E lines to an AI; that helps far more than "it doesn't work". Read them first and delete your Wi-Fi name, passwords, tokens and any conversation you'd rather keep private. [This table](GUIDE.md#9-read-the-boards-log) says what the lines mean.

**Then go to our troubleshooting pages:**

| What's happening | Go here |
|---|---|
| Board not found, won't connect, or text but no sound | [Check these three first](GUIDE.md#check-these-three-first) |
| Stuck somewhere else | [Find your problem](GUIDE.md#find-your-problem) |
| You already have a board and wonder if it works | [Will my board work?](CHECK-BOARD.md) |
| It works, and you want more | [What next](GUIDE.md#8-it-works-what-next) |

<sub>We haven't tried every board. Prices are from [JJenglert1/esp32-muse-agent](https://github.com/JJenglert1/esp32-muse-agent) and will change; install steps are from the [official SDK](https://github.com/meta/muse-gadget-sdk), 2026-12-31. Unofficial: not made or endorsed by Meta.</sub>
