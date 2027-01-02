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
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
 * INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef DM32_SPECTRUM_H
#define DM32_SPECTRUM_H

// The Spectrum add-on's measurements (app/spectrum_screen.c draws them and has the radio): the levels of a row of
// points, the noise floor they stand on, what is a signal over it, and the waterfall. No radio and no screen in here:
// tools/spectrum/test_spectrum.c runs it on the computer.
//
// A level is the raw RSSI of radio_sweep_read(), about 1 dB a step; 0: none read yet.

#include <stdbool.h>
#include <stdint.h>

#define SPECTRUM_POINTS  110 // 2 px each over the width the case doesn't hide (widgets.h WIDGET_SAFE)
#define SPECTRUM_ROWS    36  // passes the waterfall keeps
#define SPECTRUM_COLOURS 16  // a waterfall's point: 4 bits
#define SPECTRUM_LOOK    2   // points to each side that tell a signal's top: read before it is asked for

typedef struct {
    uint8_t count;  // points used
    uint8_t margin; // dB over the floor: a signal
    uint8_t level[SPECTRUM_POINTS];
    uint16_t floor_q4;                                // the noise floor, 16ths of a step; 0: no pass done yet
    uint8_t over[(SPECTRUM_POINTS + 7) / 8];          // the signals of the pass before (spectrum_pass())
    uint8_t skipped[(SPECTRUM_POINTS + 7) / 8];       // points left out of the detection
    uint8_t marks[(SPECTRUM_POINTS + 7) / 8];         // signals confirmed (spectrum_pass())
    uint8_t rows[SPECTRUM_ROWS][SPECTRUM_POINTS / 2]; // a ring, head the newest
    uint8_t head;
    uint8_t row_count;
    uint8_t held;       // the point listened to (spectrum_hold())
    uint8_t held_first; // the points its signal reaches, with their levels as last swept
    uint8_t held_last;
    uint8_t held_level[SPECTRUM_POINTS];
} spectrum_t;

void spectrum_reset(spectrum_t *s, int count); // another row of points: nothing read, the margin kept
// The same row moved by points (+: up in frequency): what was read moves with it
void spectrum_shift(spectrum_t *s, int points);

int spectrum_floor(const spectrum_t *s);     // raw; 0: not known yet
int spectrum_threshold(const spectrum_t *s); // the floor and the margin; 0: not known yet

void spectrum_skip(spectrum_t *s, int point, bool on);
bool spectrum_is_skipped(const spectrum_t *s, int point);
bool spectrum_is_marked(const spectrum_t *s, int point);

// The strongest signal whose top is in points first .. last: over the threshold, not skipped, higher than the points
// beside it (a strong transmitter's sides are not signals). -1: none
int spectrum_find(const spectrum_t *s, int first, int last);
// The middle of the signal at a point: of the points within 3 dB of it
int spectrum_centre(const spectrum_t *s, int point);

// A pass done: into the waterfall, the marks and the floor. Returns the strongest signal it confirmed, -1: none. One
// reading alone isn't enough (a spark, a motor): a point beside it stands out too, or it was there in the last pass
int spectrum_pass(spectrum_t *s);

int spectrum_colour(const spectrum_t *s, int level);              // 0 .. SPECTRUM_COLOURS - 1, from the floor up
int spectrum_row_colour(const spectrum_t *s, int age, int point); // age 0: the last pass done; -1: none that old

// The sweep stops and the receiver stays on a point: only its level is measured from here on. Each reading is a row of
// the waterfall: all the points its signal reaches go up and down with it, the rest stay as last swept
void spectrum_hold(spectrum_t *s, int point);
void spectrum_hold_row(spectrum_t *s, int level);

// The peak of a few points read closer together, each the sum of its readings (passes of them; 0: a point left out):
// the middle of what is near its strongest, weighted, in 1/16 of a point from the first. -1: nothing read
int32_t spectrum_peak(const uint16_t *sums, int count, int passes);
// The middle of the signal there by its two sides, in the same measure: where they have fallen as much from its top.
// They are steep and alike in FM, while the top is flat and, from a transmitter close by, the same reading on many
// points. noise: its floor, where the sides are no more the signal's. -1: a side is not in the points
int32_t spectrum_middle(const uint16_t *sums, int count, int passes, int noise);
// A curve through four points in a row: between b (at 0) and c (at of), never past the two
int spectrum_curve(int a, int b, int c, int d, int at, int of);

/* Standing on a signal the sweep found: is it one, and how long to stay */

typedef enum {
    SPECTRUM_STAY,
    SPECTRUM_OPEN,   // a signal: the audio on
    SPECTRUM_CLOSE,  // it stopped: the audio off, the wait for an answer runs
    SPECTRUM_RESUME, // nothing there, or the wait is over: the sweep goes on
} spectrum_action_t;

typedef struct {
    uint8_t threshold;
    bool confirmed;
    bool open;
    bool quiet; // under the threshold since quiet_ms
    uint8_t reads;
    uint8_t good;
    uint32_t quiet_ms;
} spectrum_listen_t;

void spectrum_listen_start(spectrum_listen_t *l, int threshold);
// A reading of the receiver there (a new one each time), now in ms; hang_ms: how long to wait once it stopped
spectrum_action_t spectrum_listen_read(spectrum_listen_t *l, uint8_t level, uint32_t now, uint32_t hang_ms);

#endif /* DM32_SPECTRUM_H */
