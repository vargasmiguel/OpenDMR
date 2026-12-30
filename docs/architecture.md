# OpenDMR firmware architecture

For `src/`: FreeRTOS instead of the uC/OS-III of the original firmware (the public uC/OS source of RA4FHE's OpenDM32, `firmware/dh4570_IAP`, version of 2025-12-28). The hardware is the Baofeng DM-32UV (SoC HR_C7000 / DH4570, C-SKY CK803S CPU, 168 MHz).

## 1. Why change

- On 2026-11-03 the original firmware's **OS tick was seen to stop**: the TIMER0 interrupt went on, and so did our 1 ms count (TIMER2), but uC/OS's `OSTickCtr` froze for several minutes. Every task was stuck in `OSTimeDly(1)`: DMR showed the caller without sound, and after it recovered the hotspot couldn't hear DMR transmissions until a restart.
- The original tick goes through a long chain: TIMER0 interrupt → `OSTimeTick()` → posted to a deferred interrupt queue of only 10 entries (`OS_CFG_ISR_POST_DEFERRED_EN = 1`, `OS_CFG_INT_Q_SIZE = 10`) → interrupt queue task → tick task → the delayed tasks wake. If any link fails, the tick stops.
- The vendor's port has doubtful parts: a task switching voluntarily (`__task_switch`) saves the EPSR (left by the last exception) instead of its own PSR, and the interrupt entry resets the interrupt stack to its top each time, so nesting doesn't work.
- OpenGD77's application code was written for FreeRTOS in the first place (the commented-out `vTaskDelay` / `xTaskCreate` are still there), so it maps directly.

## 2. Layers

```
Application   UI (menus, channel/VFO screens), trx (transmit/receive state machine), settings/codeplug, APRS, satellites...
Services      sound (beeps, voice prompts), cps (programming cable link, debug commands), display (frame buffer -> LCD)
Drivers       LCD, keys/knob/PTT, SPI flash, FD6818 (FM, software SPI), HR_C7000 (DMR, audio),
              AMBE codec, ADC (battery), UART (programming cable, GPS)
Hardware      hw.c: clocks, pin multiplexing, GPIO, interrupt registration, timers
Kernel        FreeRTOS V11.3.3 (tasks/list/queue) + the port in portable/CK803
Startup       startup/crt0.S: vector table, cache, copying data and RAM code, clearing bss
```

The rule: a layer calls only the ones below. Drivers don't use FreeRTOS's blocking calls directly; the task that calls them decides how to wait.

Directories and layers match one to one (names: [coding-style.md](coding-style.md)):

| Directory | Layer | Contents |
|---|---|---|
| `startup/` | Startup | crt0.S (vector table, cache, copying, clearing) |
| `freertos/`, `freertos/portable/CK803/` | Kernel | The FreeRTOS kernel, the CK803 port |
| `config/` | Configuration | FreeRTOSConfig.h |
| `hal/` | Hardware abstraction | hw.h (registers, pins), hal.h (functions), clock, gpio (with the pin setup at power on), delay, irq (interrupt table, exceptions), systick (FreeRTOS tick), newlib (libc's system calls), util.h |
| `drivers/` | Drivers | panel (display setup, the bus and its lock), framebuffer (true colour; each frame is first drawn dry to hash it in cells of 32 × 8 pixels, and only the changed cells are drawn and sent), uart, spi0, flash (25Q128, 7 MB window), adc, rtc (I2C2), keys (keypad, side keys, PTT), rotary, leds, backlight |
| `graphics/`, `graphics/fonts/`, `graphics/themes/` | Graphics | font (Western fonts), font_cjk (Han characters), draw (primitives), icons, theme (a theme's colours, light or dark by the time of day), themes (one file per theme, registered in themes.c), font data |
| `ui/` | UI framework | ui (events, the UI task, the screen stack, see section 6 of [ui-design.md](ui-design.md)), list (list screens described by tables; each menu remembers its position), codeplug_text (GB2312 names → UTF-8) |
| `ui/text/` | Texts | text.h / text_en.c / text_keys.c, generated from en.json by `tools/text/gen_text.py`; other languages come from the language files the CPS writes (services/language.c) |
| `ui/widgets/` | UI | Widgets: status_bar, channel_panel, bottom_bar (with the soft key bar), s_meter, list_view; the rest come with their screens |
| `services/` | Services | input (input task: keys, knob → UI events), systime (1 ms time, monitor), power (switching off with the knob), cable_link (programming cable), debug (debug commands), settings, codeplug (channel data), battery, datetime, radio (receive and transmit: FM, the layer around the DMR engine, VOX, APRS transmit), sound (beeps), vox (VOX decision), aprs (APRS beacons), hotspot (DMR hotspot, MMDVM protocol), gps, display (backlight, themes), idle (auto power off / key lock), last_heard, tones, custom_data, satellite, dmr_ids (DMR ID database: our format written by `tools/ids/id_db.py`, with city, state/province and country; OpenGD77's format as a fallback), dmr_countries (ID prefix → country, a generated table), extra_options (options outside the original settings structure: callers' places, theme), addon (installable add-ons, see [addons.en.md](addons.en.md)) |
| `modules/` | Add-ons | The add-ons linked against this firmware, each built into its own `.mod` |
| `dmr/` | DMR | The original HR_C7000 engine (hr_c7000.c almost unchanged), dmr_compat (the interfaces the engine needs), dmr (interrupts, mode changes, caller → UI), dmr_sound, the AMBE codec |
| `app/` | Application | main.c (start), the screens (channel_screen…), menus (menu tables) |
| `docs/` | Documents | Installation guide, user manual, architecture, UI design, coding style |

## 3. Kernel and port (`freertos/portable/CK803`)

| Item | Design |
|---|---|
| Kernel version | FreeRTOS V11.3.3, MIT licence |
| Memory | Static allocation only (`configSUPPORT_DYNAMIC_ALLOCATION 0`): task stacks and TCBs are global arrays, there is no heap |
| Tick | TIMER0 (interrupt 1, vector 33), 1 kHz, as in the original |
| Context | 68 bytes: r0–r13, r15, PSR, PC, as in the vendor's uC/OS port |
| Voluntary switch | `vPortYield()` saves the context as a function call, with **the caller's own PSR** |
| Switching in a critical section | Put off until it ends (`vPortExitCritical`) |
| Interrupt entry | Every interrupt goes through `VectorIrqISR`: save the context on the interrupted task's stack → the first level changes to the interrupt stack (a nested one stays on it) → acknowledge the PIC → call `g_irqvector[n]` → on the way out, switch task if `xPortSwitchRequired` is set |
| Waking tasks from interrupts | The `...FromISR()` functions; `portYIELD_FROM_ISR()` only sets the flag, and the switch happens once on leaving |
| Assertions | A failed `configASSERT` disables interrupts, writes the line to `freertosAssertLine` and stops; a debug command can read it |

## 4. Tasks and priorities

In FreeRTOS a larger number is a higher priority. In the original uC/OS a smaller one was: the main and beep tasks had 1, the HR_C7000 task 3.

| Task | Priority | Originally | Woken by (goal) |
|---|---|---|---|
| rf (RF switching) | 7 | In the HR_C7000 interrupt | Switches PA and LNA on and off for each DMR burst (the tightest timing) |
| cable_link (programming cable) | 6 | `tick_com_request()` | UART0's interrupt notifies on each byte; debug requests are answered even when another task doesn't yield |
| hrc7000 (DMR) | 5 | `hrc7000TaskFunction`, polling each 1 ms | Timeslot work can't wait; runs only in DMR mode |
| radio (receive and transmit) | 4 | trx.c, the squelch in the main loop | Squelch and signal each 25 ms, VOX; requests from the UI are notifications |
| hotspot | 4 | hotspot.c, in the UI's main loop | The state machine each 1 ms while the hotspot runs; notified by frames from the cable or the air |
| input | 3 | The main loop's key scan | Keys each 10 ms; battery, time and auto power off each second; APRS beacons |
| sound (beeps) | 3 | `soundBeepTaskFunction`, polling each 1 ms | Notified when there is a beep to play, then paced by the tick |
| ui | 2 | `applicationMainTask` | Blocks on the event queue, see section 6 of [ui-design.md](ui-design.md) |
| gps | 1 | gps.c | Notified when UART1 receives NMEA |
| idle | 0 | uC/OS's idle task | The kernel's, runs from RAM |

Notes:
- DMR's timeslot work and the RF switching have strict timing, so they come first. In the original, DMR had a lower priority than the main task and kept up by polling each 1 ms.
- Following "notify with events wherever possible", polling is gradually replaced by task notifications from interrupts. The first version kept the original polling (1 ms / 10 ms); each is changed once its function is complete.

## 5. Interrupts

| Interrupt | Vector | Work | Rule |
|---|---|---|---|
| TIMER0 | 33 | FreeRTOS tick | Only advances the tick |
| TIMER2 | 34 | 1 ms count `uwTick`, seconds, knob, hang detection | Never blocks; the hang detection answers cable requests from here |
| TIMER3 | 35 | Battery ADC | |
| UART0 | 44 | Programming cable (CPS / debug commands; the hotspot's MMDVM frames) | Notifies the cable_link task on each byte, which decides whether the request is complete; MMDVM frames, starting with 0xE0, are put together in the interrupt and given to the hotspot task (when a hotspot type is on) |
| UART1 | 42 | GPS | |
| GPIOB | 46 | Knob | |
| PCM read / write | 59 / 60 | Audio samples (microphone, playing) | Must be fast; in RAM |
| HR_C7000 system / slot receive / slot transmit / transmit burst | 61 / 63 / 62 / 64 | DMR | **Must not wait on `ticksGetMillis()`** (the tick can't interrupt them, so it would hang); vector 64 is past the first 32 interrupts and needs the PIC's second set of registers (`PIC_MASK_1`) |

No interrupt handler **enables interrupts**, so they don't nest. The port copes with nesting, but the design doesn't rely on it.

## 6. Memory

| Region | Address | Contents |
|---|---|---|
| Application flash | From 0x0300C000, 0xD2000 bytes | Baofeng's bootloader is at 0x1000–0xBFFF; the application image has a 256-byte BFUV32-V2 header |
| Flash cache | 8 MB from 0x03000000 | 4-way write-back cache, enabled by crt0 |
| RAM | 0x00010000–0x00058000 | Data, RAM code (vector table, kernel, port, `.staticcode`), bss (task stacks), a 4 KB interrupt stack |
| Startup stack | 4 KB down from 0x00057FFC | Only until `main()` starts the scheduler |
| Vocoder / update area | 0x00044400 – 0x00056F24 (74.8 KB, `__update_area_start/end` in `ckcpu.ld`) | Our vocoder (`.vocoder_overlay`), copied from flash by `vocoder_sync()` the first time DMR encodes or decodes; the stock codec isn't supported. The vocoder takes 53.4 KB: the encoder's code (in RAM so that flash bus activity doesn't reach the microphone), the tables used most (`AMBE_RAM_DATA`, `.vocoder_rodata`) and the codec state; the decoder's code stays in cached flash, where it is faster |
| Updater | 0x00044400 | For a cable update the firmware's loader puts it here and runs it (section 8); receiving and transmitting have stopped by then |

RAM is tight (the original's bss was about 145 KB). Task stacks are sized from the measured high water marks (`uxTaskGetStackHighWaterMark`). The space from g_top_irqstack to 0x44400 is free and used by the cable's debugging tools (trampoline, large stack; benchmarking the vocoder needs about 6.6 KB). It was about 4.5 KB in release 0.10.4 (2026-12-02) and only 148 bytes on 2026-12-27; after shrinking the stacks of hrc7000, hotspot and gps it was about 10.3 KB (measure stacks with `tools/debug/stacks.py`). In this version with add-ons, 20 KB from 0x3F400 are set aside for them ([addons.en.md](addons.en.md)).

The debug logs and test functions (about 26 KB) don't all fit at once, so they are built in groups, separated by commas (`make DEBUG=1` stops and lists them). mic, p25 and modem don't fit together, nor do mic and modem with RX_CAPTURE; every other combination links: `make DEBUG=mic` (microphone level), `p25` (P25 monitoring and delay log), `modem` (P25 capture / transmit log / transmit test, NXDN discriminator capture), `vocoder` (benchmark), `dmr` (DMR transmit trace), for example `make DEBUG=mic,p25`. In a release the logs keep one entry and the test functions aren't linked; the matching tools in `tools/debug` need a debug build with that group. To make room, a debug build has no 16 KB language slot (`services/language.c`): it is English only, and `DEBUG_LANG=<code>` builds one language into the program flash. `make check-configs` builds the usual configurations (CONFIGS in the Makefile), checks that they still link and prints the memory left in each.

**Code in RAM or in flash** (measured 2026-11-06): RAM has a single port, so fetching instructions waits for data accesses, and small loops run faster from cached flash (decoder 2.13 ms against 2.48 ms). Large tables looked up at random are slow in flash (they don't fit the cache) and belong in RAM. The exception is the DMR encoder's code: in flash, the transmitted voice got worse, because flash bus activity leaked into the microphone.

## 7. Constraints the design must keep

Learned by measuring on the original firmware; the new architecture has to follow them:

1. **FM audio doesn't go through the HR_C7000 baseband, as in the stock firmware.** When receiving, the audio switch 0x2F ("Switch audio PWM/FD6818" in the pin table) is high and the speaker takes the FD6818's audio directly; when transmitting, only the FD6818's own microphone path is used and the baseband doesn't start an FM transmission (FM_PTT = 0). Once audio passes through the baseband (codec ADC, DAC), the bus activity of CPU, flash and LCD and the GPS module's interference can be heard: every "bus activity can be heard" problem of the original firmware came from this (2026-11-04, found by patching the stock firmware to read its registers while receiving and transmitting). With the stock routing there is no need to put code in RAM, limit screen updates or hold the LCD data lines while transmitting; all of those were removed and listened to one by one.
2. **Mind the LCD's DB6/DB7 when transmitting DMR.** Their solder balls sit next to the codec's microphone inputs (A12/B12). DMR's microphone goes through the codec, and the original firmware's clicks during FM transmission came from these lines toggling (FM went through the codec by mistake then). Measure when transmitting DMR; if needed, the way of holding the two lines is in the git history (`fb_hold_data_lines_begin/end`, before 6a855ea).
3. **Only the frame buffer decides what goes to the screen.** A screen is always drawn whole; the frame buffer finds the changed cells and draws and sends only those. The UI code keeps no record of what to redraw. `draw()` is called several times per frame (once dry, once per window), so it only draws and never changes state (`docs/ui-design.md`). Redrawing and sending the whole screen leaves pulses in an FM transmission (measured 2026-12-05, see the history below: DB6/DB7 next to the microphone inputs).
4. **HR_C7000 interrupts must not wait for the tick.**
5. **A request on the programming cable masks the PTT for 1 second** (`cpsLinkBusy`): bytes on the line would be misread as the headset socket's PTT. Don't poll continuously when debugging.
6. **The FD6818's bandwidth for the digital modes (register 0x43)**: DMR, P25, M17 and YSF use 0x4648, D-STAR and NXDN48 0x4048, NXDN96 0x3028 (25 kHz). Bits 11:9 are the RF filter the chip changes to by itself on weak signals. The stock 0 (1.7 kHz) cuts the modes with a wide deviation: at about −121 dBm YSF had 8.1 % bit errors, against 0.8 % with 3 (3 kHz); for the two narrow modes 0 is better (2026-12-26, `trx_fd68xx.c`). The receive volume takes the factory calibration and so on; see the comments in `firmware/dh4570_IAP` and the commits.
7. **When in doubt, compare registers with the stock firmware.** It can be written back from the backup, and patched to store its registers in the data flash while receiving and transmitting, to be read with this firmware.
8. **DMR can't be decoded with interrupts disabled.** The 3 frames of a burst take 7–15 ms and the play interrupt wants a block each 10 ms; decoding with interrupts off starves it (60 ms gaps and clicks). `hr_c7000.c` copies just the 27 bytes in the critical section and decodes outside it.
9. **The microphone is connected by mode, not on each transmission.** MIC_MUT high connects it to the FD6818 (FM), low to the modem's codec (DMR), set by the channel's mode in `apply_channel()` of `radio.c`, as in the stock firmware. Switching it on each transmission leaves a spike down to −32000 in the capture, sent as a pop at the start.
10. **The capture at the start of a DMR transmission is dropped, and the encoder starts afresh.** After capturing is switched on (bit 4 of AUDIO_CONTROL) the ADC takes 150 ms to fall from about 12000 to the microphone's DC (about 2470). This is captured while the headers are sent. `DMR_STATE_TX_START_4` drops the backlog and calls `codecInit()` to reset the encoder; otherwise the encoder has seen that stretch, makes a thump and takes the speech after it for a quiet one. At power on `dmr_sound_init()` clears bits 4 and 5 of AUDIO_CONTROL (a reset doesn't).

### History: the first two rules, replaced (set 2026-11-03, changed 2026-11-04)

The original two rules are kept here for the record. What was measured then was real (a loop in RAM was inaudible, reading flash ticked faintly, reading peripheral registers ticked loudly, writing the LCD clicked, and toggling DB6/DB7 alone could be heard), but the conclusion was wrong: it could be heard because FM audio went through the HR_C7000 baseband. With the stock routing, each measure was removed and listened to, and none was needed.

> 1. **Don't access flash or peripherals while receiving FM**: bus activity can be heard. All code that runs with the FM squelch open, including the idle task, wait loops and the software SPI that reads the RSSI, goes in RAM. The kernel is already there.
> 2. **DB6/DB7 must not toggle while transmitting FM**: the solder balls of LCD data lines DB6/DB7 sit next to the codec's microphone inputs (A12/B12). During a transmission hold both lines low as GPIO, and refresh only the time and the microphone level bar in a preset window (the original firmware's `lcdHoldDataLinesBegin/End`).

## 8. Debugging

- Exceptions: crt0 writes the exception number, EPC, EPSR and LR to `dm32Exception[]` and stops.
- Assertions: `freertosAssertLine`.
- Debug commands over the programming cable (`dm32dbg.py`): read and write memory, call functions; the main way of finding problems.
- Hang detection: when the main loop hasn't run for over 2 seconds, TIMER2's interrupt records the interrupted PC and answers the cable's requests.
- **Watchdog** (`services/systime.c`): on once the start is complete (3 second timeout), fed by the 1 ms interrupt while both the tick and the main task run. After 5 seconds of a hang it is no longer fed, and the radio resets at about 8 seconds; with interrupts stopped or a CPU exception (interrupts off), after 3 seconds. Only with `systime_watchdog_hold` not 0 (written with `dm32dbg.py`, to look at a hang) is it always fed; a busy cable no longer counts (on 2026-11-12 a debug call to a wrong address never returned, the cable counted as busy for ever, the watchdog was fed and the radio stayed stuck until switched off). It is switched off before powering down (`power_off()`: with auto power off the knob is still on and the supply stays) and before a cable update. Before the reset the cause is written to RAM that isn't cleared (the reset record in `.noinit`); after the restart it is in `systime_last_reset` ([0] magic number, [1] cause: bit 0 the tick stopped / bit 1 the main task stopped, or 0x100 + the exception number, [2] PC, the rest as `systime_monitor_last` or the exception's PSR and LR) and `systime_watchdog_resets` (watchdog resets since power on), read with `dm32dbg.py`. The watchdog's registers survive its own reset: to enter the update mode with PTT+SK1 after a hang, cut the power first (it isn't confirmed whether the bootloader switches the watchdog off).
- **Cable update** (without the update mode): `python tools/debug/fw_update.py`. The firmware's loader (`services/serial_update.c`, debug command 'D' 'U' "UPD!") stops receiving and transmitting, locks everything and disables interrupts, then puts the updater sent by the computer (`tools/debug/updater/updater.bin`, in git; rebuild it with `build.sh` after changing `updater.c`) at 0x44400 and runs it. It compares CRCs by 4 KB sector, writes only the changed ones, reads them back, and resets with the watchdog. It connects at 115200, then tries 750000, 375000 and 250000 and keeps the fastest that answers; on lost bytes or errors it steps down, to 115200 at worst (#267; above 375000 a CH340 now and then loses a byte on its way to the computer; written sectors are read back and checked). How long a full write takes depends on the speed. It writes only firmware with the loader's mark. The bootloader (below 0xC000) isn't touched, so PTT+SK1 still works after a failure.
- **Reset**: only the watchdog resets the whole chip (as at power on: modem and codec return to their reset state; RAM is kept). Its counter goes up from a start value until it overflows (`WDG_OT_LOAD` 7:C0000000 is about 60 seconds), its registers take only 32-bit writes, and they **survive** the reset it causes: the first thing `clock_init()` does is switch it off, or it would reset for ever. `watchdog_reset()` (`hal/watchdog.c`) resets after about 1 second, and is used for the restart after writing a codeplug. `SYS_SOFT_RSTN = 0` hangs (the clocks' and flash interface's setup isn't reset). Jumping to the bootloader's entry (0x03001000) starts, but leaves the peripherals as they were (it once left DMR transmission silent after a reset).
- Measuring the vocoder by reading and writing RAM over the cable: `vocoder/py/vocoder_bench.py time` (speed and time of each step), or calling `vocoderEncodeFrame` / `vocoderDecodeFrame` directly and comparing bit by bit with the C version on the computer (see `vocoder/README.en.md`). Before writing a test program to 0x44400, make sure that the radio is idle (`slotState` 0), or it overwrites a decoder in use.
