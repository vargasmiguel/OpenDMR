# DM-32UV user interface

Status: **implemented; this document matches the firmware** (2026-11-15, firmware commit 9aff18c).

> Sections 1 - 5 were first built in the ucos firmware (RA4FHE's OpenDM32, `firmware/dh4570_IAP`) and carried over to the current firmware (`src/`). Section 6 describes how `src/` builds its UI.

The pictures are the screenshots of the [user manual](manual.en.md) (`docs/manual/en/`), real
screens of this firmware taken with `tools/debug/fshot.py`, all in the Deep sea theme.

## 1. Why

The interface came from OpenGD77, designed for a 160x128 screen, and was stretched on the DM-32UV's 240x320
portrait screen (x1.5 across, x2.5 down): tall thin characters, a few fixed-width bitmap fonts, no Chinese.
It is now drawn at the native 240x320 resolution, in the style of Motorola radios (XPR / SL series).

## 2. Principles

- **Fast**: boot straight into the channel screen, power off as soon as the data is saved, no fixed waits or animations;
- **Extras are options, off by default** (boot screen, boot melody, ...);
- **Information hierarchy**: channel name > frequency > state; state shown with icons and colour, not abbreviations;
- **Colour means something**: colour only for state (accent = selected/current, green = receive, red = transmit,
  amber = warning); the colours themselves come from the theme (4.1);
- **Values change only with the arrows and the knob**: the menu key opens and confirms, it never changes a value;
- **Chinese and English** interface (Russian removed); Chinese channel and contact names;
- **Write little to the screen**: every LCD transfer leaves a little interference in the FM audio (see 6.1),
  only what changed is sent.

## 3. Keys

The DM-32UV has no orange key.

| Key | Action |
|---|---|
| Left key | Menu / OK (open, confirm, select); on the main screens **short press = main menu, long press = the editing screen of the channel or VFO**; never changes a value |
| Right key | Back / Home (up one level, delete a digit; home on the main screen) |
| Up / down, knob | Channel, move in lists; frequency in the VFO |
| SK1 alone | FM broadcast radio |
| SK1 + * | FM / DMR in the VFO |
| SK2 + left / right | Power down / up (SK2 + long right: highest level) |
| SK2 + up / down | Choose the receive (up) or the transmit (down) frequency to change in the VFO |
| SK1 + SK2 (VFO) | Swap Rx and Tx while held |
| PTT | Transmit |

The two labels of the bottom bar belong to the left and right keys and say what they do on that screen
(Select, OK, Save, Edit, Back, ...). The idle main screens show no key labels: the bottom bar shows the mode,
power and bandwidth or colour code. The left key has no label when it has nothing to do: on a settings row that is a
value (on/off, a choice, a number).

## 4. Visual rules

Sizes are real screen pixels (240x320), and so are the screenshots.

### 4.1 Colours

| Role (`THEME_COLOUR_`) | Use | Deep sea | Sunlight |
|---|---|---|---|
| `BACKGROUND` | Screen | #07131F | #FFFFFF |
| `LINE` | The main area's separators, the empty part of bars | #1C3448 | #7A8696 |
| `OFF` | Unlit: signal and S meter segments, digits not entered yet | #24425A | #C2CAD3 |
| `TEXT_DIM` | The other path of the dual watch; unlit signal bars (Sunlight: the line colour) | #8FB0C9 | #2E3A48 |
| `TEXT_LABEL` | Zone, labels, units, place | #CFE3F1 | #101820 |
| `TEXT_SECOND` | Frequency, talk group | #F4FAFF | #000000 |
| `TEXT` | Channel name, callsign, main values | #F4FAFF | #000000 |
| `ACCENT` | Selected / current: the list row, mode chip, PTT chip | #00B4D8 | #B0420A |
| `RX` | Receive: the whole status bar while receiving, the S meter, RX chip | #9BE15D | #009E4A |
| `TX` | Transmit: the status bar while transmitting, TX chip | #FF5D5D | #E0102E |
| `WARNING` | Warning: low battery, scan, timeout near | #FFC145 | #8A5600 |
| `WHITE` | Text on the receive, transmit and warning colours | #FFFFFF | #FFFFFF |
| `ON_ACCENT` | Text on the accent | #04111C | #FFFFFF |
| `PANEL` | The band: status bar, list title | #0E2A44 | #0B3D91 |
| `PANEL_TEXT` | Text on the band | #F4FAFF | #FFFFFF |
| `PANEL_LABEL` | Labels on the band | #C2DEF2 | #D4E2F8 |

The screen shows true colour (RGB565): a theme sets the colour of each of these uses, and anti-aliasing blends the real
foreground and background colours. A theme is this set of colours
(`graphics/theme.c`), one file a theme (`graphics/themes/`, listed in `themes.c` and compiled in). Users choose a whole
theme in Display options, not single colours:

![The six themes](manual/themes.png)

| Theme | Dark/light | |
|---|---|---|
| Deep sea | Dark | Navy, a sea blue band, cyan accent; the default at night |
| Sunlight | Light | For outdoors: pure white, black text, every layer darker, readable in bright light; the default by day |
| Clear sky | Light | White, a royal blue band, orange accent |
| Graphite | Dark | Graphite and orange |
| Night amber | Dark | Amber on black, keeps the eyes dark adapted |
| High contrast | Light | Black on white, a black band, yellow accent |

- **Auto** (the default): the first light theme from sunrise to sunset and the first dark theme overnight. Uses
  a GPS fix or the saved location, falls back to 07:00–19:00 local time without a location and uses the dark theme
  without a valid clock;
- **Little grey**: the screen is small, low resolution and not bright, grey text is hard to read. Second text
  (frequency, talk group) is in the text colour, labels one step lighter; text of 22 px and less is not anti-aliased
  (`fb_set_solid_levels()`: half coverage or more is the colour, less nothing), the large fonts (32 px and up) keep
  it; text on the accent, receive, transmit and warning colours is solid too (`fb_set_solid_backgrounds()`);
- The light themes are made for outdoors: on this transmissive LCD a dark background can't be seen in sunlight (tried
  outdoors), so the text contrast is as high as it goes;
- Icons and text on the band use the band's own colours (`PANEL_TEXT`, `PANEL_LABEL`): no grey on grey.

### 4.2 Fonts

- Digits and Latin: Roboto Condensed (Medium for the text sizes, 12 - 22 px, Bold for the large ones; Regular looked
  faint on the screen), made by `tools/fonts/regen_fonts.py`, 16 grey levels, in the program flash; drawn
  without them up to 22 px (see 4.1);
- Chinese: Noto Sans SC cut down to GB2312, made by `tools/fonts/mkfont_pack.py`: 17 px Medium (all of GB2312) and 24 and
  32 px bold (3755 common characters), 4 bit anti-aliased, a font file (3.8 MB) in the data flash, written by
  the CPS (docs/i18n.md);
- Sizes: 13 (status bar, bottom bar, units), 17 (lists, labels), 20 (frequency, talk group), 32~44 bold
  (channel name, caller, timer, large frequency).

### 4.3 Layout

```
y=0   ┌──────────────────────────────┐
      │ status bar (band)              │ signal · slot · colour code …… scan · GPS · time · battery
      │                              │ all green when receiving; all red when transmitting, the TX icon for the bars
      │ main area, 12 px margins        │ the separators in the main area stay
      │                              │
      │ bottom bar (raised, card colour)│ mode chip · power · bandwidth/CC, or key labels
y=320 └──────────────────────────────┘
```

The status bar and list titles are the theme's band, set apart from the main area by colour, with no lines. The
bottom bar is raised: the card colour, lighter at the top to darker at the foot, its top row lit, a soft shadow over
the 4 rows above it, its text in the text colours; the mode box on it is raised too (the accent lighter at the top
to darker at the foot, its top row lit, a shadow row under it). The status bar and list titles are 32 rows in every state (green or red fill no taller); transmitting, only
the signal bars change to the transmit icon, nothing else moves. List screens (menus, settings) have a title and position (`4/9`) at the top instead of the signal status bar.
The main screens (channel, VFO, DMR receive, dual watch) all have the same compact S meter: one line, S value and
segments.

### 4.4 Cards, colour edges and notices

- Cards only for the frequencies and the channel (name, frequency, who is called: the main content); no cards in the
  menus, settings and elsewhere;
- **The colour edge (a receive green / transmit red bar on a card's left) only on frequency cards**: the VFO, channel,
  hotspot and satellite frequency cards, the channel details' frequency entry. The caller's card, the transmit
  screen's card, the dual watch's path cards and the DMR ID entry have none;
- Every corner is a small 3 px cut (`WIDGET_CORNER`): cards, slim cards, chips, tags, the mode box, the icon tiles and
  the notice; only pills (radius half the height) are round;
- Notices (`ui_notify()`): a white box on every theme, centred, at least 180 px wide, 20 px each side of the text,
  small corner cuts; the kind's round badge on top (done green, failed or transmit red, the rest blue, the icon white
  in it), the dark text centred under it; a faint shadow on a light theme.

## 5. Screens

### 5.1 Channel (DMR idle)

![Channel](manual/en/channel-idle.png)

- Status bar: signal bars, `TS1`, `CC1`, time, battery;
- Main area: zone and position (`Zone1 1/1`) → channel name (large) → frequency → line → talk group → on DMR / P25
  channels the last two callers of Last heard of that protocol (callsign and name, their TG or `PC`, how long ago;
  Display options can hide them) → compact S meter (always shown in receive, the value turns green when the squelch
  opens);
- Bottom bar: `DMR` chip (accent), power, bandwidth.

### 5.2 VFO

![VFO](manual/en/vfo-idle.png)

- Top line: `VFO A` (17 px bold), step;
- Receive and transmit frequency equally large (Saira SemiBold 40 px, 5 decimals, the last two digits small at 22 px), each with an `RX` (green) / `TX` (red) chip
  on the right and `MHz` under it;
- The frequency being changed in the text colour, the other in the second text colour; the digit the step changes
  is underlined in the RX / TX colour, so the line shows both which frequency and what step; **SK2 + up / down**
  chooses receive or transmit, up/down and the knob change it by the step, the digits enter it;
- Under the line: the talk group (DMR) or the tones (CTCSS / DCS, FM); compact S meter;
- Bottom bar: mode, power, bandwidth.

### 5.3 DMR receive

![DMR receive](manual/en/receive-vfo.png)

- The whole status bar green (its text, bars and icons dark on a dark theme's light green, white on a light theme's,
  by contrast);
- Top line: the channel or VFO name (17 px bold, the size and place of the VFO screen's `VFO A`), the caller's DMR
  ID on the right;
- The caller's card (no colour edge): callsign (44 px bold; the DMR ID when neither the ID database nor the contacts
  know it) → name (24 bold) → city, state (20) → country (20; the pin, distance and direction on its right when the
  call carries GPS data) → a hairline → the radio's receive and transmit frequencies (as the dual watch's: Saira 17,
  receive in the text colour, transmit in its colour, no RX / TX; `--` on a receive-only channel; none when the
  channel's frequencies are hidden);
- Every line has a fixed place, empty when not known: nothing moves when the position comes mid-call;
- Under the card: the chips (talk group, the call's time ...) → compact S meter; bottom bar as when idle, DMR's slot
  and colour code staying on its right (not moved to the status bar);
- The callsign-only modes (M17, YSF, D-STAR): a shorter card, the callsign, the hairline and the frequencies;
- Names and places come from the radio's ID database (written by `tools/ids/id_db.py`, an OpenGD77 database as
  fallback); city and state can be switched off in Display options (Caller's place), the country always shows
  (from the ID's first three digits when there is no database).

### 5.4 Transmit

(No screenshot of the transmit screen.)

- Red status bar, the transmit icon in place of the signal bars, nothing else moves (slot / colour code in DMR);
- Main area: what is called (`Group Call` + talk group, or zone + channel/VFO) → channel and frequency →
  large timer (with a timeout: time left, "Time left of m:ss" and a bar, amber from the timeout warning on;
  without: elapsed time) → 8 segment mic level;
- Bottom bar: mode, power, colour code (DMR) or bandwidth (FM);
- Repeater: "Waking repeater" while waking it, "No repeater" when it doesn't answer; out of band, Rx only,
  timeout and no repeater stay on the screen until the PTT is released; while waking the repeater the timer and
  timeout do not count (they start once the repeater answers and the voice is on the air).

### 5.5 Dual watch

![Dual watch](manual/en/dual-watch.png)

- Two paths, each **any channel or VFO**, both may be the same; **no main/sub, no A/B naming**;
- Switched on with the Dual watch tile of the editing screen; kept over power off;
- Two panels, each: name (channel or VFO), mode and power, receive and transmit frequency (small grey `RX` / `TX`,
  both frequencies in the normal colour);
- The transmit path has a `PTT` chip (accent) top right, no background tint;
- The selected path framed in the accent colour; the path being received framed in the receive colour, its card
  faintly tinted (no colour edge), the other faded; the S meter on the last line;
- A DMR call: the caller's callsign replaces the large name, the channel/VFO name moves to the panel's header, the
  ID top right; without a callsign the ID is large;
- Transmit follows the path last heard, or the one chosen with up/down; Back returns to the single watch;
  soft keys Menu / Back.

### 5.6 Menus and settings

![Main menu](manual/en/main-menu.png) ![Options](manual/en/options.png) ![General options](manual/en/general-options.png)

- Title bar (band): name and position (`1/9`);
- A menu whose items open something is a page of icons (`ui_list_t.large_icons`, `icon_grid.c`): 3 x 3, 9 at most, no
  second page; the name under the icon, on two lines when long; the selected one filled with the accent; the digits
  1 - 9 open one by its place. A menu under it is icons again, until its items are values;
- The icons are drawn by `tools/image/mkicons.py` (40 x 40, 4 bit);
- A page of values is a list (`settings_view.c`): name left, value right and dim, a switch for on/off; groups with a
  heading in the accent and a line after it (`ui_item_t.section`, on the first item of a group);
- The selected item is opened in an accent frame: a number on a slider with its smallest and largest value, a choice
  with all its options side by side and the current one filled (when they fit), any other value large between two
  arrows; the page scrolls to keep it about the middle, only whole rows are drawn;
- Values (on/off, choices, numbers) change with left/right and the knob only, not with the menu key;
- When name and value don't fit: the value a size smaller (same baseline), then cut; the selected item shows its value
  whole, on a second line; the key combinations of Key settings are always a size smaller (`small_value`), the same on
  the whole page;
- Bottom bar left key: `Select` on rows that open a submenu or screen, no label on a value row; the knob mark with `Change` on a
  value row; right key `Back`.

Same style: zones, contacts, contact lists, DTMF contacts, radio / display / sound / APRS options, channel details,
edit contact (see the [user manual](manual.en.md)). Language is a list to pick from, theme a value of
Display options.

### 5.7 Editing screen (the menu key held on a main screen)

The home screen in edit mode: status bar, name + mode + an `Edit` tag; RX and TX each a full-width card; then tiles,
3 a row, all the same size, each framed; ▲▼ marks under the grid when there is more. Every change applies at once.

- Frequency cards: the knob on RX steps by the channel step and TX follows; on TX it steps the repeater shifts;
  digits or the menu key type a frequency;
- Tiles: the channel's settings (power, mode, squelch ...), then filters, dual watch, scan lockout ..., then the
  actions marked `›` (channel ↔ VFO, add to zone, channel details ...): the menu key runs them, overwriting ones ask
  to confirm;
- Hint bar: `≡ Edit`, arrows `Move`, knob `Change`.

### 5.8 Other screens

| Screen | Screenshot | Notes |
|---|---|---|
| Radio info | ![](manual/en/radio-info.png) | Battery, time, date, location, battery graph; time/date/location with the digit entry widget |
| RSSI | ![](manual/en/rssi.png) | dBm (large), S meter, frequency and mode |
| Last heard | ![](manual/en/last-heard.png) | Two lines per call: ID/callsign, talk group and slot, how long ago |
| Number entry | ![](manual/en/number-entry.png) | `#` cycles TG / PC / All Call / contact |
| Firmware info | ![](manual/en/firmware-info.png) | Version, build time, chip, model, credits |
| GPS | ![](manual/en/gps.png) | Sky plot (GPS blue, BeiDou amber, filled when received), position, satellites, height, UTC and local time, Maidenhead locator top left; OK switches the GPS, ◀ / ▶ decimal degrees / DMS |
| Satellites | ![](manual/en/satellite.png) | Asks for the location first when none is set; then the passes list and the pass (polar track, Doppler corrected frequencies) |
| FM radio | ![](manual/en/fm-radio.png) | Large frequency, RDS name, 87~108 MHz dial, RDS text; knob 100 kHz, # / * seek |

## 6. Implementation (the UI framework in `src/`)

The look is the design of sections 1 – 5. The code doesn't carry over OpenGD77's `menuSystem.c` and its menu files (38,000 lines): it is a small, event-driven framework (`src/ui/`) with the screens (`src/app/`) written anew on top of it; the original project was only a reference for functions and wording.

### 6.1 Goals

1. **Event driven**: with no key and no data change, not one line of UI code runs.
2. **A screen only describes what it should look like now**: each redraw draws the whole screen, and the frame buffer finds what changed by itself (the rule in the coding style and architecture documents). Screens don't keep track of "what to redraw".
   How (`drivers/framebuffer.c`): each frame is first drawn with nothing written, each drawing call only going into a hash of the 32 × 8 pixel tiles it touches (text by its character codes, without decoding glyphs or reading fonts from the SPI flash). Only the tiles whose hash differs from the last frame's have changed, and only windows around them are really drawn and sent. A whole true colour screen (150 KB) doesn't fit in memory: a window has at most 64 full rows (30 KB), more when it is narrower.
   Why not redraw everything: drawing and sending the whole screen every second left a pulse each second in FM transmissions (the transmit timer; about 8 dB over the noise at the receiver, 2026-12-05); with only the timer's tiles nothing can be measured, as in v0.11.0. Han glyphs drawn again come from a small cache (`font_cjk.c`), because reading the SPI flash while transmitting is heard too.
   So `draw()` may only draw, never change state, and the live data it shows (signal, calls) are read once per frame (`app/frame_values.c`), or the windows could disagree.
3. **Menus and settings are described by tables**: most settings menus are just a table (name, icon, values, how to change them), with no file for each.
4. **Small**: the framework itself aims at under 1000 lines.

### 6.2 Parts

```
Input service services/input    scans the key matrix, side keys and PTT every 10 ms (the rows are shared with the LCD,
                                so no interrupts); debouncing, long press, repeat, key combinations; the knob is counted
                                by the 1 ms interrupt, with an event only when it moves
        │ ui_event_t (FreeRTOS queue)
        ▼
UI task ui/ui.c                 waits on the event queue; gives events to the screen on top of the stack; redraws the
                                whole screen when needed, fb_flush()
        │
        ├── screen stack        ui_push() / ui_pop() / ui_replace() / ui_home(), up to 8 deep
        ├── lists ui/list.c     menus and settings: described by an ui_list_t table
        ├── notices ui/notice.c ui_notify(): from any task, drawn over the top screen, closed by time or any key
        ├── message box ui/message_box.c   questions to answer, results: pushed as a screen
        └── text ui/text.c      string ID → text in the current language (English, or a language file)

Data changes (battery, the clock's minute, signal …) are sent by the services as UI_EVENT_DATA, and the screen decides
whether to redraw.
```

### 6.3 Events

```c
typedef enum {
    UI_EVENT_KEY_PRESS,   // key: pressed
    UI_EVENT_KEY_LONG,    // held longer than the long press time (setting keypad_timer_long)
    UI_EVENT_KEY_REPEAT,  // after the long press, repeated at the repeat interval (setting keypad_timer_repeat)
    UI_EVENT_KEY_RELEASE, // released; long_pressed: whether LONG was sent before
    UI_EVENT_ROTARY,      // steps: positive clockwise
    UI_EVENT_DATA,        // what: which data changed (battery, time, signal, receive state ...)
    UI_EVENT_TIMER,       // the timer the screen asked for is up
    UI_EVENT_NOTICE,      // an ui_notify() bubble: handled by the UI task itself, screens don't get it
} ui_event_type_t;

typedef struct {
    ui_event_type_t type;
    uint8_t key;          // UI_KEY_x: the keypad's 18 keys, SK1, SK2, PTT
    uint8_t modifiers;    // SK1 / SK2 held when it was pressed (combinations: SK2 + left / right = power)
    int16_t steps;
    uint16_t what;
} ui_event_t;
```

### 6.4 Screens

```c
typedef struct ui_screen {
    void (*enter)(void *arg);              // entering (pushed, or back on top)
    void (*leave)(void);                   // leaving
    bool (*handle)(const ui_event_t *ev);  // handles an event; returns true to redraw
    void (*draw)(void);                    // draws the whole screen; called several times a frame, only draws
    const codeplug_channel_t *(*channel)(void); // the channel the receiver should be on, from the screen's present
                                                // data; NULL: the one of the screen below
} ui_screen_t;
```

- Entering a screen, coming back to the top and `handle()` returning true each cause a redraw: a first empty pass for the tiles' hashes, then for each window clear it → `draw()` → overlay → `fb_flush()`.
- `draw()` runs several times a frame (the empty pass and once per window), so what is outside the current window is skipped whole, formatting and text widths included: the shared controls (status bar, bottom bar, chips, tags, mode box, header line, S meter, `layout_text()`) check it themselves; screens use `layout_row_drawn()` by row and `fb_window_rows()` by block; what has to be read from the SPI flash (the recent calls' callsigns) is read once per frame (`ui_frame()`).
- Data events (`UI_EVENT_DATA`) are merged into one in the queue, `what` adding up bit by bit, so that however often the signal changes no key is lost to a full queue; keys and the knob redraw at once, other redraws are at least 50 ms apart (`UI_FRAME_MIN_MS`); the screen's timer and the queue are taken in turns.
- Screens don't read keys or wait by themselves; for a delay they ask the framework for a timer (`ui_timer_start(ms)`) and get `UI_EVENT_TIMER`.
- The main screen (channel, VFO) is at the bottom of the stack; `ui_home()` goes back to it.
- The receiver's channel is the framework's job, like the display: a screen only changes its own data and doesn't call `radio_set_channel()`. After each event (with every push, pop and replace of `handle()` done), the framework looks from the top down for the first screen with a `channel()` and gives the channel it works out to the receiver (`ui_tune()`), which does nothing if it is the same. Screens such as menus have no `channel()` and use the one the main screen below works out from the latest data, so what is changed in a menu takes effect at once. With a `channel()`: channel, VFO, dual watch, satellites (once a pass is open); the hotspot returns `UI_CHANNEL_KEPT`, as its service tunes by itself; `UI_CHANNEL_UNDER` means the screen below's for now. Before transmitting, `tx_screen_open()` calls `ui_tune()` first.

### 6.5 Lists (menus and settings)

7 rows a screen, the current one on the accent colour, the name and position in the title bar, what the left and right keys do in the bottom bar (see 5.6). One table describes one menu:

```c
typedef enum {
    UI_ITEM_SCREEN, // opens another screen (target NULL: the "not implemented yet" page)
    UI_ITEM_LIST,   // opens a submenu (another ui_list_t)
    UI_ITEM_BIT,    // one bit of a word in the settings: on / off (can be inverted, as "All LEDs off")
    UI_ITEM_CHOICE, // a byte with one of several options
    UI_ITEM_NUMBER, // an 8-bit number: minimum, maximum, step, step 1 below a value, unit, 0 shown as "Off"
    UI_ITEM_CUSTOM, // others: format() shows it, change(direction, modifiers) changes it; select() (opens a screen)
                    // only for those without change()
} ui_item_type_t;

typedef struct {
    text_id_t label;     // text ID
    icons_id_t icon;     // ICONS_x, ICONS_COUNT for none
    ui_item_type_t type;
    const void *target;  // screen / submenu / description of the setting
    void *arg;
} ui_item_t;
```

Values are at the right of the row. Keys:

| Key | What it does |
|----|------|
| UP / DOWN | Move (hold to repeat) |
| LEFT / RIGHT | Decrease / increase the current item's value (hold to repeat) |
| Knob | Only changes values, doesn't move; nothing on an item without a value |
| Left soft key (menu) | Only opens submenus / screens; switches, options and numbers aren't changed with it (and the bottom bar doesn't say "Select", `item_selectable()`) |
| Right soft key (back) | Back on release, held: main screen |

On the channel and VFO main screens a **short press of the left soft key opens the main menu** and a **long press the editing screen** (the channel's or VFO's tiles of settings and actions, the last one the channel details). What belongs to the current channel is only in the editing screen; the main menu has only what is for the whole radio.

Menus remember where they were (`ui_list_recall()` / `ui_list_remember()`): each one keeps its last item, by a hash of its English title, for as long as the radio is on; with "General settings → Remember menu position" on (off by default) it is written on power off to the custom data block 0x4D454E55 and is still there after a restart.

A change goes at once into `settings` (memory) with a note that something changed, and leaving the list calls `settings_save_if_changed()`. On power off the interrupt only sends a request (power.c) and the input task saves before cutting the power; if it hasn't within 2 seconds, the interrupt does.

### 6.6 Text

- Only English is built into the firmware: `src/ui/text/text_en.c` and the enum of string IDs `text.h`, generated by `tools/text/gen_text.py` from `tools/text/languages/en.json`. Other languages are files the CPS writes to the radio (`es.json` …, see [i18n.md](i18n.md)).
- To add a string: write it in `en.json` (and in the other language files if the translation is known) and run `gen_text.py`.
- At most 25 bytes; controls cut what is longer.

### 6.7 Tasks

| Task | Priority | What it does |
|---|---|---|
| input | 3 | Scans the keys every 10 ms and sends events to the UI queue when something changes |
| ui | 2 | Waits for events, handles them, redraws |

Other tasks (radio, hotspot, gps …) send `UI_EVENT_DATA` with `ui_post()`, `what` saying what changed. A function registered with `ui_set_event_hook()` sees every event before the top screen, to put a screen over all others (`screen_hooks()` in `app/main.c`: the hotspot screen when its host arrives, the codeplug screen when the CPS starts reading or writing).

### 6.8 Screenshots

```
py tools/debug/fshot.py shot.png      # a screenshot as a PNG: holds the UI strip by strip and reads it (about 20 s)
py tools/debug/fkey.py down green     # sends key events to the UI queue, to go through screens with fshot
```

## 7. Problems seen in the screenshots (to fix)

- **English left in the Chinese interface**: `Tx <--> Rx`, `Rx --> Tx`, `Tx --> Rx` on the VFO's editing tiles, the VFO's
  `RX`/`TX` chips;
- **S meter in DMR receive**: reads S7 while no or only 4 segments are lit (maybe a redraw during the capture;
  to check on the radio);
- **Lock notice**: a short band above the bottom bar, gone before the capture.
