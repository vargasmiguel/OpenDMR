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

/*
 * OpenDMR, service: what the Spectrum add-on makes of the sweep's readings (spectrum.h).
 *
 * The noise floor is the lowest quarter of a pass, so the signals in it don't lift it. It follows slowly, so that one
 * pass doesn't move the threshold; a change larger than FLOOR_JUMP (the antenna taken off, another band) at once, or
 * the waterfall would stay all dark or all bright for a while.
 */

#include <string.h>
#include "spectrum.h"

#define FLOOR_WEIGHT    4
#define FLOOR_JUMP      10 // dB
#define TOP_DB          3  // points this close to the strongest are its top
#define TOP_POINTS      8
#define SIDE_POINTS     4 // is_side_of_skipped()
#define SIDE_DB         15
#define SIDE_SHADE_FROM 8 // paint_row(): dB under a neighbour ...
#define SIDE_SHADE_DB   4 // ... a colour less each
#define SIDE_DARKEST    3
#define OTHER_RISE      10 // dB up again from a signal's side: another signal
#define NOISE_TOP       5  // spectrum_middle(): the noise's readings reach this far over its floor
#define PEAK_DB         6  // spectrum_peak(): the points this far under the strongest and up
#define COLOUR_UNDER    2  // dB under the floor: the darkest colour
#define COLOUR_SPAN                                                                                                    \
    28 // dB from there to the brightest: a signal at the usual threshold is cyan, 26 dB over the noise gold
#define VERIFY_READS 4   // readings on the signal before it is believed ...
#define VERIFY_GOOD  3   // ... so many of them over the threshold
#define HYSTERESIS   3   // dB under the threshold: it is gone
#define CLOSE_MS     100 // under that so long: a dip of the signal isn't its end

static bool bit_get(const uint8_t *bits, int i)
{
    return (i >= 0) && (i < SPECTRUM_POINTS) && (((bits[i / 8] >> (i % 8)) & 1U) != 0);
}

static void bit_set(uint8_t *bits, int i, bool on)
{
    if ((i < 0) || (i >= SPECTRUM_POINTS)) {
        return;
    }
    if (on) {
        bits[i / 8] |= (uint8_t)(1U << (i % 8));
    } else {
        bits[i / 8] &= (uint8_t) ~(1U << (i % 8));
    }
}

static int level_at(const spectrum_t *s, int point)
{
    return ((point >= 0) && (point < s->count)) ? s->level[point] : 0;
}

void spectrum_reset(spectrum_t *s, int count)
{
    uint8_t margin = s->margin;

    memset(s, 0, sizeof(*s));
    s->margin = margin;
    s->count = (uint8_t)((count > SPECTRUM_POINTS) ? SPECTRUM_POINTS : count);
}

static uint8_t row_get(const uint8_t *row, int point)
{
    return (point & 1) ? (row[point / 2] & 0x0F) : (row[point / 2] >> 4);
}

static void row_set(uint8_t *row, int point, uint8_t colour)
{
    uint8_t *pair = &row[point / 2];

    *pair = (uint8_t)((point & 1) ? ((*pair & 0xF0) | colour) : ((*pair & 0x0F) | (colour << 4)));
}

void spectrum_shift(spectrum_t *s, int points)
{
    uint8_t row[SPECTRUM_POINTS / 2];

    memset(s->over, 0, sizeof(s->over));
    memset(s->marks, 0, sizeof(s->marks));
    memset(s->skipped, 0, sizeof(s->skipped)); // by frequency: the screen sets them again
    if ((points >= s->count) || (points <= -s->count)) {
        memset(s->level, 0, sizeof(s->level));
        s->row_count = 0;
        return;
    }
    if (points >= 0) {
        memmove(s->level, &s->level[points], (size_t)(s->count - points));
        memset(&s->level[s->count - points], 0, (size_t)points);
    } else {
        memmove(&s->level[-points], s->level, (size_t)(s->count + points));
        memset(s->level, 0, (size_t)-points);
    }
    for (int r = 0; r < SPECTRUM_ROWS; r++) {
        memcpy(row, s->rows[r], sizeof(row));
        for (int i = 0; i < s->count; i++) {
            int from = i + points;

            row_set(s->rows[r], i, ((from >= 0) && (from < s->count)) ? row_get(row, from) : 0);
        }
    }
}

int spectrum_floor(const spectrum_t *s)
{
    return (s->floor_q4 + 8) / 16;
}

int spectrum_threshold(const spectrum_t *s)
{
    int threshold = spectrum_floor(s) + s->margin;

    return (s->floor_q4 == 0) ? 0 : ((threshold > UINT8_MAX) ? UINT8_MAX : threshold);
}

void spectrum_skip(spectrum_t *s, int point, bool on)
{
    bit_set(s->skipped, point, on);
}

bool spectrum_is_skipped(const spectrum_t *s, int point)
{
    return bit_get(s->skipped, point);
}

bool spectrum_is_marked(const spectrum_t *s, int point)
{
    return bit_get(s->marks, point);
}

// Beside a strong signal the user skipped: its modulation's sides, not another one
static bool is_side_of_skipped(const spectrum_t *s, int point)
{
    for (int i = -SIDE_POINTS; i <= SIDE_POINTS; i++) {
        if (spectrum_is_skipped(s, point + i) && (level_at(s, point + i) >= (level_at(s, point) + SIDE_DB))) {
            return true;
        }
    }
    return false;
}

// A signal's top: over the threshold, and the highest of the points around it (of equal ones, the first)
static bool is_top(const spectrum_t *s, int point, int threshold)
{
    int level = level_at(s, point);

    if ((threshold == 0) || (level < threshold) || spectrum_is_skipped(s, point)) {
        return false;
    }
    for (int i = 1; i <= SPECTRUM_LOOK; i++) {
        if ((level_at(s, point - i) >= level) || (level_at(s, point + i) > level)) {
            return false;
        }
    }
    return !is_side_of_skipped(s, point);
}

int spectrum_find(const spectrum_t *s, int first, int last)
{
    int threshold = spectrum_threshold(s);
    int best = -1;

    for (int i = (first < 0) ? 0 : first; (i <= last) && (i < s->count); i++) {
        if (is_top(s, i, threshold) && ((best < 0) || (s->level[i] > s->level[best]))) {
            best = i;
        }
    }
    return best;
}

static bool near_top(const spectrum_t *s, int point, int level)
{
    return (level_at(s, point) != 0) && ((level_at(s, point) + TOP_DB) > level);
}

int spectrum_centre(const spectrum_t *s, int point)
{
    int level = level_at(s, point);
    int first = point;
    int last = point;

    for (int i = 1; i <= TOP_POINTS; i++) { // a point of them read low (its modulation) doesn't end it
        first = (near_top(s, point - i, level) && ((first - (point - i)) <= 2)) ? (point - i) : first;
        last = (near_top(s, point + i, level) && (((point + i) - last) <= 2)) ? (point + i) : last;
    }
    return (first + last) / 2;
}

// The level a quarter of the points are under; 0: nothing read
static int quarter_of(const spectrum_t *s)
{
    int read = 0;
    int under = 0;

    for (int i = 0; i < s->count; i++) {
        read += (s->level[i] != 0) ? 1 : 0;
    }
    for (int level = 1; (read > 0) && (level <= UINT8_MAX); level++) {
        for (int i = 0; i < s->count; i++) {
            under += (s->level[i] == level) ? 1 : 0;
        }
        if ((under * 4) >= read) {
            return level;
        }
    }
    return 0;
}

static void follow_floor(spectrum_t *s)
{
    int now = quarter_of(s) * 16;
    int apart = now - s->floor_q4;

    if (now == 0) {
        return;
    }
    if ((s->floor_q4 == 0) || (apart > (FLOOR_JUMP * 16)) || (apart < -(FLOOR_JUMP * 16))) {
        s->floor_q4 = (uint16_t)now;
    } else {
        s->floor_q4 = (uint16_t)(s->floor_q4 + (apart / FLOOR_WEIGHT));
    }
}

// The levels into the newest row. The sides of a much stronger point in a darker colour than their level has: a
// transmitter close by is over the brightest on all of them, and its middle would not be seen
static void paint_row(spectrum_t *s)
{
    for (int i = 0; i < s->count; i++) {
        int colour = spectrum_colour(s, s->level[i]);
        int over = 0;

        for (int side = -SIDE_POINTS; side <= SIDE_POINTS; side++) {
            int apart = level_at(s, i + side) - s->level[i];

            over = (apart > over) ? apart : over;
        }
        if ((over > SIDE_SHADE_FROM) && (colour > SIDE_DARKEST)) {
            colour -= (over - SIDE_SHADE_FROM) / SIDE_SHADE_DB;
            colour = (colour < SIDE_DARKEST) ? SIDE_DARKEST : colour;
        }
        row_set(s->rows[s->head], i, (uint8_t)colour);
    }
}

int spectrum_pass(spectrum_t *s)
{
    uint8_t over[sizeof(s->over)] = {0};
    int best = -1;

    follow_floor(s); // the first pass has its colours and signals too

    int threshold = spectrum_threshold(s);
    int beside = spectrum_floor(s) + ((s->margin + 1) / 2);

    for (int i = 0; i < s->count; i++) {
        bool top = is_top(s, i, threshold);

        bit_set(over, i, top);
        if (top && ((level_at(s, i - 1) >= beside) || (level_at(s, i + 1) >= beside) || bit_get(s->over, i - 1) ||
                    bit_get(s->over, i) || bit_get(s->over, i + 1))) {
            bit_set(s->marks, i, true);
            best = ((best < 0) || (s->level[i] > s->level[best])) ? i : best;
        }
    }
    memcpy(s->over, over, sizeof(over));

    s->head = (uint8_t)((s->head + 1) % SPECTRUM_ROWS);
    paint_row(s);
    s->row_count = (uint8_t)((s->row_count < SPECTRUM_ROWS) ? (s->row_count + 1) : SPECTRUM_ROWS);
    return best;
}

int32_t spectrum_peak(const uint16_t *sums, int count, int passes)
{
    int best = 0;
    int first;
    int last;
    int foot;
    int32_t weight = 0;
    int32_t moment = 0;

    for (int i = 1; i < count; i++) {
        best = (sums[i] > sums[best]) ? i : best;
    }
    if (sums[best] == 0) {
        return -1;
    }
    foot = sums[best] - (PEAK_DB * passes);
    first = best;
    last = best;
    while ((first > 0) && (sums[first - 1] > foot)) {
        first--;
    }
    while ((last < (count - 1)) && (sums[last + 1] > foot)) {
        last++;
    }
    for (int i = first; i <= last; i++) {
        weight += sums[i] - foot;
        moment += (sums[i] - foot) * i;
    }
    return ((moment * 16) + (weight / 2)) / weight;
}

// Where the readings fall to level from the point best on, in 1/16 of a point; -1: not before the last one (or one left
// out)
static int32_t side_at(const uint16_t *sums, int count, int best, int way, int level)
{
    for (int i = best; ((i + way) >= 0) && ((i + way) < count); i += way) {
        int there = sums[i + way];

        if (there == 0) {
            return -1;
        }
        if (there <= level) {
            return (i * 16) + ((way * 16 * (sums[i] - level)) / (sums[i] - there));
        }
    }
    return -1;
}

int32_t spectrum_middle(const uint16_t *sums, int count, int passes, int noise)
{
    static const uint8_t UNDER[] = {8, 12, 16, 20, 24}; // dB under the top
    int best = 0;
    int32_t sum = 0;
    int found = 0;

    for (int i = 1; i < count; i++) {
        best = (sums[i] > sums[best]) ? i : best;
    }
    for (unsigned i = 0; i < sizeof(UNDER); i++) {
        int level = sums[best] - (UNDER[i] * passes);
        int32_t left;
        int32_t right;

        if (level < ((noise + NOISE_TOP) * passes)) {
            break;
        }
        left = side_at(sums, count, best, -1, level);
        right = side_at(sums, count, best, 1, level);
        if ((left >= 0) && (right >= 0)) {
            sum += left + right;
            found++;
        }
    }
    return (found == 0) ? -1 : ((sum + found) / (2 * found));
}

// Catmull-Rom, held between the two it joins
int spectrum_curve(int a, int b, int c, int d, int at, int of)
{
    int32_t t = (at * 64) / of;
    int32_t t2 = (t * t) / 64;
    int32_t t3 = (t2 * t) / 64;
    int32_t sum =
        (2 * b * 64) + ((c - a) * t) + (((2 * a) - (5 * b) + (4 * c) - d) * t2) + (((3 * b) - a - (3 * c) + d) * t3);
    int y = (int)((sum + 64) / 128);
    int low = (b < c) ? b : c;
    int high = (b < c) ? c : b;

    return (y < low) ? low : ((y > high) ? high : y);
}

// The last point that way the signal at the point held reaches: down to the noise, or to where another one begins
static int reach(const spectrum_t *s, int way)
{
    int lowest = s->level[s->held];
    int last = s->held;

    for (int i = s->held + way; (i >= 0) && (i < s->count); i += way) {
        int level = s->level[i];

        if ((level < (spectrum_floor(s) + NOISE_TOP)) || (level > (lowest + OTHER_RISE))) {
            break;
        }
        lowest = (level < lowest) ? level : lowest;
        last = i;
    }
    return last;
}

void spectrum_hold(spectrum_t *s, int point)
{
    s->held = (uint8_t)point;
    memcpy(s->held_level, s->level, sizeof(s->held_level));
    s->held_first = (uint8_t)point;
    s->held_last = (uint8_t)point;
    if (s->level[point] >= (spectrum_floor(s) + NOISE_TOP)) { // else nothing there now: the point alone
        s->held_first = (uint8_t)reach(s, -1);
        s->held_last = (uint8_t)reach(s, 1);
    }
}

void spectrum_hold_row(spectrum_t *s, int level)
{
    s->head = (uint8_t)((s->head + 1) % SPECTRUM_ROWS);
    s->row_count = (uint8_t)((s->row_count < SPECTRUM_ROWS) ? (s->row_count + 1) : SPECTRUM_ROWS);
    for (int i = s->held_first; i <= s->held_last; i++) {
        int there = level - (s->held_level[s->held] - s->held_level[i]);

        if ((i != s->held) && (there < spectrum_floor(s))) {
            there = spectrum_floor(s);
        }
        s->level[i] = (uint8_t)((there < 1) ? 1 : ((there > UINT8_MAX) ? UINT8_MAX : there));
    }
    paint_row(s);
}

int spectrum_colour(const spectrum_t *s, int level)
{
    int colour;

    if ((level == 0) || (s->floor_q4 == 0)) {
        return 0;
    }
    colour = ((level - (spectrum_floor(s) - COLOUR_UNDER)) * (SPECTRUM_COLOURS - 1)) / COLOUR_SPAN;
    return (colour < 0) ? 0 : ((colour >= SPECTRUM_COLOURS) ? (SPECTRUM_COLOURS - 1) : colour);
}

int spectrum_row_colour(const spectrum_t *s, int age, int point)
{
    if ((age < 0) || (age >= s->row_count) || (point < 0) || (point >= s->count)) {
        return -1;
    }
    return row_get(s->rows[(s->head + SPECTRUM_ROWS - age) % SPECTRUM_ROWS], point);
}

void spectrum_listen_start(spectrum_listen_t *l, int threshold)
{
    memset(l, 0, sizeof(*l));
    l->threshold = (uint8_t)threshold;
}

spectrum_action_t spectrum_listen_read(spectrum_listen_t *l, uint8_t level, uint32_t now, uint32_t hang_ms)
{
    if (!l->confirmed) {
        l->good = (uint8_t)(l->good + ((level >= l->threshold) ? 1 : 0));
        if (++l->reads < VERIFY_READS) {
            return SPECTRUM_STAY;
        }
        l->confirmed = (l->good >= VERIFY_GOOD);
        l->open = l->confirmed;
        return l->confirmed ? SPECTRUM_OPEN : SPECTRUM_RESUME;
    }
    if (level >= (l->open ? (l->threshold - HYSTERESIS) : l->threshold)) {
        bool was_open = l->open;

        l->quiet = false;
        l->open = true;
        return was_open ? SPECTRUM_STAY : SPECTRUM_OPEN; // an answer on the same frequency
    }
    if (!l->quiet) {
        l->quiet = true;
        l->quiet_ms = now;
    }
    if ((now - l->quiet_ms) >= hang_ms) {
        return SPECTRUM_RESUME;
    }
    if (l->open && ((now - l->quiet_ms) >= CLOSE_MS)) {
        l->open = false;
        return SPECTRUM_CLOSE;
    }
    return SPECTRUM_STAY;
}
