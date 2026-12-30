/*
 * The themes of the menu on the PC: src/graphics/theme.c, src/services/custom_data.c, src/drivers/flash.c and
 * src/services/display.c (the choice) over a played 25Q128 (flashsim.c). Pascal Noche is the theme of a radio where none
 * was chosen or Peperina (retired) was, the CPS hides it as any other, and auto takes the user's own themes first, then
 * Pascal Dia by day and Pascal Noche at night.
 */

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "flashsim.h"
#include "custom_data.h"
#include "datetime.h"
#include "display.h"
#include "extra_options.h"
#include "settings.h"
#include "text.h"
#include "theme.h"
#include "themes/themes.h"

#define LENGTH    (4 + (14 * 68)) // the CPS's block
#define DARK      0x01
#define HIDDEN    0x02
#define COLOURS   0x04
#define NIGHT     THEME_ID_PASCAL_NIGHT
#define DAY       THEME_ID_PASCAL_DAY
#define RETIRED   6 // Peperina
#define DAY_UTC   1782820800U // 2026-06-30 12:00
#define NIGHT_UTC 1782864000U // 2026-07-01 00:00

static uint32_t utc;
static uint8_t stored_theme;

// What display.c and theme.c call, as far as the choice needs it
settings_t settings;
const char *text(text_id_t id) { return (id == TEXT_THEME_PASCAL_NIGHT) ? "Pascal Noche" : "other"; }
uint16_t panel_rgb888_to_native(uint32_t rgb) { return (uint16_t)rgb; }
uint16_t paint_mix(uint16_t a, uint16_t b, int32_t t) { (void)b; (void)t; return a; }
uint32_t datetime_from_fields(const datetime_fields_t *fields) { (void)fields; assert(false); return 0; } // no position
void datetime_to_fields(uint32_t seconds, datetime_fields_t *fields) { (void)seconds; (void)fields; assert(false); }
bool settings_valid(void) { return true; }
bool radio_audio_heard(void) { return false; }
bool radio_is_transmitting(void) { return false; }
void backlight_set_percent(int percent) { (void)percent; }
uint32_t datetime_now(void) { return utc; }
bool gps_position(int32_t *latitude, int32_t *longitude) { (void)latitude; (void)longitude; return false; }
bool position_own(int32_t *latitude, int32_t *longitude) { (void)latitude; (void)longitude; return false; }
uint8_t extra_options_theme(void) { return stored_theme; }
void extra_options_set_theme(uint8_t theme) { stored_theme = theme; }

static uint8_t block[LENGTH];

static void reset(void)
{
    flashsim_reset();
    memset(block, 0xFF, sizeof(block));
    block[0] = 1;
    block[1] = 0;
    settings.timezone = 64; // UTC
    stored_theme = THEME_ID_AUTO;
    theme_init();
}

static void entry(uint8_t id, uint8_t flags)
{
    uint8_t *e = &block[4 + (block[1]++ * 68)];

    memset(e, 0, 68);
    e[0] = id;
    e[1] = flags;
}

static void cps_writes(void)
{
    assert(custom_data_write(CUSTOM_DATA_TYPE_THEMES, block, sizeof(block)));
    theme_init();
}

static uint8_t auto_theme(uint32_t now)
{
    utc = now;
    display_theme_apply();
    return theme_current();
}

// Text and signals that must read well (the CPS warns of the same pairs)
static void readable(uint8_t id)
{
    static const struct {
        theme_colour_t a, b;
        float min;
    } pairs[] = {
        {THEME_COLOUR_TEXT, THEME_COLOUR_BACKGROUND, 4.5f},      {THEME_COLOUR_TEXT_SECOND, THEME_COLOUR_BACKGROUND, 4.5f},
        {THEME_COLOUR_TEXT_LABEL, THEME_COLOUR_BACKGROUND, 4.5f}, {THEME_COLOUR_TEXT_DIM, THEME_COLOUR_BACKGROUND, 3.0f},
        {THEME_COLOUR_PANEL_TEXT, THEME_COLOUR_PANEL, 4.5f},     {THEME_COLOUR_PANEL_LABEL, THEME_COLOUR_PANEL, 3.0f},
        {THEME_COLOUR_ON_ACCENT, THEME_COLOUR_ACCENT, 3.0f},     {THEME_COLOUR_WHITE, THEME_COLOUR_TX, 3.0f},
        {THEME_COLOUR_WHITE, THEME_COLOUR_RX, 3.0f},             {THEME_COLOUR_WHITE, THEME_COLOUR_WARNING, 3.0f},
        {THEME_COLOUR_RX, THEME_COLOUR_BACKGROUND, 3.0f},        {THEME_COLOUR_TX, THEME_COLOUR_BACKGROUND, 3.0f},
        {THEME_COLOUR_RX, THEME_COLOUR_OFF, 2.0f},
    };

    theme_set(id);
    assert(theme_current() == id);
    for (unsigned i = 0; i < (sizeof(pairs) / sizeof(pairs[0])); i++) {
        float got = theme_contrast(pairs[i].a, pairs[i].b);

        if (got < (pairs[i].min * 0.9f)) { // theme_contrast()'s curve gives a little less than the CPS's
            fprintf(stderr, "theme %u: colours %d and %d: %.2f\n", id, (int)pairs[i].a, (int)pairs[i].b, (double)got);
            assert(false);
        }
    }
}

int main(void)
{
    // the menu: Pascal Noche and Dia first, no Peperina; auto: Dia by day, Noche at night
    reset();
    assert((theme_count() == 8) && (theme_id(0) == NIGHT) && (theme_id(1) == DAY) && (theme_id(2) == 0));
    assert((theme_index(RETIRED) < 0) && !theme_index(NIGHT));
    readable(NIGHT);
    readable(DAY);
    assert(auto_theme(DAY_UTC) == DAY);
    assert(!theme_dark());
    assert(auto_theme(NIGHT_UTC) == NIGHT);
    assert(theme_dark());

    // auto as saved before the user's themes (6): auto
    stored_theme = 6;
    assert(display_theme_choice() == THEME_ID_AUTO);
    assert(auto_theme(DAY_UTC) == DAY);
    display_theme_choose(DAY); // chosen: kept, day and night
    assert((stored_theme == DAY) && (auto_theme(NIGHT_UTC) == DAY));

    // Peperina chosen before, or none chosen yet: Pascal Noche, day and night
    for (int i = 0; i < 2; i++) {
        reset();
        stored_theme = i ? 0xFF : 0x30;
        assert(display_theme_choice() == NIGHT);
        assert((auto_theme(DAY_UTC) == NIGHT) && (auto_theme(NIGHT_UTC) == NIGHT));
    }
    display_theme_step(1);
    assert(stored_theme == DAY);
    for (int i = 0; i < 7; i++) { // the six others, then auto after the last
        display_theme_step(1);
    }
    assert((stored_theme == THEME_ID_AUTO) && (auto_theme(DAY_UTC) == DAY));

    // Peperina hidden or recoloured by the CPS before: nothing of it is left
    reset();
    entry(RETIRED, HIDDEN | COLOURS | DARK);
    cps_writes();
    stored_theme = 0x30;
    assert((theme_count() == 8) && (theme_index(RETIRED) < 0) && (display_theme_choice() == NIGHT));
    assert((auto_theme(NIGHT_UTC) == NIGHT) && theme_dark());
    theme_set(RETIRED); // asked for all the same: the first of the menu
    assert(theme_current() == NIGHT);

    // hidden by the CPS, as any other: not in the menu; auto where it was chosen, or none was
    reset();
    entry(NIGHT, HIDDEN);
    cps_writes();
    assert((theme_index(NIGHT) < 0) && (theme_count() == 7));
    for (int i = 0; i < 10; i++) { // round the menu: never on it
        display_theme_step(1);
        assert(display_theme_choice() != NIGHT);
    }
    stored_theme = 0xFF;
    assert((display_theme_choice() == THEME_ID_AUTO) && (auto_theme(NIGHT_UTC) == 0));

    // auto: the user's own first, each for its half of the day; one hidden never; without one of a kind, the built-in
    reset();
    entry(THEME_ID_USER, DARK | HIDDEN);
    entry(THEME_ID_USER + 1, 0);
    cps_writes();
    assert(auto_theme(DAY_UTC) == (THEME_ID_USER + 1));
    assert(auto_theme(NIGHT_UTC) == NIGHT);
    entry(THEME_ID_USER + 2, DARK);
    cps_writes();
    assert(auto_theme(NIGHT_UTC) == (THEME_ID_USER + 2));
    assert(display_theme_choice() == THEME_ID_AUTO);

    // all of them hidden: Pascal Noche all the same
    reset();
    for (uint8_t id = 0; id <= DAY; id++) {
        entry(id, HIDDEN);
    }
    cps_writes();
    assert((theme_count() == 1) && (auto_theme(DAY_UTC) == NIGHT));

    puts("themes: ok");
    return 0;
}
