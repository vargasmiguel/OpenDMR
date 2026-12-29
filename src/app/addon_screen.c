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
 * OpenDMR, screen: the installed add-ons, and the one that is open (services/addon.h, docs/addons.md).
 *
 * An add-on runs in the UI task from the overlay RAM, which the software receivers and the vocoder also use. So it is
 * opened in steps: the screen asks for no channel (every receiver stops), waits until the radio task has done that,
 * takes the RAM (overlay_lend(): from then on no receiver that needs it starts), and loads. Then FM is received again
 * (the FD6818 plays it without the CPU), without what the CPU adds to it: APRS, noise reduction, bass and treble, DTMF.
 * On a channel of any other mode the receiver stays off until the add-on is left.
 *
 * Whatever goes over it or takes it off the screen (a message, the CPS, the hotspot, home) unloads it first; back on
 * top, it is loaded again and starts anew. No call into it is ever under way then: its functions are called from here
 * only, and the one thing it can ask for that changes the screens, close(), is done after they return.
 */

#include <stdio.h>
#include <string.h>
#include "addon.h"
#include "font.h"
#include "fonts.h"
#include "framebuffer.h"
#include "language.h"
#include "paint.h"
#include "radio.h"
#include "sound.h"
#include "systime.h"
#include "text.h"
#include "theme.h"
#include "ui.h"
#include "vocoder.h"
#include "widgets.h"
#include "addon_screen.h"

#define POLL_MS   20  // how often the radio is looked at while its receivers stop
#define SETTLED   2   // looks in a row with it off, before the RAM is taken
#define POLLS_MAX 100 // 2 s: then "busy"

extern uint8_t __update_area_start[], __update_area_end[]; // ckcpu.ld: the overlay RAM

typedef enum {
    ADDON_CLOSED,
    ADDON_WAITING, // for the receivers to stop
    ADDON_RUNNING, // in the RAM, which is lent
    ADDON_REFUSED, // message: why
} addon_state_t;

static struct {
    addon_state_t state;
    uint32_t address; // in the store
    uint8_t polls;
    uint8_t settled;
    bool closing; // it called close()
    text_id_t message;
    const addon_app_t *app;
    char name[sizeof(((addon_header_t *)0)->name)];
} open;

static uint32_t kept[ADDON_KEEP_SIZE / sizeof(uint32_t)]; // api keep(): of the last one opened
static char kept_id[ADDON_ID_SIZE];

/* The table (addon_api.h) */

static const font_t *font_of(int font)
{
    static const font_t *const fonts[ADDON_FONT_COUNT] = {
        [ADDON_FONT_12] = &font_roboto12,           [ADDON_FONT_14] = &font_roboto14, [ADDON_FONT_17] = &font_roboto17,
        [ADDON_FONT_17_BOLD] = &font_roboto17_bold, [ADDON_FONT_20] = &font_roboto20,
    };

    return ((font >= 0) && (font < ADDON_FONT_COUNT)) ? fonts[font] : &font_roboto17;
}

static void api_close(void)
{
    open.closing = true;
}

static void api_draw_text(int32_t x, int32_t y, const char *string, int font, int align, uint16_t colour)
{
    font_align_t a = (align == ADDON_ALIGN_CENTER)  ? FONT_ALIGN_CENTER
                     : (align == ADDON_ALIGN_RIGHT) ? FONT_ALIGN_RIGHT
                                                    : FONT_ALIGN_LEFT;

    font_draw_text(x, y, string, font_of(font), a, colour);
}

static int32_t api_text_width(const char *string, int font)
{
    return font_text_width(font_of(font), string);
}

static void api_draw_status_bar(void)
{
    bars_status_t bar = {0};

    bars_draw_status(&bar);
}

static const char *api_text(const char *name, const char *fallback)
{
    int id = language_find_text(name);

    return (id >= 0) ? text((text_id_t)id) : fallback;
}

static void api_sound(int sound)
{
    static const int16_t *const sounds[ADDON_SOUND_COUNT] = {
        [ADDON_SOUND_KEY] = SOUND_KEY,
        [ADDON_SOUND_ACK] = SOUND_ACK,
        [ADDON_SOUND_ERROR] = SOUND_ERROR,
    };

    if ((sound >= 0) && (sound < ADDON_SOUND_COUNT)) {
        sound_play(sounds[sound]);
    }
}

static void *api_keep(void)
{
    return kept;
}

static const addon_api_t api = {
    .major = ADDON_API_MAJOR,
    .minor = ADDON_API_MINOR,
    .target = ADDON_TARGET_DM32,
    .width = FB_WIDTH,
    .height = FB_HEIGHT,
    .top = WIDGET_MAIN_TOP,
    .bottom = WIDGET_HINT_BAR_TOP,
    .margin = WIDGET_MARGIN,
    .close = api_close,
    .timer_start = ui_timer_start,
    .timer_stop = ui_timer_stop,
    .millis = systime_get_ms,
    .colour = paint_rgb,
    .fill = paint_fill,
    .round_rect = paint_round_rect,
    .draw_text = api_draw_text,
    .text_width = api_text_width,
    .draw_status_bar = api_draw_status_bar,
    .draw_keys = bars_draw_keys,
    .text = api_text,
    .format = snprintf,
    .sound = api_sound,
    .keep = api_keep,
};

/* The open one */

static void refuse(text_id_t message)
{
    open.state = ADDON_REFUSED;
    open.message = message;
}

// p: code or constants of the image just loaded
static bool in_image(const void *p, uint32_t length, const addon_header_t *header)
{
    uint32_t offset = (uint32_t)p - header->load_address;

    return ((uint32_t)p >= header->load_address) && (offset < header->image_size) &&
           (length <= (header->image_size - offset));
}

static bool is_code(const void *p, const addon_header_t *header)
{
    return in_image(p, 2, header) && (((uint32_t)p & 1) == 0);
}

static bool app_is_valid(const addon_app_t *app, const addon_header_t *header)
{
    return in_image(app, sizeof(*app), header) && (((uint32_t)app & 3) == 0) &&
           is_code((const void *)app->enter, header) && is_code((const void *)app->handle, header) &&
           is_code((const void *)app->draw, header) && (!app->leave || is_code((const void *)app->leave, header));
}

// The RAM is lent
static addon_status_t start(void)
{
    static addon_header_t header; // not on the UI task's stack
    addon_status_t status = addon_load(open.address, __update_area_start, (uint32_t)__update_area_start,
                                       (uint32_t)(__update_area_end - __update_area_start), &header);

    if (status != ADDON_OK) {
        return status;
    }
    open.app = ((const addon_app_t *(*)(const addon_api_t *))header.entry)(&api);
    if (!app_is_valid(open.app, &header)) {
        return ADDON_DAMAGED;
    }
    if (memcmp(kept_id, header.id, sizeof(kept_id)) != 0) {
        memcpy(kept_id, header.id, sizeof(kept_id));
        memset(kept, 0, sizeof(kept));
    }
    return ADDON_OK;
}

static void try_start(void)
{
    static const text_id_t messages[] = {
        [ADDON_DAMAGED] = TEXT_ADDON_DAMAGED,
        [ADDON_OTHER_RADIO] = TEXT_ADDON_OTHER_RADIO,
        [ADDON_OTHER_FIRMWARE] = TEXT_ADDON_OTHER_FIRMWARE,
    };

    open.settled = radio_is_off() ? (open.settled + 1) : 0;
    if ((open.settled < SETTLED) || !overlay_lend()) {
        if (++open.polls >= POLLS_MAX) {
            refuse(TEXT_ADDON_BUSY);
        } else {
            ui_timer_start(POLL_MS);
        }
        return;
    }

    addon_status_t status = start();

    if (status != ADDON_OK) {
        overlay_release();
        refuse(messages[status]);
        return;
    }
    open.state = ADDON_RUNNING;
    open.closing = false;
    open.app->enter();
}

static void enter(void *arg)
{
    (void)arg; // open.address and open.name: addon_pick()
    open.state = ADDON_WAITING;
    open.polls = 0;
    open.settled = 0;
    ui_timer_start(POLL_MS); // the UI task gives the radio its new channel (none) once this event is done
}

static void leave(void)
{
    if (open.state == ADDON_RUNNING) {
        if (open.app->leave) {
            open.app->leave();
        }
        open.app = NULL;
        overlay_release();
    }
    open.state = ADDON_CLOSED;
}

static uint8_t key_of(uint8_t key)
{
    int digit = ui_key_digit(key);

    if (digit >= 0) {
        return (uint8_t)digit;
    }
    switch (key) {
        case UI_KEY_STAR:
            return ADDON_KEY_STAR;
        case UI_KEY_HASH:
            return ADDON_KEY_HASH;
        case UI_KEY_GREEN:
            return ADDON_KEY_OK;
        case UI_KEY_RED:
            return ADDON_KEY_BACK;
        case UI_KEY_UP:
            return ADDON_KEY_UP;
        case UI_KEY_DOWN:
            return ADDON_KEY_DOWN;
        case UI_KEY_LEFT:
            return ADDON_KEY_LEFT;
        case UI_KEY_RIGHT:
            return ADDON_KEY_RIGHT;
        case UI_KEY_SK1:
            return ADDON_KEY_SIDE1;
        case UI_KEY_SK2:
            return ADDON_KEY_SIDE2;
        default: // the PTT too
            return ADDON_KEY_NONE;
    }
}

// The event as the add-ons know it; false: not one for them
static bool event_of(const ui_event_t *ev, addon_event_t *out)
{
    out->key = ADDON_KEY_NONE;
    out->steps = 0;
    switch (ev->type) {
        case UI_EVENT_KEY_PRESS:
            out->type = ADDON_EVENT_KEY_PRESS;
            break;
        case UI_EVENT_KEY_LONG:
            out->type = ADDON_EVENT_KEY_LONG;
            break;
        case UI_EVENT_KEY_REPEAT:
            out->type = ADDON_EVENT_KEY_REPEAT;
            break;
        case UI_EVENT_KEY_RELEASE:
            out->type = ADDON_EVENT_KEY_RELEASE;
            break;
        case UI_EVENT_ROTARY:
            out->type = ADDON_EVENT_ROTARY;
            out->steps = ev->steps;
            return true;
        case UI_EVENT_TIMER:
            out->type = ADDON_EVENT_TIMER;
            return true;
        default:
            return false;
    }
    out->key = key_of(ev->key);
    return out->key != ADDON_KEY_NONE;
}

static bool handle(const ui_event_t *ev)
{
    bool changed = false;

    if (open.state == ADDON_RUNNING) {
        addon_event_t event;

        if (event_of(ev, &event)) {
            changed = open.app->handle(&event);
        } else if ((ev->type == UI_EVENT_DATA) && (ev->what & (UI_DATA_BATTERY | UI_DATA_TIME))) {
            changed = true; // the status bar
        }
    } else if ((open.state == ADDON_WAITING) && (ev->type == UI_EVENT_TIMER)) {
        try_start();
        changed = (open.state != ADDON_WAITING);
    } else if ((ev->type == UI_EVENT_KEY_PRESS) && (ev->key == UI_KEY_RED)) {
        ui_pop();
        return true;
    }
    if ((open.state == ADDON_RUNNING) && open.closing) {
        ui_pop(); // leave(): out of the RAM, none of its functions under way
    }
    return changed;
}

static void draw(void)
{
    if (open.state == ADDON_RUNNING) {
        open.app->draw();
        return;
    }
    api_draw_status_bar();
    bars_draw_title(open.name, NULL);
    font_draw_text(FB_WIDTH / 2, FB_HEIGHT / 2, text((open.state == ADDON_REFUSED) ? open.message : TEXT_ADDON_OPENING),
                   &font_roboto17, FONT_ALIGN_CENTER, theme_colour(THEME_COLOUR_TEXT));
    bars_draw_keys(NULL, text(TEXT_UI_BACK));
}

static const codeplug_channel_t *channel(void)
{
    if (open.state == ADDON_WAITING) {
        return NULL;
    }
    if (open.state == ADDON_RUNNING) {
        const codeplug_channel_t *under = ui_channel_under();

        // the hotspot's (kept) and none: as they are
        return (!under || (under == UI_CHANNEL_KEPT) || (under->mode == CODEPLUG_MODE_FM)) ? under : NULL;
    }
    return UI_CHANNEL_UNDER;
}

static const ui_screen_t addon_screen = {
    .enter = enter,
    .leave = leave,
    .handle = handle,
    .draw = draw,
    .channel = channel,
};

/* The list */

static int list_count(void)
{
    return addon_scan(); // read again each time: one installed or removed over the cable while it shows
}

static void list_name(int index, char *buffer, size_t size)
{
    addon_header_t header;

    snprintf(buffer, size, "%s", addon_header(addon_address(index), &header) ? header.name : "");
}

static void list_version(int index, char *buffer, size_t size)
{
    addon_header_t header;

    snprintf(buffer, size, "%s", addon_header(addon_address(index), &header) ? header.version : "");
}

static void list_pick(int index)
{
    open.address = addon_address(index);
    list_name(index, open.name, sizeof(open.name));
    ui_push(&addon_screen, NULL);
}

const ui_pick_list_t addon_list = {
    .title = TEXT_ADDONS,
    .icon = ICONS_CHANNEL,
    .count = list_count,
    .name = list_name,
    .value = list_version,
    .pick = list_pick,
    .action = TEXT_UI_OPEN,
};
