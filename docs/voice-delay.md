# Voice delay (M17, DMR, NXDN, 2026-11-20)

The time from pressing the PTT on one radio to the sound leaving the other's speaker. During a call the delay stays about the same: once playing starts it runs in real time, so whatever was buffered at the start remains until the call ends. With a long delay, one of two nearby radios sounds like an echo of the other.

## How it is measured

With the event log `p25_ev` of the debug firmware (`make DEBUG=p25` or `make DELAY_LOG=1`; `src/services/p25_radio.c`, 64 entries, millisecond time stamps). Both ends log an entry at the key points (numbers at the top of `tools/debug/voice_delay.py`).

```sh
py tools/debug/voice_delay.py --tx COM23 --rx COM22 --runs 5 --hold 3
```

The script first reads both radios' tick counters over the cable to align their clocks (it takes the fastest round trip, an error of about ±4 ms), clears the logs, and holds the transmitter's PTT through the test interface. It reads the logs only after releasing it, and doesn't touch the radios during the transmission. For each run it prints both timelines, "PTT to the first sound at the speaker", and the receiver's underruns (the play queue ran empty and silence was played). Both radios are on the same simplex frequency and mode, with the same firmware (the script reads memory at the ELF's symbol addresses) built after `make clean`: in several incremental builds the other end always missed the voice header of the first transmission after entering DMR (4 of 4 failed); with a clean build 5 of 5 were right. Which object file was stale wasn't found (that drive's file times have a resolution of only 2 seconds).

## Results

| | Before | After (20 runs) |
|---|---|---|
| M17 | 314–338 ms | 216–235 ms (median 225) |
| DMR (direct, software receive and transmit) | 430–440 ms | 214–233 ms (median 224) |
| NXDN48 | 440–614 ms | 289–309 ms (median 295) |
| P25 (reception moved to software, section 5 of [p25.md](p25.md)) | 250–264 ms | 224–232 ms |
| YSF (DN, 2026-11-26, see [ysf/README.md](../ysf/README.md)) | 312–328 ms | 274–285 ms (3 runs) |

For comparison, NIST measured about 200 ms "mouth to ear" for P25 direct (NISTIR 8206). No public figure was found for commercial DMR.

## Where the time goes (after the changes, medians)

M17 (a stream frame every 40 ms, two Codec 2 frames):

| | ms |
|---|---|
| RF set up | 38 |
| First stream frame in the transmit queue (40 ms of microphone + two encodings) | 54 |
| Preamble and LSF sent; the first stream frame waited about 63 ms in the queue | |
| The receiver has the LSF, switches the amplifier on | 137 / 148 |
| First stream frame received | 178 |
| Enough buffered (2 frames, then 25 ms more) | 213 |
| First sound (the amplifier's 85 ms start is now the bottleneck) | 225 |

DMR (a burst every 60 ms, three AMBE+2 frames): one voice header; RF is keyed once the second frame is encoded; the receiver switches the amplifier on at the voice header and plays 25 ms after the first burst.

NXDN48 (a frame every 80 ms, four AMBE+2 frames): 60 ms of lead-in, the preamble, a VCALL frame (80 ms), then the voice frames; the receiver switches the amplifier on at the first frame that passes its check (usually the VCALL frame) and plays 10 ms after the first voice frame.

## What changed

**Playing (`voice_play.c`, shared by the three modes)**

- It used to switch the amplifier on only when enough frames were queued (M17 4, DMR 5, NXDN 6). During the amplifier's 85 ms start (path 10 ms + amplifier 75 ms) voice kept arriving, so 6–9 frames (120–180 ms) were queued when the first sound came out, and stayed queued until the call ended.
- Now `voice_play_prepare()` switches the amplifier on as soon as a call starts (M17's LSF, DMR's voice header, NXDN's first frame that passes its check) and plays silence. Playing starts once `start` frames are there and `start_ms` have passed since the first (the arrival jitter comes from recordings reaching the software in blocks).

**Reading the recording (`afrec_read()` in `p25_phy.c`)**

- The modem changes recording buffer every 256 samples (32 ms). The first half's 128 samples are now read while it writes the second half (≥ 18 ms after the change), so the software has the data 16 ms earlier and the jitter halves; the margin before playing could go from 40 ms to 25 ms.
- If no new change is seen 30 ms after the last (the receive task was held up and missed one), it doesn't read early; after power on it starts once it has seen two changes. The debug build (`make DEBUG=modem`) checks whether samples read early changed afterwards (`afrec_early_mismatch`): 0 in about 20,000 checks. Writing 0 to `afrec_early` turns it off.

**DMR transmit (`dmr_soft.c`)**

- One voice header instead of three: ETSI TS 102 361-1, 5.1.2.2, for conventional systems "a voice LC header shall be sent", followed by the A burst. Three headers kept the first burst about 120 ms longer in the queue.
- RF is keyed once the second AMBE frame is encoded (`TX_KEY_AFTER`), so the first burst is ready when the header goes out. Waiting for the first frame only, the queue ran empty between header and burst in about 1 of 12 calls.
- **If the transmit queue runs empty for an odd number of blocks, every later burst lands in the other timeslot** (the empty block is sent as zeros, and DMR's two timeslots alternate): the receiver aligned to the voice header drops the voice as the other timeslot's, and the rest of the call is silent. Now `put_burst()` adds an empty block when the number of missed blocks is odd, which brings the timeslot back (counted in `dmr_soft_tx_realigned`).

**YSF transmit (`ysf_radio.c`)**

- `p25_phy_tx_put()` doesn't check the space left: another frame into a full queue wraps around and overwrites data not sent yet, and the modem's stream is broken. Now, before each header, V-D, end frame and block of preamble, it waits until the queue has 624 dibits free (a frame of 480 + a block of 144 as a margin), as DMR's `put_burst()` does. The transmit timing doesn't change.

**NXDN receive (`nxdn_radio.c`, `nxdn_core.c`)**

- The start of the timeout wasn't reset when a call began: a call started by the VCALL frame was ended at once by `poll()` with the previous call's time, and the first voice frame started it again (10 transmissions counted as 14–16 calls, and the amplifier switched on early was switched off).
- When to lock: it used to lock on a good LICH parity (half of all noise passes) without even checking the SACCH when the channel type wasn't a traffic channel, so it often locked on noise while idle. When the other end started, it had to lose the lock (3 frames, 240 ms) and search again, missing the VCALL frame and even the first voice frame. Now it needs a traffic channel and a good CRC in SACCH or FACCH1; once locked, 2 frames in a row with bad CRCs also restart the search.
- Searching: after first passing the threshold it scanned a whole frame more (80 ms) for the best peak. Now it looks only 4 symbols ahead for the top, tries to decode at once, and carries on from there if that fails (the samples are in a ring buffer, nothing is missed). The results of the 10 recordings of `nxdn/c/run.py` on the PC are unchanged.
- A call starts with the first frame whose SACCH passes, without waiting for the VCALL to decode (the VCALL frame's FACCH1 sometimes fails). If the VCALL read later is someone else's individual call, it ends.

## What could still be done

- M17: drop about the first 60 ms of microphone after the PTT (the protocol requires the preamble and the LSF, and the first stream frame has to wait for them). That would save about 60 ms, at the cost of clipping the first word when speaking at once. The amplifier's 85 ms start is now the bottleneck of M17 reception.
- DMR: at the end of a call (from the end of the last superframe to the terminator) a few tens of milliseconds of silence are sometimes counted as an underrun.
- NXDN: the demodulator still sets the levels once per frame from the sync word, without the decision-directed levels and three-tap equaliser of DMR / M17. The effect on weak signals has to be measured with weak recordings (next step).
