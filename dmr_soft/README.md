# DMR software synchronisation experiments (2026-11-20)

The idea: demodulate DMR in software from the 8 kHz discriminator recording, as NXDN / M17. The first conclusion was that on weak signals it did clearly worse than the HR_C7000's own DMR receiver, so it wasn't adopted (corrected below).

- `py/dmr_lab.py`: least squares fit of the sync word (5/3 samples per symbol, cubic interpolation), compared symbol by symbol with the hotspot's test file.
- `py/dmr_frames.py`: takes the AMBE+2 frames out of the bursts and counts them by our decoder's rule (more than 3 corrections in C0 + C1 is a bad frame). `--bit` counts the chip's frames captured by `tools/debug/rx_capture.py`; `--v2` is the version with one time axis and decision direction.

Results (about −115 dBm, both radios without antennas, no programming cable on the transmitter):

| | Chip | Software |
|---|---|---|
| Bad frames | 1.2% | About 21% |
| Missed syncs | None | About 1/5 of the superframes |

On strong signals both had 0 errors. A global time axis, decision-directed timing / gain / DC, DC drift within a burst and a matched filter were tried, with only marginal gains; the bottleneck was the 8 kHz recording (1.67 samples per symbol, the FM block's fixed rate).

Found along the way: in our firmware's DMR transmission, at the same weak level, 46% of the first AMBE frames of each burst were bad (4% and 1% of the second and third). The other radio didn't have the problem; to be looked into.

## Correction (same day: known content and proper statistics)

The conclusion above, "software 10–20 times worse", came from the way it was counted: the recordings hold the voice header / data bursts at the start of a transmission, and the time axis jumps between two transmissions, so extrapolating from one sync counted whole bursts of rubbish as bad frames. Besides, soft_ / weak_ / dmrtone_ all came from our own transmitter (whose first frame is bad).

- `py/dmr_tone.py`: transmitter with `vocoder_tx_test=1` (every frame is a 1031 Hz tone frame); the chip's `.bit` or a recording are both scored by "all right after correction".
- `py/dmr_tune.py`: compares filters / ways of finding the levels.
- `py/dmr_eval.py`: by stretches of the time axis (one stretch = one transmission, at least 2 syncs), takes only voice superframes and counts bad frames by position in the burst.

The receive chain: RRC 0.2 → four decision-directed levels per burst (thresholds halfway between the cluster means) → a fixed 3-tap equaliser [-0.05, 0.95, -0.05] (8 kHz is 1.67 samples per symbol, so there is intersymbol interference after the RRC; cross-validated training gave these coefficients both times) → slicer.

| Frames 2 and 3 (about −116 dBm) | Bad frames | Frames with 0 errors | All right after correction (tone) |
|---|---|---|---|
| Chip, chip_tone.bit | 0.3 % | 33 % | 67 % |
| Software, raw | 9.8 % | 22 % | 29 % |
| Software, RRC + decision levels + equaliser | 0 % | 77 % | About 90 % |

The other transmitter, other_*: no bad frames with either the raw or the new chain (frames with 0 errors 70 % → 83 %). The chip's and the recorded data weren't taken at the same moment.

## In the firmware (same day)

DMR channels are now received in software (`src/services/dmr_soft.c`). At that time the HR_C7000 engine still transmitted: on the PTT the recording stopped, the engine sent, and the recording started again. `dmr_soft_enabled = 0` (serial) went back to the chip for comparison; the hotspot mode still uses the chip. (Later, transmitting moved to software too, in direct and repeater mode, including waking a repeater (#96, #153). Since 2026-12-27 the switches `dmr_soft_enabled` and `dmr_soft_tx` are gone: the chip's engine no longer encodes or decodes voice, it is only for the hotspot mode, and its task's stack went from 8 KB to 1 KB.)

- `dmr_demod.c`: RRC → fsk4 sample ring. While acquiring, every 1/3 sample the "sample signs + 64-bit mask" screen for the 4 voice sync words (the data syncs are their inverse), then a least squares fit. Once locked, a burst every 30 ms, with the sync searched within ±1 sample of where it should be, decision levels within the burst and the 3-tap equaliser; a strong sync off the time axis (another transmission) replaces the axis. No 64-bit division on the radio (the first version took 113 ms per half block).
- `dmr_l2.c`: our own implementation from TS 102 361-1: sync word classes, slot type Golay(20,8), EMB QR(16,7,6), TACT Hamming(7,4), BPTC(196,96), RS(12,9) + mask (corrects 1 byte), embedded LC (B.2.1).
- `dmr_soft.c`: timeslots (base station: the CACH's TC points to the next burst; direct TDMA: the sync word; MS: the channel's timeslot). A voice header / embedded LC starts a call, a terminator or a timeout ends it. The EMB must match the call's colour code (a random QR passes about 1 time in 4); an A burst without a sync is accepted only with mse < 0.30.
- Shared parts: `fsk4.c`, `afrx.c`, `afrec_*`, used by NXDN / M17 too.
- PC tests: `c/l2_test.c` (hotspot test frame files), `c/demod_test.c` (recordings, scored by superframe), `c/burst_look.c` (burst log).

Measured:

| | Chip | Software |
|---|---|---|
| Radio to radio, −116 dBm, bad frames 2 and 3 | 0.3 % (before) | 0 % (92 % all right after correction) |
| Hotspot, two timeslots, −122 dBm, bad frames | 14.3 % | About 2.6 % |

Found: our chip engine's direct transmission sends no terminator (the last 25 ms or so are an unmodulated carrier).

## Delay (2026-11-20)

A direct transmission sends only one voice header and keys RF once the second frame is encoded; the receiver switches the amplifier on at the voice header. PTT to sound went from 430–440 ms to about 225 ms. When the transmit queue misses an odd number of blocks one is added, so the bursts don't move to the other timeslot. See [docs/voice-delay.md](../docs/voice-delay.md).
