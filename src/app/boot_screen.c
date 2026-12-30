/*
 * Copyright (C) 2026 Junqiang Shi, VA3BPF / BG8AM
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
 * OpenDMR, screen: boot splash screen (boot_screen.c).
 * Shown at power on when the "Boot screen" radio option (SETTINGS_BIT_BOOT_SCREEN) is enabled: the user's 240x320
 * 4-bpp image of custom_data (CUSTOM_DATA_TYPE_BOOT_IMAGE), or without one this version's own, Pascal the dog.
 */

#include <stddef.h>
#include "framebuffer.h"
#include "flash.h"
#include "custom_data.h"
#include "settings.h"
#include "theme.h"
#include "display.h"
#include "draw.h"
#include "fonts.h"
#include "paint.h"
#include "pascal.h"
#include "peperina.h"
#include "ui.h"
#include "boot_screen.h"

#define BOOT_SPLASH_DISPLAY_MS 1800
#define BOOT_PALETTE_COLORS    16
#define BOOT_PALETTE_BYTES     (BOOT_PALETTE_COLORS * sizeof(uint16_t))
#define BOOT_IMAGE_BLOCK_BYTES (BOOT_PALETTE_BYTES + FB_PALETTE_IMAGE_BYTES)
#define BOOT_RULE_X            62 // the line under the name
#define BOOT_ROW_BYTES         (FB_WIDTH / 2)

static bool has_custom_image(uint32_t *out_address)
{
    uint32_t length = 0;
    uint32_t address = custom_data_find(CUSTOM_DATA_TYPE_BOOT_IMAGE, &length);
    uint16_t head[2];

    if ((address == 0) || (length != BOOT_IMAGE_BLOCK_BYTES) ||
        !flash_read(address, (uint8_t *)head, sizeof(head)) ||
        ((head[0] == 0xFFFF) && (head[1] == 0xFFFF))) {
        return false;
    }
    if (out_address) {
        *out_address = address;
    }
    return true;
}

static void enter(void *arg)
{
    (void)arg;
    ui_timer_start(BOOT_SPLASH_DISPLAY_MS);
}

static void leave(void)
{
    ui_timer_stop();
    theme_set(theme_current());
    display_theme_apply();
}

static bool handle(const ui_event_t *ev)
{
    if ((ev->type == UI_EVENT_TIMER) || (ev->type == UI_EVENT_KEY_PRESS)) {
        ui_pop();
        return true;
    }
    return false;
}

static void draw_centred(int32_t y, const char *text, const font_t *font, uint32_t rgb888)
{
    font_draw_text(FB_WIDTH / 2, y, text, font, FONT_ALIGN_CENTER, paint_rgb(rgb888));
}

// This version's name, what it comes from, and the dog it is named after, sitting on the bottom edge
static void draw_pascal(void)
{
    const int32_t top = FB_HEIGHT - PASCAL_HEIGHT;
    uint16_t palette[BOOT_PALETTE_COLORS];
    uint16_t row[PASCAL_WIDTH];

    fb_fill(0, 0, FB_WIDTH, FB_HEIGHT, paint_rgb(PASCAL_BACKGROUND));
    fb_draw_levels((FB_WIDTH - PASCAL_NAME_WIDTH) / 2, 18, pascal_name, PASCAL_NAME_WIDTH, PASCAL_NAME_HEIGHT,
                   paint_rgb(0xF6F8F3));
    fb_fill(BOOT_RULE_X, 66, FB_WIDTH - BOOT_RULE_X, 69, paint_rgb(0xFF7300));
    draw_centred(74, PASCAL_CALL, &font_roboto22, 0xFF9640);
    draw_centred(100, PASCAL_FROM, &font_roboto14, 0xD3DEC9);

    for (int32_t i = 0; i < BOOT_PALETTE_COLORS; i++) {
        palette[i] = paint_rgb(pascal_palette[i]);
    }
    for (int32_t y = (fb_window_top() > top) ? fb_window_top() : top; y < fb_window_bottom(); y++) {
        const uint8_t *packed = &pascal_pixels[(y - top) * PASCAL_ROW_BYTES];

        for (int32_t i = 0; i < PASCAL_ROW_BYTES; i++) {
            row[2 * i] = palette[packed[i] >> 4];
            row[(2 * i) + 1] = palette[packed[i] & 0x0F];
        }
        fb_draw_row((FB_WIDTH - PASCAL_WIDTH) / 2, y, row, PASCAL_WIDTH);
    }
}

// The rows of the current strip, read from the image one at a time and turned into colours by its palette
static void draw(void)
{
    uint32_t address = 0;
    uint16_t custom_palette[BOOT_PALETTE_COLORS];
    uint8_t packed[BOOT_ROW_BYTES];
    uint16_t row[FB_WIDTH];

    // Custom boot image format: 32 bytes palette (16x uint16_t) + 38400 bytes 4-bpp pixel data (high nibble first)
    if (!has_custom_image(&address)) {
        draw_pascal();
        return;
    }
    if (!flash_read(address, (uint8_t *)custom_palette, sizeof(custom_palette))) {
        return;
    }
    for (int32_t y = fb_window_top(); y < fb_window_bottom(); y++) {
        if (!flash_read(address + BOOT_PALETTE_BYTES + ((uint32_t)y * BOOT_ROW_BYTES), packed, sizeof(packed))) {
            return;
        }
        for (int32_t i = 0; i < BOOT_ROW_BYTES; i++) {
            row[2 * i] = custom_palette[packed[i] >> 4];
            row[(2 * i) + 1] = custom_palette[packed[i] & 0x0F];
        }
        fb_draw_row(0, y, row, FB_WIDTH);
    }
}

const ui_screen_t boot_screen = {
    .enter = enter,
    .leave = leave,
    .handle = handle,
    .draw = draw,
    .channel = NULL,
};

const ui_screen_t *boot_screen_start(void)
{
    if (settings_valid() && (settings.bitfield_options & SETTINGS_BIT_BOOT_SCREEN)) {
        return &boot_screen;
    }
    return NULL;
}
