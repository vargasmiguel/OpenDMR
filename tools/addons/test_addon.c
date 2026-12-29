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

/*
 * src/services/addon.c on a simulated data flash (tools/custom_data/flashsim.c): what is found in the store, what is
 * refused, and the RAM as an add-on gets it. tests/firmware/test_addon.py runs it.
 */

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "addon.h"
#include "crc.h"
#include "flashsim.h"

#define RAM_ADDRESS 0x44400u
#define RAM_SIZE    0x400u

// tools/addons/mkaddon.py build() of the bytes 0 - 15, checked there too: the two sides agree on the layout
static const uint8_t golden[] = {
    // golden
    0x48, 0x41, 0x4D, 0x41, 0x44, 0x44, 0x30, 0x31, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x44,
    0x04, 0x00, 0x10, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x04, 0x44, 0x04, 0x00, 0x88, 0xE2, 0xCE, 0xCE,
    0x67, 0x6F, 0x6C, 0x64, 0x65, 0x6E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x44, 0x6F, 0x72, 0x61, 0x64, 0x6F,
    0x20, 0xC3, 0xB1, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x31, 0x2E, 0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xDF, 0xDC,
    0xD2, 0x1A, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
};

static uint8_t *const store = &flashsim_memory[FLASH_WINDOW_BASE + ADDON_STORE_ADDRESS];
static uint8_t image[3 * FLASH_SECTOR_SIZE];
static uint8_t ram[RAM_SIZE + 16];
uint8_t __addon_area_start[1], __addon_area_end[1]; // ckcpu.ld: addon_area_load() isn't run here

#define BUILD 0x12345678u

uint32_t fwdata_build(void)
{
    return BUILD;
}

static addon_header_t header_of(const char *id, uint32_t size)
{
    addon_header_t h = {.target = ADDON_TARGET_DM32,
                        .api_major = ADDON_API_MAJOR,
                        .api_minor = ADDON_API_MINOR,
                        .load_address = RAM_ADDRESS,
                        .image_size = size,
                        .memory_size = size + 8,
                        .entry = RAM_ADDRESS};

    memcpy(h.magic, ADDON_MAGIC, sizeof(h.magic));
    snprintf(h.id, sizeof(h.id), "%s", id);
    snprintf(h.name, sizeof(h.name), "%s", id);
    h.image_crc = crc32(&CRC32_IEEE, image, size);
    return h;
}

static void put(uint32_t sector, addon_header_t h)
{
    uint8_t *at = store + (sector * FLASH_SECTOR_SIZE);

    h.header_crc = crc32(&CRC32_IEEE, (const uint8_t *)&h, offsetof(addon_header_t, header_crc));
    memcpy(at, &h, sizeof(h));
    memcpy(at + sizeof(h), image, h.image_size);
}

static addon_status_t load(uint32_t sector)
{
    addon_header_t h;

    memset(ram, 0xEE, sizeof(ram));
    return addon_load(ADDON_STORE_ADDRESS + (sector * FLASH_SECTOR_SIZE), ram, RAM_ADDRESS, RAM_SIZE, &h);
}

static void untouched(void)
{
    for (size_t i = 0; i < sizeof(ram); i++) {
        assert(ram[i] == 0xEE);
    }
}

int main(void)
{
    addon_header_t h;

    memset(flashsim_memory, 0xFF, FLASH_SIZE);
    for (size_t i = 0; i < sizeof(image); i++) {
        image[i] = (uint8_t)(i * 7);
    }
    assert(flash_init());
    assert((ADDON_STORE_ADDRESS + ADDON_STORE_SIZE) == 0x4FF000); // the OpenDMR DMR ID database after it
    assert(addon_scan() == 0);
    assert(load(0) == ADDON_DAMAGED);

    // the file as the tool makes it
    memcpy(store, golden, sizeof(golden));
    assert(addon_scan() == 1);
    assert(addon_header(addon_address(0), &h));
    assert((strcmp(h.id, "golden") == 0) && (strcmp(h.name, "Dorado \xC3\xB1") == 0) &&
           (strcmp(h.version, "1.2") == 0));
    assert(load(0) == ADDON_OK);
    for (int i = 0; i < 16; i++) {
        assert((ram[i] == i) && (ram[16 + i] == 0) && (ram[32 + i] == 0xEE)); // image, cleared, not its
    }

    // several, a gap, one longer than a sector with what looks like a header inside
    put(3, header_of("long", 2 * FLASH_SECTOR_SIZE));
    addon_header_t inner = header_of("inner", 64);
    inner.header_crc = crc32(&CRC32_IEEE, (const uint8_t *)&inner, offsetof(addon_header_t, header_crc));
    memcpy(store + (4 * FLASH_SECTOR_SIZE), &inner, sizeof(inner));
    put(63, header_of("last", 100)); // the store's last sector
    assert((addon_scan() == 3) && (addon_count() == 3));
    assert(addon_address(1) == (ADDON_STORE_ADDRESS + (3 * FLASH_SECTOR_SIZE)));
    assert(addon_address(2) == (ADDON_STORE_ADDRESS + (63 * FLASH_SECTOR_SIZE)));
    assert(load(63) == ADDON_OK);
    assert(load(3) == ADDON_DAMAGED); // more RAM than there is, and its image damaged
    untouched();

    // damaged: a header's bit, an image's bit
    store[(63 * FLASH_SECTOR_SIZE) + 130] ^= 1;
    assert((addon_scan() == 3) && (load(63) == ADDON_DAMAGED));
    store[(63 * FLASH_SECTOR_SIZE) + 40] ^= 1;
    assert(addon_scan() == 2);

    // past the store's end
    h = header_of("past", 64);
    h.image_size = FLASH_SECTOR_SIZE;
    put(63, h);
    assert(addon_scan() == 2);

    // refused before anything goes into the RAM
    for (int i = 0; i < 13; i++) {
        static const addon_status_t expected[] = {
            ADDON_OTHER_RADIO, ADDON_OTHER_RADIO, ADDON_OTHER_FIRMWARE, ADDON_OTHER_FIRMWARE, ADDON_OTHER_FIRMWARE,
            ADDON_DAMAGED,     ADDON_DAMAGED,     ADDON_DAMAGED,        ADDON_DAMAGED,        ADDON_DAMAGED,
            ADDON_OTHER_BUILD, ADDON_OK,          ADDON_OK,
        };

        h = header_of("changed", 64);
        switch (i) {
            case 0:
                h.target = 2;
                break;
            case 1:
                h.load_address += 4;
                break;
            case 2:
                h.api_major++;
                break;
            case 3:
                h.api_minor++;
                break;
            case 4:
                h.flags = 2;
                break;
            case 5:
                h.memory_size = RAM_SIZE + 1;
                break;
            case 6:
                h.memory_size = h.image_size - 1;
                break;
            case 7:
                h.entry = RAM_ADDRESS - 2;
                break;
            case 8:
                h.entry = RAM_ADDRESS + h.image_size;
                break;
            case 9:
                h.entry++;
                break;
            case 10:
                h.flags = ADDON_FLAG_NATIVE;
                h.firmware_build = BUILD + 1;
                break;
            case 11:
                h.flags = ADDON_FLAG_NATIVE;
                h.firmware_build = BUILD;
                break;
            default:
                break; // as it was: it loads
        }
        put(10, h);
        assert(load(10) == expected[i]);
        if (expected[i] != ADDON_OK) {
            untouched();
        }
    }

    // by its id
    uint32_t address = 0;

    assert(addon_find("changed", &address, &h) && (address == (ADDON_STORE_ADDRESS + (10 * FLASH_SECTOR_SIZE))));
    assert(!addon_find("change", &address, &h));

    // full: no more than ADDON_MAX listed
    for (uint32_t i = 0; i < 64; i++) {
        put(i, header_of("many", 64));
    }
    assert(addon_scan() == ADDON_MAX);
    printf("ok\n");
    return 0;
}
