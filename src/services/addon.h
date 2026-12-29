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

#ifndef DM32_ADDON_H
#define DM32_ADDON_H

// OpenDMR, service: the installable add-ons (docs/addons.md). Each is a .mod file (addons/sdk/addon_api.h) written over
// the cable into a store of its own in the data flash, not in the firmware's program flash; opened, it runs from the
// overlay RAM (ckcpu.ld), one at a time, so an add-on that isn't open costs no RAM.
//
// The store: the window's last sectors before the OpenDMR DMR ID database. The files lie anywhere in it, each from a
// sector's start: no directory, a header found at a sector's start is an add-on (addon_scan()).

#include <stdbool.h>
#include <stdint.h>
#include "addon_api.h"
#include "flash.h"

#define ADDON_STORE_ADDRESS 0x4BF000u // in the window (flash_read()); tools/addons/addon_tool.py has the same
#define ADDON_STORE_SIZE    0x40000u
#define ADDON_MAX           16 // listed

typedef enum {
    ADDON_OK,
    ADDON_DAMAGED,        // no whole add-on there: its header or its image isn't what was built
    ADDON_OTHER_RADIO,    // built for another radio, or for another RAM layout
    ADDON_OTHER_FIRMWARE, // it needs a newer firmware, or another version of the table
    ADDON_OTHER_BUILD,    // a native one of another build of the firmware: to be installed again
} addon_status_t;

int addon_scan(void); // the store read again: how many are there (their headers whole; the image is checked opening it)
int addon_count(void);
uint32_t addon_address(int index); // where it is in the window
bool addon_header(uint32_t address, addon_header_t *header);

// Whether a header read whole may be loaded into the RAM [address, address + size) with this firmware's table
addon_status_t addon_check(const addon_header_t *header, uint32_t address, uint32_t size);
// The add-on at a window address into the RAM (size bytes, which the firmware calls `ram_address`) and its variables
// cleared. ADDON_OK: its entry may be called
addon_status_t addon_load(uint32_t address, uint8_t *ram, uint32_t ram_address, uint32_t size, addon_header_t *header);

// The one with this id; false: not installed. Any task (addon_scan()'s list isn't used)
bool addon_find(const char *id, uint32_t *address, addon_header_t *header);

/*
 * The two places an add-on runs from (ckcpu.ld):
 *
 *   the add-on area     its own RAM, below the overlays: the receivers and the vocoder go on working. The games of the
 *                       SDK and the native ones with screens;
 *   the overlay RAM     for the large ones that receive (TETRA, SSTV): there instead of the vocoder or another receiver.
 *
 * A native add-on (ADDON_FLAG_NATIVE, src/modules/) stays in the area once loaded, with its variables, until another is
 * opened. addon_area_x(): the UI task's only.
 */
extern uint8_t __addon_area_start[], __addon_area_end[];   // ckcpu.ld
extern uint8_t __update_area_start[], __update_area_end[]; // the overlay RAM
#define ADDON_AREA_SIZE  ((uint32_t)(__addon_area_end - __addon_area_start))
#define ADDON_HEAVY_SIZE ((uint32_t)(__update_area_end - __update_area_start))

// What a native add-on begins with (module_main): its screens opened for arg, NULL from the menu
typedef void (*addon_native_t)(const void *arg);
void module_main(const void *arg);

bool addon_area_has(uint32_t address); // the native add-on installed there is loaded, whole
bool addon_area_is(const char *id);    // the same by its id: its functions may be called
addon_status_t addon_area_load(uint32_t address, addon_header_t *header);
// A native add-on something else runs besides its screens (a receiver, a task): stop() is called before its RAM is
// given away and again until it returns true. Set by it once loaded
void addon_area_set_stop(bool (*stop)(void));
bool addon_area_stopped(void); // true: nothing of it runs any more

#endif /* DM32_ADDON_H */
