/*
 * The languages of the menu on the PC: src/services/language.c over a played 25Q128 (flashsim.c). English is built in,
 * Spanish comes from its slot, and a Chinese file left by an earlier version is not offered: a radio that had it chosen
 * comes up in English, and Spanish chosen stays Spanish.
 */

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "flashsim.h"
#include "crc.h"
#include "custom_data.h"
#include "font_cjk.h"
#include "language.h"
#include "settings.h"

settings_t settings;
bool settings_valid(void) { return true; }
void settings_changed(void) {}
void settings_set_option(uint32_t bit, bool on) { (void)bit; (void)on; }
bool font_cjk_has(const char *name) { (void)name; return true; }
void font_cjk_prefer(const char *name) { (void)name; }
void font_cjk_reload(void) {}

static void put32(uint8_t *p, uint32_t v)
{
    for (int i = 0; i < 4; i++) {
        p[i] = (uint8_t)(v >> (8 * i));
    }
}

// A language with no strings, as tools/text/langfile.py build_slot() lays it out
static void write_slot(int slot, const char *code, const char *name)
{
    uint8_t data[92] = "DM32LANG";

    strcpy((char *)&data[16], code);
    strcpy((char *)&data[24], name);
    strcpy((char *)&data[56], name);
    put32(&data[8], sizeof(data));
    put32(&data[12], crc32(&CRC32_IEEE, &data[16], sizeof(data) - 16));
    memcpy(&flashsim_memory[LANGUAGE_FLASH_ADDRESS + (slot * LANGUAGE_SLOT_SIZE)], data, sizeof(data));
}

static void choose(const char *code)
{
    uint8_t choice[4 + LANGUAGE_CODE_SIZE] = {1};

    strcpy((char *)&choice[4], code);
    assert(custom_data_write(CUSTOM_DATA_TYPE_LANGUAGE, choice, sizeof(choice)));
    language_load();
}

int main(void)
{
    flashsim_reset();
    write_slot(0, "zh", "Chinese");
    write_slot(1, "es", "Spanish");
    language_load();
    assert(language_count() == 2);
    assert(strcmp(language_code(0), "en") == 0);
    assert(strcmp(language_code(1), "es") == 0);
    assert(language_get() == 0);

    choose("zh");
    assert(language_get() == 0);
    choose("es");
    assert(language_get() == 1);
    assert(strcmp(language_name(1), "Spanish") == 0);

    // The older ways of having chosen Chinese: "DT" 4, then the option bit
    flashsim_reset();
    write_slot(0, "zh", "Chinese");
    settings.bitfield_options = SETTINGS_BIT_SECONDARY_LANGUAGE;
    language_load();
    assert(language_count() == 1);
    assert(language_get() == 0);
    puts("ok");
    return 0;
}
