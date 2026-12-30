# Firmware (src/) coding style

This project has its own names and code style. It does **not copy the file names, function names or formatting of the original project** (`firmware/dh4570_IAP`). The original is a reference: code brought over from it is renamed and reformatted to this document, keeping only its behaviour.

The format is guaranteed by the tool: `clang-format -i <file>` (configured in `.clang-format`, clang-format 19). Names and the other rules are up to people, and are checked in the review.

## 1. Files and directories

- File names are lower case, words joined with underscores: `cable_link.c`, `list_view.c`, `roboto17_bold.c`.
- The name says what the file is for, not a chip code or a historical name: the display driver is `panel.c`, not `HX8353E.c` (the actual chip takes the ST7789 command set).
- Every `.c` has a `.h` of the same name; the header holds only the public interface.
- Directories follow the layers (see section 2 of [architecture.md](architecture.md)); a file goes in the layer it belongs to.
- `#include` gives only the file name: `#include "panel.h"`. The directories come from `INCDIRS` in the Makefile, so file names must be unique in the whole project.

## 2. Names

All lower case with underscores (snake_case). Every public name has the **module prefix**, which is the file name (or its short form, table below).

| Kind | Rule | Examples |
|---|---|---|
| Public function | `prefix_action[_object]` | `panel_init()`, `fb_fill()`, `keys_read_keypad()` |
| Function inside a module | `static`, the prefix is optional | `static void settle(void)` |
| Interrupt handler | `prefix_isr` / `prefix_action_isr` | `uart0_isr()`, `systime_isr()` |
| Task function | `prefix_task` | `cable_link_task()`, `app_ui_task()` |
| Global variable | Avoid; if needed, with the prefix | `systime_ms` |
| Variable inside a module | `static`, no prefix | `static uint32_t request_length;` |
| Type | `prefix_name_t` | `font_glyph_t`, `fb_colour_t` |
| Enum values, macros, constants | Upper case, with the prefix | `FB_WIDTH`, `KEYS_GREEN`, `BUTTONS_PTT` |
| Registers and pins (`hw.h`) | Upper case, grouped by peripheral | `UART0_LSR`, `PIN_PTT` |
| Header guard | `DM32_FILENAME_H` | `DM32_PANEL_H` |

Module prefixes:

| Layer | Module → prefix |
|---|---|
| hal | clock → `clock_`, gpio → `gpio_`, delay → `delay_`, irq → `irq_`, systick → `systick_`, pin setup → `pins_` |
| drivers | panel → `panel_`, framebuffer → `fb_`, keys → `keys_`, rotary → `rotary_`, leds → `leds_`, backlight → `backlight_`, uart → `uart0_` |
| graphics | font → `font_`, font_cjk → `font_cjk_`, icons → `icons_`, draw → `draw_`, theme → `theme_`, font data → `font_roboto17` and so on |
| ui | Widgets → the widget's name, such as `status_bar_draw()`, `list_view_draw_row()` |
| services | systime → `systime_`, power → `power_`, cable_link → `cable_link_`, debug → `debug_` |
| app | `app_` |

Units go in the name: `_ms`, `_us`, `_hz`, `_percent`: `delay_ms()`, `backlight_set_percent()`.

Booleans are a question or an adjective: `is_busy`, `down`, `cable_link_is_busy()`.

## 3. Format (`.clang-format`)

- Indent with 4 spaces, no tabs.
- Braces: a function's `{` goes on its own line; the `{` of `if` / `for` / `while` / `switch` / `struct` stays on the same line (K&R / Linux style).
- The body of `if`, `for` and `while` **always has braces**, even for one line.
- 120 columns.
- The pointer `*` goes with the variable name: `uint8_t *data`.
- `case` is indented one level inside `switch`.

```c
void keys_init(void)
{
    for (int column = 0; column < KEYS_COLUMNS; column++) {
        gpio_input(PIN_KEY_1 + column);
    }
}
```

## 4. Comments

- Comments are in **English**. The documents (`docs/`) are in English, and those for users in Spanish too.
- Each file starts with a comment: what the file is, which part of the original project it follows, and the hardware facts to watch.
  - **Files rewritten for this firmware** say `After OpenDM32 <file> (<function>)`: the code is new; the behaviour and the order of the registers follow that file of OpenDM32 (OpenDM32 = the public uC/OS source of RA4FHE's OpenDM32, `firmware/dh4570_IAP`, version of 2025-12-28).
  - **Code brought from the original project** (a high share of identical lines, such as `dmr/hr_c7000.c`, `services/hotspot.c`) keeps its source note and copyright notice (OpenGD77's BSD-style licence, whose clause 4 forbids commercial use).
- Comments say **why**, and the hardware facts (shared pins, timing, what was measured). They don't repeat what the code does.
- A constraint learned by measuring is written where it is used, with its origin, for example "LCD_DB6/DB7 sit next to the codec microphone inputs (HR_C7000 A12/B12)".

## 5. Code rules

- Integers use the fixed-width types of `<stdint.h>`, booleans `<stdbool.h>`.
- Every function and variable that isn't public is `static`.
- Registers are accessed only through the macros of `hw.h` (`REG()`), never by bare addresses in the code; a new peripheral's registers go into `hw.h` first.
- No magic numbers: pins, register bits and time constants are named macros, with their unit.
- Code that runs from RAM uses `RAM_CODE`; large constants kept in flash (fonts) use `FLASH_CONST` (`hw.h`). Section 7 of architecture.md says which code has to be in RAM.
- Interrupt handlers don't block, don't wait for the tick and don't enable interrupts. They wake tasks only with FreeRTOS's `...FromISR()` functions, followed by `portYIELD_FROM_ISR()`.
- Between tasks, prefer **task notifications** for events; poll as little as possible.
- No dynamic memory: every FreeRTOS object is created with `...Static()`.
- State variables read by the debugging tools (`dm32dbg.py mr`) may be global `volatile`, with the module prefix and a comment on what they mean where they are defined.

## 6. Exceptions

- **The FreeRTOS kernel** (`freertos/*.c`, `freertos/include/`) is third-party code, kept as it is: no renaming, no reformatting (`freertos/.clang-format` turns formatting off).
- **The port** (`freertos/portable/CK803/`): the kernel fixes the function names (`pxPortInitialiseStack`, `vPortYield`, `xPortSysTickHandler`…); it follows FreeRTOS's names and format.
- **The startup code** (`startup/crt0.S`) is assembly; its labels stay as they are.
- Symbols the linker and startup code need (`main`, `__start`, `g_irqvector`, `g_top_irqstack`…) keep their names.
