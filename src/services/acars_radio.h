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

// The ACARS receiver (#759): on a channel marked CODEPLUG_ACARS (acars_screen.c, mode AM, receive only) the FD6818's
// AM audio goes through the baseband into the modem's recording, acars_demod.c finds the messages in it. All of it is the
// add-on "acars" (src/modules/acars.c), its state in the add-on area. The messages wait here until the screen stores them
// (acars_store_tick()).
#ifndef DM32_ACARS_RADIO_H
#define DM32_ACARS_RADIO_H

#include <stdbool.h>
#include <stdint.h>

#include "acars_demod.h"

typedef struct {
    uint32_t halves, missed, busy_us_max, busy_us_sum; // afrx (the CPU: busy_us_sum / halves of 6.67 ms)
    acars_stats_t frames; // since the receiver started
    uint32_t dropped;     // messages lost: the queue full
} acars_radio_stats_t;
extern volatile acars_radio_stats_t acars_radio_stats;

bool acars_radio_start(void); // false: the recording is another's
void acars_radio_stop(void);

// How the radio task (radio_rx.c) starts and stops it: set by the add-on once loaded, NULL when it isn't
typedef struct {
    bool (*start)(void);
    void (*stop)(void);
} acars_receiver_t;
extern const acars_receiver_t *volatile acars_receiver;
void acars_radio_module(void); // the add-on: sets it

bool acars_radio_running(void);
bool acars_radio_receiving(void); // in a message now
// The next message received, once, and its signal; false: none
bool acars_radio_get(acars_message_t *m, int *dbm);

#endif
