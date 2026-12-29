/*
 * The themes of the menu on the PC: src/graphics/theme.c, src/services/custom_data.c, src/drivers/flash.c and
 * src/services/display.c (the choice) over a played 25Q128 (flashsim.c). Peperina is the theme of a radio where none was
 * chosen, the CPS hides it as any other, and auto takes the user's own themes first and Peperina last.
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
#define DAY_UTC   1782820800U // 2026-06-30 12:00
#define NIGHT_UTC 1782864000U // 2026-07-01 00:00

static uint32_t utc;
static uint8_t stored_theme;

// What display.c and theme.c call, as far as the choice needs it
settings_t settings;
const char *text(text_id_t id) { return (id == TEXT_THEME_PEPERINA) ? "Peperina" : "other"; }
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

int main(void)
{
    // auto as it comes: Sunlight by day, Deep sea at night
    reset();
    assert(theme_index(THEME_ID_PEPERINA) == 6);
    assert(auto_theme(DAY_UTC) == 1);
    assert(auto_theme(NIGHT_UTC) == 0);

    // auto as saved before Peperina (6): auto, not Peperina; Peperina chosen now is kept through a restart
    stored_theme = 6;
    assert(display_theme_choice() == THEME_ID_AUTO);
    assert(auto_theme(DAY_UTC) == 1);
    display_theme_choose(THEME_ID_PEPERINA);
    assert((stored_theme != 6) && (display_theme_choice() == THEME_ID_PEPERINA));
    assert(auto_theme(DAY_UTC) == THEME_ID_PEPERINA);

    // none chosen yet: Peperina, day and night; auto once it is chosen
    reset();
    stored_theme = 0xFF;
    assert(display_theme_choice() == THEME_ID_PEPERINA);
    assert((auto_theme(DAY_UTC) == THEME_ID_PEPERINA) && (auto_theme(NIGHT_UTC) == THEME_ID_PEPERINA));
    display_theme_step(1); // the last of the built-in ones: auto after it
    assert((stored_theme == THEME_ID_AUTO) && (auto_theme(DAY_UTC) == 1));

    // hidden by the CPS, as any other: not in the menu; auto where it was chosen, or none was
    entry(THEME_ID_PEPERINA, HIDDEN);
    cps_writes();
    assert((theme_index(THEME_ID_PEPERINA) < 0) && (theme_count() == 6));
    for (int i = 0; i < 10; i++) { // round the menu: never on it
        display_theme_step(1);
        assert(display_theme_choice() != THEME_ID_PEPERINA);
    }
    stored_theme = 0x30;
    assert((display_theme_choice() == THEME_ID_AUTO) && (auto_theme(NIGHT_UTC) == 0));
    stored_theme = 0xFF;
    assert((display_theme_choice() == THEME_ID_AUTO) && (auto_theme(NIGHT_UTC) == 0));

    // auto: the user's own first, each for its half of the day; one hidden never; without one of a kind, the built-in
    reset();
    entry(THEME_ID_USER, DARK | HIDDEN);
    entry(THEME_ID_USER + 1, 0);
    cps_writes();
    assert(auto_theme(DAY_UTC) == (THEME_ID_USER + 1));
    assert(auto_theme(NIGHT_UTC) == 0);
    entry(THEME_ID_USER + 2, DARK);
    cps_writes();
    assert(auto_theme(NIGHT_UTC) == (THEME_ID_USER + 2));
    assert(display_theme_choice() == THEME_ID_AUTO);

    // the built-in dark ones hidden: Peperina at night only when it is the last; it hidden too: what there is
    reset();
    entry(0, HIDDEN);
    entry(3, HIDDEN);
    cps_writes();
    assert(auto_theme(NIGHT_UTC) == 4);
    entry(4, HIDDEN);
    entry(5, HIDDEN);
    cps_writes();
    assert(auto_theme(NIGHT_UTC) == THEME_ID_PEPERINA);
    entry(THEME_ID_PEPERINA, HIDDEN);
    cps_writes();
    assert(auto_theme(NIGHT_UTC) == 1);

    puts("themes: ok");
    return 0;
}
