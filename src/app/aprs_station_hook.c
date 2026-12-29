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
 * OpenDMR, app: what the firmware keeps of the APRS station's page (aprs_station.h): when it opens, the banner, and the
 * maps' names of the options. The page and the QR code (aprs_station.c, qr_screen.c) are the add-on "aprsqr"; without
 * it the stations heard are in Last heard and on the banner, as always.
 */

#include <string.h>

#include "addon.h"
#include "addon_screen.h"
#include "aprs_heard.h"
#include "aprs_station.h"
#include "channel_screen.h"
#include "dual_watch.h"
#include "extra_options.h"
#include "last_heard.h"
#include "lock_screen.h"
#include "position.h"
#include "qr_screen.h"
#include "radio.h"
#include "vfo_screen.h"

aprs_station_shown_t (*aprs_station_on_heard)(const char *callsign);

text_id_t qr_screen_map_name(uint8_t which)
{
    static const text_id_t NAMES[QR_MAPS] = {TEXT_QR_MAP_GEO, TEXT_QR_MAP_APPLE, TEXT_QR_MAP_GOOGLE, TEXT_QR_MAP_AMAP,
                                             TEXT_QR_MAP_OSM};

    return NAMES[(which < QR_MAPS) ? which : QR_MAP_GEO];
}

// The banner (the last heard entry has the station's position and text)
static void banner_station(const char *callsign)
{
    static last_heard_entry_t entry; // not on the UI task's stack
    char right[24] = "";
    int at = last_heard_find(0, LAST_HEARD_TS_APRS, callsign);

    if ((at < 0) || !last_heard_get(at, &entry)) {
        return;
    }
    if (entry.has_location) {
        position_format(right, sizeof(right), entry.latitude_e5, entry.longitude_e5);
    }
    ui_notify_banner(entry.text, right, entry.talker_alias, APRS_HEARD_BANNER_MS,
                     extra_option(EXTRA_OPTION_APRS_POPUP_PAGE));
}

void aprs_station_open(const last_heard_entry_t *e)
{
    aprs_station_arg_t arg = {.what = APRS_STATION_ENTRY, .entry = e};

    addon_open("aprsqr", &arg);
}

void aprs_station_open_position(const char *name, int32_t latitude_e5, int32_t longitude_e5)
{
    aprs_station_arg_t arg = {
        .what = APRS_STATION_POSITION, .callsign = name, .latitude_e5 = latitude_e5, .longitude_e5 = longitude_e5};

    addon_open("aprsqr", &arg);
}

static bool home_on_top(void)
{
    const ui_screen_t *top = ui_top_screen();

    return (top == &channel_screen) || (top == &vfo_screen) || (top == &dual_watch_screen);
}

static aprs_station_shown_t tell_page(const char *callsign)
{
    return (addon_area_is("aprsqr") && aprs_station_on_heard) ? aprs_station_on_heard(callsign)
                                                              : APRS_STATION_NOT_ON_TOP;
}

bool aprs_station_hook(const ui_event_t *ev)
{
    char callsign[LAST_HEARD_TEXT_SIZE];

    if ((ev->type != UI_EVENT_DATA) || !(ev->what & UI_DATA_APRS_HEARD)) {
        return false;
    }
    if (!aprs_heard_take_station(callsign, sizeof(callsign))) {
        return false;
    }

    aprs_station_shown_t shown = tell_page(callsign);

    if (shown == APRS_STATION_SHOWN) {
        return true;
    }
    // The full page only with its option, and only over the home screens (the channel screen included): elsewhere
    // the banner, its menu key opening the page (banner_open())
    if ((shown == APRS_STATION_BANNER) || !extra_option(EXTRA_OPTION_APRS_POPUP_PAGE) ||
        lock_screen_is_keypad_locked() || radio_is_transmitting() || !home_on_top() || !addon_installed("aprsqr")) {
        banner_station(callsign);
        return false;
    }

    aprs_station_arg_t arg = {.what = APRS_STATION_HEARD, .callsign = callsign};

    return addon_open("aprsqr", &arg);
}

// An APRS station's banner (aprs_heard.c): its page, from the banner's menu key, or automatic with the popup option
// Page: then only over the home screens (the channel, VFO and dual watch; not in a menu or while transmitting). A
// page shown already shows the station instead.
static bool banner_open(const char *call, bool automatic)
{
    if (lock_screen_is_keypad_locked() ||
        (automatic &&
         (radio_is_transmitting() || !addon_installed("aprsqr") ||
          !(home_on_top() || (addon_area_is("aprsqr") && ui_uses(__addon_area_start, __addon_area_end)))))) {
        return false;
    }

    aprs_station_arg_t arg = {.what = APRS_STATION_BANNER_KEY, .callsign = call, .automatic = automatic};

    return addon_open("aprsqr", &arg);
}

void aprs_station_init(void)
{
    ui_set_banner_action(banner_open);
}
