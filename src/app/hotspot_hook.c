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
 * OpenDMR, app: the hotspot screen opened when a host asks for it (hotspot_screen.h): it is the add-on "hotspot"
 * (src/modules/hotspot.c). Without it a notice says so, once a minute while the host goes on asking.
 */

#include "addon.h"
#include "addon_screen.h"
#include "hotspot.h"
#include "systime.h"
#include "vocoder.h"
#include "hotspot_screen.h"

#define TELL_MS 60000

bool hotspot_screen_hook(const ui_event_t *ev)
{
    static uint32_t told_ms;
    static bool told;

    if ((ev->type != UI_EVENT_DATA) || !(ev->what & UI_DATA_HOTSPOT) || !hotspot_wanted() || hotspot_active()) {
        return false;
    }
    if (told && ((systime_get_ms() - told_ms) < TELL_MS)) {
        hotspot_forget();
        return false;
    }
    if (overlay_lent()) {
        ui_home(); // the hotspot's YSF receiver needs that RAM
    }
    if (!addon_open("hotspot", NULL)) {
        told = true;
        told_ms = systime_get_ms();
        hotspot_forget();
    }
    return false;
}
