/*
 * The themes of the menu on the PC: src/graphics/theme.c, src/services/custom_data.c, src/drivers/flash.c and
 * src/services/display.c (the choice) over a played 25Q128 (flashsim.c). Peperina hidden and shown from the radio in
 * the CPS's block, a restart (theme_init()), and auto, which must not take Peperina while another theme will do.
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
#define OTHER     0x44540003      // another block of ours after it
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
    uint8_t other[4] = {1, 2, 3, 4};
    uint8_t read[4];
    uint32_t length;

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

    // hidden with no block, no header: made, the size the CPS's; still hidden after a restart, and auto is used
    assert(theme_set_hidden(THEME_ID_PEPERINA, true));
    assert(custom_data_find(CUSTOM_DATA_TYPE_THEMES, &length) && (length == LENGTH));
    assert(custom_data_write(OTHER, other, sizeof(other)));
    theme_init();
    assert((theme_index(THEME_ID_PEPERINA) < 0) && (theme_count() == 6));
    assert(display_theme_choice() == THEME_ID_AUTO);
    assert(auto_theme(DAY_UTC) == 1);
    for (int i = 0; i < 10; i++) { // round the menu: never on it
        display_theme_step(1);
        assert(display_theme_choice() != THEME_ID_PEPERINA);
    }
    // shown again, and hidden again: the same entry
    assert(theme_set_hidden(THEME_ID_PEPERINA, false) && (theme_index(THEME_ID_PEPERINA) == 6));
    assert(theme_set_hidden(THEME_ID_PEPERINA, true));
    assert(custom_data_read(CUSTOM_DATA_TYPE_THEMES, block, sizeof(block)) && (block[1] == 1) && (block[4] == 6) &&
           (block[5] == HIDDEN));
    assert((block[24] == 0x04) && (block[25] == 0x1A) && (block[26] == 0x14)); // its background
    assert(custom_data_read(OTHER, read, sizeof(read)) && (memcmp(read, other, sizeof(other)) == 0));

    // beside the CPS's entries: theirs kept; recoloured and hidden keeps its colours
    reset();
    entry(0, HIDDEN);
    entry(THEME_ID_PEPERINA, COLOURS | DARK);
    entry(THEME_ID_USER, DARK);
    cps_writes();
    assert(theme_set_hidden(THEME_ID_PEPERINA, true));
    assert(custom_data_read(CUSTOM_DATA_TYPE_THEMES, block, sizeof(block)) && (block[1] == 3) &&
           (block[4 + 68 + 1] == (COLOURS | DARK | HIDDEN)));
    assert((theme_index(0) < 0) && (theme_index(THEME_ID_USER) >= 0));

    // auto at night with the other built-in dark ones hidden: the user's dark one, before Peperina; Peperina only
    // when it is the last dark one
    reset();
    entry(0, HIDDEN);
    entry(3, HIDDEN);
    entry(4, HIDDEN);
    cps_writes();
    assert(auto_theme(NIGHT_UTC) == THEME_ID_PEPERINA);
    entry(THEME_ID_USER, DARK);
    cps_writes();
    assert(auto_theme(NIGHT_UTC) == THEME_ID_USER);

    // the last theme of the menu stays; no room left: nothing changed
    reset();
    for (uint8_t id = 0; id < 6; id++) {
        entry(id, HIDDEN);
    }
    cps_writes();
    assert(!theme_set_hidden(THEME_ID_PEPERINA, true) && (theme_count() == 1));
    for (uint8_t id = 0; id < 8; id++) {
        entry(THEME_ID_USER + id, DARK);
    }
    cps_writes();
    assert(!theme_set_hidden(THEME_ID_PEPERINA, true) && (theme_index(THEME_ID_PEPERINA) == 0));

    puts("themes: ok");
    return 0;
}
