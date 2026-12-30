# M17 receive and transmit

M17 in the firmware:

- Receive: the HR_C7000 records the discriminator output at 38.4 kHz, taken to 19.2 kHz; `m17_demod_fast.c` demodulates in software, then frames, Codec 2 3200 decoding, and play through the prompt FIFO.
- Transmit: every 20 ms of microphone is encoded with Codec 2 3200, two make a stream frame (preamble, LSF, stream frames, the last with the end bit, EoT). The dibits go out through P25's physical layer transmit FIFO (4800 symbols/s, the same as M17), with the modulator's 4FSK level scaled to M17's ±2.4 kHz (`m17_tx_dev`, where P25's ±1.8 kHz is 1024). The source is the codeplug's callsign (Radio name / callsign), the destination the ALL broadcast.

It is all integer code of our own (the encoder also has a few dozen float operations a frame), written from the M17 specification and the algorithms of the Codec 2 reference implementation, with no third party code.

| File | Contents |
|---|---|
| `src/services/m17_demod_fast.c` | The 4FSK demodulator for receiving, 19.2 kHz (4 samples a symbol) |
| `src/services/m17_core.c` | Frames: sync, descrambling, QPP deinterleaving, soft decision Viterbi (P1/P2 puncturing), CRC, LSF put together from LICH (Golay 24,12), callsigns; for transmitting, convolutional code, puncturing, interleaving, scrambling, LICH, LSF |
| `src/services/c2dec.c` | Codec 2 3200 fixed point decoder, the algorithm in sections 1–8 of [codec2-3200.md](codec2-3200.md) |
| `src/services/c2enc.c` | Codec 2 3200 fixed point encoder, section 9 of the same |
| `src/services/m17_radio.c` | Recording → demodulation → frames → decoding → play; with the PTT, microphone → encoding → frames → transmission. The state, codecs (when transmitting, the encoder shares RAM with the decoder and play queue) and task stack are all in M17's overlay RAM |

## Tests on a PC (`C:/msys64/ucrt64/bin/gcc`)

```sh
gcc -O2 -Isrc/services -o m17/out/m17_demod_test.exe m17/c/m17_demod_test.c src/services/m17_demod_fast.c src/services/m17_core.c src/services/crc.c
gcc -O2 -Isrc/services -o m17/out/m17_core_test.exe m17/c/m17_core_test.c src/services/m17_core.c src/services/crc.c
gcc -O2 -Isrc/services -o m17/out/c2dec_run.exe m17/c/c2dec_run.c src/services/c2dec.c
gcc -O2 -Isrc/services -o m17/out/c2enc_run.exe m17/c/c2enc_run.c src/services/c2enc.c src/services/c2dec.c
gcc -O2 -Isrc/services -o m17/out/m17_tx_test.exe m17/c/m17_tx_test.c src/services/m17_core.c src/services/crc.c
```

- `m17_demod_test in.raw [out.c2]`: a 19.2 kHz 16-bit recording → demodulation → frames. `data/real_stream.raw` (a stream recorded by the radio, from midway), `data/call_start.raw` (the start of a transmission, 1.5 s in all); both were 8 kHz recordings, interpolated to 19.2 kHz.
- `py/m17_sim.py frames.txt out.raw [--snr --dc --ppm]`: simulates a 19.2 kHz discriminator recording from a frame file (40 ms standard preamble, RRC α=0.5, noise, DC, clock error).
- `m17_core_test in.dibits [out.c2] [--preamble] [--gap FROM N] [--flip K]`: feeds dibits directly, with erasures and errors if wanted.
- `c2dec_run in.c2 out.raw`; `py/c2_3200_model.py`: floating point model of Codec 2 3200 (checked against the reference decoder); `py/c2_check.py ref.raw ours.raw`: compares two decoder outputs.
- `c2enc_run in.raw out.c2`: the fixed point encoder; `py/c2_3200_enc_model.py in.raw out.c2 [ref.c2]`: the encoder's floating point model, `--cmp ours.c2 ref.c2` compares two bit streams field by field (the reference ones made with libcodec2 on the hotspot, `out/speech/*.c2`).
- `m17_tx_test in.c2 out.txt [SRC]`: builds frames for transmitting, with the output format of `py/m17_frames.py` (byte for byte the same), and gives them back to the receiver to check every frame, the LSF and the EoT.

## Test signals (hotspot)

- `data/m17_tone1k.txt`: a pure tone (about 1 kHz, 33 dB), from the Codec 2 frames `data/tone1k.c2` found by `py/c2_tone.py` and packed by `py/m17_frames.py`; `data/m17_zh.txt`: 10 pieces of Mandarin speech from thchs30 (96.6 s), encoded with the reference library and packed.
- The hotspot sends them frame by frame in MMDVM's M17 mode (pistar-signal-gen's transmitter got M17 frame types); see `OpenDM32/notes/dm32-m17-2026-11-19.md` in the ai repo. When it starts transmitting, the hotspot drops the LSF at the start of the file, so in the tests the callsign comes from the LICH.
- `py/m17_trials.py FILE N`: sends it N times, reading the radio's counters after each; `py/m17_monitor.py --port COM22 [--tap] [--raw]`: reads the counters, the last dibits, the recording around the start of the call; `py/af_fit.py`: aligns a recording with known symbols for gain and frequency offset.
- Codec times on the radio: `m17_radio_stats.decode_us_max` receiving, `m17_tx_stats` transmitting; `make DEBUG=vocoder` also has times by step, `c2dec_prof` and `c2enc_prof` (`py/m17_tx_check.py` prints the latter).

## Transmit tests (two radios, the transmitter with a `make DEBUG=vocoder` build)

`py/m17_tx_check.py --tx COM22 --rx COM23 [--seconds 3] [--power low|high] [--dev N]`: both in M17 mode on the same simplex frequency. The transmitter uses a test signal (`m17_tx_source` = 1: a 300 Hz → 3 kHz sweep every 2 s, 1/4 of full scale, at the microphone's pace) with the PTT held for some seconds; it isn't read meanwhile. Then the receiver's counters and captured dibits (the last 4096) are read, Codec 2 frames are taken out on the PC and compared one by one with the PC encoder's output for the same sweep; the transmitter's encoding time (by step) and the gain fitted by the receiver's demodulator (the deviation) are printed too.

2026-11-20: COM22 → COM23 and COM23 → COM22 both received the LSF, 75 stream frames and the EoT, with 0 Viterbi errors, and the 26–40 Codec 2 frames in the capture match the PC encoder's bit for bit; encoding takes 8.2 ms per 20 ms frame (8.9 at most); COM22 receives COM23 with a gain of 1154 per symbol level, and a hotspot's M17 with about 1100 (deviation about 5% apart). The transmitter's 2 underruns are the 60 ms tail after the EoT (as NXDN).

## Weak signals and soft decisions (2026-11-20)

At about −115 dBm (both without antennas, the transmitter at lowest power) the transmitter sends the test sweep and `py/m17_rx_check.py --tx COM23 --rx COM22` reads the receiver's last 64 decoded stream frames live (`m17_stream_log`), looking up each Codec 2 frame in the PC encoder's same sweep:

| | Stream frames received | Muted | Right Codec 2 frames |
|---|---|---|---|
| Hard decisions (before) | 96.6% | 13 frames | 85.3% |
| Soft decisions | 96.8% | 0 | 94.8% |

- Soft decisions: the demodulator gives a soft value per symbol (normalised level ×16); how sure each coded bit is: for the high bit, how far from 0; for the low bit (inner / outer), how far \|z\| is from 2; the Viterbi's cost weighs them. `metric` is still the number of wrong bits by hard decisions (the decoded data encoded again and compared).
- The mute threshold went from 24 to 64: with soft decisions 71–75% of the frames with 25–48 wrong bits are right. Stream frames of voice have no CRC, so wrong ones can't be picked out; only those that look like noise (about 130) are muted. Offline, on the same recording (`m17_demod_test` with `-DM17_HARD_VITERBI` is the hard version): 86.8% → 97.8%.
- The sync isn't the limit: when receiving continuously it stays locked. (Old note: it was thought then that only 8 kHz could be recorded; the divider at 0x1100001C turned out to be adjustable, and now it records 38.4 kHz.)

## Delay (2026-11-20)

The amplifier goes on with the LSF, and play starts 25 ms after the first stream frame: from the PTT to the sound, 314–338 ms became about 225 ms. See [docs/voice-delay.md](../docs/voice-delay.md).
