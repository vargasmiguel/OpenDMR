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
 * OpenDMR, service: the installed add-ons in the data flash, and their way into the RAM (addon.h). What calls them:
 * app/addon_screen.c.
 */

#include <string.h>
#include "crc.h"
#include "flash.h"
#include "fwdata.h"
#include "addon.h"

_Static_assert((ADDON_STORE_SIZE / FLASH_SECTOR_SIZE) <= UINT8_MAX, "store sectors as bytes");

static uint8_t sectors[ADDON_MAX]; // where each one found begins, in sectors from the store's start
static int found;

static bool ends(const char *s, size_t size)
{
    return (s[0] != '\0') && (memchr(s, '\0', size) != NULL);
}

bool addon_header(uint32_t address, addon_header_t *header)
{
    uint32_t end = ADDON_STORE_ADDRESS + ADDON_STORE_SIZE;

    if ((address < ADDON_STORE_ADDRESS) || (address > (end - sizeof(*header))) ||
        !flash_read(address, (uint8_t *)header->magic, sizeof(header->magic)) || // most sectors: no more is read
        (memcmp(header->magic, ADDON_MAGIC, sizeof(header->magic)) != 0)) {
        return false;
    }
    return flash_read(address, (uint8_t *)header, sizeof(*header)) &&
           (crc32(&CRC32_IEEE, (const uint8_t *)header, offsetof(addon_header_t, header_crc)) == header->header_crc) &&
           (header->image_size > 0) && (header->image_size <= (end - address - sizeof(*header))) &&
           ends(header->id, sizeof(header->id)) && ends(header->name, sizeof(header->name)) &&
           (memchr(header->version, '\0', sizeof(header->version)) != NULL);
}

int addon_scan(void)
{
    addon_header_t header;
    uint32_t offset = 0;

    found = 0;
    while ((offset < ADDON_STORE_SIZE) && (found < ADDON_MAX)) {
        uint32_t length = 1;

        if (addon_header(ADDON_STORE_ADDRESS + offset, &header)) {
            sectors[found++] = (uint8_t)(offset / FLASH_SECTOR_SIZE);
            length = sizeof(header) + header.image_size; // not looked for inside it
        }
        offset += ((length + FLASH_SECTOR_SIZE - 1) / FLASH_SECTOR_SIZE) * FLASH_SECTOR_SIZE;
    }
    return found;
}

int addon_count(void)
{
    return found;
}

uint32_t addon_address(int index)
{
    return ADDON_STORE_ADDRESS + (((index >= 0) && (index < found)) ? (sectors[index] * FLASH_SECTOR_SIZE) : 0);
}

addon_status_t addon_check(const addon_header_t *header, uint32_t address, uint32_t size)
{
    if (header->target != ADDON_TARGET_DM32) {
        return ADDON_OTHER_RADIO;
    }
    if ((header->api_major != ADDON_API_MAJOR) || (header->api_minor > ADDON_API_MINOR) ||
        ((header->flags & ~ADDON_FLAG_NATIVE) != 0)) {
        return ADDON_OTHER_FIRMWARE;
    }
    if ((header->flags & ADDON_FLAG_NATIVE) && (header->firmware_build != fwdata_build())) {
        return ADDON_OTHER_BUILD; // before the address: that of another build's area may differ
    }
    if (header->load_address != address) {
        return ADDON_OTHER_RADIO;
    }
    if ((header->memory_size > size) || (header->image_size > header->memory_size) || (header->entry < address) ||
        ((header->entry - address) >= header->image_size) || ((header->entry & 1) != 0)) {
        return ADDON_DAMAGED;
    }
    return ADDON_OK;
}

addon_status_t addon_load(uint32_t address, uint8_t *ram, uint32_t ram_address, uint32_t size, addon_header_t *header)
{
    if (!addon_header(address, header)) {
        return ADDON_DAMAGED;
    }

    addon_status_t status = addon_check(header, ram_address, size);

    if (status != ADDON_OK) {
        return status;
    }
    if (!flash_read(address + sizeof(*header), ram, header->image_size) ||
        (crc32(&CRC32_IEEE, ram, header->image_size) != header->image_crc)) { // what will run, as it is in the RAM
        return ADDON_DAMAGED;
    }
    memset(ram + header->image_size, 0, header->memory_size - header->image_size);
    return ADDON_OK;
}

bool addon_find(const char *id, uint32_t *address, addon_header_t *header)
{
    for (uint32_t offset = 0; offset < ADDON_STORE_SIZE;) {
        uint32_t length = 1;

        if (addon_header(ADDON_STORE_ADDRESS + offset, header)) {
            if (strcmp(header->id, id) == 0) {
                *address = ADDON_STORE_ADDRESS + offset;
                return true;
            }
            length = sizeof(*header) + header->image_size;
        }
        offset += ((length + FLASH_SECTOR_SIZE - 1) / FLASH_SECTOR_SIZE) * FLASH_SECTOR_SIZE;
    }
    return false;
}

/* The add-on area */

static struct {
    uint32_t address; // 0: none, or one of the SDK, loaded anew each time
    uint32_t crc;     // its image's: another may have been installed there since
    char id[ADDON_ID_SIZE];
    bool (*stop)(void);
} area;

bool addon_area_has(uint32_t address)
{
    addon_header_t header;

    return (area.address != 0) && (area.address == address) && addon_header(address, &header) &&
           (header.image_crc == area.crc) && (strcmp(header.id, area.id) == 0);
}

bool addon_area_is(const char *id)
{
    return (area.address != 0) && (strcmp(area.id, id) == 0);
}

addon_status_t addon_area_load(uint32_t address, addon_header_t *header)
{
    area.address = 0;
    area.stop = NULL;

    addon_status_t status =
        addon_load(address, __addon_area_start, (uint32_t)(uintptr_t)__addon_area_start, ADDON_AREA_SIZE, header);

    if ((status == ADDON_OK) && (header->flags & ADDON_FLAG_NATIVE)) {
        area.address = address;
        area.crc = header->image_crc;
        memcpy(area.id, header->id, sizeof(area.id));
    }
    return status;
}

void addon_area_set_stop(bool (*stop)(void))
{
    area.stop = stop;
}

bool addon_area_stopped(void)
{
    if (area.stop && !area.stop()) {
        return false;
    }
    area.stop = NULL;
    return true;
}
