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
 * OpenDMR, screen: the Spectrum add-on. Above, the level of each point around the centre frequency; below, the
 * waterfall, a row a pass. The radio's own sweep measures them (radio_sweep_start(): 10 ms a point, no audio
 * meanwhile), services/spectrum.c tells the signals from the noise, and this screen decides where the receiver is:
 *
 *   sweeping    the sweep runs on a receive only FM copy of the centre frequency (sweep_ch), always the whole row
 *   finding     "tune and listen": of a whole pass the strongest signal, not the first one (that may be a side of it, or
 *               a neighbour's modulation). Three short passes around it, closer together, confirm it and give its middle
 *   checking    the receiver goes there (listen_ch), and a few readings tell a transmission from a spark. Not one: the
 *               next strongest of the row, then another pass
 *   listening   it is one: the squelch held open (radio_monitor()) while it is over the threshold, closed when it
 *               stops; after the hang time without another the sweep goes on. The waterfall goes on with the level of
 *               that frequency, the only one measured, the rest as last swept
 *   refining    every few seconds (an option) the three short passes again, in case the peak is beside it. No audio
 *               meanwhile, about a third of a second
 *   peeking     an option: every few seconds a whole pass, fast, so the waterfall has the rest too. No audio meanwhile
 *
 *   held        the PTT: a page that only listens to that frequency (the one listened to, the last one marked, else the
 *               centre), the audio opened by the same threshold; the PTT again or the back key: the sweep goes on
 *
 * "Mark only" never leaves the sweep by itself. The channel or VFO under this screen is not touched: the radio is on it
 * again as soon as this one is left (ui_screen_t.channel). Receive only: the PTT never transmits here.
 */

#include <stdio.h>
#include <string.h>
#include "util.h"
#include "codeplug.h"
#include "draw.h"
#include "fonts.h"
#include "framebuffer.h"
#include "hotspot.h"
#include "list_screen.h"
#include "paint.h"
#include "radio.h"
#include "scan.h"
#include "settings.h"
#include "sound.h"
#include "spectrum.h"
#include "systime.h"
#include "text.h"
#include "widgets.h"
#include "spectrum_screen.h"

#define SWEEP_TICK_MS   50
#define LISTEN_TICK_MS  30       // the radio reads the signal every 25
#define SETTLE_MS       60       // after the retune, before its readings count
#define RETUNE_MAX_MS   500      // not tuned by then: the sweep goes on
#define SHOWN_MS        250      // the level's number while listening: each transfer to the LCD is heard a little
#define START_FREQUENCY 14550000 // the radio is on none the sweep can show
#define KNOB_POINTS     10       // a step of the knob; with a side button held: one
#define AIRBAND_FROM    10800000
#define AIRBAND_TO      13700000 // AM under it
#define FLAG4_WIDE      0x02
#define MARGIN_HELD     5 // dB at a time, the key held
#define MARGIN_START    10
#define MARGIN_MIN      4
#define MARGIN_MAX      100 // nothing opens: to see it all, then down to the signal wanted
#define NUMBER_H        14  // a line of the plot's numbers
#define LABEL_SIZE      24
#define NO_HANG         UINT32_MAX // held: it stays, heard or not

// The page held on a frequency
#define HELD_STATE_Y 64
#define HELD_FREQ_Y  92
#define HELD_METER_Y 150
#define HELD_DBM_Y   226

// The page, in rows
#define STATE_Y    58 // what it is doing; the level right
#define FREQ_Y     72 // the line top of the large digits: their ink rows 14 - 35
#define PLOT_TOP   116
#define PLOT_BOT   200
#define MARK_Y     201 // under the plot: the signals marked, the points skipped
#define SCALE_Y    203
#define FALL_TOP   218
#define FALL_ROW   2
#define FALL_BOT   (FALL_TOP + (SPECTRUM_ROWS * FALL_ROW))
#define PLOT_UNDER 4   // dB under the floor at the foot of the plot
#define PLOT_SPAN  108 // dB over its height: with the highest threshold in it
#define PLOT_LINES 20  // dB from one line to the next, over the floor; every other one with its number
#define PLOT_W     (SPECTRUM_POINTS * 2)
_Static_assert(FALL_BOT <= WIDGET_HINT_BAR_TOP, "the waterfall over the hint bar");

typedef enum {
    SWEEPING,
    FINDING,
    CHECKING,
    LISTENING,
    REFINING,
    PEEKING,
    HELD,
    PAUSED
} state_t;
typedef enum {
    MODE_TUNE,
    MODE_MARK,
    MODE_COUNT
} work_mode_t;
enum {
    OPTION_MODE,
    OPTION_SPAN,
    OPTION_POINTS,
    OPTION_READING,
    OPTION_MARGIN,
    OPTION_HANG,
    OPTION_PEEK,
    OPTION_WIDTH,
    OPTION_SKIPPED,
    OPTION_COUNT
};

static const uint16_t STEPS[] = {250, 500, 625, 1250, 2500}; // between points, 10 Hz
static const uint8_t POINTS[] = {SPECTRUM_POINTS, SPECTRUM_POINTS / 2};
static const uint8_t READINGS_MS[] = {10, 5}; // 5: twice as fast, a strong signal smears into the next point
#define ROW_MS  500                           // listening: a row of the waterfall, the strongest reading in it
#define PEEK_MS 5                             // a point, in a peek
// What is measured again while listening, and how often
static const struct {
    bool whole; // the row (PEEKING), else around the peak (REFINING)
    uint8_t s;  // 0: nothing
} AGAIN[] = {{false, 0}, {false, 3}, {false, 5}, {false, 10}, {true, 5}, {true, 10}, {true, 20}};
// Around the peak: points to each side, as far as the neighbour channel
#define FIND_SIDE   4
#define REFINE_SIDE 4
#define FIND_NEAR   4 // of the row's points, before that: one that began during the pass was seen from its side on
#define FIND_TRIES  3
#define FIND_OFF    2 // halves of a point from the middle of those read
#define FIND_PASSES 3
#define FIND_GOOD   2  // passes with it over the threshold
#define FIND_MS     25 // the signal reading has an inertia: 10 ms (the row) leaves some of the point before
#define REFINE_MS   10
#define FIND_TICK   30
#define FIND_WIDEST 6000 // 10 Hz to each side: a top wider than the points is looked at farther apart
#define AGAIN_DB    30   // over the noise: read_again()
#define CLOSE_DB    50   // over the noise: a transmitter close by, looked at without the LNA
#define WEAK_MARGIN 6    // its threshold then
#define FIND_STEP   500  // 10 Hz: always the same points, whatever the row's step is
#define MOVED       250  // 10 Hz: the peak is somewhere else, not a reading's error
static const uint16_t HANGS_MS[] = {500, 1000, 2000, 3000, 5000, 10000};
#define COUNT_OF(a) ((int)(sizeof(a) / sizeof((a)[0])))

// Kept while the add-on stays loaded: until another one is opened or the radio is switched off
static struct {
    uint8_t mode; // work_mode_t
    uint8_t step;
    uint8_t points;
    uint8_t reading;
    uint8_t hang;
    uint8_t peek;
    bool wide; // the audio, FM and AM
} set = {.step = 3, .hang = 2, .peek = 2};

static spectrum_t spectrum = {.margin = MARGIN_START};
static spectrum_listen_t listen;
static codeplug_channel_t sweep_ch; // static: the radio reads them after channel() returned
static codeplug_channel_t listen_ch;
static state_t state;
static bool running; // on top
static bool options; // its page is shown
static uint8_t option;
static uint32_t centre;
static int again_from = -1;   // the row's points from this one down are read again (read_again()); -1: not now
static bool was_close;        // the pass before had a transmitter close by
static int swept_from;        // where the sweep started (sweep_start()) ...
static uint32_t swept_passes; // ... and the passes done then
static uint32_t passes;       // the sweep's, as last read
static int here;              // the point listened to, or the last signal marked; -1: none
static uint32_t here_frequency;
static int here_dbm;
static uint32_t row_ms;   // listening: the waterfall's last row
static uint8_t row_level; // the strongest reading since
static uint32_t peek_ms;  // the last whole pass
static struct {
    uint32_t first;
    uint32_t step;
    uint16_t sums[(2 * FIND_SIDE) + 1];
    uint8_t count;
    uint8_t passes;
    uint8_t good;
    uint8_t weight; // of the passes
    int8_t side;
    int8_t direction;
    bool sure;                // both its sides seen
    bool weak;                // without the LNA
    bool row;                 // first a pass of the row's own points around it
} find;                       // finding, refining
static uint8_t find_tries;    // finding: times done again around what it gave
static int marked_point = -1; // marking: the point whose frequency was measured
static bool hold_wanted;      // the PTT while finding: held on it once found
static uint32_t found_point;  // the last one found: the row's point ...
static uint32_t found_middle; // ... and its middle as measured, before the channel
static uint32_t moved_to;     // refining: the other channel the last one found, 0: none
static uint8_t held_margin;   // of the page held on a frequency
static bool reopen;           // listening, back from a measurement: the audio on again
static uint32_t since_ms;     // checking: tuned there; listening: the level last shown
static bool tuned;
static bool settled; // tuned, and its readings count
static bool saved_scanning;
static bool star_down;
static digit_entry_t entry = {.max = 8, .dot_after = 3, .zero_fill = true, .ok_on_release = true};

/* The row of points */

static uint32_t step_hz10(void)
{
    return STEPS[set.step];
}

static int points(void)
{
    return POINTS[set.points];
}

static uint32_t first_of(uint32_t middle)
{
    return middle - ((uint32_t)(points() / 2) * step_hz10());
}

static uint32_t frequency_of(int point)
{
    return first_of(centre) + ((uint32_t)point * step_hz10());
}

static int dbm_of(int level, uint32_t frequency) // radio.h radio_signal()
{
    return level - ((radio_band_of(frequency) == 2) ? 167 : 177);
}

// The whole row on frequencies the radio receives
static bool fits(uint32_t middle)
{
    uint32_t side = (uint32_t)(points() / 2) * step_hz10();

    return (middle > side) && codeplug_frequency_is_valid(middle - side) &&
           codeplug_frequency_is_valid(middle - side + ((uint32_t)(points() - 1) * step_hz10()));
}

// The frequencies skipped in the VFO scan (* there or here, until power off or for good): left out here too
static void mask_one(uint32_t frequency)
{
    uint32_t near = (step_hz10() >= 1250U) ? (step_hz10() / 2U) : 900U; // not the next channel

    for (int i = 0; i < points(); i++) {
        uint32_t f = frequency_of(i);

        if (((f > frequency) ? (f - frequency) : (frequency - f)) <= near) {
            spectrum_skip(&spectrum, i, true);
        }
    }
}

static void mask_skipped(void)
{
    for (int i = 0; i < points(); i++) {
        spectrum_skip(&spectrum, i, false);
    }
    for (int i = 0; i < scan_skipped_frequencies.count; i++) {
        mask_one(scan_skipped_frequencies.item[i]);
    }
    for (int i = 0; i < scan_skip_count(); i++) {
        mask_one(scan_skip_frequency(i));
    }
}

/* The receiver */

static void build_channel(codeplug_channel_t *ch, uint32_t frequency, uint8_t mode, bool wide)
{
    int band = radio_band_of(frequency);

    memset(ch, 0, sizeof(*ch));
    memset(ch->name, 0xFF, CODEPLUG_NAME_LENGTH);
    ch->rx_freq = frequency;
    ch->tx_freq = frequency;
    ch->mode = mode;
    ch->rx_tone = CODEPLUG_CSS_NONE;
    ch->tx_tone = CODEPLUG_CSS_NONE;
    ch->sql = settings.squelch_defaults[(band >= 0) ? band : 0];
    ch->flag4 = (uint8_t)(CODEPLUG_FLAG4_RX_ONLY | (wide ? FLAG4_WIDE : 0));
    ch->not_in_codeplug_distance_x10 = -1;
}

static uint8_t mode_at(uint32_t frequency)
{
    return ((frequency >= AIRBAND_FROM) && (frequency < AIRBAND_TO)) ? CODEPLUG_MODE_AM : CODEPLUG_MODE_FM;
}

static bool on_signal(void) // found one, or at it
{
    return (state == FINDING) || (state == CHECKING) || (state == LISTENING) || (state == REFINING) ||
           (state == PEEKING);
}

static const codeplug_channel_t *radio_channel(void)
{
    if (!running) {
        return UI_CHANNEL_UNDER;
    }
    return ((state == CHECKING) || (state == LISTENING) || (state == HELD)) ? &listen_ch : &sweep_ch;
}

static void sweep_row(uint32_t first, uint32_t step, int count, int from, uint8_t reading_ms, int direction, bool weak)
{
    radio_sweep_t sweep = {
        .first = first,
        .step = step,
        .count = (uint32_t)count,
        .bins = (uint16_t)count,
        .settle_ms = reading_ms,
        .direction = (int8_t)direction,
        .without_lna = weak,
    };

    radio_monitor(NULL);
    // The sweep's own wide filter would show a signal on several points: always the narrow one
    build_channel(&sweep_ch, centre, CODEPLUG_MODE_FM, false);
    (void)radio_sweep_start(&sweep, (uint32_t)from);
    passes = radio_sweep_read(NULL, 0);
}

static void sweep_start(int from, uint8_t reading_ms)
{
    again_from = -1;
    sweep_row(first_of(centre), step_hz10(), points(), from, reading_ms, 1, false);
    swept_from = from;
    swept_passes = passes;
    ui_timer_start(SWEEP_TICK_MS);
}

static void sweep_on(int from)
{
    if ((from < 0) || (from >= points())) {
        from = 0;
    }
    state = SWEEPING;
    hold_wanted = false;
    sweep_start(from, READINGS_MS[set.reading]);
}

static void receiver_off(void)
{
    ui_timer_stop();
    radio_sweep_stop();
    radio_monitor(NULL);
}

static void clear_row(void)
{
    was_close = false;
    spectrum_reset(&spectrum, points());
    mask_skipped();
    here = -1;
}

static void start_over(void)
{
    clear_row();
    sweep_on(0);
}

static bool move_to(uint32_t frequency)
{
    int32_t apart = (int32_t)(frequency - centre);
    int32_t step = (int32_t)step_hz10();

    if (!fits(frequency)) {
        return false;
    }
    centre = frequency;
    if (((apart % step) != 0) || ((apart / step) >= points()) || ((apart / step) <= -points())) {
        start_over();
        return true;
    }
    apart /= step;
    was_close = false;
    spectrum_shift(&spectrum, (int)apart); // what was seen goes along; first the points that came in
    mask_skipped();
    here = -1;
    sweep_on((apart > 0) ? (points() - (int)apart) : 0);
    return true;
}

// The receiver to the signal (here), its level alone in the waterfall from now on
static void listen_tune(void)
{
    radio_sweep_stop();
    build_channel(&listen_ch, here_frequency, mode_at(here_frequency), set.wide);
    if ((state != LISTENING) || listen.open) { // back from the pass after it stopped: as wide as it was, if it is back
        spectrum_hold(&spectrum, here);
    }
    tuned = false;
    settled = false;
    since_ms = systime_get_ms();
    row_ms = since_ms;
    row_level = 0;
    reopen = (state == LISTENING) && listen.open;
    peek_ms = since_ms;
    ui_timer_start(LISTEN_TICK_MS);
}

// The short passes around a frequency
static void find_sweep(int direction)
{
    find.direction = (int8_t)direction;
    sweep_row(find.first, find.step, find.count, (direction > 0) ? 0 : (find.count - 1),
              (state == REFINING) ? REFINE_MS : FIND_MS, direction, find.weak);
    ui_timer_start(FIND_TICK);
}

// On multiples of FIND_STEP
static void find_start(uint32_t middle, int side, uint32_t step, bool weak)
{
    memset(&find, 0, sizeof(find));
    find.step = step;
    find.first = (((middle + (FIND_STEP / 2U)) / FIND_STEP) * FIND_STEP) - ((uint32_t)side * step);
    find.count = (uint8_t)((2 * side) + 1);
    find.side = (int8_t)side;
    find.weak = weak;
    find_sweep(1);
}

static bool is_close(int level) // a transmitter close by
{
    return level >= (spectrum_floor(&spectrum) + CLOSE_DB);
}

static void find_at(int point)
{
    here = spectrum_centre(&spectrum, point);
    here_frequency = frequency_of(here);
    here_dbm = dbm_of(spectrum.level[point], here_frequency);
    state = FINDING;
    find_tries = 0;
    memset(&find, 0, sizeof(find)); // first the row's own points around it again
    find.row = true;
    find.step = step_hz10();
    find.first = here_frequency - (FIND_NEAR * find.step);
    find.side = FIND_NEAR;
    find.count = (2 * FIND_NEAR) + 1;
    find_sweep(1);
}

// The strongest signal of the row; none: another pass
static void find_strongest(void)
{
    int point = spectrum_find(&spectrum, 0, points() - 1);

    if (point < 0) {
        here = -1;
        sweep_on(0);
        return;
    }
    find_at(point);
}

// Nothing there after all: the next strongest
static void find_next(void)
{
    hold_wanted = false;
    if (set.mode == MODE_MARK) {
        here = -1;
        sweep_on(0);
        return;
    }
    for (int i = here - SPECTRUM_LOOK; i <= (here + SPECTRUM_LOOK); i++) {
        if ((i >= 0) && (i < points())) {
            spectrum.level[i] = (uint8_t)MIN((int)spectrum.level[i], spectrum_floor(&spectrum));
        }
    }
    find_strongest();
}

static void hold_here(void)
{
    hold_wanted = false;
    held_margin = spectrum.margin;
    if (state != LISTENING) { // listening there already: it goes on as it is
        held_margin =
            MIN(held_margin, MARGIN_START); // put high to see it all: what is asked for here is to hear this one
        spectrum_listen_start(&listen, spectrum_floor(&spectrum) + held_margin);
        listen.confirmed = true; // the user says so
        listen_tune();
    }
    state = HELD;
    ui_timer_start(LISTEN_TICK_MS);
}

// The PTT: to a page that only listens to the signal there is
static void hold(void)
{
    if (spectrum_floor(&spectrum) == 0) { // the first pass is not done: no threshold to open the audio by
        ui_key_beep(SOUND_ERROR);
        return;
    }
    if (here < 0) {
        here = points() / 2;
        here_frequency = centre;
        here_dbm = dbm_of(spectrum.level[here], centre);
    }
    if (state == FINDING) { // its frequency is being measured
        hold_wanted = true;
        return;
    }
    hold_here();
}

static void hold_end(void)
{
    was_close = false;
    sweep_on(0);
    here = -1;
}

/* The timer */

// The levels read since the sweep started: the radio still gives those of before for the others (the signal listened to
// as it was when it was found)
static uint32_t take_levels(void) // returns the passes done
{
    uint8_t levels[SPECTRUM_POINTS];
    int at = (int)((radio_sweep_position() - first_of(centre)) / step_hz10());
    uint32_t done = radio_sweep_read(levels, (uint16_t)points());
    uint32_t since = done - swept_passes;

    for (int i = 0; i < points(); i++) {
        bool fresh = (since == 0)   ? ((i >= swept_from) && (i < at))
                     : (since == 1) ? ((i >= swept_from) || (i < at))
                                    : true;

        if (fresh && (levels[i] != 0)) {
            spectrum.level[i] = levels[i];
        }
    }
    return done;
}

// Back to the signal from a measurement in the middle of it
static void listen_again(void)
{
    state = LISTENING;
    listen_tune();
}

// A whole pass in the middle of a transmission
static void peek_tick(void)
{
    if (take_levels() == passes) {
        ui_timer_start(SWEEP_TICK_MS);
        return;
    }
    (void)spectrum_pass(&spectrum);
    listen_again();
}

// Channels are on multiples of 5 or 12.5 kHz: the nearest of them
static uint32_t channel_near(uint32_t frequency)
{
    uint32_t a = ((frequency + 250U) / 500U) * 500U;
    uint32_t b = ((frequency + 625U) / 1250U) * 1250U;
    uint32_t to_a = (a > frequency) ? (a - frequency) : (frequency - a);
    uint32_t to_b = (b > frequency) ? (b - frequency) : (frequency - b);

    return (to_b <= to_a) ? b : a;
}

static int point_near(uint32_t frequency)
{
    int32_t apart = (int32_t)(frequency - first_of(centre)) + (int32_t)(step_hz10() / 2U);

    return CLAMP((int)(apart / (int32_t)step_hz10()), 0, points() - 1);
}

// The short passes done: the peak's frequency; 0: not over the threshold
static uint32_t find_result(void)
{
    int32_t peak;
    uint32_t apart;

    for (int i = 0; !find.weak && (i < find.count); i++) { // what they read of the row's points, into it
        apart = find.first + ((uint32_t)i * find.step) - first_of(centre);
        if (((apart % step_hz10()) == 0) && ((apart / step_hz10()) < (uint32_t)points()) && (find.sums[i] != 0)) {
            spectrum.level[apart / step_hz10()] = (uint8_t)(find.sums[i] / find.weight);
        }
    }
    if (find.good < FIND_GOOD) {
        return 0;
    }
    peak = spectrum_middle(find.sums, find.count, find.weight, spectrum_floor(&spectrum));
    find.sure = (peak >= 0);
    if (!find.sure) { // no two sides: of its top
        peak = spectrum_peak(find.sums, find.count, find.weight);
    }
    return find.first + (((uint32_t)peak * find.step) / 16U);
}

// The row's points around the signal read again, together: its strongest, then the short passes around that
static void find_around(const uint8_t *levels)
{
    int best = here;
    int first = here - FIND_NEAR;

    for (int i = 0; i < find.count; i++) {
        int point = first + i;

        if ((point >= 0) && (point < points())) {
            spectrum.level[point] = levels[i];
        }
    }
    for (int point = MAX(first, 0); point < MIN(first + (int)find.count, points()); point++) {
        if (!spectrum_is_skipped(&spectrum, point) && (spectrum.level[point] > spectrum.level[best])) {
            best = point;
        }
    }
    here = spectrum_centre(&spectrum, best);
    here_frequency = frequency_of(here);
    here_dbm = dbm_of(spectrum.level[best], here_frequency);
    find_start(here_frequency, FIND_SIDE, FIND_STEP, is_close(spectrum.level[best]));
}

static bool is_off_middle(uint32_t frequency)
{
    uint32_t middle = find.first + ((uint32_t)find.side * find.step);

    return ((frequency > middle) ? (frequency - middle) : (middle - frequency)) > ((FIND_OFF * find.step) / 2U);
}

static bool find_sure_moved(uint32_t frequency)
{
    uint32_t apart = (frequency > here_frequency) ? (frequency - here_frequency) : (here_frequency - frequency);
    uint32_t channel = channel_near(frequency);
    bool again = (channel == moved_to);

    moved_to = (find.sure && (apart > MOVED)) ? channel : 0;
    return again && (moved_to != 0);
}

// Its sides are farther out than the points: one of the outer ones not well under the top
static bool is_wide(void)
{
    int best = 0;

    for (int i = 0; i < find.count; i++) {
        best = MAX(best, (int)find.sums[i]);
    }
    best -= 8 * find.weight;
    return (find.sums[0] > best) || (find.sums[find.count - 1] > best);
}

static void find_tick(void)
{
    uint8_t levels[(2 * FIND_SIDE) + 1];
    uint32_t done = radio_sweep_read(levels, find.count);
    // Up, down, up: a reading has a little of the point before it, so the way down counts as both ways up
    int weight = (find.direction < 0) ? 2 : 1;
    int threshold = find.weak ? (spectrum_floor(&spectrum) + WEAK_MARGIN) : spectrum_threshold(&spectrum);
    bool good = false;
    uint32_t frequency;

    if (done == passes) {
        ui_timer_start(FIND_TICK);
        return;
    }
    passes = done;
    if (find.row) {
        find_around(levels);
        return;
    }
    for (int i = 0; i < find.count; i++) {
        uint32_t at = find.first + ((uint32_t)i * find.step);

        if (!spectrum_is_skipped(&spectrum, point_near(at)) && codeplug_frequency_is_valid(at)) {
            find.sums[i] = (uint16_t)(find.sums[i] + (weight * levels[i]));
            good = good || (levels[i] >= threshold);
        }
    }
    find.weight = (uint8_t)(find.weight + weight);
    find.good = (uint8_t)(find.good + (good ? 1 : 0));
    if (++find.passes < FIND_PASSES) {
        find_sweep(-find.direction);
        return;
    }
    if ((find.good < FIND_GOOD) && find.weak) { // too weak without the LNA: with it
        find_start(find.first + ((uint32_t)find.side * find.step), find.side, find.step, false);
        return;
    }
    frequency = find_result();
    if ((frequency != 0) && !find.sure && is_wide() && (((uint32_t)find.side * find.step * 2U) <= FIND_WIDEST)) {
        find_start(frequency, find.side, find.step * 2U, find.weak);
        return;
    }
    if ((state == FINDING) && (frequency != 0) && (find_tries < FIND_TRIES) && is_off_middle(frequency)) {
        find_tries++; // one of its sides half seen: around it
        find_start(channel_near(frequency), find.side, find.step, find.weak);
        return;
    }
    if (state == FINDING) {
        if (frequency == 0) {
            find_next();
            return;
        }
        found_point = frequency_of(here);
        found_middle = frequency;
        here_frequency = channel_near(frequency);
        here = point_near(here_frequency);
        moved_to = 0;
        if (hold_wanted) {
            hold_here();
        } else if (set.mode == MODE_MARK) { // only its frequency was wanted: the sweep goes on
            marked_point = here;
            sweep_on(0);
        } else {
            spectrum_listen_start(&listen, spectrum_threshold(&spectrum));
            state = CHECKING;
            listen_tune();
        }
        return;
    }
    // Somewhere else twice, the same place: not a reading's error
    if ((frequency != 0) && find_sure_moved(frequency)) {
        here_frequency = channel_near(frequency);
        here = point_near(here_frequency);
        moved_to = 0;
    }
    listen_again();
}

static int strongest(void)
{
    int best = 0;

    for (int i = 1; i < points(); i++) {
        best = (spectrum.level[i] > spectrum.level[best]) ? i : best;
    }
    return best;
}

// A transmitter close by that wasn't there in the pass before: until the receiver comes to it, its gain is still that for
// weak signals, and all the points on the way read high; the ones after it don't. So the points before it again, the
// other way, from it on
static bool read_again(void)
{
    int best = strongest();
    bool before = was_close;

    was_close = (spectrum_floor(&spectrum) != 0) && (spectrum.level[best] >= (spectrum_floor(&spectrum) + AGAIN_DB));
    if (!was_close || before) {
        return false;
    }
    if (best == 0) { // none before it, or the transmission began at the very end of the pass: the next one tells
        was_close = false;
        return false;
    }
    again_from = MIN(best + 1, points() - 1);
    sweep_row(first_of(centre), step_hz10(), points(), again_from, READINGS_MS[set.reading], -1, false);
    ui_timer_start(SWEEP_TICK_MS);
    return true;
}

// Done: its transmission began when the pass was past it already, and it is only found now: the points after it again
static bool read_rest(void)
{
    int from = again_from;
    int best = strongest();

    again_from = -1;
    if (best >= (from - SPECTRUM_LOOK - 1)) {
        return false;
    }
    sweep_start(MAX(best - 1, 0), READINGS_MS[set.reading]);
    return true;
}

static uint32_t take_again(void) // returns the passes done
{
    uint8_t levels[SPECTRUM_POINTS];
    int at = (int)((radio_sweep_position() - first_of(centre)) / step_hz10());
    uint32_t done = radio_sweep_read(levels, (uint16_t)points());

    for (int i = (done == passes) ? (at + 1) : 0; i <= again_from; i++) {
        if (levels[i] != 0) {
            spectrum.level[i] = levels[i];
        }
    }
    return done;
}

static void sweep_tick(void)
{
    bool again = (again_from >= 0);
    uint32_t done = again ? take_again() : take_levels();

    if (done != passes) {
        int marked;

        passes = done;
        if (again ? read_rest() : read_again()) {
            return;
        }
        marked = spectrum_pass(&spectrum);
        if (set.mode == MODE_TUNE) {
            if (spectrum_find(&spectrum, 0, points() - 1) >= 0) {
                find_strongest();
                return;
            }
        } else if (marked >= 0) {
            int point = spectrum_centre(&spectrum, marked);

            here_dbm = dbm_of(spectrum.level[marked], here_frequency);
            if ((here < 0) || (marked_point < 0) || (point > (marked_point + 1)) || (point < (marked_point - 1))) {
                find_at(marked); // another one: its frequency, finer than the row's points
                return;
            }
        }
        if (again) { // the row from its start, as ever
            sweep_on(0);
            return;
        }
    }
    ui_timer_start(SWEEP_TICK_MS);
}

static bool listen_tick(uint32_t now)
{
    bool stopped = false;
    bool redraw = false;

    if (!tuned) { // the radio task sets the channel
        if (radio_current_frequency() == here_frequency) {
            tuned = true;
            since_ms = now;
        } else if ((state != HELD) && ((now - since_ms) > RETUNE_MAX_MS)) {
            sweep_on(0);
            return true;
        }
    } else if (settled || ((now - since_ms) >= SETTLE_MS)) {
        uint8_t level = radio_signal_raw();

        settled = true;
        row_level = MAX(row_level, level);
        switch (spectrum_listen_read(&listen, level, now, (state == HELD) ? NO_HANG : HANGS_MS[set.hang])) {
            case SPECTRUM_OPEN:
                state = (state == HELD) ? HELD : LISTENING;
                radio_monitor(&listen_ch);
                redraw = true;
                break;
            case SPECTRUM_CLOSE:
                radio_monitor(NULL);
                row_level = level; // not what it was before it stopped
                stopped = true;
                redraw = true;
                break;
            case SPECTRUM_RESUME:
                was_close = false;
                if (state == CHECKING) {
                    find_next();
                } else {
                    here = -1;
                    sweep_on(0);
                }
                return true;
            default:
                break;
        }
        if (reopen && !listen.quiet) {
            radio_monitor(listen.open ? &listen_ch : NULL);
            reopen = false;
        }
        if ((state != CHECKING) && (redraw || ((now - row_ms) >= ROW_MS))) { // opened: seen at once
            spectrum_hold_row(&spectrum, row_level);
            row_ms = now;
            row_level = 0;
            redraw = true;
        }
        // It stopped: nothing to be heard in the hang time, so the whole row once, or what its transmitter did to the
        // rest (close by, all of it) would stay until the sweep goes on
        if (stopped && (state == LISTENING)) {
            for (int i = 0; i < points(); i++) { // until then none of what was read with it on the air
                spectrum.level[i] = (uint8_t)MIN((int)spectrum.level[i], spectrum_floor(&spectrum));
            }
            was_close = false;
            state = PEEKING;
            sweep_start(0, PEEK_MS);
            return true;
        }
        if ((state == LISTENING) && listen.open && !listen.quiet && (AGAIN[set.peek].s != 0) &&
            ((now - peek_ms) >= (AGAIN[set.peek].s * 1000U))) {
            if (AGAIN[set.peek].whole) {
                state = PEEKING;
                sweep_start(0, PEEK_MS);
            } else {
                state = REFINING;
                find_start(here_frequency, REFINE_SIDE, FIND_STEP, is_close(level));
            }
            return true;
        }
        if (((state == LISTENING) || (state == HELD)) && (redraw || ((now - since_ms) >= SHOWN_MS))) {
            int dbm = dbm_of(level, here_frequency);

            redraw = redraw || (dbm != here_dbm);
            here_dbm = dbm;
            since_ms = now;
        }
    }
    ui_timer_start(LISTEN_TICK_MS);
    return redraw;
}

/* The keys */

static void skip_here(bool for_good)
{
    bool listening = on_signal();
    bool added;

    if (here < 0) {
        ui_key_beep(SOUND_ERROR);
        return;
    }
    added = for_good ? scan_skip_add(here_frequency) : scan_skipped_add(&scan_skipped_frequencies, here_frequency);
    ui_key_beep(added ? SOUND_ACK : SOUND_ERROR);
    mask_skipped();
    if (listening) {
        sweep_on(0);
    }
    here = -1;
}

// The step to another, smaller while the row doesn't fit the band
static bool set_step(int step)
{
    uint8_t before = set.step;

    if ((step < 0) || (step >= COUNT_OF(STEPS))) {
        return false;
    }
    set.step = (uint8_t)step;
    if (!fits(centre)) {
        set.step = before;
        return false;
    }
    return true;
}

static bool set_frequency(uint32_t frequency)
{
    bool taken = move_to(frequency);

    if (!taken) {
        ui_key_beep(SOUND_ERROR);
    }
    return taken;
}

static int stepped(int value, int direction, int count)
{
    return CLAMP(value + direction, 0, count - 1);
}

static void change_margin(int direction)
{
    uint8_t *margin = (state == HELD) ? &held_margin : &spectrum.margin;

    *margin = (uint8_t)CLAMP((int)*margin + direction, MARGIN_MIN, MARGIN_MAX);
    listen.threshold = (uint8_t)MIN(spectrum_floor(&spectrum) + *margin, UINT8_MAX); // where it listens now, too
}

static void change_mode(void)
{
    set.mode = (uint8_t)((set.mode + 1) % MODE_COUNT);
    if (on_signal()) {
        sweep_on(0);
    }
    here = -1;
}

static bool change_option(int direction)
{
    uint8_t before;

    switch (option) {
        case OPTION_MODE:
            set.mode = (uint8_t)((set.mode + 1) % MODE_COUNT);
            break;
        case OPTION_SPAN:
            return set_step((int)set.step + direction);
        case OPTION_POINTS:
            before = set.points;
            set.points = (uint8_t)stepped(set.points, direction, COUNT_OF(POINTS));
            if (!fits(centre)) {
                set.points = before;
            }
            break;
        case OPTION_READING:
            set.reading = (uint8_t)stepped(set.reading, direction, COUNT_OF(READINGS_MS));
            break;
        case OPTION_MARGIN:
            change_margin(direction);
            break;
        case OPTION_HANG:
            set.hang = (uint8_t)stepped(set.hang, direction, COUNT_OF(HANGS_MS));
            break;
        case OPTION_PEEK:
            set.peek = (uint8_t)stepped(set.peek, direction, COUNT_OF(AGAIN));
            break;
        case OPTION_WIDTH:
            set.wide = !set.wide;
            break;
        default:
            return false;
    }
    return true;
}

static void options_close(void)
{
    options = false;
    start_over();
}

// The options: the sweep off meanwhile, so nothing is tuned behind them
static bool options_handle(const ui_event_t *ev)
{
    int direction = 0;

    if (ev->type == UI_EVENT_ROTARY) {
        direction = (ev->steps > 0) ? 1 : -1;
    } else if ((ev->type == UI_EVENT_KEY_PRESS) || (ev->type == UI_EVENT_KEY_REPEAT)) {
        switch (ev->key) {
            case UI_KEY_UP:
                option = (uint8_t)((option + OPTION_COUNT - 1) % OPTION_COUNT);
                return true;
            case UI_KEY_DOWN:
                option = (uint8_t)((option + 1) % OPTION_COUNT);
                return true;
            case UI_KEY_LEFT:
                direction = -1;
                break;
            case UI_KEY_RIGHT:
                direction = 1;
                break;
            case UI_KEY_GREEN:
                if ((option == OPTION_SKIPPED) && (ev->type == UI_EVENT_KEY_PRESS)) {
                    while (scan_skipped_frequencies.count > 0) {
                        scan_skipped_remove(&scan_skipped_frequencies, 0);
                    }
                    ui_key_beep(SOUND_ACK);
                    return true;
                }
                break;
            default:
                break;
        }
    } else if ((ev->type == UI_EVENT_KEY_RELEASE) && (ev->key == UI_KEY_RED)) {
        options_close();
        return true;
    }
    if (direction == 0) {
        return ev->type == UI_EVENT_DATA;
    }
    if (!change_option(direction)) {
        ui_key_beep(SOUND_ERROR);
    }
    return true;
}

static bool key_press(const ui_event_t *ev)
{
    bool repeat = (ev->type == UI_EVENT_KEY_REPEAT);

    switch (ev->key) {
        case UI_KEY_UP:
        case UI_KEY_DOWN:
            change_margin(((ev->key == UI_KEY_UP) ? 1 : -1) * ((ev->type == UI_EVENT_KEY_REPEAT) ? MARGIN_HELD : 1));
            return true;
        case UI_KEY_LEFT:
        case UI_KEY_RIGHT:
            if (!set_step((int)set.step + ((ev->key == UI_KEY_RIGHT) ? 1 : -1))) {
                ui_key_beep(SOUND_ERROR);
                return false;
            }
            start_over();
            return true;
        default:
            break;
    }
    if (repeat) {
        return false;
    }
    switch (ev->key) {
        case UI_KEY_GREEN:
            receiver_off();
            state = PAUSED;
            options = true;
            return true;
        case UI_KEY_HASH:
            change_mode();
            return true;
        case UI_KEY_0: // the sweep held: the centre frequency is heard, with the squelch
            if (state == PAUSED) {
                sweep_on(0);
            } else {
                receiver_off();
                build_channel(&sweep_ch, centre, mode_at(centre), set.wide);
                state = PAUSED;
                here = -1;
            }
            return true;
        case UI_KEY_STAR:
            star_down = true;
            return false;
        default:
            return false;
    }
}

// The page held on a frequency: the threshold, and the ways out
static bool held_handle(const ui_event_t *ev)
{
    if ((ev->type == UI_EVENT_KEY_RELEASE) && (ev->key == UI_KEY_RED)) {
        hold_end();
        return true;
    }
    if (((ev->type == UI_EVENT_KEY_PRESS) || (ev->type == UI_EVENT_KEY_REPEAT)) &&
        ((ev->key == UI_KEY_UP) || (ev->key == UI_KEY_DOWN))) {
        change_margin(((ev->key == UI_KEY_UP) ? 1 : -1) * ((ev->type == UI_EVENT_KEY_REPEAT) ? MARGIN_HELD : 1));
        return true;
    }
    return ev->type == UI_EVENT_DATA;
}

static bool handle_entry(const ui_event_t *ev)
{
    if (!digit_entry_active(&entry)) {
        int digit = ui_key_digit(ev->key);

        if ((ev->type != UI_EVENT_KEY_PRESS) || (digit < 1) || ev->modifiers) {
            return false;
        }
    }
    return digit_entry_handle(&entry, ev, set_frequency) || digit_entry_active(&entry);
}

static void enter(void *arg)
{
    (void)arg;
    uint32_t origin = radio_current_frequency();

    if (centre == 0) { // the first time: where the radio is
        centre = origin;
    }
    while (!fits(centre) && (set.step > 0)) {
        set.step--;
    }
    if (!fits(centre)) {
        centre = START_FREQUENCY;
    }
    saved_scanning = radio_is_scanning();
    radio_set_scanning(true); // no receive beeps and no beacons
    running = true;
    options = false;
    star_down = false;
    digit_entry_stop(&entry);
    start_over();
}

static void leave(void)
{
    receiver_off();
    radio_set_scanning(saved_scanning);
    digit_entry_stop(&entry);
    running = false; // from here on the radio is on the channel of the screen under this one
    state = PAUSED;
    if (ui_removing()) {
        centre = 0;
    }
}

static bool handle(const ui_event_t *ev)
{
    if (ev->type == UI_EVENT_TIMER) {
        if (options || (state == PAUSED)) {
            return false;
        }
        if (radio_is_transmitting() || hotspot_active()) {
            ui_pop();
            return true;
        }
        if (state == SWEEPING) {
            sweep_tick();
            return true;
        }
        if (state == PEEKING) {
            peek_tick();
            return true;
        }
        if ((state == FINDING) || (state == REFINING)) {
            find_tick();
            return true;
        }
        return listen_tick(systime_get_ms());
    }
    if ((ev->type == UI_EVENT_KEY_PRESS) && (ev->key == UI_KEY_PTT)) {
        if (ev->what & UI_KEY_FROM_VOX) {
            return false; // the VOX: nobody pressed it
        }
        if (!options) { // in the options it does nothing
            digit_entry_stop(&entry);
            if (state == HELD) {
                hold_end();
            } else {
                hold();
            }
        }
        return true;
    }
    if (options) {
        return options_handle(ev);
    }
    if (state == HELD) {
        return held_handle(ev);
    }
    if (ev->type == UI_EVENT_DATA) {
        return true; // battery, time, signal
    }
    if (ev->type == UI_EVENT_ROTARY) {
        int32_t by = ev->steps * (ev->modifiers ? 1 : KNOB_POINTS) * (int32_t)step_hz10();

        if (!digit_entry_active(&entry) && !move_to((uint32_t)((int32_t)centre + by))) {
            ui_key_beep(SOUND_ERROR);
        }
        return true;
    }
    if (handle_entry(ev)) {
        return true;
    }
    if (star_down && (ev->key == UI_KEY_STAR) &&
        ((ev->type == UI_EVENT_KEY_LONG) || (ev->type == UI_EVENT_KEY_RELEASE))) {
        star_down = false;
        skip_here(ev->type == UI_EVENT_KEY_LONG); // as in the scan: held, for good
        return true;
    }
    if (((ev->type == UI_EVENT_KEY_PRESS) || (ev->type == UI_EVENT_KEY_REPEAT)) && key_press(ev)) {
        return true;
    }
    list_handle_back(ev);
    return false;
}

/* Drawing */

// The colours of the bench receivers' waterfalls: deep blue the noise, cyan and green a signal, yellow to gold a
// strong one. The same on every theme, on a dark ground
#define GROUND            0x020A1E
#define THRESHOLD_LINE    0xFFB43C
#define SIGNAL_LINE       0x5AF08C
#define LINES             0x1C3A5E
#define NUMBERS           0x6E8CB4
#define SIGNAL_DB         10 // over the noise: drawn as a signal
#define SHADES_PER_COLOUR 4  // finer than the waterfall keeps them, for the glow
#define SHADES            (((SPECTRUM_COLOURS - 1) * SHADES_PER_COLOUR) + 1)
static uint16_t colours[SHADES];

// The glow of a signal, on the screen only: a carrier is a point or two of the sweep, a thin line. Drawn as a bench
// receiver's spectrum shows it, falling to both sides. The levels, the threshold and the waterfall kept don't have it
#define GLOW_PX    10                      // to each side
#define GLOW_WIDTH 12                      // the square of the pixels where it is at half
#define GLOW_FROM  (5 * SHADES_PER_COLOUR) // the shade of a signal: not the noise's

static void glow(uint8_t *row, int x, int w, int value)
{
    for (int d = 1; d <= GLOW_PX; d++) {
        uint8_t there = (uint8_t)((value * GLOW_WIDTH) / (GLOW_WIDTH + (d * d)));

        if ((x - d) >= 0) {
            row[x - d] = MAX(row[x - d], there);
        }
        if ((x + w - 1 + d) < PLOT_W) {
            row[x + w - 1 + d] = MAX(row[x + w - 1 + d], there);
        }
    }
}

static void colours_make(void)
{
    static const uint32_t STOPS[] = {0x04103A, 0x0A3CA0, 0x00B4DC, 0x28D264, 0xFFE646, 0xFFAA00};
    const int parts = COUNT_OF(STOPS) - 1;

    for (int i = 0; i < SHADES; i++) {
        int at = (i * parts * 256) / (SHADES - 1);
        int part = (at / 256 >= parts) ? (parts - 1) : (at / 256);

        colours[i] = paint_mix(paint_rgb(STOPS[part]), paint_rgb(STOPS[part + 1]), at - (part * 256));
    }
}

static int32_t height_of(int level)
{
    int over = level - (spectrum_floor(&spectrum) - PLOT_UNDER);

    return CLAMP((over * (PLOT_BOT - PLOT_TOP)) / PLOT_SPAN, 1, PLOT_BOT - PLOT_TOP);
}

static int32_t beside(int point, int32_t h) // the height of a point; none read: h
{
    return ((point >= 0) && (point < points()) && (spectrum.level[point] != 0)) ? height_of(spectrum.level[point]) : h;
}

// dB over the noise, as the threshold is
static void draw_numbers(void)
{
    char buffer[LABEL_SIZE];

    for (int db = 2 * PLOT_LINES; db < PLOT_SPAN; db += 2 * PLOT_LINES) {
        snprintf(buffer, sizeof(buffer), "%d", db);
        font_draw_text(WIDGET_SAFE + 2, PLOT_BOT - height_of(spectrum_floor(&spectrum) + db) + 1, buffer,
                       &font_roboto12, FONT_ALIGN_LEFT, paint_rgb(NUMBERS));
    }
}

// Of the signal found, for a photo to tell what went wrong: the row's point, the middle measured, how it was
static void draw_found(int32_t x, int32_t y, uint16_t colour)
{
    char buffer[2 * LABEL_SIZE];

    if (found_middle == 0) {
        return;
    }
    snprintf(buffer, sizeof(buffer), "%lu.%05lu > %lu.%05lu %u%s%s", (unsigned long)(found_point / 100000U),
             (unsigned long)(found_point % 100000U), (unsigned long)(found_middle / 100000U),
             (unsigned long)(found_middle % 100000U), (unsigned)find_tries, find.weak ? "A" : "", find.sure ? "" : "?");
    font_draw_text(x, y, buffer, &font_roboto12, FONT_ALIGN_LEFT, colour);
}

static void draw_plot(void)
{
    int32_t w = PLOT_W / points();
    uint16_t ground = paint_rgb(GROUND);
    int32_t middle = WIDGET_SAFE + ((points() / 2) * w) + (w / 2);
    int threshold = spectrum_threshold(&spectrum);
    uint8_t heights[PLOT_W] = {0};
    char buffer[LABEL_SIZE];

    if (!fb_window_rows(PLOT_TOP - 6, SCALE_Y)) {
        return;
    }
    paint_fill(WIDGET_SAFE, PLOT_TOP, PLOT_W, PLOT_BOT - PLOT_TOP, ground, FB_ALPHA_OPAQUE);
    for (int db = PLOT_LINES; (threshold != 0) && (db < PLOT_SPAN); db += PLOT_LINES) {
        paint_fill(WIDGET_SAFE, PLOT_BOT - height_of(spectrum_floor(&spectrum) + db), PLOT_W, 1, paint_rgb(LINES),
                   FB_ALPHA_OPAQUE);
    }
    for (int i = 0; (threshold != 0) && (i < points()); i++) {
        int level = spectrum.level[i];

        if (level != 0) {
            int32_t h = height_of(level);

            for (int px = 0; px < w; px++) {    // a curve through the middles of the points
                int at = (2 * px) + 1 - (int)w; // from this one's, in halves of a pixel
                int k = (at < 0) ? (i - 1) : i;
                int y = spectrum_curve((int)beside(k - 1, h), (int)beside(k, h), (int)beside(k + 1, h),
                                       (int)beside(k + 2, h), (at < 0) ? (at + (2 * (int)w)) : at, 2 * (int)w);

                heights[(i * w) + px] = (uint8_t)MAX(heights[(i * w) + px], y);
            }
            if (level >= (spectrum_floor(&spectrum) + SIGNAL_DB)) { // whatever the threshold is
                glow(heights, i * (int)w, (int)w, (int)h);
            }
        }
    }
    for (int x = 0; x < PLOT_W; x++) {
        int32_t h = heights[x];

        if (h > 0) { // its colour: the level that high has in the waterfall
            int level = spectrum_floor(&spectrum) - PLOT_UNDER + ((h * PLOT_SPAN) / (PLOT_BOT - PLOT_TOP));
            int shade = (spectrum_colour(&spectrum, level) + 2) * SHADES_PER_COLOUR;
            uint16_t colour = colours[CLAMP(shade, 0, SHADES - 1)];

            paint_vgradient(WIDGET_SAFE + x, PLOT_BOT - h, 1, h, colour, paint_mix(colour, ground, 150));
        }
    }
    for (int i = 0; i < points(); i++) {
        int32_t x = WIDGET_SAFE + (i * w);

        if (spectrum_is_skipped(&spectrum, i)) {
            draw_fill_rect(x, MARK_Y, w, 2, THEME_COLOUR_TX);
        } else if (spectrum_is_marked(&spectrum, i)) {
            draw_fill_rect(x, MARK_Y, w, 2, THEME_COLOUR_RX);
        }
    }
    if (threshold != 0) {
        int32_t y = PLOT_BOT - height_of(threshold);

        draw_numbers();
        for (int32_t x = WIDGET_SAFE; x < (WIDGET_SAFE + PLOT_W); x += 6) {
            paint_fill(x, y, 3, 1, paint_rgb(THRESHOLD_LINE), FB_ALPHA_OPAQUE);
        }
        snprintf(buffer, sizeof(buffer), "+%u", (unsigned)spectrum.margin);
        font_draw_text(WIDGET_SAFE + PLOT_W - 2, (y > (PLOT_TOP + NUMBER_H)) ? (y - NUMBER_H) : (y + 1), buffer,
                       &font_roboto12, FONT_ALIGN_RIGHT, paint_rgb(THRESHOLD_LINE));
    }
    if (here >= 0) {
        draw_found(WIDGET_SAFE + 20, PLOT_TOP + 1, paint_rgb(NUMBERS));
    }
    // The centre frequency: a line and a mark over it; the signal listened to or marked: a green line
    paint_fill(middle, PLOT_TOP, 1, PLOT_BOT - PLOT_TOP, paint_rgb(0xFFFFFF), 8);
    for (int r = 0; r < 5; r++) {
        draw_fill_rect(middle - (4 - r), PLOT_TOP - 6 + r, (2 * (4 - r)) + 1, 1, THEME_COLOUR_TEXT);
    }
    if (here >= 0) {
        paint_fill(WIDGET_SAFE + (here * w) + (w / 2), PLOT_TOP, 1, PLOT_BOT - PLOT_TOP, paint_rgb(SIGNAL_LINE),
                   FB_ALPHA_OPAQUE);
    }
}

static void draw_waterfall(void)
{
    uint16_t row[PLOT_W];
    uint8_t shades[PLOT_W];
    int32_t w = PLOT_W / points();

    for (int age = 0; age < SPECTRUM_ROWS; age++) {
        int32_t y = FALL_TOP + (age * FALL_ROW);

        if (!fb_window_rows(y, y + FALL_ROW)) {
            continue;
        }
        memset(shades, 0, sizeof(shades));
        for (int i = 0; i < points(); i++) {
            int shade = MAX(spectrum_row_colour(&spectrum, age, i), 0) * SHADES_PER_COLOUR;

            for (int px = 0; px < w; px++) {
                shades[(i * w) + px] = (uint8_t)MAX(shades[(i * w) + px], shade);
            }
            if (shade >= GLOW_FROM) {
                glow(shades, i * (int)w, (int)w, shade);
            }
        }
        for (int x = 0; x < PLOT_W; x++) {
            row[x] = colours[shades[x]];
        }
        for (int i = 0; i < FALL_ROW; i++) {
            fb_draw_row(WIDGET_SAFE, y + i, row, PLOT_W);
        }
    }
}

// A width or a frequency in 10 Hz: "687.5 kHz", "1.375 MHz"
static void format_width(uint32_t width, char *out, size_t size)
{
    if (width >= 100000U) {
        snprintf(out, size, "%lu.%03lu MHz", (unsigned long)(width / 100000U),
                 (unsigned long)((width % 100000U) / 100U));
    } else {
        snprintf(out, size, "%lu.%lu kHz", (unsigned long)(width / 100U), (unsigned long)((width % 100U) / 10U));
    }
}

static void format_mhz(uint32_t frequency, char *out, size_t size)
{
    snprintf(out, size, "%lu.%03lu", (unsigned long)(frequency / 100000U),
             (unsigned long)((frequency % 100000U) / 100U));
}

static text_id_t mode_name(void)
{
    return (set.mode == MODE_TUNE) ? TEXT_SPECTRUM_TUNE : TEXT_SPECTRUM_MARK;
}

static void draw_head(void)
{
    bool signal = on_signal() || ((state == SWEEPING) && (here >= 0));
    text_id_t doing = ((state == SWEEPING) || (state == PEEKING))   ? TEXT_SPECTRUM_SWEEPING
                      : ((state == CHECKING) || (state == FINDING)) ? TEXT_SPECTRUM_CHECKING
                      : (state == PAUSED)                           ? TEXT_SPECTRUM_PAUSED
                      : listen.open                                 ? TEXT_SPECTRUM_LISTENING
                                                                    : TEXT_SPECTRUM_WAITING;
    char buffer[LABEL_SIZE];
    int32_t x;

    format_width((uint32_t)points() * step_hz10(), buffer, sizeof(buffer));
    header_line_draw(HEADER_LINE_Y, text(mode_name()), buffer);

    x = WIDGET_SAFE;
    draw_text(x, STATE_Y, text(doing), &font_roboto17, FONT_ALIGN_LEFT,
              (((state == LISTENING) || (state == REFINING)) && listen.open) ? THEME_COLOUR_RX
                                                                             : THEME_COLOUR_TEXT_LABEL);
    if (signal) {
        snprintf(buffer, sizeof(buffer), "%d dBm", here_dbm);
    } else {
        snprintf(buffer, sizeof(buffer), "%s +%u dB", text(TEXT_SPECTRUM_THRESHOLD), (unsigned)spectrum.margin);
    }
    draw_text(FB_WIDTH - WIDGET_SAFE, STATE_Y, buffer, &font_roboto17, FONT_ALIGN_RIGHT,
              signal ? THEME_COLOUR_TEXT : THEME_COLOUR_WARNING);

    if (digit_entry_active(&entry)) {
        (void)digit_entry_draw_freq(&entry, WIDGET_SAFE, FREQ_Y, &FREQ_STYLE_CHANNEL);
        return;
    }
    digit_entry_format_frequency(signal ? here_frequency : centre, buffer, sizeof(buffer));
    (void)freq_text_draw(WIDGET_SAFE, FREQ_Y, buffer, &FREQ_STYLE_CHANNEL,
                         signal ? THEME_COLOUR_RX : THEME_COLOUR_TEXT);
    if (signal) { // the key that leaves it out
        snprintf(buffer, sizeof(buffer), "* %s", text(TEXT_SPECTRUM_SKIP));
        draw_text(FB_WIDTH - WIDGET_SAFE, FREQ_Y + 16, buffer, &font_roboto17, FONT_ALIGN_RIGHT,
                  THEME_COLOUR_TEXT_LABEL);
    }
}

static void draw_scale(void)
{
    char buffer[LABEL_SIZE];

    format_mhz(frequency_of(0), buffer, sizeof(buffer));
    draw_text(WIDGET_SAFE, SCALE_Y, buffer, &font_roboto12, FONT_ALIGN_LEFT, THEME_COLOUR_TEXT_LABEL);
    format_mhz(centre, buffer, sizeof(buffer));
    draw_text(FB_WIDTH / 2, SCALE_Y, buffer, &font_roboto12, FONT_ALIGN_CENTER, THEME_COLOUR_TEXT_LABEL);
    format_mhz(frequency_of(points() - 1), buffer, sizeof(buffer));
    draw_text(FB_WIDTH - WIDGET_SAFE, SCALE_Y, buffer, &font_roboto12, FONT_ALIGN_RIGHT, THEME_COLOUR_TEXT_LABEL);
}

static void option_value(int i, char *out, size_t size)
{
    switch (i) {
        case OPTION_MODE:
            snprintf(out, size, "%s", text(mode_name()));
            break;
        case OPTION_SPAN:
            format_width((uint32_t)points() * step_hz10(), out, size);
            break;
        case OPTION_POINTS:
            snprintf(out, size, "%d", points());
            break;
        case OPTION_READING:
            snprintf(out, size, "%u ms", (unsigned)READINGS_MS[set.reading]);
            break;
        case OPTION_MARGIN:
            snprintf(out, size, "+%u dB", (unsigned)spectrum.margin);
            break;
        case OPTION_HANG:
            snprintf(out, size, "%u.%u s", (unsigned)(HANGS_MS[set.hang] / 1000U),
                     (unsigned)((HANGS_MS[set.hang] % 1000U) / 100U));
            break;
        case OPTION_PEEK:
            if (AGAIN[set.peek].s == 0) {
                snprintf(out, size, "%s", text(TEXT_OFF));
            } else {
                snprintf(out, size, "%s %u s", text(AGAIN[set.peek].whole ? TEXT_SPECTRUM_ALL : TEXT_SPECTRUM_PEAK),
                         (unsigned)AGAIN[set.peek].s);
            }
            break;
        case OPTION_WIDTH:
            snprintf(out, size, "%s", set.wide ? "25 kHz" : "12.5 kHz");
            break;
        default:
            snprintf(out, size, "%u", (unsigned)scan_skipped_frequencies.count);
            break;
    }
}

static void draw_options(void)
{
    static const text_id_t NAMES[OPTION_COUNT] = {
        [OPTION_MODE] = TEXT_SPECTRUM_MODE,        [OPTION_SPAN] = TEXT_SPECTRUM_SPAN,
        [OPTION_POINTS] = TEXT_SPECTRUM_POINTS,    [OPTION_READING] = TEXT_SPECTRUM_READING,
        [OPTION_MARGIN] = TEXT_SPECTRUM_THRESHOLD, [OPTION_HANG] = TEXT_SPECTRUM_HANG,
        [OPTION_PEEK] = TEXT_SPECTRUM_PEEK,        [OPTION_WIDTH] = TEXT_SPECTRUM_WIDTH,
        [OPTION_SKIPPED] = TEXT_SPECTRUM_SKIPPED,
    };
    char value[LABEL_SIZE];

    bars_draw_title(text(TEXT_SPECTRUM), NULL);
    for (int i = 0; i < OPTION_COUNT; i++) {
        list_view_row_t row = {
            .icon = ICONS_COUNT,
            .name = text(NAMES[i]),
            .value = value,
            .selected = (i == option),
            .adjustable = (i != OPTION_SKIPPED),
        };

        option_value(i, value, sizeof(value));
        list_view_draw_row(i, &row);
    }
    bars_draw_keys((option == OPTION_SKIPPED) ? text(TEXT_SPECTRUM_CLEAR) : NULL, text(TEXT_UI_BACK));
}

// Held: the frequency, its signal and the threshold alone
static void draw_held(void)
{
    s_meter_data_t meter = {.active = true, .open = listen.open};
    char buffer[LABEL_SIZE];

    header_line_draw(HEADER_LINE_Y, text(TEXT_SPECTRUM_ONLY), codeplug_mode_name(listen_ch.mode));
    draw_text(WIDGET_SAFE, HELD_STATE_Y, text(listen.open ? TEXT_SPECTRUM_LISTENING : TEXT_SPECTRUM_WAITING),
              &font_roboto17, FONT_ALIGN_LEFT, listen.open ? THEME_COLOUR_RX : THEME_COLOUR_TEXT_LABEL);
    digit_entry_format_frequency(here_frequency, buffer, sizeof(buffer));
    (void)freq_text_draw(WIDGET_SAFE, HELD_FREQ_Y, buffer, &FREQ_STYLE_VFO,
                         listen.open ? THEME_COLOUR_RX : THEME_COLOUR_TEXT);
    s_meter_set_signal(&meter, here_dbm);
    s_meter_draw(HELD_METER_Y, &meter);
    snprintf(buffer, sizeof(buffer), "%d dBm", here_dbm);
    draw_text(WIDGET_SAFE, HELD_DBM_Y, buffer, &font_roboto20, FONT_ALIGN_LEFT, THEME_COLOUR_TEXT);
    snprintf(buffer, sizeof(buffer), "%s %d dBm", text(TEXT_SPECTRUM_THRESHOLD),
             dbm_of(listen.threshold, here_frequency));
    draw_text(FB_WIDTH - WIDGET_SAFE, HELD_DBM_Y + 2, buffer, &font_roboto17, FONT_ALIGN_RIGHT, THEME_COLOUR_WARNING);
    draw_found(WIDGET_SAFE, HELD_DBM_Y + 30, theme_colour(THEME_COLOUR_TEXT_LABEL));
    bars_draw_keys(NULL, text(TEXT_UI_BACK));
}

static void draw(void)
{
    bars_status_t bar = {0};

    if (options) {
        draw_options();
        return;
    }
    if (colours[SHADES - 1] == 0) {
        colours_make();
    }
    bar.state =
        (((state == LISTENING) || (state == REFINING) || (state == HELD)) && listen.open) ? BARS_RECEIVING : BARS_IDLE;
    bar.scanning = (state == SWEEPING) || (state == PEEKING);
    bars_draw_status(&bar);
    if (state == HELD) {
        draw_held();
        return;
    }
    draw_head();
    draw_plot();
    draw_scale();
    draw_waterfall();
    bars_draw_keys(text(TEXT_SPECTRUM_OPTIONS), text(TEXT_UI_BACK));
}

const ui_screen_t spectrum_screen = {
    .enter = enter,
    .leave = leave,
    .handle = handle,
    .draw = draw,
    .channel = radio_channel,
};
