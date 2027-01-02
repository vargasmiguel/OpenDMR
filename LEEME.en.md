# Pascal, firmware for the Baofeng DM-32

<img src="https://raw.githubusercontent.com/vargasmiguel/OpenDMR/complementos/docs/pascal/pascal-240-color.png" alt="Pascal, the dog this version is named after" width="140" align="right">

*En español: `LEEME.md`, en esta misma carpeta.*

Pascal is HJ6MVV's version of OpenDMR with add-ons. It is named after their dog.

It is a firmware for the DM-32 whose functions are added or removed over the cable, with nothing to compile. Each separate function is an **add-on**: it is stored in the radio's data memory and takes RAM only while it is open.

> The first two versions were installed and worked on a real radio, without testing function by function. The later ones, among them the first with the name Pascal, have not been on one yet. Make the backup (step 4) before installing anything.

**[Manual with pictures](https://github.com/vargasmiguel/OpenDMR/blob/complementos/docs/manual-complementos/README.en.md)**: installing, using each add-on, themes, and how to make your own. Also [as PDF](https://github.com/vargasmiguel/OpenDMR/blob/complementos/docs/manual-complementos/OpenDMR-Complementos-manual.en.pdf).

## Download

**[Download OpenDMR-Complementos.zip](https://github.com/vargasmiguel/OpenDMR/releases/latest/download/OpenDMR-Complementos.zip)**: always the latest version, built by GitHub Actions from the code of this repository.

## What is in the folder

| File | What it is |
|---|---|
| `LEEME.md`, `README.md` | This guide, in Spanish and in English |
| `opendmr-cps.html` | Pascal CPS: the program that installs everything and programs the channels. Open it in Chrome or Edge |
| `opendmr.bin` | The firmware |
| `opendmr_data.bin` | The firmware's data (digital voices and accented letters). It always goes with `opendmr.bin` |
| `addons/` | The add-ons, one `.mod` file each |
| `idiomas/` | Languages for the radio's menus: Spanish, and the English reference |
| `tools/` | Two small programs the CPS uses for updates and backups. Not for opening by hand |
| `licencias/` | The licences of OpenDMR and of what it uses |
| `VERSION.txt` | Which version it is |

The CPS downloads the last published version by itself, so with internet it is enough to open `opendmr-cps.html`. The rest of the folder is for installing without internet.

Don't move the files or mix those of two downloads: the add-ons work only with the firmware in their own folder.

## Installing

1. Charge the battery. Connect the radio to the computer with the cable and switch it on.
2. Open `opendmr-cps.html` with **Chrome or Edge**. Safari won't do.
3. On the start screen, press **Open** on the DM-32. Then press **Connect** and choose the cable's port.
4. **Backup.** Go to **Flasher**, task **Backup and restore**. Wait until it says **Last published version** (without internet, press **Choose folder…** and choose this one) and copy both memories: the program flash (1 minute) and the data flash (about 10 minutes). The CPS asks you to switch the radio off and on, and checks each copy against the radio. Keep both files: they hold the calibration, and another radio's are no use.
5. Does the radio still have Baofeng's stock firmware? In the same **Flasher** use **Install on a stock radio**. If it already has Pascal or OpenDMR, skip this step.
6. Go to **Add-ons**. Tick the ones you want; they all fit. Press the install button: it updates the firmware if needed and writes the add-ons. Don't unplug the cable or switch the radio off until it says **Done**.
7. The radio's menus are in English. For Spanish, go to **Languages**, where it is already ticked, and press **Write to the radio**. Then, on the radio: Options → Language.

To remove an add-on, untick it on the same page and apply the change.

## The add-ons

On the radio they are in **Tools → Add-ons**, each with its icon, just like the main menu. The arrows move, the menu key opens, and the digits 1 to 9 open directly.

| Add-on | What for | File |
|---|---|---|
| Satellites | See the next passes and work satellites | `satellites.mod` |
| SSTV | Receive and send pictures over FM | `sstv.mod` |
| TETRA | Listen to TETRA. It starts when a channel or VFO is set to that mode | `tetra.mod` |
| Spectrum | See a band's signals in a plot and a waterfall, and listen to them. Receive only | `spectrum.mod` |
| ACARS | Receive aircraft data messages | `acars.mod` |
| Frequency copy | Pick up the frequency of a nearby radio | `freqcopy.mod` |
| APRS QR | Show a received station, or yours, as a QR code | `aprsqr.mod` |
| Hotspot | Use the radio as a hotspot over the cable, with MMDVM or BlueDV | `hotspot.mod` |
| Tetris, Snake, Pac-Man | Games | `tetris.mod`, `snake.mod`, `pacman.mod` |

With SSTV or TETRA open, the radio doesn't receive DMR or the other digital modes. Messages (SMS), WIRES-X, the rest of APRS and the digital voices are always in the firmware.

## Themes

**Pascal Noche** (night), olive green with orange details, is the theme a radio starts with when none has been chosen. **Pascal Día** (day) is the same in light colours. They replace Peperina: a radio that had it chosen goes to Pascal Noche, and your custom themes stay as they were. Themes are changed in Options → Display options → Theme, and hidden, recoloured or made on the CPS's **Themes** page. In **Auto**, the radio uses your first light theme by day and your first dark theme by night; if you made none of a kind, it uses Pascal Día and Pascal Noche.

## The start screen

With **Boot screen** on in Options → Radio options, Pascal appears when the radio is switched on, with the callsigns HJ6MVV, VA3BPF and LU8HPA. If you loaded a picture of your own from the CPS, yours is shown. The exact version is in **About → Firmware info**.

## Where everything is on GitHub

| What | Where |
|---|---|
| Firmware and add-ons | [vargasmiguel/OpenDMR](https://github.com/vargasmiguel/OpenDMR/tree/complementos), branch `complementos` |
| CPS | [vargasmiguel/opendmr-cps](https://github.com/vargasmiguel/opendmr-cps/tree/complementos), branch `complementos` |
| Downloads | [Releases](https://github.com/vargasmiguel/OpenDMR/releases) |
| Builds | [Actions](https://github.com/vargasmiguel/OpenDMR/actions/workflows/paquete.yml): each change in `complementos` builds and publishes a new version |
| How add-ons work and how to make one | [docs/addons.en.md](https://github.com/vargasmiguel/OpenDMR/blob/complementos/docs/addons.en.md) |
| Manual of the add-ons | [docs/manual-complementos](https://github.com/vargasmiguel/OpenDMR/blob/complementos/docs/manual-complementos/README.en.md) |
| Manual of the firmware | [docs/manual.en.md](https://github.com/vargasmiguel/OpenDMR/blob/complementos/docs/manual.en.md) |

Based on [OpenDMR](https://github.com/va3bpf/OpenDMR), by VA3BPF, and on its Peperina version, by Pablo, LU8HPA (Pablog5395 on GitHub). Non-commercial use: see `licencias/`.
