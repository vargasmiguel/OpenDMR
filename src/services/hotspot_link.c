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
 * OpenDMR, service: what the firmware keeps of the DMR hotspot (hotspot.h). The hotspot itself is the add-on "hotspot"
 * (hotspot.c); here the cable link's interrupt recognizes the frames of an MMDVM host. The first ones, before the add-on
 * is loaded, only ask for it (the host repeats them until it is answered); then they go into its queue.
 */

#include <string.h>

#include "FreeRTOS.h"
#include "task.h"
#include "dmr_compat.h"
#include "hal.h"
#include "settings.h"
#include "systime.h"
#include "ui.h"
#include "hotspot.h"

#define FRAME_START  0xE0 // MMDVM
#define FRAME_GAP_MS 100  // a frame that stopped short: dropped

volatile bool hotspot_running;
volatile bool hotspot_asked;

static const hotspot_module_t *volatile module; // NULL: not loaded
static hotspot_queue_t *volatile filling;       // the queue the frame being received goes into, NULL: none
static uint16_t position;
static uint16_t length;
static uint32_t last_ms;
static bool told;

bool RAM_CODE hotspot_rx_byte(uint8_t c, bool frame_start)
{
    uint32_t now = systime_get_ms();

    if ((position != 0) && ((now - last_ms) > FRAME_GAP_MS)) {
        position = 0;
    }
    last_ms = now;
    // A frame starts with its start byte, no CPS or debug request does: those stay the cable link's, also while the
    // hotspot runs (dm32dbg.py)
    if ((position == 0) &&
        !(frame_start && (c == FRAME_START) && (hotspot_running || (settings.hotspot_type != HOTSPOT_TYPE_OFF)))) {
        return false;
    }
    if (position == 0) {
        filling = module ? module->queue : NULL;
    }

    hotspot_queue_t *q = filling;

    if (q) {
        q->current[position % HOTSPOT_FRAME_MAX] = c;
    }
    position++;
    if (position == 2) {
        length = c; // the whole frame
        if (length < 3) {
            position = 0;
        }
    } else if ((position >= 3) && (position >= length)) {
        position = 0;
        if (!q) {
            hotspot_asked = true; // hotspot_link_tick() tells the UI
            return true;
        }
        if ((uint8_t)(q->in - q->out) < HOTSPOT_QUEUE_FRAMES) {
            memcpy(q->frames[q->in % HOTSPOT_QUEUE_FRAMES], q->current, length);
            q->in++;
        }

        BaseType_t woken = pdFALSE;

        vTaskNotifyGiveFromISR(*module->task, &woken);
        portYIELD_FROM_ISR(woken);
    }
    return true;
}

void hotspot_link(const hotspot_module_t *loaded)
{
    taskENTER_CRITICAL();
    module = loaded;
    filling = NULL;
    position = 0;
    taskEXIT_CRITICAL();
}

void hotspot_link_tick(void)
{
    if (!hotspot_asked) {
        told = false;
    } else if (!told && !hotspot_running) {
        ui_event_t ev = {.type = UI_EVENT_DATA, .what = UI_DATA_HOTSPOT};

        told = ui_post(&ev);
    }
}

void hotspot_forget(void)
{
    hotspot_asked = false;
}

bool hotspot_wanted(void)
{
    return hotspot_asked;
}

bool hotspot_active(void)
{
    return hotspot_running;
}

// From the HR_C7000 task, a frame received (hrc7000Tick())
void hotspotRxFrameHandler(uint8_t *frame)
{
    const hotspot_module_t *m = module;

    if (m) {
        m->rx_frame(frame);
    }
}
