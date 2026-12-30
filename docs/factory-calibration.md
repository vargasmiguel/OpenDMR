# The factory calibration table

In the factory each radio is adjusted with the **Test Mode** of the CPS (a hidden calibration window), and the result goes into one 4 KB sector of the data flash (25Q128). This firmware doesn't write that sector (`services/factory_cal.c`; the "Calibration" menu shows it), it only keeps a copy in its own window (see "The copy and the default table").

The layout below was worked out on 2026-11-11 with the green radio: with the stock firmware DM32.01.L01.048 written back, Test Mode was read, and the values of each row were searched for in that radio's sector backup (each row matched in exactly one place). It was then compared with the sector of the orange radio (25DM32025845).

## Where the sector is

Search 0x1000 – 0xC9000 by 4 KB sectors for one whose last byte is 0x02 and whose first frequencies at 0x300 / 0x328 fall in UHF (380 – 480 MHz) and VHF (130 – 180 MHz). Codeplug data can end in 0x02 too, so the frequency check is needed. **The address differs from radio to radio**: 0xC0000 on the green one, 0xAA000 on the orange. The first row of the "Calibration" menu shows the address found.

It differs because the stock firmware puts each radio's own data (codeplug, channels, zones, calibration…) in free sectors around 0x4A000 – 0xC8FFF, one 4 KB sector per kind of data, recognised by the type number in the last byte and not by the address (type 0x0E differs between the two as well: 0x27000 on the orange, 0x66000 on the green). The fixed resources in between (such as the interface text table at 0xBC000) are the same byte for byte. From 0xC9000 up are the stock fonts, boot picture, Chinese font and voice prompts, identical in both; the calibration table won't be there.

## The copy and the default table

Other firmware or tools can overwrite the stock sector (issue #142: the menu showed N/A, FM was fine, and DMR / P25 had a carrier the other end couldn't decode: without the table the 4FSK bias was 0xFF, more than three times too much deviation). So at power on:

1. If the stock sector is found, it is used, and the whole 4 KB is copied as it is to window address 0x10000 (physical 0x710000). Nothing is written if it is the same.
2. If not, the copy at 0x10000 is used (the menu shows "Copy").
3. If there is no copy either (the last byte isn't 0x02 or the frequency check fails), a default table is written at 0x10000 and used (the menu shows "Default").

0x10000 is where OpenGD77 codeplugs have the calibration: the firmware drops what a CPS writes to this sector (`CPS_CALIBRATION` in `cable_link.c`) and our CPS doesn't write it either (`IGNORED_SECTORS`), so writing a codeplug, even another radio's, never touches the copy. Byte 0xFFE of the copy says where it came from: 0xFF is a plain copy of the stock table (it is 0xFF in both radios' stock tables), `D` is the default table. The stock sector always comes first: once restored, it is used at the next power on and replaces the copy.

The default table has only the fields in use, the rest 0xFF: crystal 110, RX 494; 4FSK the mean of the two radios (UHF 77 74 71 68 66, VHF 226 213 199 188 176); each power point the smaller of the two (they happen to be all the orange's); the calibration frequencies and receive levels are the same in both. Tested on the green radio on 2026-11-23: without the stock table, DMR received and transmitted normally with the copy and with the default table, and so did P25 with the default table.

## Layout

Unless noted, each row is 5 bytes for the 5 calibration frequencies (see 0x300 / 0x328). "Per radio" compares the green and the orange: **only the bytes marked "yes" differ**. The rest are identical, so they can be taken as defaults written in, not calibrated radio by radio.

| Offset | Length | Test Mode row | Green radio | Per radio | This firmware |
|---|---|---|---|---|---|
| 0x000 | 2 | Low Freq(U), little-endian BCD, 0.1 MHz | 400.0 | | Not used |
| 0x002 | 2 | High Freq(U) | 470.0 | | Not used |
| 0x00C | 2 | Low Volt, little-endian | 600 | | Not used |
| 0x00E | 2 | Battery Adjust, little-endian | 636 | | Not used (this firmware has its own "Battery calibration") |
| 0x010 | 5 | 4FSK(300) | 48 66 72 202 140 | | Not used (another model's band) |
| 0x016 | 1 | TX Freq Adjust | 111 | yes | Used: `SIG_CENTER = (v << 24) \| (v << 16)` |
| 0x017 | 5 | **4FSK(400)** | 80 77 74 70 69 | yes | Used: low half of `RF_MOD_BIAS_CTRL` (below) |
| 0x01C | 5 | **Analog Mode(400)** | 231 234 228 80 80 | | The first 3 are used: FD6818 0x40 when transmitting FM (below) |
| 0x027 | 2 | RX Freq Adjust, little-endian | 495 | yes | Used: high half of `RF_MOD_BIAS_CTRL` (below) |
| 0x030 | 15 | Low / Mid / High Power(300) | 0 37 2 64 0 / … | | Not used (these bytes look like other data that the CPS shows by position) |
| 0x040 | 5 | Low Power(400) | 144 129 108 129 122 | yes | Used: PA DAC = value × 16, linear between the frequencies (below the table) |
| 0x045 | 5 | Mid Power(400) | 173 158 154 160 156 | yes | The same |
| 0x04A | 5 | High Power(400) | 221 210 250 206 196 | yes | The same |
| 0x050 | 5 | SQ9 Open(300)(W) | 113 110 104 101 103 | | Not used |
| 0x055 | 5 | SQ1 Open(300)(W) | 23 23 23 24 24 | | Not used |
| 0x05A | 5 | SQ9 Open(300)(N) | 95 93 85 84 86 | | Not used |
| 0x05F | 5 | SQ1 Open(300)(N) | 14 19 19 20 20 | | Not used |
| 0x064 | 5 | SQ9 Open(400)(W) | 100 98 94 92 93 | | Not used |
| 0x069 | 5 | SQ1 Open(400)(W) | 81 77 75 74 75 | | Not used |
| 0x06E | 5 | SQ9 Open(400)(N) | 17 20 19 21 20 | | Not used |
| 0x073 | 5 | SQ1 Open(400)(N) | 19 22 21 23 22 | | Not used |
| 0x078 | 1 | RSSI 1(U) | 160 | | Not used |
| 0x079 | 1 | RSSI 4(U) | 170 | | Not used |
| 0x080 | 5 | SQ9 Open(AM) | 61 61 61 61 61 | | Not used |
| 0x085 | 5 | SQ1 Open(AM) | 71 71 71 71 71 | | Not used |
| 0x0A1 | 5 | 4FSK(200) | 46 52 113 130 104 | | Not used |
| 0x0A6 | 5 | **4FSK(136)** | 240 223 208 197 184 | yes | Used: as 4FSK(400) |
| 0x0AB | 5 | **Analog Mode(136)** | 210 211 213 255 255 | | The first 3 are used: the same |
| 0x0C0 | 1 | RSSI 1(V) | 130 | | Not used |
| 0x0C1 | 1 | RSSI 4(V) | 131 | | Not used |
| 0x0D0 | 5 | Low Power(136) | 135 114 125 124 133 | yes | Used: as UHF |
| 0x0D5 | 5 | Mid Power(136) | 165 158 152 155 174 | yes | The same |
| 0x0DA | 5 | High Power(136) | 218 189 189 186 218 | yes | The same |
| 0x0E0 | 5 | SQ9 Open(136)(W) | 113 117 121 120 118 | | Not used |
| 0x0E5 | 5 | SQ1 Open(136)(W) | 93 97 103 102 100 | | Not used |
| 0x0EA | 5 | SQ9 Open(136)(N) | 106 109 113 113 109 | | Not used |
| 0x0EF | 5 | SQ1 Open(136)(N) | 24 28 30 33 35 | | Not used |
| 0x0F4 | 5 | SQ9 Open(200)(W) | 33 35 38 42 42 | | Not used |
| 0x0F9 | 5 | SQ1 Open(200)(W) | 35 37 40 44 44 | | Not used |
| 0x0FE | 5 | SQ9 Open(200)(N) | 28 30 33 36 36 | | Not used |
| 0x103 | 5 | SQ1 Open(200)(N) | 30 32 35 38 38 | | Not used |
| 0x20A | 1 | Analog RX Volume | 13 | | Used: FD6818 0x48, low 4 bits |
| 0x20B | 1 | Digital RX Volume | 39 | | Used: `GCR_DACL` |
| 0x300 | 40 | RX Freq(400), TX Freq(400): 5 little-endian BCD uint32 each, in 10 Hz | 400 417.5 435 452.5 470 | | Used: the RX set only recognises the sector (its first point in range); the TX set has the frequencies between which the FM deviation is interpolated (below) |
| 0x328 | 40 | RX Freq(136), TX Freq(136) | 136 145.5 155 164.5 174 | | The same |
| 0xFFF | 1 | 0x02 | | | Finds the sector |

**Interpolating power and 4FSK** (`point_of()` in `factory_cal.c`) doesn't read the table's frequencies; it uses the stock firmware's fixed points: UHF every 17.5 MHz from 400 MHz, VHF every 9.5 MHz from 136 MHz. 280 MHz and above use the UHF table, below it (200–279.975 MHz included) the VHF one. Below the first point or above the last, the end value is used, with no extrapolation. Power is truncated towards the lower point's value, 4FSK is rounded.

Not located yet (the values are 255 / 65535, and with 0xFF all over the sector they can't be searched for; none is used):

- Low / Mid / High Power(200), Analog Mode(300) / (200): all 255
- RX Sensitivity(U) / (V): all 255
- VOX 1 – 9: all 65535
- Low Freq(V) / High Freq(V) (136.0 / 174.0): 136.0 is at both 0x0C2 and 0x0CC, and 174.0 at 0x0CE; which pair it is isn't settled. The meaning of the other BCD values in 0x0C2 – 0x0CB (150.0, 150.5, 173.8 …) is unknown

## What this firmware uses

**Every byte that differs between radios is used.** The "Osc tune" row of the "Calibration" menu shows the TX and RX values.

### 4FSK

0x017 (UHF) / 0x0A6 (VHF) go into the low half of `RF_MOD_BIAS_CTRL`, the same value in both bytes (`modem_set_frequency_calibration()` in `drivers/modem.c`). `HRC7000SetDMRModemCalibration()` writes it when DMR starts receiving or transmitting.

Between the points it is linear as the power table (the fixed points above), rounded, and at a calibration point it is the table's value; outside, the end value, not extrapolated. (It used to be 1/f: the mean of `frequency × value` over the band divided by the frequency, 1 – 2 off at the ends; for example the green radio's VHF at 136 MHz came out as 238 against 240 in the table.)

### RX Freq Adjust

0x027 goes into the high half of `RF_MOD_BIAS_CTRL`. It used to be computed as `TX Freq Adjust + 384`: green 111 + 384 = 495 and orange 110 + 384 = 494 both happened to be right, but a screenshot of another radio has 113 and 495, where the formula gives 497, 2 off. Now it is read directly, and the formula is used only when those two bytes are 0x0000 or 0xFFFF.

### Analog Mode (FM transmit deviation)

When transmitting FM, the stock firmware writes "base + this byte" to the FD6818's 0x40: 0x3400 for the FD6818, 0x3480 for the FD6818B (RadioFoundry `hardware-dm32.md` 8.10, `drivers/cal/baofeng/baofeng_cal.c`). Only the first 3 bytes are used, for points 0, 2 and 4 of the TX frequency table (UHF 0x314, VHF 0x33C). The frequency is first limited to points 0 – 4, then it is linear between two points, truncated towards the lower one's byte; above 200 MHz counts as UHF. The last two bytes (80, 255) aren't used, which is why they looked unfilled.

Both chips used to get a fixed 0x34EA, exactly these two FD6818 radios' value in the middle of UHF (0x3400 + 234); on an FD6818B it amounts to only 0x3480 + 0x6A. The default table (no factory data) doesn't have this row and still uses 0x34EA (`factory_cal_fm_deviation()` returns 0). DMR doesn't change.

### Not used

All of these are defaults, the same in both radios and not calibrated one by one, so they aren't used:

| Item | This firmware | Why not |
|---|---|---|
| SQ9 / SQ1 Open | The squelch has a fixed scale (`squelch_level()` in `radio.c`) | It isn't known which reading the stock firmware compares them with; narrow 400's SQ9 (17 – 21) is even below SQ1 (19 – 23), which makes no sense |
| RSSI 1 / 4 | The S meter has its own conversion | Only two points; an accurate S meter has to be measured with a signal source |
| Low Volt, Battery Adjust | Its own low battery warning and "Battery calibration" | Not needed |
| Band limits | Its own band table | Not needed |

## To be checked

- Each row on the screenshots matched in just one place, so the offsets above are certain, but only the green radio's Test Mode was checked.
- The 255 / 65535 rows can be found too by changing one cell at a time: change it by 1 in Test Mode, write it to the radio, compare the sector with the one before, and change it back. None of them is used, so there is no hurry.

A radio's sector data belong to that radio only and aren't put in the repository.
