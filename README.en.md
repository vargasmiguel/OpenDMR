<img src="docs/pascal/portada.png" alt="Pascal, a Boston terrier with an olive green harness, next to a Baofeng DM-32">

# Pascal, firmware for the Baofeng DM-32

[Español](README.md) · **[Manual with pictures](docs/manual-complementos/README.en.md)** · **[Download](https://github.com/vargasmiguel/OpenDMR/releases/latest/download/OpenDMR-Complementos.zip)** · [CPS](https://github.com/vargasmiguel/opendmr-cps/tree/complementos)

Open firmware for the **Baofeng DM-32 / DM-32UV** whose functions are added and removed over the cable, with nothing to compile. Each separate function is an **add-on**: it is stored in the radio's data memory and takes RAM only while it is open. You install the ones you use.

Pascal is HJ6MVV's version of [OpenDMR](https://github.com/va3bpf/OpenDMR), by VA3BPF, and starts from its Peperina version, by Pablo, LU8HPA. It is named after a Boston terrier.

<p align="center">
  <img src="docs/manual-complementos/img-en/boot.png" width="200" alt="Start screen: Pascal, HJ6MVV, VA3BPF, LU8HPA">
  <img src="docs/manual-complementos/img-en/main.png" width="200" alt="Main menu with the Pascal Noche theme">
  <img src="docs/manual-complementos/img-en/addons1.png" width="200" alt="The add-ons menu">
  <img src="docs/manual-complementos/img-en/sat-pass.png" width="200" alt="A satellite pass">
</p>
<p align="center">
  <img src="docs/manual-complementos/img-en/main-dia.png" width="200" alt="Main menu with the Pascal Día theme">
  <img src="docs/manual-complementos/img-en/sstv-rx.png" width="200" alt="Receiving an SSTV picture">
  <img src="docs/manual-complementos/img-en/aprs-qr.png" width="200" alt="An APRS station as a QR code">
  <img src="docs/manual-complementos/img-en/tetris.png" width="200" alt="Tetris">
</p>

| Always in the firmware | Add-ons |
|---|---|
| FM, DMR, P25, NXDN, M17, YSF with WIRES-X and D-STAR; channels, VFO, scan, dual watch, contacts, FM broadcast radio, GPS, APRS, messages (SMS), VOX, themes | Satellites, SSTV, Spectrum with waterfall, ACARS, TETRA, hotspot over the cable, Freq copy, APRS QR, Tetris, Snake and Pac-Man |

The radio, the CPS and the documents are in **Spanish and English**. The developer documents are in English only.

> ⚠️ **Installing a firmware can brick the radio; you do it at your own risk. Before installing anything, back up both memories** (the CPS does it, page Flasher). The backup holds **this radio's own transmit and receive calibration**, which can't be recovered from another radio.
>
> The first two versions were installed and worked on a real radio, without testing function by function. The later ones, among them the first with the name Pascal, have not been on one yet.

## Installing

1. Download [OpenDMR-Complementos.zip](https://github.com/vargasmiguel/OpenDMR/releases/latest/download/OpenDMR-Complementos.zip) and unzip it.
2. Open `opendmr-cps.html` with Chrome or Edge, connect the radio with its cable and press **Open** on the DM-32.
3. Make the backup in **Flasher**.
4. In **Add-ons**, tick what you want and press the install button. The CPS downloads the last published version by itself; without internet, choose the unzipped folder.

Every step, with pictures: [manual](docs/manual-complementos/README.en.md), also [as PDF](docs/manual-complementos/OpenDMR-Complementos-manual.en.pdf).

<p align="center">
  <img src="docs/manual-complementos/img-en/cps-inicio.png" width="760" alt="The start screen of Pascal CPS">
</p>

---

## Layout

| Path | Contents |
|---|---|
| `src/` | The firmware source (`make`, see below) |
| `vocoder/` | Submodule, repository [va3bpf/dmr-vocoder](https://github.com/va3bpf/dmr-vocoder): our DMR vocoder (AMBE+2 compatible): algorithm, Python verification, fixed-point C (`c/ambe/`, used by the firmware), tests, documents |
| `p25/` | Submodule, repository [va3bpf/p25-core](https://github.com/va3bpf/p25-core): the P25 Phase 1 IMBE vocoder and air interface (frames, error correction), C code and tests on the PC; the radio side is in [docs/p25.md](docs/p25.md) |
| `ysf/` | YSF (System Fusion) research and test tools: [README.md](ysf/README.md) the work and its results, [facts.md](ysf/facts.md) the air interface from Yaesu's public specification, `py/` model, demodulation, radio and hotspot tests, `c/` the firmware's YSF code built on the PC |
| `dstar/` | D-STAR research and test tools: [README.md](dstar/README.md) the work and its results, [facts.md](dstar/facts.md) the air interface from JARL's public standard, `py/` model, demodulation, hotspot tests, `c/` the firmware's D-STAR code built on the PC |
| `nxdn/` | NXDN48 research and test tools (our own, from the public NXDN TS 1-A): [README.md](nxdn/README.md) the work and its results, `py/` scripts for demodulation, frames, transmit and hotspot tests, `c/` the firmware's NXDN code built on the PC to compare |
| `addons/` | The add-ons: one folder each, built into `.mod` files; how they work: [docs/addons.en.md](docs/addons.en.md) |
| `docs/` | [Manual of Pascal](docs/manual-complementos/README.en.md), [user manual of the firmware](docs/manual.en.md) (screenshots in `docs/manual/`), [installation with commands](docs/installation.en.md); developer documents (in English): [architecture.md](docs/architecture.md) (architecture), [ui-design.md](docs/ui-design.md) (user interface), [coding-style.md](docs/coding-style.md), [fd6818-registers.md](docs/fd6818-registers.md) (RF chip registers), [i18n.md](docs/i18n.md) (languages: the design, read it to add one) |
| `tools/backup/` | `dm32_dump.py`: backup / write tool through the chip's bootloader (and `dumper/`, which it uploads to the radio) |
| `tools/debug/` | Cable update `fw_update.py` (and `updater/`), debug commands `dm32dbg.py`, screenshots `fshot.py`, simulated keys `fkey.py`, mic level `miclevel.py`, ... |
| `tools/fonts/` | Font conversion (`mkfont.py`), the font files (`mkfont_pack.py` → `build/cjk.bin`, written by the CPS; published in [opendmr-languages](https://github.com/va3bpf/opendmr-languages) with the languages) |
| `tools/text/` | The generator of the interface text tables and the original language files (from OpenGD77) |
| `tools/satellite/` | Writes the satellite keps (`write_keps.py`) |
| `tools/sstv/` | SSTV test tools: test picture signals (`sstv_gen.py`), sent with a HackRF (`sstv_hackrf.py`), the radio's pictures over the cable (`sstv_slot.py`), the decoder checked on the computer (`sstv_c_check.py`) |
| `tools/ids/` | The DMR ID database with places (`id_db.py`: build it from RadioID's list, write it over the cable; the countries built into the firmware) |
| `tools/release/` | `paquete.py` packs Pascal; `make_release.py` is OpenDMR's release script |

---

## Building

1. Get the source (the vocoder and P25 are submodules):

   ```powershell
   git clone --recursive -b complementos https://github.com/vargasmiguel/OpenDMR.git
   ```

   Pascal is in the branch `complementos`. In a clone made without `--recursive`: `git submodule update --init` in the root.

2. The toolchain (not in the repository): **GNU GCC 13.3.0 + binutils 2.42 + newlib 4.2.0 (csky-elfabiv2)**, built
   from the GNU sources by [tools/toolchain/build.sh](tools/toolchain/build.sh) (the source archives are checked
   against their SHA-256).

   - Windows: download `csky-gnu-win64.zip` from
     [Releases](https://github.com/va3bpf/OpenDMR/releases/tag/toolchain-gcc-13.3.0) (or build it on Linux / WSL with
     [tools/toolchain/build-windows.sh](tools/toolchain/build-windows.sh)) and unpack it in the repository root, so
     that there is `toolchain/csky-gnu-win64/bin`. make comes from MSYS2 (<https://www.msys2.org>): `pacman -S make`
     in an MSYS2 shell.
   - Linux / WSL (x86_64, glibc 2.34 or newer, e.g. Ubuntu 22.04): download `csky-gnu-linux-x86_64.tar.xz` from the
     same release, `tar xf csky-gnu-linux-x86_64.tar.xz -C ~ && mv ~/csky-gnu-linux-x86_64 ~/csky-gnu`. Or build it:
     `sudo apt install build-essential texinfo bison flex libgmp-dev libmpfr-dev libmpc-dev wget xz-utils`, then
     `tools/toolchain/build.sh` (about 45 minutes with 8 cores), installed in `~/csky-gnu`.

   Both give the same firmware, byte for byte. `make` checks that the image is CK803S code and stops with an error
   otherwise (`make check-cpu`): a toolchain without the `csky-elfabiv2-gcc` driver loses `-mcpu` and the multilib,
   links the ck810 libc and the radio does not boot. `ALLOW_WRONG_CPU=1` turns the check into a warning, for a
   deliberate other target.

3. Put the toolchain and make on the PATH and run `make` in `src/`:

   ```powershell
   $env:PATH = "$PWD\toolchain\csky-gnu-win64\bin;C:\msys64\usr\bin;$env:PATH"
   cd src; make
   ```

   Linux / WSL: `cd src && make CROSS=~/csky-gnu/bin/csky-elfabiv2-`.

The output is `src/build/opendmr.bin` (and `.elf`, `.map`, and `opendmr_BFUV32.bin` with the header of the stock
update mode). The vocoder is built straight from `vocoder/c/ambe/` by `src/Makefile`. The add-ons: `make -C addons all`,
after the firmware, because each add-on works only with the firmware it was built with. Languages are written by the CPS
(or `tools/lang/lang_tool.py`), see [docs/i18n.md](docs/i18n.md).

## Testing

The tests in `tests/` build the C test programs with the PC's gcc and run them; no radio is needed and nothing is
written in the repository.

1. Once: `py -3 -m pip install pytest numpy`, and a gcc for the PC: MSYS2 (<https://www.msys2.org>), then in its UCRT64
   shell `pacman -S mingw-w64-ucrt-x86_64-gcc` (`C:\msys64\ucrt64\bin\gcc.exe` is found by itself; `$env:GCC` to use
   another gcc). Ubuntu: `sudo apt install gcc python3-pytest python3-numpy`; macOS: `xcode-select --install`.

2. In the repository root:

   ```powershell
   py -3 -m pytest                    # every test (Linux, macOS: python3 -m pytest)
   py -3 -m pytest -k sms             # only the ones whose name has "sms"
   py -3 -m pytest tests\firmware     # only one folder
   ```

A test that cannot run here (no gcc, no numpy, the `p25` submodule not checked out) is skipped, and the summary at
the end says what is missing and how to install it. With `$env:OPENDMR_REQUIRE = "all"` (or a list such as
`gcc,numpy`) these are failures instead, for a CI run that must not pass by skipping. The scripts such as
`tools\radio_fsm\run.py` still work on their own.

## Flashing (development)

Replace `COM6` in the commands with your programming cable's port: plug the cable in and look under Device Manager →
Ports (COM & LPT).

- First install, or a radio that doesn't start: `dm32_dump.py --write`; see section 3 of the
  [installation guide](docs/installation.en.md). **Each command** goes: radio off → run the command → switch the radio
  on within 30 s (no keys) → when it is done, switch off again before the next command:

  ```powershell
  py -u tools\backup\dm32_dump.py COM6 program src\build\opendmr.bin --write --start 0xC000
  ```

- Otherwise, with OpenDMR running and the cable in: `py tools\debug\fw_update.py src\build\opendmr.bin --port COM6`.
  Only the changed sectors are written (about 35 s), the radio restarts at the end.

## Branches and releases

- **`complementos`** is Pascal. Each push is built by [Actions](https://github.com/vargasmiguel/OpenDMR/actions/workflows/paquete.yml), which publishes a new [release](https://github.com/vargasmiguel/OpenDMR/releases) with firmware, add-ons, CPS and languages; commits with `[skip ci]` don't publish one.
- `develop` and `main` are those of OpenDMR. To contribute to OpenDMR, see [CONTRIBUTING.md](CONTRIBUTING.md).

---

## Related projects

| Project | What for |
|---|---|
| [OpenGD77](https://www.opengd77.com/) | Where this firmware comes from (DMR engine, hotspot, interface texts); its CPS writes the codeplug |
| OpenDM32 (RA4FHE), [forum thread](http://infotex58.ru/forum/index.php?topic=1168.0) | The DM-32 port of OpenGD77, the reference for the features |
| [rogerclarkmelbourne/DM32](https://github.com/rogerclarkmelbourne/DM32) | DM-32 flash backup / write scripts (the bootloader handshake) |
| [M7OCM/DM-32UV](https://github.com/M7OCM/DM-32UV) | Stock CPS and stock firmware archive (to go back to the stock firmware) |
| [infamy/DM32-Protocol-Spec](https://github.com/infamy/DM32-Protocol-Spec) | The DM-32 programming protocol |
| [gzalo/RadioFoundry](https://github.com/gzalo/RadioFoundry) | Another open DMR firmware with DM-32UV support |

## Licences

Each file's header decides; the full text is in [LICENSE](LICENSE):

| Part | Licence |
|---|---|
| Our own files (header with only `Copyright (C) 2026 Junqiang Shi, VA3BPF / BG8AM`: most of `src/`, including the rewritten files marked `After OpenDM32 ...`), `tools/` | BSD-style licence, clause 4: **commercial use only with Junqiang Shi's (VA3BPF's) written permission** |
| Code taken from OpenGD77 (`src/dmr/hr_c7000.*`, `src/dmr/codec.*`, `src/dmr/dmr*.c/h`, `src/services/hotspot.c`, `src/hal/util.h`; the original authors kept in the headers) | OpenGD77's BSD-style licence, **clause 4: no commercial use** |
| Files partly taken from OpenDM32 (`src/graphics/font_cjk.c`, `src/services/fm_broadcast.c`, `src/services/debug.c`; copyright OpenDM32 contributors + Junqiang Shi) | The same, **no commercial use** |
| `src/startup/crt0.S` | C-SKY's startup file, no licence statement |
| `src/graphics/fonts/roboto*.c`, `src/ui/text/text*` | Generated data (fonts below; the text tables come from OpenGD77's language files) |
| `src/freertos/` | FreeRTOS, MIT |
| `vocoder/` | Our own; the decoder is ported from mbelib (ISC). AMBE+2 is DVSI's patented technology: search the patents before any commercial use |
| `p25/` | Our own; the IMBE parameter decoding and tables ported from mbelib, the positions in the frames from DSD (ISC). IMBE is DVSI's technology too: the same |
| `ysf/`, `src/services/ysf_*` | Our own, from Yaesu's public "Amateur Radio Digital Standards"; of MMDVMHost and other open implementations only their facts (numbers, tables) were read, no code. YSF voice is AMBE+2: as `vocoder/` |
| `dstar/`, `src/services/dstar_*` | Our own, from JARL's public D-STAR standard STD 7.0; DSD's header code is GPL and was not used; of MMDVM only the serial protocol's facts. D-STAR voice is AMBE 3600x2400 (DVSI's technology, as `vocoder/`), its codebooks from mbelib (ISC) |
| `nxdn/`, `src/services/nxdn_*` | Our own, from the public NXDN TS 1-A specification only, no one else's code. NXDN voice is AMBE+2: as `vocoder/` |
| Code ported from [gzalo/RadioFoundry](https://github.com/gzalo/RadioFoundry): `src/services/aprs_dmr.*`, `ax25.*`, `hdlc.*`, `aprs_parse.*`, `aprs_msg.*`, and the transmit-data parts of `src/dmr/hr_c7000.c` | RadioFoundry's MIT licence (full text in NOTICE) |
| BK4819 / FD6818 register values and MDC1200 support written from the Quansheng UV-K5 custom firmwares ([egzumer](https://github.com/egzumer/uv-k5-firmware-custom), fagci, OneOfEleven): `src/drivers/trx_fd68xx.c`, `src/services/mdc1200.c`, `tones.c`, `radio_tx.c`, `radio_aprs.c` | Their GPL-3.0 for those projects; only public register values and protocol facts were used (see NOTICE) |
| References read as documentation/facts only (no code): DM32-nxdn-p25 (lyra XE1POC), Open25-DM32 (tylerwatt12), OP25, MMDVM / MMDVMHost / MMDVM_HS / MMDVM_CM, DSDcc (all GPL) | Only their public documentation and facts were used for NXDN, P25 and YSF; no code (see NOTICE) |
| Fonts `tools/fonts/ttf/` | Roboto Condensed, Noto Sans SC, Saira and Atkinson Hyperlegible, all SIL Open Font License 1.1 (licence texts in the same folder) |

So the firmware as a whole **can't be used commercially** for now: that would at least need a new DMR engine and
hotspot, and the AMBE+2 patents checked.

## Support OpenDMR

Pascal exists because of OpenDMR, by VA3BPF. These donations go to its author, not to this version.

OpenDMR is free and made in spare time; developing and testing it takes a lot of time and AI tool fees. If it is useful
to you, a donation helps keep it maintained and growing.

<a href="https://ko-fi.com/opendmr"><img src="https://ko-fi.com/img/githubbutton_sm.svg" alt="Support OpenDMR on Ko-fi"></a>

- **Ko-fi** (cards and more): <https://ko-fi.com/opendmr>
- **PayPal** (PayPal balance, no card needed): <https://paypal.me/va3bpf>
- **WeChat**: [appreciation code](https://github.com/va3bpf/OpenDMR/blob/develop/docs/donate/wechat.jpg), in the OpenDMR repository

## Thanks

RA4FHE (Alexey), the OpenDM32 author, said on the forum that the code may be freely distributed and modified.
Thanks to Roger Clark VK3KYY, Kai Ludwig DG4KLU and the other OpenGD77 authors, to andynvkz (OpenUV008, flash
tools), and to everyone in the DM-32 forum thread.
