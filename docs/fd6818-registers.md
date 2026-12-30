# FD6818 registers: the essentials

The FD6818's registers are compatible with Beken's **BK4819** (the chip of the Quansheng UV-K5; checked 2026-11-04). Read on this radio, 0x71 = 0x8517, 0x72 = 0x2854, 0x44 = 0x9009, 0x45 = 0x31A9 and 0x74 / 0x75 = 0xF50B are all BK4819 reset defaults; 0x30 = 0xC1FE transmitting / 0xBFF1 receiving, 0x37 = 0x1D0F and the AGC table in 0x10 – 0x14 are typical BK4819 values too. So the BK4819's official manual says what the registers mean.

References (not kept in the repository):

- Beken, "BK4819 Registers V1.1" (REG-BK4819-E02): https://github.com/egzumer/uv-k5-firmware-custom/files/13532694/BK4819.Registers_V1.1.pdf
- RadioFoundry, Radioddity DB25-D hardware (4.4 BK4819, 4.8 the FD6818's tone sequence): https://radiofoundry.org/docs/spec/hardware-db25d
- The BK4819 driver of the open UV-K5 firmware (egzumer/uv-k5-firmware-custom) shows how it can be written.

The crystal counts as 13/26 MHz (the subtone factor 20.64888 matches this firmware's `CTCSS_SCALE`).

## Registers to do with sound

| Register | Bits | Meaning |
|---|---|---|
| 0x30 | 9 | Audio DAC on (set it to hear a tone on this radio while transmitting: 0xC1FE → 0xC3FE; the stock firmware uses 0xC3FA for tones) |
| 0x47 | 11:8 | Audio output: 0 mute, 1 normal audio, 2 Tone1 while receiving, 3 the tone while transmitting (switch Tone1 on first, and set 0x30 bit 9), 6 subtone (test), 8 FSK (test) |
| 0x47 | 13 | +6 dB after the demodulator |
| 0x48 | 11:10 / 9:4 / 3:0 | Receive audio Gain1 (0 – -18 dB) / Gain2 (-26 – +5.5 dB) / DAC gain (about 2 dB a step); this firmware writes 0x31E0 \| the calibrated volume |
| 0x50 | 15 | Transmit microphone mute ("for sending DTMF etc."). 0x3B20 is normal, 0xBB20 / 0xBB18 muted: the old project's "BB20 deviation too small" was the muted microphone |
| 0x51 / 0x52 | — | CTCSS / CDCSS transmit, tail (120° / 180° / 240° phase shift or 134.4 Hz) |
| 0x58 – 0x5F | — | FSK transmit and receive (used by the stock firmware at 0x3065330, 0x3065b38) |
| 0x70 | 15 / 14:8 | Tone1 on / gain |
| 0x70 | 7 / 6:0 | Tone2 on / gain (the FSK gain too) |
| 0x71 | 15:0 | Tone1 frequency word = Hz × 10.32444 |
| 0x72 | 15:0 | Tone2 / FSK frequency word = Hz × 10.32444 |
| 0x52 | 15 / 14:13 | Tail: bit 15 on, 14:13 = 0 134.4 Hz (DCS), 1 120°, 2 180°, 3 240° phase shift; normally 0x028F |

## How the stock firmware and others use them

- Stock, sending data / tones (0x3065a88): 0x50 = 0xBB18 (microphone muted), 0x30 = 0xC3FA to transmit, then 0x50 = 0x3B18.
- RadioFoundry's tones on the FD6818: write 0x71 and 0x70, 0x30 = 0xC3FA, 0x47 = 0x7840; stop with 0x70 = 0, 0x47 = 0x7040. (That radio's high bits of 0x47 differ from this one's; here 0x6042 / 0x6142, changing only bits 11:8.)
- Stock FM voice: 0x50 = 0x3B18, the FD6818's own microphone path, no FM_PTT in the baseband (see section 7 of architecture.md).
- Stock tail (0x300E84C, the same as BK4819_GenTail() of the UV-K5 firmware, by its parameter): 0x07 = 0x046F (the subtone generator at 55 Hz), or 0x52 = 0x828F / 0xA28F / 0xC28F / 0xE28F. At the end of a transmission (0x300DD44) it uses the 240° shift (0xE28F) or 55 Hz as set, then waits 300 ms and stops transmitting.

## How this firmware uses them

- Key beeps, and voice prompts later: the prompt channel of the HR_C7000 baseband (as OpenGD77), with the audio switch 0x2F low while it plays.
- Tones on the air at the start / end of FM transmissions, 1750 Hz with SK2 while transmitting, DTMF with the digits: Tone1 (and Tone2 for DTMF), 0x30 = 0xC3FA (microphone ADC off, AF DAC on, as the stock tones), then 0x70 = 0, 0x30 = 0xC1FE. Gain = the air tone level × 12 (the UV-K5 firmware uses 66).
- This radio's own start / end tones and its monitor of 1750 / DTMF: the baseband's prompt channel, as key beeps.
- Tail elimination: as the stock firmware; DCS sends 134.4 Hz (0x828F), CTCSS a 240° shift or 55 Hz as set, transmission stops after 300 ms, and 0x52 = 0x028F again. Detecting a tail when receiving isn't done yet.
- MDC1200 PTT ID (packets from `services/mdc1200`, sent by `fd6818_tx_fsk()`): as BK4819_send_MDC1200() of the UV-K5 firmware (OneOfEleven). 0x58 = 0x3C03 (FFSK 1200/1800), 0x72 = 1200 Hz, 0x70 = 0x0080 | 96, 0x2B = 0x0005 (pre-emphasis and the 300 Hz high-pass off), 0x40 deviation 850 (narrow) / 1050 (wide), subtone off in 0x51 meanwhile, 0x59 with a 4-byte preamble and 4-byte sync (sync bytes 0; MDC's sync is in the data), 0x5C = 0x5625 (no CRC), data written 16 bits at a time to 0x5F, the "sent" interrupt on in 0x3F, and 0x0C bit 0 / 0x02 bit 15 checked for the end.
- MDC1200 receive (#472, `fd68xx_fsk_rx()`): as OneOfEleven's BK4819_enable_mdc1200_rx(). 0x70 = 0, 0x72 = 1200 Hz (it doesn't sync without 0x72), 0x58 = 0x3F03, 0x5A / 0x5B = the 4 bytes after the sync, 0x5C = 0x5625, 0x5E = (64 << 3) | 1, 0x5D = 13 << 8 (14 bytes), 0x59 = 0xC008 then 0x1008, 0x3F = 0x2002 (sync + received). Check 0x0C bit 0, write 0x02 = 0 and read it: bit 13 is "received", and 7 words are read from 0x5F (low byte first). It syncs to both polarities and gives the data with the polarity received, which 0x0B doesn't show: `mdc_rx.c` decodes them as they are first, and inverted if the CRC is wrong. Tested on the FD6818 (both polarities with a HackRF, and this radio's own transmissions). The unit ID is the DMR ID's last 4 decimal digits (1234 is 0x1234).
- DTMF receive (used in 0.13.1, on together with MDC receive; speech gave a false digit every 3 - 8 seconds (#756), and an 0x24 threshold that stopped them lost weak digits too, so it is now decoded in software by `services/dtmf_demod.c`): 0x21 = 0x06D8, 0x24 = 0x8C7E (the FD6818B's setup table and the UV-K5's BK4819_EnableDTMF()), plus bit 11 of 0x3F. Write 0x02 = 0 and read it: bit 11 = a digit received, which is in 0x0B bits 11:8 (its index in "0123456789ABCD*#"), reported once. With standard dual tones from a HackRF all 16 digits decode at 40 ms.
- DTMF transmit (`fd68xx_tx_tone()`): 0x24 = 0x8C7E with two tones (bit 5 = DTMF mode), 0x8C5E with one (the usual value). Bit 5 takes the tones past the transmit pre-emphasis: without it (0.13.0) the high tone was 5 - 7 dB above the low one (HackRF, 2026-12-24: '3' had 353 Hz of deviation at 697 Hz and 771 Hz at 1477 Hz), beyond DTMF's +4 dB twist, and the other end couldn't decode '3' '5' '6'; with it both are equal. Single tones (start / end, the user's tone) still go through the pre-emphasis. With two tones the chip halves each by itself: at gain 60 one tone has 1152 Hz, two have 576 Hz each (a total peak of 1.15 kHz, narrow). Gain and deviation (narrow, one tone with bit 5 on, the same at 697 / 1477 Hz): 12 → 422 Hz, 24 → 537, 36 → 691, 48 → 921, 60 → 1152, 72 → 1536, 84 → 1997, 96 → 2457, 108 → 3209 (starts to clip, third harmonic 4 %).
