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

// What the firmware keeps of TETRA (#669, tetra_radio.h): its start and stop with the channel, the last result and the
// voice's switch. The receiver itself is the add-on "tetra" (tetra_receiver.c), loaded into the overlay RAM when a TETRA
// channel is tuned, as the P25 and M17 decoders are; without it a TETRA channel is silent, and a notice says why.

#include <string.h>

#include "FreeRTOS.h"
#include "task.h"
#include "addon.h"
#include "afrx.h"
#include "leds.h"
#include "p25_phy.h"
#include "systime.h"
#include "trx.h"
#include "ui.h"
#include "vocoder.h"
#include "tetra_radio.h"

#define TELL_MS 60000 // the notice again at most so often: a scan comes back to its TETRA channels all the time

volatile tetra_radio_stats_t tetra_radio_stats;
volatile tetra_result_t tetra_radio_view;
volatile uint32_t tetra_radio_inject_at, tetra_radio_inject_n;

static volatile bool voice_on; // not saved: off at power on (the UI task writes, the receiver reads)
static bool call_led;          // the green LED lit for a call

// The receiver's, taken from the add-on by tetra_radio_load(). afrx_start() reads the first two before it
static afrx_ops_t ops = {
    .bw = AFREC_BW_FLAT, // no band-pass, no de-emphasis
    .rate = AFREC_38K4,  // the recording as it comes
    .overlay = OVERLAY_TETRA,
};

void tetra_radio_set_voice(bool on)
{
    voice_on = on;
}

bool tetra_radio_voice(void)
{
    return voice_on;
}

// The green LED with a call, played or not: set again each time (the playback turns it off between its frames, the
// DMR engine under the receiver at times)
void tetra_radio_led(bool call)
{
    if (call || call_led) {
        leds_green(call);
        call_led = call;
    }
}

static void no_init(void)
{
}

static void no_samples(int16_t *x, int n)
{
    (void)x;
    (void)n;
}

// overlay_use(): the overlay RAM is this receiver's from now on
void tetra_radio_load(void)
{
    static addon_header_t header;
    uint32_t address;

    if (addon_find("tetra", &address, &header) &&
        (addon_load(address, __update_area_start, (uint32_t)__update_area_start, ADDON_HEAVY_SIZE, &header) ==
         ADDON_OK)) {
        const afrx_ops_t *loaded = NULL;

        ((addon_native_t)header.entry)(&loaded);
        ops = *loaded;
        return;
    }
    // damaged: it runs and hears nothing
    ops = (afrx_ops_t){
        .bw = AFREC_BW_FLAT,
        .rate = AFREC_38K4,
        .ring = (int16_t *)__update_area_start,
        .ring_n = 1024,
        .overlay = OVERLAY_TETRA,
        .rx_init = no_init,
        .samples = no_samples,
    };
}

static void tell_missing(void)
{
    static uint32_t told_ms;
    static bool told;
    uint32_t now = systime_get_ms();

    if (!told || ((now - told_ms) >= TELL_MS)) {
        told = true;
        told_ms = now;
        ui_notify_text(TEXT_ADDON_MISSING, "TETRA", UI_NOTICE_ERROR, 3000);
    }
}

void tetra_radio_start(void)
{
    taskENTER_CRITICAL();
    memset((void *)&tetra_radio_view, 0, sizeof(tetra_radio_view));
    taskEXIT_CRITICAL();

    static addon_header_t header;
    uint32_t address;

    if (!addon_find("tetra", &address, &header) ||
        (addon_check(&header, (uint32_t)__update_area_start, ADDON_HEAVY_SIZE) != ADDON_OK)) {
        tell_missing();
        return;
    }
    trx_wide_baseband(true);
    (void)afrx_start(&ops);
}

void tetra_radio_stop(void)
{
    if (afrx_running(&ops)) {
        afrx_stop();
    }
    tetra_radio_led(false);
    trx_wide_baseband(false);
}

void tetra_radio_result(tetra_result_t *out)
{
    taskENTER_CRITICAL();
    memcpy(out, (const void *)&tetra_radio_view, sizeof(*out));
    taskEXIT_CRITICAL();
}

bool tetra_radio_cell(tetra_result_t *out)
{
    if (!afrx_running(&ops)) {
        return false;
    }
    tetra_radio_result(out);
    return out->locked && out->cell.sync_valid;
}

bool tetra_radio_call(void)
{
    tetra_result_t r;

    return tetra_radio_cell(&r) && r.call.active && (r.call.carrier == TETRA_CARRIER_SAME) && !r.encrypted &&
           r.wanted;
}
