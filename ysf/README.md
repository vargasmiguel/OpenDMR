# YSF (Yaesu System Fusion)

YSF receive and transmit for OpenDMR (branch `feature/ysf`). Written by ourselves from Yaesu's public "Amateur Radio Digital Standards" rev 1.02; from open implementations such as MMDVMHost, MMDVM and DSDcc only facts were read (values, tables, frame order), no code was used. The air interface put together from them is in [facts.md](facts.md).

## Files

| Path | Contents |
|---|---|
| `facts.md` | The air interface: modulation, frames, FICH, DCH, V/D modes 1/2, VW, test vectors, where each fact comes from and what is uncertain |
| `py/ysf.py` | Python model: CRC, Golay(24,12), convolutional code and Viterbi, whitening, interleaving, coding and decoding of FICH / DCH / V/D 2 voice, HC / CC / TC frames. `python ysf/py/ysf.py` tests itself with the specification's vectors |
| `py/demod.py` | Discriminator recordings (wav at any rate, DSDcc's .dis, the radio's 8 kHz .raw) → 8 kHz → sync → gain and DC fitted to the sync of each frame → frames; voice is written as 72-bit DMR AMBE frames (`--bit`) |
| `c/ysf_test.c`, `c/build.sh` | The firmware's `ysf_core.c` + `p25_demod.c` built on a computer: `rx` (a recording), `dibits`, `tx` (makes a DN call) |
| `py/rig.py` | Sets a radio to VFO, YSF, simplex on a frequency |
| `py/tx_check.py` | Radio to radio: one holds the PTT for some seconds, the other's receive counters and last frames (`ysf_frame_log`) are read |
| `py/capture.py`, `py/record.py` | With the receiving radio in M17 mode, records 1.5 s of discriminator output through M17's raw tap (our own transmission / a hotspot's) |
| `py/levels.py`, `py/ser.py` | Level distribution and frequency offset of a recording; the firmware demodulator's symbol error rate (decoded frames encoded again and compared) |
| `py/hs_rx.py` | A hotspot (pistar-signal-gen with YSF added) sends a frame file, the radio receives, voice frames are compared one by one with the originals |
| `data/` | The specification PDF, recordings, captures: **not in the repository** |

## How it works, in short

- C4FM: 4800 symbols/s four-level FSK, dibit 01 → +3, 00 → +1, 10 → −1, 11 → −3 (as DMR and P25), wide ±900 / ±2700 Hz, root raised cosine α = 0.2.
- A frame is 100 ms = 960 bits: sync `D471C9634D` (40) + FICH (200) + payload (720).
- FICH: 32 information bits (FI frame type, FN/FT frame number, DT data type, SQ/DG-ID …) + CRC-16 → 4 Golay(24,12) → 4 tail bits → rate 1/2 K=5 convolutional code (M17's polynomials) → 20×5 interleave.
- DCH: the data are whitened first (PN9), the CRC is over the whitened bytes, then convolutional code and interleave, cut into 5 parts spread over the frame.
- DN (V/D mode 2): each frame has 5 × (40 bits of DCH + 104 of voice). The voice is AMBE+2 half rate, 49 bits: the first 27 are sent three times, the last 22 once, plus a 0, whitened and interleaved 26×4. No Golay; it relies on two out of three. The 49 bits convert to and from DMR's 72-bit frame (checked with the silence frame).
- A call: preamble (+3 −3) → 1 header HC (CSD1: destination + callsign) → CC frames (FN 0..6 carry in turn destination, callsign, down/uplink, Rem, DT1) → terminator TC.

## In the firmware

- Receive: `afrx.c` records the discriminator (8 kHz, no de-emphasis) → `p25_demod.c` (with a configurable sync word; P25's default unchanged, its 6 regression recordings byte for byte the same; YSF uses a 20-symbol sync, at least 17 of 20 signs right) → `ysf_core.c` (finds the sync, once locked goes by frames of 480 dibits, guesses a bad FICH from the last frame, lost after 4 bad frames) → `ysf_radio.c` (call, callsigns, DG-ID; voice 49 bits → 72 bits → our AMBE+2 decoder → `voice_play.c`). Its state is after the AMBE overlay (`ckcpu.ld .ysf_rx`, 15.6 KB), shared with NXDN / DMR software reception.
- Transmit: microphone → AMBE+2 encoder, 5 frames make a CC; 240 dibits of preamble + HC go into the FIFO before keying; on releasing the PTT silence is filled in and a TC sent. P25's physical layer FIFO (4800 symbols/s), modulation level `ysf_tx_dev` 1536 (1024 = P25's ±1.8 kHz → ±2.7 kHz).
- DG-ID: in the channel's colour code byte, valid only with the 0xB0 mark in `unused2` (as P25's NAC), otherwise 0: a VFO changed over from DMR colour code 1 used to send DG-ID 1, which a hotspot's DG-ID gateway takes for a room. It is sent; reception doesn't filter by it (as M17's CAN) and shows the other's.
- UI: under the frequency on the channel / VFO screens, `All` and `DG-ID n`; during a call a large callsign (`qso_panel_draw_ysf`, one drawing function shared with M17).

## Test results (2026-11-26)

| Test | Result |
|---|---|
| Python model against the specification's vectors | 5 FICH, 2 DCH, the whole HC frame and the silence frame all right |
| A real FTM-400D direct recording (DN, 22 s) | 203/203 frames, 0 bit errors; the voice decodes normally with our AMBE+2 (`data/rec/dn_decoded.wav`) |
| Recording of repeater F5ZOO | FICH right in all 326 frames, callsign F6FCE, repeater F5ZOO-R1 |
| C (firmware code) against Python | Voice frames byte for byte the same; transmit output dibit for dibit the same; 0 errors in a loop |
| Radio to radio (strong signal) | 32 frames, 0 wrong |
| **MMDVMHost receiving us** | `YSF, received RF header from GD77 to DG-ID 0` … `end of transmission, 4.2 seconds, BER: 0.2%` (0.1 % another time) |
| A hotspot replaying the FTM-400D's frames (−123 dBm) | 200 of 203 frames received, callsign right; 6.9 % errors in the repetition code (signal too weak) |
| Weak signal (COM23 without antenna, −114 dBm) | 2.2 – 2.9 % wrong symbols; P25 in the same batch 2.70 %: on a par with P25 |
| Joining midway | Sound 0.2 – 0.5 s after changing to YSF, the callsign at about 0.5 s |
| Our transmit deviation | With a hotspot's P25 (±1.8 kHz) as the ruler: outer ±2.58 kHz (standard 2.7, −4.5 %) |

## Voice delay (2026-11-26)

`make DELAY_LOG=1` (just the 64-entry delay log; `make DEBUG=p25` has it too, plus the P25 monitor), `tools/debug/voice_delay.py --tx COM23 --rx COM22`.

| | PTT → sound at the other end |
|---|---|
| First version | 312 – 328 ms, and a break every ~0.8 s |
| Decoding while receiving + 40 ms preamble + playing 40 ms after the first part | **274 – 285 ms**, no breaks |

- Timeline (now): transmission starts at 35 ms (30 ms to set up RF, as in every mode) → at 127 ms the first voice frame is in the FIFO (5 × 20 ms gathered) → the receiver turns the amplifier on at 125 ms with the header's FICH → at 222 ms the first voice frame's FICH → the first voice part about 15 ms later → 40 ms wait → sound.
- Receive: `ysf_core.c` no longer waits for the whole frame (100 ms): it decodes the FICH when it is in (dibit 120) and each voice part as it comes (dibit 192 + 72 j); the last part and the DCH at the end of the frame. The longest time per half buffer in the receive task went from 30 to 6 ms.
- Start of play: it used to wait 10 ms after all 5 parts, and broke when the next frame was more than 10 ms late (the recording is read in 32 ms blocks). Simulating when each part arrives (15 ms apart in a frame, 40 ms between frames, 32 ms blocks): 40 ms after the first part leaves about 12 ms of margin; 30 ms leaves 2.
- Preamble: with 20 ms the first voice frame isn't ready in time (the physical layer takes blocks 30 ms ahead), the FIFO runs dry, everything after shifts and 3 frames are lost at the start; 40 ms works. A hotspot with DMR + YSF on often misses the header the time it changes from idle to YSF (late entry): the header came through 2 times of 3 with a 40 ms preamble, 0 with 50 ms. That is MMDVM changing modes, whatever the preamble.

## Pitfalls

- **Don't pipe the flashing command into a filter**: with a wrong pattern in `fw_update.py ... | grep` the pipe closes, flashing stops halfway and the radio stays in the updater (it looks dead). Don't switch it off: just run `fw_update.py` again (it carries on). Send its output only to a file.
- Once after flashing and restarting, COM23's 1 ms timer interrupt was stopped from power on (knob and power off dead, keys fine; times read 0xFFFFFFFF). 8 soft restarts didn't repeat it. After each flashing check that `systime_ms` runs on both.
- A hotspot's YSF transmission: with MMDVMHost YSFTXLevel=50 the outer deviation is only ±2.0 kHz; with pistar-signal-gen `--level 173` the hotspot's own modulation breaks (no sync at all in the recording), it isn't our receiver. The hotspot reaches the radio at only −123 dBm: good for interworking, not for comparing sensitivity.
- **Screenshots starve the receiver**: while `fshot.py` reads the frame buffer, the receive task missed 186 half buffers and the call broke 8 times, the screen jumping between VFO and call (it looks like a UI bug). Without screenshots none are missed. Look at the screen, or capture only after the call.
- In the 60 ms wait after a transmission the FIFO counts 2 underruns (NXDN / M17 too); no frame is affected.
- `p25_phy_tx_put()` doesn't check for a full queue: frames would wrap around over data not yet sent. Now each frame waits for room first (a frame plus a block of margin), as DMR does.

## GPS (DT1/DT2)

- **Receive**: FN6/FN7 of DN (DT1+DT2, 10 bytes each) and DT1..DT5 of V/D mode 1 (FN3..FT, 20 bytes each) are decoded to a position (0.01 minute ≈ 18 m), shown in the middle of the call screen (under the callsign) and in the recent calls. `0,0` counts as no fix.
- **Transmit (calls)**: with `YSF` on in the APRS options, the APRS beacon on (SK1+1) and an APRS configuration in the channel, DN calls carry our position: `FT=7`, FN6/FN7 with DT1/DT2. Without a position, a configuration or the option it is still `FT=6` with the usual DT1 filling. VW carries no GPS (it has no data channel).
- **Transmit (beacons)**: with APRS "Send by" set to `YSF` or `All`, SK1+3 / automatic / PTT on a YSF channel send a position without voice (DN, FT=7, two rounds), which MMDVM/YSFGateway uploads by its own APRS settings; pressing the PTT meanwhile stops it at once and sends voice. It is independent of the `YSF` switch for calls. `All` = AFSK + the channel's own digital way (YSF on a YSF channel, LRRP on a DMR one); one channel can't send both DMR and YSF.
- The format is in section 4.3 of [facts.md](facts.md); it comes from YSFGateway `GPS.cpp` (g4klx) and urfd-ng `YSFGps.cpp`, and decoding was tested with real captures. **It hasn't been tried on the air with a real Yaesu radio**.

## VW (full rate voice, IMBE, #310)

- Each frame has 5 IMBE frames of 144 bits, with P25's error correction, scrambling and interleaving ([facts.md](facts.md) 4.5): `ysf_core.c` takes them out by the interleave table and hands them to p25-core's `imbe_decode_frame` / IMBE decoder. The subheader (FN 0, FT 1) has only the 3rd and 4th, with the CSD3 before them (a 20-byte DCH).
- Memory: IMBE is in P25's overlay, which can't be there at the same time as AMBE's. On a FICH with DT=3 it changes to `OVERLAY_YSF_VW` (P25's code, clearing only IMBE's own variables, `ckcpu.ld` `__p25_codec_bss_end`), with the YSF receive state kept above; VW's decoder / encoder are in `.ysf_vw_bss`. A DN FICH changes back to AMBE.
- Transmit: Rate = VW in the channel details (flag3 0x04). Header DT=3 FT=0; subheader (CSD3 = 15 spaces + `*****`, 2 IMBE frames), FN 1 FT 1, then FN 0 FT 0, as in the FTM-400D's recording; terminator FT=0. No GPS.
- Play: calls that start at the subheader first play 20 ms of silence (after its two frames the next comes 40 ms later; without it every call broke once).
- Tests (2026-12-19, COM23 + hotspot): the hotspot sent the FTM-400D's VW recording, 240 frames, 1187 IMBE frames, all received and played; 1182 of the VW we built; DN unchanged. COM23 sending VW: MMDVMHost got the header, BER 0.1–0.2 % (as DN). Starting from idle the hotspot often loses the first frame: DN can be joined midway, but MMDVMHost has no late entry for VW (`YSFControl.cpp` processVWData receives only after a header), so then the whole call is lost; it works when the hotspot is already in YSF (after a DN call, for example).
- On a computer: `ysf/c/ysf_test.exe rx recording.raw out.pcm` decodes VW to 8 kHz PCM; `txvw in.pcm out.dibits callsign` builds VW in the firmware's order.

## Not done yet

- DN / VW of YSF channels in the CPS; YSF calls in the recent calls; Wires-X, data FR.
- On the air with a real Yaesu radio (none at hand); transmitting GPS hasn't been measured either.
