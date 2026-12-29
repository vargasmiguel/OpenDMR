/*
 * Copyright (C) 2026 OpenDMR contributors
 *
 * Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
 * following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following
 *    disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the
 *    following disclaimer in the documentation and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote
 *    products derived from this software without specific prior written permission.
 *
 * 4. Use of this source code or binary releases for commercial purposes is strictly forbidden without the written
 *    permission of the copyright holder. This includes, without limitation, incorporation in a commercial product or
 *    incorporation into a product or project which allows commercial use.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
 * INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef ADDON_API_H
#define ADDON_API_H

// Installable add-ons: what an add-on (addons/) and the firmware that runs it (src/services/addon.c) agree on. An
// add-on includes only this file, never the firmware's headers, so the same source builds for every radio whose
// firmware offers this table, and an installed one goes on working after a firmware update (docs/addons.md).
//
// The rules that keep that true:
//   - nothing here is reordered, removed or given another meaning. A new function goes at the end of addon_api_t, with
//     ADDON_API_MINOR one up; a new event, key, font or sound gets the next number;
//   - an add-on built for a newer ADDON_API_MINOR than the firmware's is refused with a message, not run;
//   - a change that can't follow them takes a new ADDON_API_MAJOR: all the add-ons are built again.

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ADDON_API_MAJOR 1
#define ADDON_API_MINOR 1

// ---- The file (.mod), little endian: this header, then the image ----

#define ADDON_MAGIC   "HAMADD01"
#define ADDON_ID_SIZE 12

// The radio an add-on is built for (addons/targets/): its CPU and the RAM it is linked for. The numbers are for good
enum {
    ADDON_TARGET_DM32 = 1, // Baofeng DM-32: HR_C7000, C-SKY CK803S
};

enum {
    // A part of the firmware kept out of it (src/modules/): it calls the firmware's own functions at the addresses of
    // the build it was linked with, so it runs only on that one (firmware_build) and is installed again after an update
    ADDON_FLAG_NATIVE = 0x0001,
};

typedef struct {
    char magic[8];          // ADDON_MAGIC, no final 0
    uint16_t target;        // ADDON_TARGET_x
    uint16_t api_major;     // the table it was built for
    uint16_t api_minor;     // the least it needs
    uint16_t flags;         // ADDON_FLAG_x; the firmware refuses those it doesn't know
    uint32_t load_address;  // where the image goes, the RAM it was linked for
    uint32_t image_size;    // the image: code, constants and initialized variables
    uint32_t memory_size;   // the RAM from load_address: the image, then the variables cleared
    uint32_t entry;         // addon_main()
    uint32_t image_crc;     // CRC-32 (IEEE) of the image
    char id[ADDON_ID_SIZE]; // a-z 0-9 -, ended with 0: one of each is installed
    char name[24];          // UTF-8, ended with 0: in the menu
    char version[12];       // ended with 0
    uint32_t firmware_build; // ADDON_FLAG_NATIVE: the one firmware build it goes with; else 0
    uint32_t icon;           // where addon_icon is in the image; 0: none (the menu shows a common one)
    uint8_t reserved[32];    // 0
    uint32_t header_crc;    // CRC-32 (IEEE) of the bytes before it
} addon_header_t;
_Static_assert(sizeof(addon_header_t) == 128, "the .mod header's layout");

// The add-on's icon in the menu: ADDON_ICON_SIZE x ADDON_ICON_SIZE pixels, how much of each one it covers (0 - 15), two a
// byte, the left one in the high half; the menu gives it the colour. tools/addons/mkicon.py makes it from a PNG
#define ADDON_ICON_SIZE  40
#define ADDON_ICON_BYTES ((ADDON_ICON_SIZE * ADDON_ICON_SIZE) / 2)
extern const uint8_t addon_icon[ADDON_ICON_BYTES];

// ---- What the firmware gives an add-on ----

enum {
    ADDON_FONT_12,
    ADDON_FONT_14,
    ADDON_FONT_17,
    ADDON_FONT_17_BOLD,
    ADDON_FONT_20,
    ADDON_FONT_COUNT
};
enum {
    ADDON_ALIGN_LEFT,
    ADDON_ALIGN_CENTER,
    ADDON_ALIGN_RIGHT
};
enum {
    ADDON_SOUND_KEY,
    ADDON_SOUND_ACK,
    ADDON_SOUND_ERROR,
    ADDON_SOUND_COUNT
};

#define ADDON_ALPHA_OPAQUE 255
#define ADDON_KEEP_SIZE    64

typedef struct {
    uint16_t major;  // ADDON_API_MAJOR and
    uint16_t minor;  // ADDON_API_MINOR of the firmware
    uint16_t target; // ADDON_TARGET_x
    int16_t width;   // the screen, in pixels
    int16_t height;
    int16_t top; // the rows left between the status bar and the key bar: [top, bottom)
    int16_t bottom;
    int16_t margin; // left and right

    void (*close)(void); // back to the menu, once the function that called it returns
    // one ADDON_EVENT_TIMER after ms; one timer, started again it begins anew
    void (*timer_start)(uint32_t ms);
    void (*timer_stop)(void);
    uint32_t (*millis)(void); // since the power on

    uint16_t (*colour)(uint32_t rgb); // 0xRRGGBB to what the functions below take
    void (*fill)(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t colour, int32_t alpha);
    void (*round_rect)(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t colour, int32_t alpha);
    void (*draw_text)(int32_t x, int32_t y, const char *text, int font, int align, uint16_t colour);
    int32_t (*text_width)(const char *text, int font);
    void (*draw_status_bar)(void);
    void (*draw_keys)(const char *left, const char *right); // the two keys' labels at the bottom; NULL: none

    // a string of the firmware's in the user's language, by its name ("TEXT_UI_BACK"); fallback: it has none so named
    const char *(*text)(const char *name, const char *fallback);
    int (*format)(char *out, size_t size, const char *format, ...); // snprintf() without floats
    void (*sound)(int sound);
    // ADDON_KEEP_SIZE bytes (aligned to 4) kept while the radio is on, until another add-on is opened: 0 the first time
    void *(*keep)(void);
    // ADDON_API_MINOR 1 ends here
} addon_api_t;

// ---- What an add-on gives the firmware ----

enum {
    ADDON_EVENT_KEY_PRESS,
    ADDON_EVENT_KEY_LONG,
    ADDON_EVENT_KEY_REPEAT,
    ADDON_EVENT_KEY_RELEASE,
    ADDON_EVENT_ROTARY, // steps: + clockwise
    ADDON_EVENT_TIMER,
};

enum {
    ADDON_KEY_0, // the digits: their own numbers
    ADDON_KEY_9 = 9,
    ADDON_KEY_STAR,
    ADDON_KEY_HASH,
    ADDON_KEY_OK,   // the left (green) key
    ADDON_KEY_BACK, // the right (red) key: an add-on must call close() with it, at least from its first page
    ADDON_KEY_UP,
    ADDON_KEY_DOWN,
    ADDON_KEY_LEFT,
    ADDON_KEY_RIGHT,
    ADDON_KEY_SIDE1,
    ADDON_KEY_SIDE2,
    ADDON_KEY_NONE = 255, // not a key's event
};

typedef struct {
    uint8_t type; // ADDON_EVENT_x
    uint8_t key;  // ADDON_KEY_x; never the PTT, which the add-ons don't get
    int16_t steps;
} addon_event_t;

typedef struct {
    void (*enter)(void);                     // loaded: its variables are as after a start
    void (*leave)(void);                     // about to be taken out of the RAM; may be NULL
    bool (*handle)(const addon_event_t *ev); // true: draw again
    void (*draw)(void);                      // the whole screen; only draws (called several times a picture)
} addon_app_t;

// The function an add-on begins with; api stays valid while it is loaded. NULL: it can't run here
const addon_app_t *addon_main(const addon_api_t *api);

#endif /* ADDON_API_H */
