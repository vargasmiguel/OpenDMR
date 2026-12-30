# D-STAR

D-STAR receive and transmit for OpenDMR (branch `feature/dstar`). Written by ourselves from JARL's public D-STAR standard STD 7.0; the air interface put together from it is in [facts.md](facts.md). DSD's `dstar_header.c` is GPL (from ON1ARF) and wasn't used; of MMDVM and MMDVMHost only facts of the serial protocol were used (for the hotspot test tool), without looking at the code.

## Files

| Path | Contents |
|---|---|
| `facts.md` | The air interface: modulation, frames, the header's CRC / convolutional code / interleave / scrambling, voice frames, slow data, each with its page in the standard and how it was checked |
| `py/dstar.py` | Python model: scrambler, P_FCS, convolutional code and Viterbi, interleave, header coding and decoding, the bits of a whole transmission. `python dstar/py/dstar.py` tests itself |
| `py/gmsk8k.py` | Model of the earlier 8 kHz firmware demodulator (8 kHz → bits); the firmware is now at 19.2 kHz and no longer matches bit for bit |
| `py/demod.py` | For analysis: 48 kHz demodulation, eye diagram (`--plot`), header and frames, compared with the frame file sent |
| `py/make_tx.py` | Makes the frame files a hotspot sends: header + ircDDBGateway's AMBE announcements + a 20-character message in the slow data |
| `py/capture.py` | The hotspot sends in a loop, the radio (M17 mode's raw tap) starts between two rounds and records 1.5 s of discriminator, with the header |
| `py/hs_rx.py`, `py/weak.py` | The hotspot sends a frame file and the radio receives in D-STAR mode; `dstar_radio_stats` and the last 64 frames are read before and after (compared bit by bit with the file); `weak.py` sweeps weak signals by the hotspot's power |
| `py/synth.py`, `py/frame_map.py` | Makes a discriminator signal from a frame file (noise can be added); maps the frames of a recording back to the file's numbers (repeated or lost frames) |
| `c/dstar_test.c`, `c/build.sh` | The firmware's `dstar_demod.c` + `dstar_core.c` + vocoder built on a computer: recording → header, frames, message, voice (PCM), bits |
| `data/` | The standard's PDF, ircDDBGateway's `.ambe`, recordings: **not in the repository** |

The hotspot (pistar-signal-gen) got D-STAR: each line of a frame file is `DSTARH 41 <header>` or `DSTARD 12 <9 bytes of AMBE + 3 of slow data>`, MMDVM commands 0x10 / 0x11 / 0x13, mode 1; the modem does the header's FEC itself, so it is also the reference for our header decoding.

## How it works, in short

- GMSK 4800 bit/s, each byte low bit first. Preamble `1010…` + 15-bit frame sync + 660-bit header, then a frame every 20 ms: 72 bits of AMBE + 24 of slow data; in the first of every 21 frames the slow data is the data sync `55 2D 16`; the end is a 32-bit preamble + a 15-bit end pattern.
- Header: 41 bytes (flags, RPT2, RPT1, YOUR, MY1, MY2, P_FCS) → convolutional code (1/2, K=3) → 24-row interleave → scrambler (x⁷+x⁴+1).
- Voice: AMBE 3600x2400 (not DMR's AMBE+2), with the D-STAR decoding added to our vocoder (`vocoder/`; parameter decoding and tables differ, error correction and synthesis are shared).
- Slow data: except in sync frames, XOR with `70 4F 93`; two frames make 6 bytes, the first a mini header: `4x` message, `5x` header sent again …

## In the firmware

- Demodulation (`dstar_demod.c`): the 19.2 kHz recording (exactly 4 samples a bit) goes through a 21-tap 3 kHz low-pass; each sample's sign goes into the shift register of one of 4 phases; when a sync appears in a phase (9 bits of preamble + 15 of frame sync, or the data sync, ≤ 2 wrong) the timing (1/8 sample), gain and DC are least squares fitted to those 24 bits; after that each bit is read by interpolation, with gain, DC and timing tracked bit by bit. While following a good signal, a sync in an unexpected place counts only without any wrong bit (in voice data about one place a second is just two bits from a sync). Before 2026-12-26 only the middle matching sample was taken, with a running mean as threshold. Bit errors of the same COM10 receiving a HackRF (−118 / −121 / −124 dBm): 0.14 / 0.57 / 2.38 % then, 0.00 / 0.10 / 0.88 % now.
- Protocol (`dstar_core.c`): while searching, a frame sync (only 24 bits; dropped if the P_FCS is wrong) starts a header and a data sync (≤ 1 wrong) starts midway; header Viterbi + P_FCS; a voice frame every 96 bits, frame 0 must have the data sync, lost after 3 without it; a data sync at the end of any frame restarts the count there (frames lost in the network); a 25-bit preamble + frame sync between voice frames is a new header; the end pattern ends it. Slow data: messages (reported once all 4 parts are in and differ from the last), headers sent again (used only with a right P_FCS).
- Receive (`dstar_radio.c`): as YSF, on `afrx.c`, with the state after the AMBE overlay (`ckcpu.ld .dstar_rx`, 5.8 KB). A call starts from a header with a right P_FCS; joining midway waits for a second data sync (with just one, noise is taken for a call every ten or so seconds). It ends with the end pattern or 300 ms without frames. Call screen: MY1/MY2 large, YOUR (CQCQCQ shown as all call), RPT1 on the right unless it is DIRECT; the message goes where the channel name is.
- The D-STAR mode comes after YSF (stored as a digital channel + `opendmr_mode` 0xA8); `codeplug_mode_can_transmit()` includes D-STAR: the PTT transmits (see "Transmit").

## Test results (2026-12-03)

| Test | Result |
|---|---|
| Model's own test | The scrambler's first 24 bits = `70 4F 93`; header coded and decoded, 18 single wrong bits all corrected |
| Hotspot sending, radio recording the discriminator (−87 dBm) | Frame sync right; header Viterbi 0 errors, P_FCS right; 56 frames + slow data with 0 bit errors |
| Firmware code on a computer (`c/dstar_test`) against `py/gmsk8k.py` | The same bits in two recordings; header, message and voice decoded |
| Vocoder against mbelib (en_GB, 2444 frames) | 0 corrections; energy per frame correlates at 0.987 |
| Radio receiving, hotspot sending 3 × 150 frames | 450/450 frames played, all 3 calls ended by the end pattern, 0 syncs missed |
| Radio receiving, hotspot sending 49 s (2444 frames) | 2444/2444 played, no underruns; heard by the user: sound, callsign and message all good |
| Joining midway (no header, from frame 10, `--late`) | First sync 0 wrong and ≤ 1 AMBE correction in the next frame: plays at once (278 frames); with the header sent again (`--resend`) there is a callsign; the last 64 frames 0 wrong |
| 30 minutes of synthetic noise (as `py/synth.py`, `c/dstar_test`) | The protocol layer entered voice by mistake 55 times, calls started 0 |
| Weak signal (COM22 without antenna, by the hotspot's power, `py/weak.py`, 15 s, 750 frames) | −120 dBm 707/750 (header missed, joined midway), 0.04 % corrected; −124 dBm 750/750, 0.76 %; −126 dBm 685/750, 4.8 %, in 3 pieces; −128 dBm 189/750, 11 %; −130 dBm nothing |

The hotspot itself lost frames: pistar-signal-gen filled the buffer by its free space, but the header (the modem adds the preamble) takes more, and 2 frames were refused (NAK 5); it now leaves 12 units free.

## Transmit (2026-12-03)

- `transmit()` in `dstar_radio.c`: preamble `dstar_tx_lead` 160 bits (33 ms), frame sync, header, a frame every 20 ms (our D-STAR encoder) with slow data (sync in frame 0 of every 21; the rest repeat the header, and with a message set, even superframes carry it), the end pattern on releasing the PTT. Bit 1 → +3, 0 → −3 into P25's physical layer FIFO, `dstar_tx_dev` 470 (it was 683). The chip shapes with a raised cosine, not a Gaussian: with 0/1 alternating the deviation is 1.4 times that of equal bits, 1.72 kHz at 683, and an IC-705 received nothing (#760); at 470 it is 0.85 / 1.18 kHz, an IC-705 receives it, and a hotspot has 0.0 % errors.
- Header: MY1 = the radio's callsign (CPS "General"). The **configuration** is in the codeplug's custom data block `0x4454000A` (`dstar_settings_t`, 48 bytes: version, module, repeater callsign 8, MY2 4, YOUR 8, message 20), written by D-STAR on the CPS's "General" page; the channel's "through a repeater" is bit 0 of the colour code byte, with 0xB1 as the mark in `unused2` (apart from YSF's 0xB0, so that a DG-ID left by YSF isn't taken for it). Through a repeater: RPT1 = repeater callsign + module, RPT2 = repeater callsign + G, with the repeater flag set; otherwise DIRECT. On the radio, left / right on the RPT row of the channel details changes it. The route really sent stays in `dstar_tx_route`; for tests, a `dstar_tx_route_fixed` other than 0 is sent as it is (`py/tx_check.py --route`).
- Encoding a frame takes up to about 23 ms (D-STAR's tables are in flash, AMBE+2's in RAM), and in long transmissions the FIFO doesn't run dry (the 2 empty blocks at the end are normal).

| Test | Result |
|---|---|
| On a computer: 12 s made by the firmware's transmit functions → synthesised → received by the firmware | Header, 599 frames, message, 14 repeated headers and end pattern all right |
| Radio to radio (433.5, 50 mW, `py/tx_check.py`) | COM23 → COM22 247/247, 497/497; COM22 → COM23 248 sent, 247 received; 0 corrections |
| **MMDVMHost (hotspot) receiving us** | `received RF header from GD77 to CQCQCQ` … `end of transmission, 5.0 seconds, BER: 0.0%` (3 times; RPT1 VA3BPF B, RPT2 VA3BPF G) |
| Hotspot receiving: preamble of 32 / 64 / 96 / 160 / 240 / 320 bits | The header always received (the first of each set sometimes a "late entry": the hotspot has DMR on too and changes mode from idle) |

Hotspot pitfalls: the first time it received nothing because COM23 had no antenna (50 mW: COM22 next to it heard it, the hotspot didn't); a short preamble and an inverted polarity were suspected, neither was it. Then the BER was a steady 1 %, whatever the deviation, frequency (±400 Hz) or length, with no 30 ms jumps in the zero crossings; MMDVMHost's debug output had just 0 or 1 errors a frame → C1's parity bit (see `vocoder/README.md`), 0.0 % after the fix.

End to end test of the configuration (the CPS reading and writing COM22 through a serial bridge): only one 4 KB sector written; the radio's channel details show RPT `VA3BPF B`; transmitting by the configuration, MMDVMHost: `received RF header from GD77 /DM32 to CQCQCQ` … `BER: 0.0%`, the route sent CQCQCQ / VA3BPF B / VA3BPF G / DM32.

## Voice delay (2026-12-03)

`make DELAY_LOG=1`, `tools/debug/voice_delay.py --tx COM23 --rx COM22` (events 70 – 74: transmission starts, header in the FIFO and RF on, voice frame in the FIFO, header received, voice frame received; the play events 50 – 53 are shared).

| | PTT → sound at the other end |
|---|---|
| Preamble of 160 bits | 310 – 326 ms (3 times each way) |
| **Preamble of 64 bits (the standard's)** | **289 – 302 ms** (16 times; once 342 and once 1164: the first after both changed mode, header missed, not seen again) |
| Compare | DMR / M17 about 225, P25 about 228, YSF 274 – 285, NXDN about 295 |

- Timeline: RF on at 37 ms → the header's 660 bits take 137.5 ms on the air (the protocol's, no way around it) → at about 210 ms the other end has the header and turns the amplifier on → first voice frame → play starts with 2 frames, 40 ms after the first.
- Preamble: recording the start of COM23's transmission, 68 alternating bits come before the frame sync (all 64 are there): the chip takes data from the FIFO only after RF is on, so setting it up doesn't eat the preamble.
- The start of play stays: reception handles a block of recording every 32 ms and frames arrive in groups. Simulating every phase: now (2 frames, 40 ms) the worst margin is 12 ms; (2, 20) would save only 12 ms with a 4 ms margin; (1, 20) breaks up.

## Not done yet

More than one repeater (one for the whole radio now), recent calls, GPS / D-PRS, fast data, tone frames (silence for now), and trying it on the air with ICOM radios.
