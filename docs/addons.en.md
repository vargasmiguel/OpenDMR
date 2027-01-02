# Installable add-ons

[Español](addons.md) · **English**

An add-on is a program that is not inside the firmware: it is installed over the cable in the data memory, appears in **Tools → Add-ons**, and takes RAM only while it is open. Everyone installs the ones they want.

With pictures, step by step: [manual](manual-complementos/README.en.md), also [as PDF](manual-complementos/OpenDMR-Complementos-manual.en.pdf).

**Status:** installed and working on one radio; not every function has been tried on it.

## What there is

| Add-on | Id | Data memory | RAM when open | Where it is used |
|---|---|---|---|---|
| Satellites | `satellites` | 12.8 KB | 17.6 KB | Add-ons, or its quick key |
| SSTV | `sstv` | 20.4 KB | 55.4 KB | Add-ons; ▲ in the pass of an FM satellite |
| TETRA | `tetra` | 30.1 KB | 59.0 KB | When a channel or VFO is set to TETRA |
| ACARS | `acars` | 10.3 KB | 17.9 KB | Add-ons |
| Frequency copy | `freqcopy` | 3.7 KB | 3.8 KB | Add-ons |
| Spectrum | `spectrum` | 15.4 KB | 15.7 KB | Add-ons |
| APRS QR | `aprsqr` | 6.6 KB | 7.8 KB | Page of an APRS station, and your own in GPS |
| Hotspot | `hotspot` | 13.0 KB | 18.8 KB | When MMDVM or BlueDV connect over the cable |
| Tetris, Snake, Pac-Man | `tetris`, `snake`, `pacman` | 4 to 6 KB | 4 to 6 KB | Add-ons |

All of them together fit in the 256 KB store. The firmware keeps FM and the digital voices (DMR, P25, NXDN, M17, YSF with WIRES-X, D-STAR), the rest of APRS, scan, dual watch, GPS, messages (SMS) and noticing a hotspot on the cable. If a function's add-on is missing, the radio says so on the screen.

There are two kinds:

- **The games** use only the firmware's table of functions: they keep working after it is updated.
- **The others** are linked against one exact firmware. When it changes, those of that build have to be installed; the radio refuses another build's and says so. The CPS's page writes the firmware and the add-ons together.

## Using them

The simplest way is the CPS's **Add-ons** page (`opendmr-cps.html`): tick the ones you want, and one button writes the firmware and installs them. From the command line:

```
python tools/addons/addon_tool.py COM23 list
python tools/addons/addon_tool.py COM23 backup store.bin
python tools/addons/addon_tool.py COM23 install addons/tetris.mod addons/satellites.mod
python tools/addons/addon_tool.py COM23 remove tetris
```

On a Mac or Linux the port is something like `/dev/cu.usbserial-…` or `/dev/ttyUSB0`. It needs `pyserial`. Installing another version replaces the one there; if the cable is cut halfway, the old one stays (unless both don't fit at once: then it has to be installed again).

Before installing the first one, keep a full copy of the radio and a `backup` of the store. If the store holds data that aren't add-ons, `install` stops and writes nothing; with `--force` it writes over them.

While an add-on is open:

- **Most of them** take their own area of RAM and the receivers keep working.
- **SSTV and TETRA** take the digital receivers' RAM. SSTV works only on FM channels.
- In the games the **PTT** doesn't transmit.
- If something comes on top (the CPS, the hotspot, a full-screen notice), it is unloaded; when you go back, it starts afresh.

SSTV sends the received picture on screen, or one loaded from the **SSTV** page of the CPS, which also saves the received ones on the computer. From the command line: `python tools/sstv/sstv_slot.py put COM23 PD120 photo.jpg` (it needs `numpy`, `pillow` and `pyserial`). Received pictures use the data memory from 0x300000: about 14 fit in Robot 36 or 2 in PD120, and when it is full the oldest is replaced.

## Spectrum

Above, the level of each frequency around the centre; below, the waterfall, a row a pass. Receive only. Tested on a real radio with another one very close: even so, a transmitter a few metres away can overload the receiver and leave, for a moment, high points that are not signals.

- **Knob:** moves the centre (a point at a time with a side button held). The **digits** type a frequency.
- **◀ ▶:** span, 275 kHz to 2.75 MHz. **▲ ▼:** threshold, 4 to 100 dB over the noise; held, by 5. At the highest nothing opens and the whole spectrum is seen: with the line lowered to a signal's crest, that one opens. The plot has the same scale, in dB over the noise, and neither it nor the colours change with the threshold.
- **#:** changes between **Tune and listen** (it ends the pass, takes the strongest signal, confirms it with three short passes around it, opens the audio and goes on after the hang time) and **Mark only**.
- **\*:** skips that frequency until the radio is switched off; held, for good. It is the VFO scan's list.
- **PTT:** never transmits. It opens **Listen only**, a page that stays on that frequency. The PTT again, or back, and the sweep goes on.
- **0:** pause. **Menu key:** options.

The radio has one receiver: it measures a frequency at a time (110 points in 1.1 s), with no audio while it sweeps. While it listens, the waterfall goes on with the level of that frequency and leaves the rest as last measured; the option **Recheck** does the three short passes again every few seconds (**Peak**, the audio cut for a third of a second; 5 s as shipped) or measures the whole span (**All**, over half a second). From the start of a transmission to its audio: 1 to 4 seconds. The glow to the sides of a signal is only drawn: the threshold doesn't see it. A transmitter close by is strong on several points in a row: the short passes are then done without the input amplifier, up and down. The middle is worked out from the signal's two sides, which fall alike in FM, not from its top, which is flat. These passes are always 5 kHz apart, whatever the span, and give the frequency in **Mark only** too. When a strong signal appears, the points before it are read again before they count, and when it stops, what it had raised is cleared. FM is heard, and AM on the air band. `src/services/spectrum.c` has the noise, the threshold and the waterfall, without radio or screen (`tools/spectrum/test_spectrum.c` tests it on the computer); `src/app/spectrum_screen.c`, the screen and the receiver.

## How it works

| Part | Where |
|---|---|
| What firmware and add-on agree on: the file and the table of functions | `addons/sdk/addon_api.h` |
| Find, check and load | `src/services/addon.c` |
| The menu, and the screen that runs it | `src/app/addon_screen.c` |
| Those linked against the firmware | `src/modules/` (`modules.mk`, a `.c` and a `.ld` each) |
| Lending the large RAM | `overlay_lend()` in `src/dmr/vocoder.c` |
| Building | `addons/Makefile`, `tools/addons/mkaddon.py` |
| Installing and removing | `tools/addons/addon_tool.py` |

**Store:** 256 KB of the data memory, addresses 0x4BF000 to 0x4FEFFF of the window (0xBBF000 in the chip), just before OpenDMR's DMR ID database. Each `.mod` starts on a 4 KB sector; there is no directory.

**RAM:** two areas, one add-on at a time in each: 20,480 bytes from 0x3F400, for add-ons only, and 76,580 bytes from 0x44400, the area the digital receivers take turns in (SSTV and TETRA).

**Checks before running:** CRC of the header and of the image (once in RAM), radio, address, version of the table and size. That finds damaged or wrong files, not malicious ones: an add-on has access to the whole radio, so install only those you trust.

## Making one

A folder in `addons/` with its `.c` files and an `addon.mk` (`NAME`, `VERSION`). The folder's name is its id. `make -C addons` leaves the `.mod` in `addons/build/dm32/`, with the firmware's own toolchain.

The code includes only `addon_api.h` and defines `addon_main()`, which gets the table and returns its functions: `enter`, `leave`, `handle` and `draw`. It calls nothing in the firmware outside the table. That is why an installed one keeps working after a firmware update, and the same code can be built for another radio.

The table only grows at its end. Adding a function raises `ADDON_API_MINOR`; an add-on that needs a newer one than the firmware's is refused with a message.

**Icon.** The menu shows add-ons like the main menu, with large icons. Each one's icon goes in its `.mod`: `addon_icon` in `addon_api.h`, 40 × 40 pixels, in one colour given by the theme. `python tools/addons/mkicon.py icon.png addons/<id>/icon.c` makes it from a PNG with transparency (it needs Pillow). Without it, the common icon is shown. Ours are drawn by `tools/image/mkicons.py`.

## Another radio

- A number in `ADDON_TARGET_x` and two files in `addons/targets/`: `<radio>.mk` (compiler) and `<radio>.ld` (address and size of the RAM).
- In its firmware: the same table, a store and an area of RAM. The add-on asks for the screen's size (`width`, `height`, `top`, `bottom`).
- The `.mod` files differ by radio even with the same code; each firmware refuses another's. For now `addon_tool.py` knows only the DM-32.
- Tetris is drawn for 240 × 320: another screen would need its measures changed.

## Tests

`python -m pytest tests/firmware/test_addon.py`: the loader on a simulated memory, Tetris with random keys, the format, and the install tool with interruptions, lack of space and wrong files.
