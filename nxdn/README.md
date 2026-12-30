# NXDN

OpenDMR's research on NXDN and its implementation (branch `feature/nxdn`). Written by ourselves from the public specifications only (NXDN TS 1-A and others), without GPL code. The notes are in the order the work was done, so the early ones describe things that changed later.

## Files

| Path | Contents |
|---|---|
| `py/demod.py` | IQ recording (48 kHz stereo wav) → FM discriminator → finds the frame sync word (FSW 0xCDF59) → each frame timed by itself, levels set by its FSW → `<wav>.frames.npy` |
| `py/frames.py` | Descrambling (X⁹+X⁴+1, from 0x0E4 in each frame) → LICH (7 bits + even parity) → 4 VCH (72 bits, in the same bit order as DMR's AMBE+2 frames) → decoded to WAV with our vocoder (`vocoder/py`) |
| `py/l2.py` | SACCH / FACCH1: deinterleaving, depuncturing, soft decision Viterbi (K=5, G1 = 1+D³+D⁴, G2 = 1+D+D²+D⁴), CRC6 / CRC12 (starting at all 1); layer 3 messages (VCALL, TX_REL, PROP_FORM). `python nxdn/py/l2.py` tests itself |
| `py/tx.py` | Transmit side: AMBE frames + source / group / RAN → a conventional group call (preamble, first frame with two FACCH1 of VCALL, voice frames with the SACCH superframe, last frame with a non-superframe SACCH like the first and two FACCH1 of TX_REL) → scrambling → 4FSK (root raised cosine α=0.2 + a hold of one symbol) → 48 kHz IQ; noise (`--snr`) and a carrier offset (`--offset`) can be added |
| `py/chip.py` | Analyses the symbols captured by the radio's physical layer (`p25_phy.py --dibits`, 4800 symbols/s) as NXDN48: levels in each block, both sampling phases, comparison symbol by symbol with the frames sent (`--reference`), LICH / SACCH / VCH |
| `py/pi.py`, `py/pi_switch.py`, `py/run_alt.py`, `py/sweep.py` | The Raspberry Pi hotspot (Pi-Star + pistar-signal-gen): control over ssh (address and password only in the environment variables `PISTAR_HOST` / `PISTAR_PASS`), P25 / NXDN in turns, capturing on the radio meanwhile, sweeps of gain and deviation |
| `py/radio_tx.py`, `py/radio_pair.py`, `py/chip96.py`, `py/patterns.py` | NXDN96 radio to radio: the firmware's `p25_phy_tx_test(..., 1)` sends the symbols in `p25_phy_tx_loop` in a loop; the receiver starts capturing first, the cable stays quiet while transmitting, and it is read afterwards; analysis at 4800 symbols/s; frames with simple patterns |
| `py/tx_test.py`, `py/hs_sweep.py`, `py/hs_trace.py`, `py/hs_compare.py`, `py/tx_level.py`, `c/check_tx.py`, `c/check_cac.py` | Tests of the firmware's transmission: two radios, one sending and one receiving, by counters; a hotspot (MMDVMHost with NXDN) receiving us, parameters swept and its log read; frames taken from MMDVMHost's modem trace, FSW found, compared bit by bit with what we sent; deviation measured with the other radio's discriminator; the firmware's transmit code built on a computer and compared symbol by symbol with `tx.py`; `check_cac.py`: the firmware's receive code on the trunking control channel (CAC, #774) |
| `py/sym_errors.py` | Symbol errors of the firmware's reception (`c/test_core.c` built with `NXDN_DEBUG`, `NXDN_SYM_OUT`): SACCH and FACCH1 with a right CRC, encoded again, are the symbols sent; each is compared with the soft symbol before the decision; by level sent, lists what it was taken for, mean and standard deviation |
| `py/probe_l2.py` | For finding errors: combinations of interleave, puncturing and tap order, to see which fits the recording |
| `data/` | The specifications' PDFs and recordings, **not in the repository** (`.gitignore`): `spec/NXDN-TS-1-*.pdf` (mirror at qsl.net/k/kb9mwr), `iq/NXDN48 IQ.wav`, `iq/NXDN96 IQ.wav` (NXDN_IQ.zip of sigidwiki.com) |

## Use

```
python nxdn/py/demod.py "nxdn/data/iq/NXDN48 IQ.wav" 2400
python nxdn/py/frames.py "nxdn/data/iq/NXDN48 IQ.wav"
python nxdn/py/demod.py "nxdn/data/iq/NXDN96 IQ.wav" 4800
python nxdn/py/frames.py "nxdn/data/iq/NXDN96 IQ.wav"
```

This gives `<wav>.decoded.wav` (the decoded sound) and `<wav>.bit` (AMBE frames, 9 bytes each, which `vocoder/py/decode.py` can read).

## From the specification (TS 1-A Ver.1.3)

- 4FSK: dibit 01 → +3, 00 → +1, 10 → −1, 11 → −3. NXDN48 (4800 bps) has 2400 symbols/s, +3 = 1050 Hz; NXDN96 (9600 bps) 4800 symbols/s, +3 = 2400 Hz.
- A frame is 384 bits = 192 symbols (80 ms in NXDN48, 40 ms in NXDN96). Voice frames: FSW 10 symbols, LICH 8, SACCH 30, VCH 4 × 36.
- The 182 symbols after the FSW are scrambled: those with a PN output of 1 are inverted. The register S8…S0 starts at 0 1 1 1 0 0 1 0 0, the output is S0, and S0 ⊕ S4 is shifted into S8 (the other way of connecting it gives a right LICH too, but all the voice wrong).
- LICH: one symbol a bit (0 → +3, 1 → −3), 7 bits + even parity of the first 4. Voice frames of conventional systems are `1010 11 x` (x: 0 sent by a radio, 1 by a repeater).
- EHR voice: AMBE+2 3600/2450, every 20 ms 49 bits of voice + 23 of error correction = 72. Test vectors: 1031 Hz tone `CEA8FE83ACC458200A`, silence `B9E881526173002A6B` (DMR's silence frame).

## First steps on a computer

- 2026-11-16: both recordings decode. NXDN48 (repeater) 512 voice frames, 34 bits corrected; NXDN96 (direct) 704 voice frames, 0 corrected.
- 2026-11-16: SACCH / FACCH1 decoded, nearly every CRC right (NXDN48 SACCH 131/131, FACCH1 6/6; NXDN96 SACCH 349/353, FACCH1 346/350). NXDN48: VCALL group call 901 → TG 0, RAN 1, 4800 EHR, clear, and a PROP_FORM of manufacturer 0x68 (in 4 parts, with the text "REPEATER"); NXDN96: VCALL group call 2 → TG 0, RAN 0, 9600 EHR. Calls end with TX_REL.
- SACCH superframe: 4 frames with 18 bits each; the structure field in SR, 11 / 10 / 01 / 00, is 1/4 … 4/4; together a message of 72 bits (9 bytes).
- FACCH1: the LICH's steal flags (the two option bits) say which half is FACCH1 (11 all voice, 10 the second, 01 the first, 00 both); each FACCH1 takes the place of two VCH (72 symbols).
- 2026-11-16: the other way round. `tx.py` makes NXDN48 / NXDN96 signals of 1234 → TG 9, RAN 1 from the recording's AMBE frames, and `demod.py` + `frames.py` decode them back: LICH, SACCH and FACCH1 all right, voice bit for bit the same. With noise (within the channel's bandwidth) and a +300 Hz offset:

  | SNR | NXDN48 | NXDN96 |
  |---|---|---|
  | 20 dB | All right | All right, 0 voice errors |
  | 12 dB | All right, voice errors 0.9 % | All right, 0.13 % |
  | 10 dB | All right, 1.8 % | All right, 0.5 % |
  | 8 dB | 1 frame lost (sync word not found) | 1 frame lost |
  | 6 dB | Many frames lost, FACCH1 not decoded | Many frames lost |

  Below 8 dB it is mainly the sync detection that fails first (correlation threshold 0.9, no prediction by the frame interval) and could be improved. Voice errors are out of step from the first lost frame, so the table has only the aligned part.

## Receiving with the radio's chip (evening of 2026-11-16, HR_C7000 physical layer, a hotspot sending the NXDN48 1031 Hz test signal)

Tools: `tools/debug/p25_phy.py capture` got `--sync` (any 48-bit sync pattern), `--gain` (`RF_MODE[23:16]`) and `--threshold` (`THRESHOLD_VALUE`). The firmware for these tests had `P25_PHY_BLOCKS` at 160 (4.8 s, `src/services/p25_phy.h`, not committed, just for the tests).

- **It can be decoded**: the chip samples at 4800 symbols/s, so each NXDN48 symbol is sampled twice, and one of the two phases gives the NXDN symbols. Locked first with P25's sync (the hotspot sending P25 / NXDN in turns, `run_alt.py`), and with `RF_MODE[23:16]` (af_recv_ctrl; the manual says it is only for AF mode, but it works in IF mode too) from DMR's 0x26 to **0x36**: about 2 % of symbol errors (4.5 % in amplitude), LICH and SACCH CRC all right, and the VCH exactly the 1031 Hz vector `cea8fe83acc458200a`.
- With a gain of 0x26 (DMR's) most of NXDN48's ±3 (1050 Hz) are taken for ±1: signs right, amplitudes wrong, voice can't be decoded.
- `THRESHOLD_VALUE` is the sync detection threshold (manual: [28:24] ratio threshold 9, [23:16] low threshold, [15:8] high threshold 0x78, [7:0] sig_cor_value 0x6F), not that of the four levels. With DMR's value the NXDN pattern (sync word + first 2 LICH symbols, each repeated: `F0F5FF55A5F5`) doesn't trigger; with **0x0140402F** it does, and arbitrary wrong patterns don't.
- **Not solved**: once locked with the NXDN pattern every symbol is one level low (+3→+1, +1→−1, −1→−3), whatever the hotspot's frequency (0 / +200 / +360 Hz), 4 times of 4; locked with P25, or on random data with a wide threshold, it is sometimes good and sometimes bad. As if the DC / level reference estimated in the sync when locking didn't suit NXDN48. Still to try then: changing the gain after locking, `SIG_CENTER`'s receive offset, fine tuning `RX_IF_FREQ` (0xBB800, in Hz), other sync patterns (outer ±3 only), reading `PHASE_OUT` after locking.
- Hotspot: TXOffset = 360 Hz in Pi-Star's configuration; pistar-signal-gen transmits without that correction. sudo over ssh takes 4–5 s there and back, so timed tests use alternating transmissions (`pi_switch.py` goes back to idle between pieces and waits for TX off, or the board doesn't set up its modulation for the new mode).
- Captures are in `nxdn/data/radio/` (not in the repository): `cap_alt*` / `sw_*` (locked by P25), `self*` / `lock*` (locked by NXDN with the threshold).

## NXDN96 radio to radio (2026-11-17)

- NXDN96 first (4800 symbols/s, the chip's own rate, without repeated samples). The hotspot (MMDVM) sends only NXDN48, so the transmitter was another DM-32: the firmware got a loop mode for the physical layer (`p25_phy_tx_loop`, 768 symbols), with the chip's own deviation (+3 = 1944 Hz; real NXDN96 is 2400 Hz).
- Two pitfalls: ① with both side by side, 50 mW of RF get into the receiver's cable, garbling the serial port and failing calls: the cable can't be used while transmitting (`radio_pair.py` starts the receiver's capture, then transmits, then reads); ② receive power saving (`settings.eco_level`, 1 by default, switching the receiver on and off after 10 s idle) upsets physical layer reception: write 0 for tests (`settings` + 0x65) and 1 afterwards.
- **The key finding**, as it was understood then: when it locks, the chip estimates the DC / level reference from the **signal really received** in the sync and takes the whole sync for ±3. DMR's and P25's sync words are all ±3; NXDN's has ±1, and locked on "sync word + LICH + SACCH" every level after it is half a step low (+3→+1 26 %, −1→−3 34 %). Writing the ±1 as ±3 in the sync registers is the same (the estimate uses the real signal). Check: with 24 symbols of ±3 only as the sync in home-made frames, 1.08 % of symbol errors after locking.
- **What works**: the **preamble** at the start of a conventional call (12 symbols, 0x5775FD, all ±3) + the sync word + the first 2 LICH symbols as the sync pattern (test frame: `5775FDCDF59D`): 2.68 % of symbol errors, LICH 59/59, SACCH CRC 57/59, 224/236 VCH exactly the 1031 Hz vector. It locks only at the start of a call (then the physical layer keeps giving data); a call joined midway can't be locked.

## Tests with the sync window (day of 2026-11-17, NXDN96 radio to radio, home-made frames)

- The guess that "the chip takes the whole sync for ±3" is **wrong**: with ±1 anywhere in the window (W2–W5, the end, the start, the header's positions) all is 100 % right after locking.
- "The chip locks in the wrong place" is wrong too: locked on a real frame header, the signs at the sync's place in the locked block are all right, only everything is **one level low**: the reference estimated when locking is off. It depends on the content: the header's 24 symbols placed after the sync word are as bad; bisecting, bits 0, 7, 10, 11 and 12 act **together** (changing either half cures it); neither sidelobes nor half sums explain it, and how the chip estimates it can't be worked out from outside.
- Also ruled out: the coding of ±1 in the registers (00 = +1, 10 = −1 is right; swapped it doesn't lock); `RF_MODE[25]` phase_avg_en, [31]/[29]; a wide threshold (it locks on random data, with 1–9 of 18 known symbols right in the locked block); trouble at the start of transmit blocks (the loop's 768 isn't a multiple of 144, so the place drifts).
- Note: `RF_MODE` on the DM-32 is 0x03269860, with `af_mode` ([24]) = 1, AF mode, which is why the `af_recv_ctrl` gain works.
- A trap in the tools: `p25_phy.py` puts each block back in order by `RX_TYPE_INFO[1:0]`; changing the block records (type / us2) makes it all wrong. When locked right, NXDN96's pattern is at the sync's place again every 4 blocks (type 2), 20 of 80 blocks; locked wrong, only the locked block is type 2.
- What works: locking on the **preamble** (in the standard, at the start of every transmission on conventional channels, all ±3). Then the physical layer keeps giving data for the whole call; joining midway isn't solved.

## Locking NXDN48 from a hotspot / first try in software (afternoon of 2026-11-17)

- The hotspot (MMDVM_HS) starts with a long preamble +3 +3 −3 −3 (the pattern `55FF55FF55FF`, each symbol repeated, locks). But shaped, it is nearly a 600 Hz sine and the chip can't tell the sampling instant from it: at best (gain 0x36) 5.5 % of signs and 9.4 % of amplitudes wrong, and not stable. The 5775FD pattern doesn't lock.
- DM32-nxdn-p25 (GPL-3.0; only its documents `docs/nxdn-modem.md` and `docs/modem.md` were read, not its code) **doesn't use the chip's 4FSK demodulator**: with the radio in FM, the FD6818's flat discriminator output (0x2B = 0x0700 turns off the 300 Hz high-pass, the 3 kHz low-pass and the de-emphasis) goes into the HR_C7000, the CPU reads an 8 kHz recording, and software does the matched filter, Gardner timing, level / DC tracking and the FSW search in both polarities.
- We tried the HR_C7000's "analogue receive recording" (manual: `WORK_MODE` bit 7 FM; RX RAM 0x160004E0 – 0x160008DF, two halves of 256 16-bit samples each; `FM_ADDR_SW` (0x56C) says which half can be read; the firmware's test function `nxdn_af_capture()`, `nxdn/py/af_capture.py`, `af_demod.py`):
  - The two halves join up (the ping-pong reading is right), but the data have only about 8 bits of precision (low byte 0).
  - With the FD6818 set for DMR (0x50 = 0xBB20) the FM recording has no input (just a ringing impulse every 64 ms); with the radio in FM, 0x2B at 0x0700 and `FM_BANDWIDTH` 0x0F (band-pass and pre-emphasis off) there is input, but whatever `fm_dev_coef_r` and `af_recv_ctrl` say it is only a few to twenty-odd steps of flat noise, without 4FSK. From which pin and with which settings the FD6818's discriminator reaches the recording wasn't clear yet.
- Reading and writing the FD6818 from the debug interface (`'D' 'r'`) isn't there; calling `fd6818_read` / `fd6818_write` with `x` works.

## NXDN48 decoded in software (evening of 2026-11-17, the FM recording path)

The idea is from the documents of DM32-nxdn-p25 (documents only): leave the chip's 4FSK demodulator out and demodulate the discriminator audio in software. The combination that works here:

- **The FD6818 stays set for DMR** (0x50 = 0xBB20: flat discriminator baseband into the HR_C7000; 0x2B = 0x0700). With the radio in FM, the FD6818's audio is **not** in the HR_C7000's FM recording (tested with a 1 kHz FM tone).
- The HR_C7000 goes to FM recording for the time (`WORK_MODE` 0x80), **`FM_BANDWIDTH` 0x1F** (bit 6 band-pass off, bit 4 de-emphasis on). 0x5F cuts sharply below 300 Hz (about 70 dB at 200 Hz), useless for 4FSK; with bit 4 off (0x0F, 0x4F) noise drowns the signal. `FM_DEV_COEF` 0x40A25 (coefficient 0x0A).
- Recording: RX RAM 0x160004E0, two halves of 256 samples, **16-bit big endian** (a 1 kHz tone is 80 % pure read as big endian, 13 % as little), 8 kHz; `FM_ADDR_SW` (0x56C) says which half can be read. Wait 0.6 s after changing: the FM path's DC blocking takes about 0.3 s to come back from far away.
- During a capture `dmr_sound.c` sets `WORK_MODE` back by `p25_phy_work_mode`; the capture function sets that to FM for the time (then a 1200 Hz tone was 100 % pure 5 times of 6).
- Software: 8 kHz → 24 kHz, **de-emphasis undone** (x + τ·dx/dt, τ ≈ 530–750 µs), low-pass, frames by the FSW (both polarities, 20 phases), timing and levels of each frame by its FSW (`af_demod.py --tau 750`).
- Result (the hotspot's NXDN48 1031 Hz test signal, −66 dBm): 3.1 % of signs and 5 % of amplitudes wrong, SACCH CRC right in 10 of 11 frames, 40/44 voice frames exactly the 1031 Hz vector. Once, with τ ≥ 750 µs, the wrong phase / polarity was picked (the script's choice had to change).
- Tools: the firmware's `nxdn_af_capture()` (p25_phy.c, `nxdn_af_settle_ms`, `nxdn_af_rewrites`), `af_capture.py`, `af_demod.py`, `fm_response.py` (another radio sends FM tones to measure the frequency response), `fm_sweep.py`. Test on UHF (VHF has interference from the computer).

## A hotspot as the reference: DMR against NXDN48 (evening of 2026-11-17, hs_ab.py)

- With the hotspot sending the DMR test signal (TS1) and the chip capturing the physical layer by DMR's sync: 0 bit errors in 6 voice bursts (`dmr_check.py`), 40 of 80 blocks synced again. The capture and reordering tools can be trusted.
- NXDN48 in the same place: locked with the real header's pattern `F0F5FF55A5F5`, 38–45 % of symbol errors, the same with the hotspot −400 / 0 / +400 Hz off (the chip's DC tracking is fine).
- Home-made NXDN48 frames (`hs_ab.py`): 12 symbols after the FSW as the sync (exactly 48 bits once repeated), the rest of the frame a staircase of levels. Even with only ±3 in the sync there are about 24 % of symbol errors, so the length of the sync word isn't the problem.
- The errors look different at each lock: with gain 0x2E the positive half is squeezed (+3→+1), with 0x32 / 0x36 the negative one (−3→−1), and locked on a real header +3 can flip to −3. The level reference / thresholds estimated at the moment of locking differ each time, and as it seldom syncs again (1–10 of 80 blocks, DMR 40), the wrong ones stay.
- What we take as the cause: the chip's matched filter, timing recovery and level estimate are made for DMR / P25 at 4800 symbols/s. NXDN48 is 2400, half the samples fall on transitions, the estimate is biased and made only once. The chip's physical layer isn't reliable for NXDN48: **reception goes by FM recording + software demodulation** (about 3 % of symbol errors by then).

### From DMR to NXDN48 step by step (dev_sweep.py, dmr_ab.py, hs_ab.py)

- **A trap**: after `p25_phy.py capture` the radio's normal DMR reception no longer works (gain / sync registers not restored), and later captures suffer too. Now the radio restarts before each capture (`dev_sweep.fresh()`; eco has to be turned off again). The earlier conclusions such as "the offset doesn't matter" and "gain 0x36" were reached in that state and can't be trusted.
- The hotspot's DMR, one variable at a time, the chip with DMR's sync:
  - each payload symbol repeated (2400 symbols/s): 0 errors → **the rate isn't the problem**.
  - transmit level (deviation) 128 / 115: 0 errors; 100 / 85 / 70: not even normal DMR is received, the physical layer doesn't lock → **the chip stands only about 10 % of deviation error**.
  - with the gain making up for it (`RF_MODE[23:16]`): level 100 → 0x2C, 85 → 0x32, 70 (≈ NXDN48's deviation) → 0x42 – 0x4C, all 0 errors.
  - repeated payload + level 70 + gain 0x46: 0 errors.
- Standard deviations: DMR ±1944 / ±648 Hz, P25 ±1800 / ±600 (93 %), NXDN48 ±1050 / ±350 (54 %), NXDN96 ±2400 / ±800 (123 %).
- Back to NXDN48 (gain 0x46): wrong signs down to 2–6 %, but one side is still a step off, in a direction that changes at each lock and without a pattern at ±360 Hz (each condition captured just once; the spread would need repeats). What is left different from the DMR case with 0 errors: the sync pattern (repeated NXDN against DMR's own), how often it syncs again (in DMR's idle slots every 60 ms, 40 of 80 blocks; NXDN 1–10), and the shaping filter of the hotspot's NXDN.
- Step 1 (repeated 4 times, gain 0x46): outer symbols 18–26 % wrong, fswlich 24–31 %, signs 2–7 %; usually only 1 of 80 blocks synced again.
- Step 2: 3 patterns a frame (every 128 chip symbols) were no better (20–54 %). With the pattern exactly every 144 chip symbols (a 30 ms block; `outerP`, a cycle of 3 frames): **4.7 % / 14.8 % / 5.6 %** of symbol errors, signs 0.1–1 %, the rest mainly −3 → −1 (15 %). But the number of blocks synced again (type 2) was sometimes 1 and sometimes 80, unrelated to the errors, so "it has to sync every 30 ms" can't be concluded. P25's LDU of 864 symbols is exactly 6 times 144.

## Stability of the FM recording path (evening of 2026-11-17, `af_stability.py`)

- The hotspot's NXDN48 1031 Hz signal, `FM_BANDWIDTH` 0x1F, de-emphasis undone with τ = 600 µs. Restarting the radio each time: **10/10** recordings normal (none constant), 0.2 – 4.1 % of wrong signs, LICH all right, SACCH CRC 104/106, 405/432 voice frames the 1031 Hz vector. Without restarting: **6/6** normal, 0.8 – 3.7 %.
- The earlier "sometimes the whole recording is constant" was probably physical layer captures leaving reception in a bad state.
- **Correction**: those 0.2 – 4 % all came from the incomplete frame at the end of the recording. With `af_demod.py` decoding only whole frames, 98 frames in 10 recordings: 0 – 0.1 % of wrong signs, LICH and SACCH CRC all right, 391 of 392 voice frames the 1031 Hz vector. `af_eq.py analyse`: noise of 0.35 rms after fitting the known symbols (levels 2 apart), no runs of errors anywhere in the frame; each frame's DC between +220 and +430 (setting it by the FSW is enough). For strong signals (−66 dBm) this demodulator was good enough, with no need of Gardner or an equaliser first.

## NXDN48 reception in the firmware (evening of 2026-11-17, with sound)

- Channel mode NXDN (`CODEPLUG_MODE_NXDN` 6, stored in the codeplug as a digital channel + `opendmr_mode` 0xA5), after P25 on the mode key.
- Path: FD6818 set for DMR, HR_C7000 in FM recording (`afrec_start()` / `afrec_read()`, p25_phy.c: `WORK_MODE` 0x80, `FM_BANDWIDTH` 0x1F, `FM_DEV_COEF` 0x40A25, DMR's interrupt handling out of the way) → `nxdn_core.c` (demodulation, sync, frames) → `nxdn_radio.c` (call, source / group / RAN shown, recent calls) → our AMBE+2 decoder → the prompt FIFO (the modem stays in FM, so DMR's play path can't be used).
- **The CPU has no floating point unit** (about 1.6 µs per floating multiply, 0.03 µs per integer multiply-add): `nxdn_core.c` is all fixed point (samples int32, time Q12, symbols Q8), with floating point only once for the low-pass coefficients at the start. Receiving takes about 18 % of the CPU (about 2.7 ms per AMBE frame).
- Finding frames: once the FSW's correlation is > 0.85 it goes on for a whole frame, keeps 3 candidates, tries each, and locks only when LICH and SACCH CRC are both right (the last 10 symbols of the test signal's frames are almost an FSW, and by correlation alone it would lock 10 symbols early); if none is, it doesn't lock (noise often has 10 symbols like an FSW). A call must start with a frame whose SACCH or FACCH1 CRC is right.
- **Play**: the prompt FIFO takes at most one block (16 samples) every 1 ms. Writing several at once overflows it (the "full" flag comes late), losing samples, with a trembling sound and clicks. 6 frames are buffered first (voice comes 4 frames every 80 ms).
- Measured (the hotspot sending DVSI's r33 `clean.bit`, 74 s): all 12.5 frames a second received, every SACCH right; about 1.4 % of voice bit errors (`vch_check.py`), 3 or more in 8 % of the frames, good to listen to.
- Our own AMBE encoder gives clicks in THCHS-30's D11 (on a computer too): for test speech use frames encoded by DVSI.
- Tools: `nxdn/c/run.py` (`nxdn_core.c` built on a computer, on recordings), `nxdn_stats.py` (counters), `vch_check.py`, `tap_grab.py`, `tap_ber.py`, `make_voice.py` (WAV / .bit → hotspot frame file), `flash_play.py` (writes AMBE frames to the debug area of the flash, 0x410000, and plays them in a loop, to test decoder and play path; the DMR ID database is at 0x5AF000 – 0x8FF000, leave it alone).

## NXDN48 transmission in the firmware (2026-11-17, 0 % BER on a hotspot)

- Coding: `nxdn_tx_*` in `nxdn_core.c` (frames, LICH, SACCH, FACCH1, VCH, VCALL / TX_REL), symbol for symbol the same as `tx.py` on a computer (`c/check_tx.py`). With the PTT the recording stops, each 20 ms of microphone goes into our AMBE+2 encoder, 4 make an NXDN frame; each symbol is repeated into P25's physical layer transmit FIFO (the chip has 4800 symbols/s). Before the preamble go 144 symbols of +3 / −3 (60 ms): the first voice frame needs 4 frames of microphone plus encoding, about 95 ms, and the interrupt takes a block 30 ms ahead. On release the frame is filled with silence, an end frame sent, and it goes back to receiving.
- Memory: the encoder's path measured about 6.1 KB of stack (`-fstack-usage`), the task has 7 KB; the transmit buffer and the receive half buffer are in the vocoder's overlay.
- **Deviation**: the low 16 bits of `RF_MOD_BIAS_CTRL` are **two bytes**, each to be scaled by itself (`modem_set_mod_scale()`). 0x4343 is DMR's / P25's level (+3 = 1944 Hz); 0x2424 (`nxdn_tx_dev` 553 / 1024) measures the same as the hotspot's own NXDN48 on another radio's discriminator (`tx_level.py`). Scaled at first as one 16-bit number, 0x2452, the deviation came out **larger**: nearly all of the hotspot's ±1 symbols wrong and nothing decoded, while our own receiver got it (it fits the levels by the FSW), which hid it.
- The polarity is the standard one (`p25_phy_tx_xor` 0). With a wrong deviation, inverting it "receives a few frames": a false trail.
- **End frame**: MMDVMHost looks for VCALL / TX_REL only in frames with a non-superframe SACCH; ours had LICH 0x50 (superframe SACCH + two FACCH1) and was logged as "transmission lost"; with 0x40, as in the first frame: "received RF end of transmission ... BER: 0.0%".
- Testing with a hotspot: back up `/etc/mmdvmhost`, set RXFrequency to the radio's, `[NXDN] Enable=1`, `[DMR] Enable=0`, `Duplex=0`, and to see the modem's frames also `[Modem] Debug=1`, `Trace=1` and `[Log] FileLevel=1`; restore it afterwards. Pi-Star's root file system goes back to read-only by itself (`mount -o remount,rw /` before changing); the log is in UTC, `date` in local time.

## NXDN settings (2026-11-17)

- **RAN** (0 – 63), one per channel / VFO, in the DMR colour code's byte (`codeplug_nxdn_ran()`, out of range counts as 1; on a channel written by OpenGD77's CPS it is its colour code). Only the same RAN is received (0 receives all; `nxdn_radio_stats.other_ran` counts the others) and it is the one transmitted.
- **Individual calls**: with an individual contact (ID ≤ 65535) call type 4 is sent; individual calls to other IDs aren't played. Groups / contacts above 16 bits go out as group 1.
- **NXDN ID** (16 bits, registered apart from the DMR ID): set in the general settings, stored in the codeplug's custom data block "DT" 6 (0x44540006: version 1, 0, ID little-endian), the CPS can change it too; when not set, the DMR ID is used (its low 16 bits above 65535).
- UI: in the channel details the colour code becomes RAN; group lists and contacts can be chosen, subtones don't apply, bandwidth 6.25kHz; channel, VFO and transmit screens show target and RAN; 6.25K in the bottom bar. CPS: NXDN mode, RAN, a RAN column in the CSV, NXDN ID on the General page.
- Measured with two radios: a RAN 1 signal is received with RAN 1 and 0, not with 2; an individual call to the receiver's ID is received, to another ID not.
- When testing over the cable: changing `tx_ran` of `nxdn_radio.c` doesn't work, as `tx_target_apply()` sets it back at each redraw (a signal received, for example); change the VFO itself (`vfos[0]` offset 44 is the RAN) or `settings.override_tg` (offset 16, individual calls with 0x03 in the high byte), then press a key to redraw.
- To do: a database from NXDN ID to callsign; scanning also stops on signals of another RAN (the signal mark comes before the RAN check); `nxdn_tx_low_power` is only a debugging variable.

## Delay (2026-11-20)

The amplifier goes on as soon as a call starts, the recording is read every 16 ms, and locking and timeouts around the VCALL frames were fixed when receiving: from the PTT to the sound, 440–614 ms became about 290–300 ms. See [docs/voice-delay.md](../docs/voice-delay.md).

## Better demodulation of weak signals (2026-11-21)

Two radios without antennas, COM23 at 50 mW sending DVSI's `clean.bit` from flash (`flash_play.py write --port COM23`, `nxdn_tx_source` 1), COM22 capturing 40 pieces of 256 ms with `tap_grab.py`, and `tap_ber.py` on a computer (the same `nxdn_core.c`) comparing the bits with the frames sent. Two sets: `w110_*` (−110 dBm, for tuning) and `v110_*` (−115 dBm, for checking).

| | −110 dBm | −115 dBm |
|---|---|---|
| Before (1440 Hz low-pass) | 0.67 %, 80 frames with errors, 3 with 3 bits or more | 0.82 %, 87 frames with errors, 2 |
| Levels of each frame estimated again from the decisions (`fsk4_relevel`) | 0.43 % | 0.68 % |
| **2000 Hz low-pass + levels again (until 2026-12-26)** | **0.06 %, 9 frames with errors** | **0.29 %, 44 frames with errors, 0** |

- The 1440 Hz low-pass was too narrow: the intersymbol interference did more harm than the noise it kept out; above 2400 Hz it gets worse again.
- DMR's / M17's three-tap equaliser is worse here (0.30 % at best with new coefficients, and not needed with the wider low-pass), and so is a root raised cosine (α 0.2, 0.35).
- Sync search: to cut the delay it had become "lock on the first above the threshold whose checks pass", and at −115 dBm one piece locked on something like a sync word inside a frame (correlation 0.88, the real one 0.99) and was all wrong. Now only ≥ 0.95 is tried at once; otherwise the best of a whole frame is taken, as before.
- On the radio (−114 dBm): 0.18 wrong bits per frame over the last 256 voice frames; from the PTT to the sound still 286–304 ms.
- Test parameters: `NXDN_OPT` (1 levels again) and `NXDN_LP` (low-pass in Hz) for `test_core.exe` / `tap_ber.py`.
- Checked again the same day (after fixing the FD6818's IF of 0 and AFC off once it had been in SSB; `c110_*`, −113 dBm): with signal, 1440 + levels 36 wrong bits / 208 frames, 2000 + levels 4; in the noise after the transmission it locked once and gave two garbage frames (not with 1440). The first two sets were recorded with the FD6818 in that bad state; the conclusion doesn't change.

## NXDN48's standard waveform and matched filter (2026-12-26)

- Specification (TS 1-A 3.4, 3.5): transmission is a root raised cosine (α 0.2) × sinc, reception a root raised cosine ÷ sinc; together there is no interference between symbols.
- Transmit: each symbol used to go out twice at the modulator's 4800 symbols/s, with a symbol error of about 0.33 after matched reception. Now software shapes it by the standard (`p25_phy_tx_shape()`, written at 38.4 kHz to the FM transmit buffer, `tx_pulse`): measured error 0.46 → 0.07, 99 % bandwidth 4.4 → 3.5 kHz.
- Receive: the standard's matched filter (`rx_filter`) instead of the 2000 Hz low-pass.
- HackRF as the source, COM10 receiving, −121 dBm (the radio's own reading, not calibrated), bit errors:

  | Waveform sent | 2000 Hz low-pass | Matched filter (now) |
  |---|---|---|
  | Before | 2.69 % | 1.51 % |
  | Standard (now) | 4.67 % | **0.67 %** |

- The standard waveform with the old low-pass is worse than the old waveform: an OpenDMR not yet updated receives the new transmission a little worse when weak.
- Not tried yet with a commercial NXDN radio.

## NXDN96 reception in the firmware (2026-12-10, a commercial repeater)

- There is a local commercial NXDN96 repeater (460.500 MHz down, DSD+ decodes it). Recording: the channel in M17 mode and M17's raw tap (`m17_raw_tap`, as `p25_soft/py/capture.py`: flat discriminator output, 8 kHz, 12000 samples at a time, 1.5 s); in DMR mode the software receiver keeps the recording and `nxdn_af_capture()` no longer works (returns −1). `af_demod.py --baud 4800` with `frames.py` gives **9600 EHR, clear, RAN 3**, group call 119 → TG 0, and in the SACCH also a PROP_FORM of manufacturer 0x68. Voice frames (4 VCH) and frames with two FACCH1 (VCALL) alternate, so the voice is still 4 AMBE frames every 80 ms, at NXDN48's pace.
- Firmware: `nxdn_core.c` got the rate as a parameter (`nxdn_rx_init(..., nxdn96)`): 5/3 samples a symbol, the input filter being DMR's / P25's root raised cosine of the same rate (`fsk4_rrc_4800`), and the rest (sync, timing, frames) the same code. NXDN48 is unchanged: on a generated NXDN48 signal old and new code give the same bits. Channel: "Rate" in the channel details (flag3 0x02, `codeplug_channel_nxdn96()`, #509); at that time NXDN96 was receive only (`codeplug_channel_rx_only()`), transmitting came later (next section).
- 4 recordings of the repeater (−103 dBm, FD6818 at the digital modes' 12.5 kHz bandwidth), symbol errors of SACCH / FACCH1 by `sym_errors.py`:

  | Receive options (`nxdn_rx_opt96`) | Symbol errors |
  |---|---|
  | 1 levels again from the decisions (NXDN48's) | 11.0 % |
  | 1 + 2 three-tap equaliser | 4.4 % |
  | 1 + 2 + 4 timing refined with all 192 symbols of each frame (±1/4 sample) | 4.7 % |

  All 36 frames of each locked, with LICH, SACCH and FACCH1 all right (the convolutional code copes), but many errors in voice (only Golay).
- The same receive code on clean NXDN96 from `tx.py --baud 4800` (discriminator to 8 kHz): **0 wrong**; 0.7 % at 12 dB SNR. So the 4 % didn't come from the demodulator. Checked: no clipping (peaks ±9000); fitting an equaliser by least squares, almost no linear interference from the neighbouring symbols; undoing a first order high-pass is worse; ±0.2 samples of timing doubles the errors (a narrow eye), and the mean is already at the best place. The errors depend on the combination of neighbouring symbols, but not linearly.
- **The cause was the FD6818's IF bandwidth**: in digital modes register 0x43 is always 0x4048 (12.5 kHz mode). Recording while the repeater was on, with different values of 0x43 in turn (same period, −103 dBm):

  | 0x43 | Symbol errors |
  |---|---|
  | 0x4048 (the digital modes', 12.5 kHz) | 3.6 – 3.9 % |
  | 0x7048 (12.5 kHz, RF filter bits at the widest) | 3.9 – 4.5 % |
  | 0x3028 (FM's 25 kHz value) | 0.00 – 0.05 % |
  | 0x7028 | 0.00 % |

  What matters is the bandwidth mode bit (25 kHz), not the RF filter's: NXDN96's ±2400 Hz is larger than P25's ±1800 Hz (0 errors on the same path), and the 12.5 kHz mode spoils it. NXDN96 channels now receive with the 25 kHz value (`receive_on()` in `radio_rx.c` passes wide, and in `bandwidth()` of `trx.c` wide in a digital mode is 25 kHz; other digital modes such as DMR don't change).
- The receive options again on 3 recordings at 25 kHz: 1 gives 1.09 %, 1 + 2 0.05 %, **1 + 2 + 4 0.02 %** (2 wrong in 9174 symbols); NXDN96 uses 1 + 2 + 4 (`nxdn_rx_opt96` 7).

## NXDN96 transmission in the firmware (2026-12-19, #372)

- The frames follow TS 1-A (9600 EHR and 4800 EHR have the same frame: FSW, LICH, SACCH, 4 VCH) and sigidwiki's direct NXDN96 recording: a frame is 40 ms, so after each voice frame (LICH 0x56) comes a FACCH1 frame with VCALL in both halves (LICH 0x50, superframe SACCH), and the 4 SACCH parts count on across both kinds (3, 2, 1, 0); the mode field of VCALL / TX_REL is 2 (9600 EHR). The VCALL frame at the start and the TX_REL one at the end go out twice (the recording has two TX_REL too), 80 ms in all, as long as one NXDN48 frame.
- Physical layer: P25's transmit FIFO has 4800 symbols/s already, so NXDN96's symbols go in as they are (NXDN48's twice); the deviation is M17's, `nxdn_tx_dev96` 1365 (±2400 Hz, also 4FSK at 4800 symbols/s). The preamble is as long as NXDN48's (60 ms).
- PC: `nxdn/c/test_tx.c ... 96` makes a call from the recording's 704 AMBE frames; modulated by `tx.py` (20 dB SNR) and decoded with `demod.py 4800` + `frames.py`: 176 voice frames, 176 FACCH1 frames, 4 non-superframe FACCH1; SACCH 356/357 and FACCH1 360/362 CRC right; VCALL 9600 EHR; 704 voice frames with 0 corrections. NXDN48's output is symbol for symbol as before (`check_tx.py`).
- Radio to radio (COM10 at 50 mW, COM23 receiving, 433.5 MHz, −107 dBm, 6 s): 153 frames with every LICH right, SACCH 152, FACCH1 156, all 296 voice VCH received (74 frames × 4 sent).
- A fix in reception on the way: the second TX_REL frame has a right SACCH, and with the call already over it started a new one (speaker on and off again, one more in `calls`). Frames with a TX_REL no longer start a call (`release()` in `nxdn_radio.c`); real NXDN96 radios send TX_REL twice too.
- Not done yet: a contact with a real Kenwood / Icom NXDN96 radio; measuring the deviation with a spectrum analyser.

## Fixes for conventional UHF repeaters, and a faster sync search (NXDN48)

### 1. Flat Discriminator Reception (`AFREC_BW_FLAT`)

- Previously, `nxdn_radio.c` used `AFREC_BW_NXDN` (`0x1F`, hardware de-emphasis enabled) paired with `deemph_q4 = 77` in `nxdn_core.c` to invert de-emphasis in software.
- While that worked in clean hotspot / bench tests, on real UHF repeaters the software differentiator (`s + 4.8 * (s - x_prev)`) amplified high-frequency discriminator noise and degraded uncoded `VCH` AMBE voice symbols.
- Switching `nxdn_radio.c` to `AFREC_BW_FLAT` (`0x0F`, matching `dmr_soft.c`, `p25_radio.c`, `m17_radio.c`, and `ysf_radio.c`) and setting `deemph_q4 = 0` in `nxdn_core.c` eliminated the noise amplification and resolved the choppy/unintelligible audio on UHF repeaters.

### 2. Superframe Coasting (`COAST_FRAMES_MAX = 2`)

- During active superframe voice calls (`NXDN_LICH_FUNC(last_lich) == 2`), if up to 2 consecutive frames lose their LICH or CRC in a brief fade, `frame_decode()` coasts using the previous LICH option so `VCH` voice frames continue feeding the AMBE+2 decoder.
- `r->coasted` is reset to `0` only when a frame passes both a traffic LICH check and a real `SACCH` or `FACCH1` CRC, preventing the receiver from latching onto noise if 1-bit LICH parity passes by chance.

### 3. TX Target Fallback (`tx_target.c`)

- When applying an NXDN TX target whose override ID is empty or out of 16-bit range, `tx_target_apply()` now falls back to the channel's configured contact (when valid in `1..65535`) before defaulting to `TG 1`.

### 4. Faster FSW Hunting (2026-12-22, #573)

- Without a signal the NXDN receiver took 35 % (NXDN48) / 38 % (NXDN96) of the CPU, DMR 12 %: 0.7-1.0 ms of
  filtering and 9-11 ms of FSW hunting per 32 ms half. `corr()` ran in full every 1/3 sample (10 cubic interpolations,
  the mean, 64-bit energy).
- Now the signs first (`signs_agree()`): the FSW's 10 symbols at their nearest samples, the mean removed; only when at
  least 8 agree with the FSW (or all the other way) is `corr()` computed. The rest is unchanged.
- PC A/B (`tx.py` clean signal + white noise 3-12 dB, offsets 0 / +500 / -1000 Hz, two noise seeds, 30 cases each for
  NXDN48 and NXDN96): frames, LICH, SACCH and VCH identical except one 3 dB case (3 frames -> 2, chance locks); 9 of 10
  lost frames at 7-9 dB, so 8.
- On the radio: NXDN48 35 % -> 16 %, NXDN96 38 % -> 20 %. Radio to radio (50 mW, 433.5 MHz): NXDN48 64 frames in 5 s,
  all LICH good, 248 VCH; NXDN96 130 frames, 248 VCH.
