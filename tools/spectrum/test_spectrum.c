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

// src/services/spectrum.c on made-up passes (tests/firmware/test_spectrum.py): the floor, what is a signal and what a
// spark, the points skipped, the row moved, the waterfall, and how long it stays on a signal.

#include <stdio.h>
#include <string.h>
#include "spectrum.h"

#define NOISE 50
#define HANG  2000

static int failed;

#define CHECK(what)                                                                                                    \
    do {                                                                                                               \
        if (!(what)) {                                                                                                 \
            printf("line %d: %s\n", __LINE__, #what);                                                                  \
            failed++;                                                                                                  \
        }                                                                                                              \
    } while (0)

static spectrum_t s;

static void noise(int level)
{
    for (int i = 0; i < s.count; i++) {
        s.level[i] = (uint8_t)(level + (i % 3));
    }
}

static void begin(int count)
{
    s.margin = 10;
    spectrum_reset(&s, count);
    noise(NOISE);
}

static void test_floor(void)
{
    begin(SPECTRUM_POINTS);
    CHECK(s.margin == 10);
    CHECK(spectrum_floor(&s) == 0);
    CHECK(spectrum_threshold(&s) == 0);
    CHECK(spectrum_find(&s, 0, s.count - 1) == -1); // nothing is a signal before the first pass
    for (int i = 10; i < 50; i++) {                 // a third of the row busy: the floor stays down
        s.level[i] = 110;
    }
    CHECK(spectrum_pass(&s) >= 0);
    CHECK((spectrum_floor(&s) >= NOISE) && (spectrum_floor(&s) <= (NOISE + 2)));
    CHECK(spectrum_threshold(&s) == (spectrum_floor(&s) + 10));

    begin(SPECTRUM_POINTS); // a little more noise: slowly
    (void)spectrum_pass(&s);
    noise(NOISE + 8);
    (void)spectrum_pass(&s);
    CHECK(spectrum_floor(&s) == (NOISE + 2));
    for (int i = 0; i < 20; i++) {
        (void)spectrum_pass(&s);
    }
    CHECK(spectrum_floor(&s) >= (NOISE + 7));
    noise(NOISE + 40); // another band: at once
    (void)spectrum_pass(&s);
    CHECK(spectrum_floor(&s) == (NOISE + 40));

    s.margin = 30;
    noise(250);
    (void)spectrum_pass(&s);
    CHECK(spectrum_threshold(&s) == UINT8_MAX);
}

static void test_signals(void)
{
    begin(SPECTRUM_POINTS);
    (void)spectrum_pass(&s);

    s.level[40] = 90; // one point, one pass: a spark
    CHECK(spectrum_pass(&s) == -1);
    CHECK(!spectrum_is_marked(&s, 40));
    noise(NOISE);
    CHECK(spectrum_pass(&s) == -1);

    s.level[40] = 90; // there again in the next: a signal
    CHECK(spectrum_pass(&s) == -1);
    CHECK(spectrum_pass(&s) == 40);
    CHECK(spectrum_is_marked(&s, 40));

    begin(SPECTRUM_POINTS);
    (void)spectrum_pass(&s);
    s.level[70] = 90; // a point beside it stands out too: at once
    s.level[71] = 62;
    CHECK(spectrum_pass(&s) == 70);

    // The sides of a strong one are not signals; the strongest of two is given
    begin(SPECTRUM_POINTS);
    (void)spectrum_pass(&s);
    s.level[19] = 100;
    s.level[20] = 120;
    s.level[21] = 101;
    s.level[60] = 80;
    CHECK(spectrum_find(&s, 0, s.count - 1) == 20);
    CHECK(spectrum_find(&s, 21, s.count - 1) == 60);
    CHECK(spectrum_find(&s, 61, s.count - 1) == -1);

    // As wide as some points: one signal, its middle
    begin(SPECTRUM_POINTS);
    (void)spectrum_pass(&s);
    s.level[30] = s.level[31] = s.level[32] = 90;
    CHECK(spectrum_find(&s, 0, s.count - 1) == 30);
    CHECK(spectrum_centre(&s, 30) == 31);

    // A transmitter close by: the same reading on some points, one of them lower. Its middle, not the first
    for (int i = 60; i <= 66; i++) {
        s.level[i] = 150;
    }
    s.level[62] = 140;
    s.level[0] = NOISE;
    CHECK(spectrum_centre(&s, spectrum_find(&s, 60, 66)) == 63);
    noise(NOISE);

    // Its sides darker, so that the middle is seen
    s.level[61] = s.level[65] = 90;
    s.level[62] = s.level[64] = 117;
    s.level[63] = 140;
    (void)spectrum_pass(&s);
    CHECK(spectrum_row_colour(&s, 0, 63) == (SPECTRUM_COLOURS - 1));
    CHECK(spectrum_row_colour(&s, 0, 62) < spectrum_row_colour(&s, 0, 63));
    CHECK(spectrum_row_colour(&s, 0, 61) < spectrum_row_colour(&s, 0, 62));
    noise(NOISE);

    // On the row's ends
    s.level[0] = 100;
    CHECK(spectrum_find(&s, -5, 10) == 0);
    CHECK(spectrum_centre(&s, 0) == 0);
    s.level[s.count - 1] = 101;
    CHECK(spectrum_find(&s, 100, 500) == (s.count - 1));
    CHECK(spectrum_centre(&s, s.count - 1) == (s.count - 1));
}

static void test_skip(void)
{
    begin(SPECTRUM_POINTS);
    (void)spectrum_pass(&s);
    s.level[40] = 100;
    s.level[80] = 80;
    CHECK(spectrum_find(&s, 0, s.count - 1) == 40);
    spectrum_skip(&s, 40, true);
    CHECK(spectrum_is_skipped(&s, 40));
    CHECK(spectrum_find(&s, 0, s.count - 1) == 80);
    spectrum_skip(&s, 40, false);
    CHECK(spectrum_find(&s, 0, s.count - 1) == 40);
    s.level[43] = 70; // beside it, much weaker: the sides of its modulation, skipped with it
    s.level[80] = 52;
    spectrum_skip(&s, 40, true);
    CHECK(spectrum_find(&s, 0, s.count - 1) == -1);
    s.level[43] = 90; // nearly as strong: another signal
    CHECK(spectrum_find(&s, 0, s.count - 1) == 43);
    spectrum_skip(&s, 40, false);
    spectrum_skip(&s, -1, true); // outside: nothing
    spectrum_skip(&s, SPECTRUM_POINTS, true);
    CHECK(!spectrum_is_skipped(&s, -1) && !spectrum_is_skipped(&s, SPECTRUM_POINTS));
}

static void test_waterfall(void)
{
    for (int count = SPECTRUM_POINTS; count >= (SPECTRUM_POINTS / 2); count -= SPECTRUM_POINTS / 2) {
        begin(count);
        CHECK(spectrum_row_colour(&s, 0, 0) == -1);
        for (int pass = 0; pass < (SPECTRUM_ROWS + 5); pass++) { // a signal a point further each pass
            noise(NOISE);
            s.level[pass % count] = 120;
            (void)spectrum_pass(&s);
        }
        for (int age = 0; age < SPECTRUM_ROWS; age++) {
            int at = (SPECTRUM_ROWS + 4 - age) % count;

            CHECK(spectrum_row_colour(&s, age, at) == (SPECTRUM_COLOURS - 1));
            CHECK(spectrum_row_colour(&s, age, (at + 7) % count) <= 2);
        }
        CHECK(spectrum_row_colour(&s, SPECTRUM_ROWS, 0) == -1);
        CHECK(spectrum_row_colour(&s, 0, count) == -1);
    }
    for (int level = 1; level < UINT8_MAX; level++) {
        CHECK(spectrum_colour(&s, level) <= spectrum_colour(&s, level + 1));
    }
}

static void test_shift(void)
{
    begin(SPECTRUM_POINTS);
    s.level[50] = 120;
    (void)spectrum_pass(&s);
    spectrum_skip(&s, 50, true);
    spectrum_shift(&s, 11); // the row 11 points up: what was at 50 is at 39
    CHECK(s.level[39] == 120);
    CHECK((s.level[SPECTRUM_POINTS - 11] == 0) && (s.level[SPECTRUM_POINTS - 1] == 0));
    CHECK(spectrum_row_colour(&s, 0, 39) == (SPECTRUM_COLOURS - 1));
    CHECK(spectrum_row_colour(&s, 0, SPECTRUM_POINTS - 1) == 0);
    CHECK(!spectrum_is_skipped(&s, 50));
    spectrum_shift(&s, -20);
    CHECK((s.level[59] == 120) && (s.level[0] == 0) && (s.level[19] == 0));
    CHECK(spectrum_row_colour(&s, 0, 59) == (SPECTRUM_COLOURS - 1));
    CHECK(spectrum_floor(&s) != 0); // the same band: the floor stays
    spectrum_shift(&s, SPECTRUM_POINTS);
    CHECK((s.level[59] == 0) && (spectrum_row_colour(&s, 0, 0) == -1));
    spectrum_shift(&s, -SPECTRUM_POINTS);
}

static void test_hold(void)
{
    begin(SPECTRUM_POINTS);
    (void)spectrum_pass(&s);
    s.level[40] = 90;
    s.level[41] = 70;
    spectrum_hold(&s, 40);
    spectrum_hold_row(&s, 90); // the row moves on, the signal in gold, the rest as last swept
    CHECK(spectrum_row_colour(&s, 0, 40) == (SPECTRUM_COLOURS - 1));
    CHECK((spectrum_row_colour(&s, 0, 41) < spectrum_colour(&s, 70)) && (spectrum_row_colour(&s, 0, 41) >= 3));
    CHECK(spectrum_row_colour(&s, 0, 50) == spectrum_row_colour(&s, 1, 50));
    CHECK(s.level[50] >= NOISE); // the plot keeps what was swept
    spectrum_hold_row(&s, 50);   // it stopped: the points beside it too
    CHECK((s.level[40] == 50) && (s.level[41] == spectrum_floor(&s)));
    spectrum_hold_row(&s, 85); // and is back, as wide as before
    CHECK((s.level[40] == 85) && (s.level[41] == 65));
    CHECK(spectrum_row_colour(&s, 2, 40) == (SPECTRUM_COLOURS - 1));

    // A transmitter close by, on many points, and another signal beside: it stops, they all go down, the other stays
    begin(SPECTRUM_POINTS);
    (void)spectrum_pass(&s);
    for (int i = 0; i <= 8; i++) {
        s.level[60 - i] = (uint8_t)(140 - (9 * i));
        s.level[60 + i] = (uint8_t)(140 - (9 * i));
    }
    s.level[70] = 90;
    spectrum_hold(&s, 60);
    spectrum_hold_row(&s, 52);
    for (int i = 50; i < 70; i++) {
        CHECK(s.level[i] <= (spectrum_floor(&s) + 5));
    }
    CHECK(s.level[70] == 90);

    begin(SPECTRUM_POINTS);
    (void)spectrum_pass(&s);
    spectrum_hold(&s, 0); // on the row's ends
    spectrum_hold_row(&s, 255);
    spectrum_hold(&s, SPECTRUM_POINTS - 1);
    spectrum_hold_row(&s, 0);
    CHECK((s.level[0] == 255) && (s.level[SPECTRUM_POINTS - 1] == 1));
}

static void test_peak(void)
{
    static const uint16_t EVEN[] = {150, 150, 150, 240, 270, 240, 150, 150}; // its top on point 4
    static const uint16_t WIDE[] = {150, 270, 270, 270, 270, 150, 150};      // flat: the middle, between 2 and 3
    static const uint16_t UP[] = {150, 150, 260, 270, 150};                  // nearer to 3 than to 2
    static const uint16_t TWO[] = {265, 150, 150, 150, 150, 270, 262};       // the stronger of two
    static const uint16_t NONE[5] = {0};
    int32_t up = spectrum_peak(UP, 5, 3);

    CHECK(spectrum_peak(EVEN, 8, 3) == (4 * 16));
    CHECK(spectrum_peak(WIDE, 7, 3) == 40);
    CHECK((up > 40) && (up < 48));
    CHECK(spectrum_peak(TWO, 7, 3) > (5 * 16));
    CHECK(spectrum_peak(NONE, 5, 3) == -1);

    // By its sides: the top lopsided or cut flat, the sides alike
    static const uint16_t SIDES[] = {180, 210, 270, 300, 330, 318, 300, 270, 210, 180}; // 3 passes, over 50 of noise
    static const uint16_t FLAT[] = {180, 240, 300, 300, 300, 300, 300, 240, 180};
    static const uint16_t CUT[] = {300, 300, 300, 240, 180};
    int32_t sides = spectrum_middle(SIDES, 10, 3, NOISE);

    CHECK((sides >= 70) && (sides <= 74)); // 4.5 points
    CHECK(spectrum_middle(FLAT, 9, 3, NOISE) == (4 * 16));
    CHECK(spectrum_middle(CUT, 5, 3, NOISE) == -1);
    CHECK(spectrum_middle(NONE, 5, 3, NOISE) == -1);

    CHECK(spectrum_curve(0, 10, 30, 40, 0, 2) == 10);
    CHECK(spectrum_curve(0, 10, 20, 30, 1, 2) == 15);
    for (int a = 0; a <= 60; a += 20) { // never past the two it joins
        for (int at = 0; at < 4; at++) {
            int y = spectrum_curve(a, 1, 60, 60 - a, at, 4);

            CHECK((y >= 1) && (y <= 60));
        }
    }
}

static void test_listen(void)
{
    spectrum_listen_t l;
    uint32_t now = UINT32_MAX - 500U; // the clock goes round meanwhile

    spectrum_listen_start(&l, 60); // a spark: one reading of four
    CHECK(spectrum_listen_read(&l, 90, now, HANG) == SPECTRUM_STAY);
    CHECK(spectrum_listen_read(&l, 50, now, HANG) == SPECTRUM_STAY);
    CHECK(spectrum_listen_read(&l, 50, now, HANG) == SPECTRUM_STAY);
    CHECK(spectrum_listen_read(&l, 50, now, HANG) == SPECTRUM_RESUME);

    spectrum_listen_start(&l, 60); // a signal: three of four
    CHECK(spectrum_listen_read(&l, 50, now, HANG) == SPECTRUM_STAY);
    CHECK(spectrum_listen_read(&l, 90, now, HANG) == SPECTRUM_STAY);
    CHECK(spectrum_listen_read(&l, 60, now, HANG) == SPECTRUM_STAY);
    CHECK(spectrum_listen_read(&l, 90, now, HANG) == SPECTRUM_OPEN);
    for (int i = 0; i < 1000; i++) { // on for half a minute
        now += 30;
        CHECK(spectrum_listen_read(&l, 57, now, HANG) == SPECTRUM_STAY);
    }
    now += 30; // a dip
    CHECK(spectrum_listen_read(&l, 50, now, HANG) == SPECTRUM_STAY);
    now += 60;
    CHECK(spectrum_listen_read(&l, 90, now, HANG) == SPECTRUM_STAY);
    now += 30; // its end: the audio off, then another answers
    CHECK(spectrum_listen_read(&l, 50, now, HANG) == SPECTRUM_STAY);
    now += 100;
    CHECK(spectrum_listen_read(&l, 50, now, HANG) == SPECTRUM_CLOSE);
    now += 1000;
    CHECK(spectrum_listen_read(&l, 58, now, HANG) == SPECTRUM_STAY); // closed: the whole threshold to open
    CHECK(spectrum_listen_read(&l, 60, now, HANG) == SPECTRUM_OPEN);
    now += 30; // nobody: the sweep goes on after the hang time
    CHECK(spectrum_listen_read(&l, 50, now, HANG) == SPECTRUM_STAY);
    now += 100;
    CHECK(spectrum_listen_read(&l, 50, now, HANG) == SPECTRUM_CLOSE);
    now += HANG - 101;
    CHECK(spectrum_listen_read(&l, 50, now, HANG) == SPECTRUM_STAY);
    now += 1;
    CHECK(spectrum_listen_read(&l, 50, now, HANG) == SPECTRUM_RESUME);
}

int main(void)
{
    test_floor();
    test_signals();
    test_skip();
    test_waterfall();
    test_shift();
    test_hold();
    test_peak();
    test_listen();
    printf("%s\n", failed ? "FAILED" : "spectrum: ok");
    return failed ? 1 : 0;
}
