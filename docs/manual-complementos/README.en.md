# Pascal

<img src="../pascal/portada.png" alt="Pascal, a Boston terrier, next to a Baofeng DM-32UV">

Manual of the firmware with add-ons for the Baofeng DM-32: install only the functions you use, over the cable, and remove them whenever you like.

[Español](README.md) · **English** · [Download as PDF](OpenDMR-Complementos-manual.en.pdf)

<table><tr>
<td><img src="img-en/boot.png" width="240" alt="The start screen"></td>
<td><img src="img-en/addons1.png" width="240" alt="Add-ons"></td>
<td><img src="img-en/sat-pass.png" width="240" alt="A satellite pass"></td>
</tr></table>

Version paquete-12 · 30 December 2026 · by HJ6MVV<br>github.com/vargasmiguel/OpenDMR, branch complementos<br>Based on OpenDMR, by VA3BPF, and on the Peperina version, by Pablo, LU8HPA (Pablog5395 on GitHub). Non-commercial use.

## The idea

The DM-32 has plenty of memory to store programs, but very little to run them all at the same time. Add-ons make use of that difference.

An add-on is a function that is not inside the firmware. It is stored in the radio's data memory, appears in the menu with its own icon and takes RAM only while it is open. When you leave it, the RAM is free for the next one.

So everyone puts together their own radio: if you work satellites, install Satellites and SSTV; if you don't play, leave the games out. There is nothing to compile and no choosing between several versions of the firmware.

| Always in the firmware | Add-ons |
|---|---|
| FM, DMR, P25, NXDN, M17, YSF with WIRES-X and D-STAR<br>Messages (SMS)<br>APRS: receive, send and messages<br>Scan, dual watch, GPS and FM radio<br>The themes, Pascal Noche and Pascal Día among them | Satellites, SSTV, ACARS and TETRA<br>Spectrum with waterfall<br>Hotspot over the cable<br>Frequency copy<br>Page and QR code of APRS stations<br>Tetris, Snake and Pac-Man |

Pascal is HJ6MVV's version of OpenDMR with add-ons, named after their dog. To see him when the radio starts, turn on **Boot screen** in Options → Radio options; if you loaded a picture of your own from the CPS, yours is shown. The exact version is in About → Firmware info.

## Contents

1. [Backup](#1-backup)
2. [Installing the add-ons](#2-installing-the-add-ons)
3. [Removing and updating](#3-removing-and-updating)
4. [Opening them on the radio](#4-opening-them-on-the-radio)
5. [Satellites](#5-satellites)
6. [SSTV](#6-sstv)
7. [Spectrum](#7-spectrum)
8. [ACARS and Frequency copy](#8-acars-and-frequency-copy)
9. [APRS QR and Hotspot](#9-aprs-qr-and-hotspot)
10. [TETRA and the games](#10-tetra-and-the-games)
11. [Messages and themes](#11-messages-and-themes)
12. [Limits and what is tested](#12-limits-and-what-is-tested)
13. [For developers: how it works](#13-for-developers-how-it-works)
14. [For developers: make your own](#14-for-developers-make-your-own)

## 1. Backup

Make it before installing anything. The data memory holds your radio's factory calibration, and another radio's is no use.

You need the programming cable, a charged battery, **Chrome or Edge** (Safari won't do), internet and `opendmr-cps.html`, which comes in `OpenDMR-Complementos.zip`. The CPS downloads the rest.

1. Plug in the cable, switch the radio on and open `opendmr-cps.html`. On the start screen, press **Open** on the DM-32.
2. Press **Connect** and choose the cable's port. The top should say "Connected".
3. Go to **Flasher**, in the Firmware group on the left, and wait until it says "Last published version". Then open **Backup and restore**.
4. Under **Program flash** press **Back up**. Switch the radio off and on within 30 seconds, as the CPS asks. It takes about a minute.
5. Do the same with **Data flash**. It takes about 10 minutes.
6. Keep the files `dm32-program-DATE.bin` and `dm32-data-DATE.bin`, which land in Downloads, somewhere safe.

<img src="img-en/cps-inicio.png" width="760" alt="The start screen of Pascal CPS. To come back to it, press Pascal at the top left.">

*The start screen of Pascal CPS. To come back to it, press Pascal at the top left.*

<img src="img-en/cps-copias.png" width="760" alt="Backup and restore. &quot;Back up&quot; reads the radio; &quot;Write back…&quot; does the opposite and returns a copy to it.">

*Backup and restore. "Back up" reads the radio; "Write back…" does the opposite and returns a copy to it.*

The CPS compares each copy with the radio and tells you if they differ. To go back to the firmware you had, write those copies from this same page.

> [!NOTE]
> **Does your radio still have Baofeng's stock firmware?**
>
> After the backup, use **Install on a stock radio** in the same Flasher. Once Pascal starts, go on with the add-ons.

## 2. Installing the add-ons

1. With the radio connected, go to **Add-ons**.
2. The CPS downloads the last published version. Wait until it says so.
3. Tick the ones you want. The bar shows how much of the 256 KB they take; all eleven fit together.
4. Press **Install firmware and add-ons**. If the radio already has that firmware, the button says **Apply to the radio**.
5. Confirm with **Install now**. The radio restarts by itself halfway through.
6. Wait for the message **Done. Installed: …**

> [!WARNING]
> **Don't unplug the cable or switch the radio off** until "Done" appears.

<img src="img-en/cps-aviso.png" width="760" alt="The confirmation. &quot;Back up first&quot; takes you to the backup.">

*The confirmation. "Back up first" takes you to the backup.*

<img src="img-en/cps-elegir.png" width="760" alt="The Add-ons page, with six ticked.">

*The Add-ons page, with six ticked.*

### No internet by the radio

Download `OpenDMR-Complementos.zip` beforehand, unpack it and press **Choose folder…** to choose the whole folder. Neither the zip nor single files from it will do: the firmware, the add-ons and the programs that install them go together.

### Menu language

The radio's menus are in English, with nothing to install. For Spanish, go to **Languages**, where it is already ticked, and use that page's **Write to the radio** button, not the one in the top bar.

Then, on the radio: **Options → Language → Español**.

<img src="img-en/cps-idiomas.png" width="760" alt="The CPS's Languages page">

## 3. Removing and updating

### Removing an add-on

On the **Add-ons** page, untick it and press **Apply to the radio**. It doesn't ask for confirmation: at the end it says "Done. Removed: …". To have it again, tick it and apply.

<img src="img-en/cps-quitar.png" width="760" alt="With SSTV unticked, &quot;Remove: 1&quot; appears next to the button.">

*With SSTV unticked, "Remove: 1" appears next to the button.*

<table><tr>
<td><img src="img-en/notice.png" width="240" alt="The radio's notice when an add-on is missing."></td>
</tr><tr>
<td>The radio's notice when an add-on is missing.</td>
</tr></table>

### Updating

Go to **Add-ons** and press the button: the CPS has already downloaded the last version, and writes the firmware and the add-ons together. If you use a folder, don't mix files from two packages.

- **The games** keep working after a firmware change.
- **The others** go with one exact firmware. If you change it some other way, the radio won't open them and says "Install it again".

### If something goes wrong

| What you see | What to do |
|---|---|
| The cable's port isn't listed | Check that it is Chrome or Edge and that no other program is using the cable. Unplug it and plug it in again. |
| "The last published version could not be downloaded" | Check the internet connection and press **Try again**, or use a downloaded folder. |
| "The radio did not come back with the new firmware" | Switch the radio off and on, and press the button again. |
| "Too much by …" | Untick an add-on. |
| "Other data where the add-ons go" | Use **Save a copy and go on**: it saves what was there before writing over it. |
| "Add-on not installed" on the radio | That function needs one that is missing. Install it. |
| "Install it again" on the radio | It belongs to another firmware. Install both from the CPS. |

## 4. Opening them on the radio

They are in **Menu → Tools → Add-ons**, each with its icon, just like the main menu.

<table><tr>
<td><img src="img-en/main.png" width="240" alt="1. Tools, in the main menu."></td>
<td><img src="img-en/tools.png" width="240" alt="2. Add-ons."></td>
<td><img src="img-en/addons1.png" width="240" alt="3. The ones installed."></td>
</tr><tr>
<td>1. Tools, in the main menu.</td>
<td>2. Add-ons.</td>
<td>3. The ones installed.</td>
</tr></table>

- The **arrows** move the selection and the **menu key** opens.
- The digits **1 to 9** open the icon in that position directly.
- With more than nine there is another page: keep going down or forward.
- The **back key** leaves and frees the memory.

### Three are used from somewhere else

| Add-on | How it starts |
|---|---|
| TETRA | When a channel or a VFO is set to TETRA mode. |
| Hotspot | When MMDVMHost or BlueDV talk over the cable. |
| APRS QR | From the page of an APRS station, or from the GPS for your own position. |

### What happens to reception

With most of them, the radio's receivers keep working. **SSTV and TETRA** use the same memory as the digital modes: while they are open, DMR, YSF and the rest are not received. When you leave, everything goes back to normal.

> [!NOTE]
> **About the radio pictures in this manual**
>
> They are generated on a computer with the same code that draws the radio's screen. The callsigns, messages, passes and frequencies are made-up examples.

## 5. Satellites

The next passes over your location, and the frequencies corrected for Doppler while the satellite goes by.

### Before using it

- The radio needs the **time** and your **location**, from the GPS or typed in the radio information.
- Load the orbit data (keps) from the CPS's **Satellites** page. They age: renew them every week or two.

### The list

- Shows the passes in order, with their maximum height and duration.
- Only those above a certain elevation are listed, 20° unless you change it. **#** turns that filter off and on.
- The **menu key** opens the pass.

### The pass

- The circle is the sky: the solid line is what it has covered and the dashed one what is left.
- The radio stays tuned and corrects the Doppler by itself. The **PTT** transmits on the uplink frequency of that moment.
- The **menu key** changes between voice, APRS and another frequency.
- **▼** swaps the circle for a large signal meter.
- **▲** opens SSTV, if the satellite is FM and you have it installed.
- **\*** shows that satellite's other passes.

> [!NOTE]
> **On the APRS frequency** the PTT sends a beacon, not voice. It needs an APRS configuration with the satellite's name, made in the CPS.

<table><tr>
<td><img src="img-en/sat-list.png" width="240" alt="The list. At the top, the pass under way."></td>
<td><img src="img-en/sat-pass.png" width="240" alt="The pass: position, Doppler, tone and squelch."></td>
</tr><tr>
<td>The list. At the top, the pass under way.</td>
<td>The pass: position, Doppler, tone and squelch.</td>
</tr></table>

## 6. SSTV

Receives and sends pictures on the channel on screen, which must be FM.

<table><tr>
<td><img src="img-en/sstv-wait.png" width="200" alt="Waiting. Dimmed, the last one received."></td>
<td><img src="img-en/sstv-rx.png" width="200" alt="Receiving, line by line."></td>
<td><img src="img-en/sstv-send.png" width="200" alt="Ready to send with the PTT."></td>
<td><img src="img-en/sstv-sending.png" width="200" alt="Sending: what has gone and what is left."></td>
</tr><tr>
<td>Waiting. Dimmed, the last one received.</td>
<td>Receiving, line by line.</td>
<td>Ready to send with the PTT.</td>
<td>Sending: what has gone and what is left.</td>
</tr></table>

### Receiving

- Leave the page open. It recognises 14 modes by itself: Robot, PD, Martin and Scottie.
- The arrows go through the stored pictures and the knob enlarges them.
- About 14 fit in Robot 36 or 2 in PD120. When full, the new one replaces the oldest.
- They are kept when the radio is switched off.

### Sending

- The **PTT** opens the send page and **the PTT again** transmits. Back or the PTT stop it.
- You can send on the received picture you are looking at.
- Robot 36 takes 36 seconds and PD120 about 2 minutes: the channel's transmit limit (TOT) must be longer.

### The menu key

**View image**, **Send received image**, **Send CPS image**, **Receive** (turns it on or off), **Beep when received** and **Delete image**.

### Your pictures, from the CPS

The CPS's **SSTV** page moves pictures over the programming cable:

- **To send one:** "Open picture", choose the mode and press "Write to radio", the button on that same page. The radio shows it as the "CPS image".
- **To save the received ones:** "Read received images", then "Read" or "Read all", and "Save PNG".
- If the image to send would take the place of a received one, the CPS says so before writing.
- PD290 can be received but not loaded from the CPS: it is so large that it would erase the add-ons.

## 7. Spectrum

Shows the signals around a frequency. Above is the plot of the level and below the waterfall, a row a pass. **It doesn't transmit.**

- The **knob** moves the centre. Type a frequency with the **digits**.
- **◀ ▶** change the span, from 275 kHz to 2.75 MHz.
- **▲ ▼** move the threshold, from 4 to 100 dB over the noise. Held, by 5.
- **#** changes between **Tune and listen** and **Mark only**.
- **\*** skips that frequency until the radio is turned off. Held, for good.
- **PTT** opens **Listen only** on the signal found. PTT again goes back to the sweep.
- **0** pauses, and the **menu key** opens the options.

<table><tr>
<td><img src="img-en/spectrum.png" width="240" alt="Listening to a signal."></td>
<td><img src="img-en/spectrum-only.png" width="240" alt="Listen only."></td>
</tr><tr>
<td>Listening to a signal.</td>
<td>Listen only.</td>
</tr></table>

### How it listens

- In **Tune and listen** it finishes the pass, picks the strongest signal over the threshold, checks its frequency and opens the audio.
- To see the whole spectrum without it opening, put the threshold at the top. Brought down to a signal's peak, it opens that one.
- The radio has one receiver: there is no audio while it sweeps. The audio takes 1 to 4 seconds to open.

> [!NOTE]
> **With another radio very close**
>
> A transmitter a few metres away overloads the receiver. An orange band may show on one side for a moment, or a neighbouring frequency come out. A little more distance helps.

## 8. ACARS and Frequency copy

### ACARS

Shows the text messages aircraft exchange with the ground, on the air band. It only receives, and only while the page is open.

- **◀ ▶** or the **knob** go through the usual frequencies. It starts on 131.550, the worldwide one. Type another with the digits.
- **▲ ▼** choose a message and the **menu key** opens it.
- **SK2 + menu key** deletes them all, after a confirmation.

At the bottom you see how many arrived well and how many damaged. The damaged ones are not shown.

<table><tr>
<td><img src="img-en/acars.png" width="240" alt="The messages, newest at the top."></td>
<td><img src="img-en/acars-read.png" width="240" alt="One of them open."></td>
</tr><tr>
<td>The messages, newest at the top.</td>
<td>One of them open.</td>
</tr></table>

### Frequency copy

Finds the frequency and tone of a radio transmitting nearby and saves them in a new channel. The radio's menu calls it **Freq copy**.

1. Open it: it starts searching at once.
2. Transmit with the other radio, close by.
3. When it says **Found**, the menu key saves the channel.

- **#** changes between VHF (137 to 180 MHz) and UHF (400 to 520 MHz).
- **\*** searches again.
- It detects CTCSS and DCS tones. With DCS it may also show the equivalent inverted code, for information.

<table><tr>
<td><img src="img-en/fc-scan.png" width="240" alt="Searching."></td>
<td><img src="img-en/fc-found.png" width="240" alt="Frequency and tone found."></td>
</tr><tr>
<td>Searching.</td>
<td>Frequency and tone found.</td>
</tr></table>

## 9. APRS QR and Hotspot

### APRS QR

Open an APRS station from **Last heard**. You will see which way it is, how far, when it was heard, its position and its comment.

- The **menu key** turns the position into a QR code to read with your phone.
- **▲ ▼** or the knob change the map: Android, Apple Maps, Google Maps, Amap and OpenStreetMap.
- If the station announces a frequency, the same menu offers to go to it (QSY).
- To share **your** position, open **GPS** with a fix and go on with **▶** to the code.

The compass and the distance appear once the radio knows your location.

<table><tr>
<td><img src="img-en/aprs-station.png" width="240" alt="The station."></td>
<td><img src="img-en/aprs-qr.png" width="240" alt="Its position as a QR code."></td>
</tr><tr>
<td>The station.</td>
<td>Its position as a QR code.</td>
</tr></table>

### Hotspot

The radio works as the modem of MMDVMHost (Pi-Star) or BlueDV, with the programming cable.

1. In **Options → General options → Hotspot** choose MMDVM or BlueDV.
2. Plug in the cable and start the program on the computer, with that port at 115200 baud.
3. The radio opens the screen by itself.

- The program sets the frequency, the colour code and the power.
- It works in DMR simplex. With MMDVM in YSF too, if it is the only mode enabled.
- It ends when MMDVMHost is silent for 20 seconds; with BlueDV, with the back key.

<table><tr>
<td><img src="img-en/hotspot-rx.png" width="240" alt="A call coming in over the air."></td>
<td><img src="img-en/hotspot-tx.png" width="240" alt="A call from the network, transmitted."></td>
</tr><tr>
<td>A call coming in over the air.</td>
<td>A call from the network, transmitted.</td>
</tr></table>

## 10. TETRA and the games

### TETRA

Receives the signal of a TETRA base station, or direct mode between radios. **It does not transmit.**

- Put the frequency in a channel or VFO and choose TETRA mode (on the VFO, **SK1 + \*** goes through the modes).
- It shows the network and, in a call, who is talking, the group and the timeslot.
- Voice is off to begin with. Turn it on with **TETRA voice** when editing the channel; it goes off when the radio is switched off.
- **ENC** marks an encrypted call. It is not decrypted.

> [!WARNING]
> **Check your country's law**
>
> In many places it is forbidden to listen to networks that are not meant for the public, and sometimes to receive their signalling too.

<table><tr>
<td><img src="img-en/tetra-call.png" width="240" alt="A sample call."></td>
</tr><tr>
<td>A sample call.</td>
</tr></table>

### Tetris, Snake and Pac-Man

<table><tr>
<td><img src="img-en/tetris.png" width="240" alt="Tetris. ◀ ▶ move, ▼ goes down, ▲ rotates and 5 drops it."></td>
<td><img src="img-en/snake.png" width="240" alt="Snake. The arrows steer. Don't touch the edge or your own body."></td>
<td><img src="img-en/pacman.png" width="240" alt="Pac-Man. The arrows steer; choose the turn before the corner."></td>
</tr><tr>
<td><b>Tetris.</b> ◀ ▶ move, ▼ goes down, ▲ rotates and 5 drops it.</td>
<td><b>Snake.</b> The arrows steer. Don't touch the edge or your own body.</td>
<td><b>Pac-Man.</b> The arrows steer; choose the turn before the corner.</td>
</tr></table>

2, 4, 6 and 8 work as arrows too. While you play, the **PTT does not transmit**. The back key leaves. The best score is kept until the radio is switched off or another game is opened.

## 11. Messages and themes

### Messages, always in the firmware

SMS is in the **main menu** and needs no installing. If you had the SMS add-on of the first version, the CPS removes it when updating.

- Sends and receives text on DMR and M17, and APRS messages on an FM channel with APRS.
- **Quick texts** are ready-made phrases prepared in the CPS.

<table><tr>
<td><img src="img-en/sms-menu.png" width="240" alt="The menu, with one unread message."></td>
<td><img src="img-en/sms-inbox.png" width="240" alt="The inbox."></td>
</tr><tr>
<td>The menu, with one unread message.</td>
<td>The inbox.</td>
</tr></table>

### Pascal Noche and Pascal Día

**Pascal Noche** (night), olive green with orange details, is the theme a radio starts with when none has been chosen. **Pascal Día** (day) is the same in light colours. Change them in **Options → Display options → Theme**.

They replace Peperina: if you had it chosen, the radio goes to Pascal Noche. Your custom themes don't change.

**Auto** uses your first light theme by day and your first dark theme by night. If you made none of a kind, it uses Pascal Día and Pascal Noche.

**Hiding a theme:**

1. In the CPS press **Read radio**. Without this step you could write an empty configuration.
2. Go to **Themes**, choose the theme and tick **Hide in the radio's theme menu**.
3. Press **Write radio**, in the top bar.

<table><tr>
<td><img src="img-en/main.png" width="240" alt="Pascal Noche."></td>
<td><img src="img-en/main-dia.png" width="240" alt="Pascal Día."></td>
</tr><tr>
<td>Pascal Noche.</td>
<td>Pascal Día.</td>
</tr></table>

<img src="img-en/cps-temas.png" width="760" alt="The CPS's Themes page also makes themes of your own, up to eight.">

*The CPS's Themes page also makes themes of your own, up to eight.*

## 12. Limits and what is tested

### Limits

- There are **256 KB** for add-ons in the data memory. The eleven there are now fit together.
- **One at a time** is open. If the CPS, the hotspot or a full-screen notice comes on top, the add-on closes, and starts afresh when you go back.
- An add-on has access to the whole radio. The check finds files that are damaged or for another radio, not malicious ones: **install only those you trust**.
- For now there are add-ons for the DM-32 only.

| Add-on | Data memory | RAM when open | Are digital modes still received? |
|---|---|---|---|
| Satellites | 12.8 KB | 17.6 KB | Yes; during a pass, the radio stays on the satellite |
| SSTV | 20.4 KB | 55.4 KB | No |
| TETRA | 30.1 KB | 59.0 KB | No |
| ACARS | 10.3 KB | 17.9 KB | The radio stays on the air band |
| Spectrum | 15.4 KB | 15.7 KB | The radio is busy sweeping |
| Frequency copy | 3.7 KB | 3.8 KB | The radio is busy searching |
| APRS QR | 6.6 KB | 7.8 KB | Yes |
| Hotspot | 13.0 KB | 18.8 KB | The radio works as a hotspot |
| Tetris, Snake, Pac-Man | 4 to 6 KB each | 4 to 6 KB | Yes |

### What is tested

| Test | Result |
|---|---|
| On a real radio | The first two versions were installed and worked on a borrowed DM-32. They were not tested function by function. |
| This version | **Spectrum** was used on a real DM-32, with another radio very close, up to version 0.8; 1.0 only removes a diagnostic line. The rest has not been checked function by function on a radio. |
| On a computer | The loader, installing with interruptions and lack of space, wrong files, and Tetris with random keys pass the automatic tests. |
| CPS with a simulated radio | Installing on a radio with the stock firmware, updating from packages 2 and 9, removing an add-on, copying and restoring both memories, refusing the copy of another radio, and reading and writing channels. The simulated radio imitates the cable and the memories, but does not run the firmware. |
| Still to be checked | That each add-on works fully on the air: a satellite pass, sending and receiving SSTV, the hotspot with a server, ACARS and TETRA. |

Two automatic tests remain open: the QR code one, failing since before this work, and the TETRA reception one, for lack of a library.

## 13. For developers: how it works

The firmware keeps the menu, the installing and a table of functions. The add-on brings the rest.

### An add-on's journey

1. The CPS writes the `.mod` file to the store: 256 KB from `0x4BF000` of the data memory. Each one starts on a 4 KB sector.
2. The menu goes through the sectors, reads the headers and shows the name and icon.
3. On opening, it checks radio, version, size and CRC, and copies the code to RAM.
4. It calls `addon_main()` with the table of functions and gets `enter`, `leave`, `handle` and `draw`.
5. On leaving, the RAM is free.

### Two kinds

|  | Independent | Linked |
|---|---|---|
| Which | The games | The other seven |
| What they use | Only `addon_api.h` | The firmware's internal functions |
| On updating | Keep working | Reinstalled with each build |
| Where they are | `addons/` | `src/modules/` |

### Two areas of RAM

- **20 KB from 0x3F400**, for add-ons only: the receivers keep working.
- **74.8 KB from 0x44400**, borrowed from the digital receivers: used by SSTV and TETRA.

### Where to look in the code

| File | What it does |
|---|---|
| `addons/sdk/addon_api.h` | The format and the table of functions |
| `src/services/addon.c` | Find, check and load |
| `src/app/addon_screen.c` | The menu and the screen that runs them |
| `src/modules/` | The seven linked with the firmware |
| `tools/addons/addon_tool.py` | List, install, remove and back up from the console |
| `docs/addons.en.md` | The full reference |

Firmware: [github.com/vargasmiguel/OpenDMR](https://github.com/vargasmiguel/OpenDMR/tree/complementos), branch `complementos`.<br>CPS: [github.com/vargasmiguel/opendmr-cps](https://github.com/vargasmiguel/opendmr-cps/tree/complementos), branch `complementos`.

## 14. For developers: make your own

This add-on counts the keys you press. It is a folder with two files; the folder's name is its identifier.

**addons/hello/addon.mk**

```make
NAME    := Hello
VERSION := 1.0
```

<table><tr>
<td><img src="img-en/hola.png" width="240" alt="The sample add-on open"></td>
</tr></table>

**addons/hello/hello.c**

```c
#include "addon_api.h"

static const addon_api_t *api;
static int count;

static void enter(void) { count = 0; }

static bool handle(const addon_event_t *ev)
{
    if (ev->type != ADDON_EVENT_KEY_PRESS) return false;
    if (ev->key == ADDON_KEY_BACK) api->close();
    else count++;
    return true; // draw again
}

static void draw(void)
{
    char line[32];
    int centre = api->width / 2;

    api->fill(0, 0, api->width, api->height, api->colour(0x001912), ADDON_ALPHA_OPAQUE);
    api->draw_status_bar();
    api->format(line, sizeof(line), "Keys: %d", count);
    api->draw_text(centre, 130, "Hello, radio", ADDON_FONT_20, ADDON_ALIGN_CENTER,
                   api->colour(0xFFFFFF));
    api->draw_text(centre, 160, line, ADDON_FONT_17, ADDON_ALIGN_CENTER,
                   api->colour(0x5DEBDF));
    api->draw_keys(NULL, api->text("TEXT_UI_BACK", "Back"));
}

static const addon_app_t app = {.enter = enter, .handle = handle, .draw = draw};

const addon_app_t *addon_main(const addon_api_t *firmware)
{
    api = firmware;
    return &app;
}
```

### Build and install

```sh
make -C addons
python tools/addons/addon_tool.py PORT \
  install addons/build/dm32/hello.mod
```

**Choose .mod files…** on the CPS's Add-ons page does it too.

### Rules

- Call nothing in the firmware outside the table.
- `draw` only draws: it is called several times per picture.
- The back key must call `close()`.
- Up to 20 KB of RAM. It doesn't get the PTT.

**Icon:** a PNG with transparency and `tools/addons/mkicon.py icon.png addons/hello/icon.c`. Without it a common one is shown. **Another radio:** it needs its compiler and its area of RAM in `addons/targets/`, and the same table in its firmware. The code is shared; the `.mod` is built for each radio.
