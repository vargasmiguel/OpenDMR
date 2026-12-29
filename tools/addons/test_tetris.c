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
 * The Tetris add-on (addons/tetris) on the PC with a table of its own: games played with random keys, every drawing
 * call inside the screen, and again after it is left. tests/firmware/test_addon.py runs it with the sanitizers.
 */

#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "addon_api.h"

#define WIDTH  240
#define HEIGHT 320

static uint32_t kept[ADDON_KEEP_SIZE / 4];
static bool closed, timer;
static uint32_t now = 1, drawn, over;

static void api_close(void)
{
    closed = true;
}
static void timer_start(uint32_t ms)
{
    assert(ms > 0);
    timer = true;
}
static void timer_stop(void)
{
    timer = false;
}
static uint32_t millis(void)
{
    return now;
}
static uint16_t colour(uint32_t rgb)
{
    return (uint16_t)rgb;
}

static void box(int32_t x, int32_t y, int32_t w, int32_t h)
{
    assert((x >= 0) && (y >= 0) && (w > 0) && (h > 0) && ((x + w) <= WIDTH) && ((y + h) <= HEIGHT));
    drawn++;
}

static void fill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c, int32_t alpha)
{
    (void)c;
    (void)alpha;
    box(x, y, w, h);
}

static void round_rect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c, int32_t alpha)
{
    (void)r;
    (void)c;
    (void)alpha;
    box(x, y, w, h);
}

static void draw_text(int32_t x, int32_t y, const char *text, int font, int align, uint16_t c)
{
    (void)c;
    assert((x >= 0) && (x <= WIDTH) && (y >= 0) && (y < HEIGHT) && text && (font >= 0) && (font < ADDON_FONT_COUNT) &&
           (align >= ADDON_ALIGN_LEFT) && (align <= ADDON_ALIGN_RIGHT));
    over += (strcmp(text, "Game over") == 0);
}

static int32_t text_width(const char *text, int font)
{
    (void)font;
    return (int32_t)strlen(text) * 8;
}
static void status_bar(void)
{
}
static void draw_keys(const char *left, const char *right)
{
    (void)left;
    assert(right);
}

static const char *text(const char *name, const char *fallback)
{
    assert((strncmp(name, "TEXT_", 5) == 0) && fallback);
    return fallback;
}

static void sound(int s)
{
    assert((s >= 0) && (s < ADDON_SOUND_COUNT));
}
static void *keep(void)
{
    return kept;
}

static const addon_api_t api = {
    ADDON_API_MAJOR, ADDON_API_MINOR, ADDON_TARGET_DM32, WIDTH,  HEIGHT,   34,    290,        12,
    api_close,       timer_start,     timer_stop,        millis, colour,   fill,  round_rect, draw_text,
    text_width,      status_bar,      draw_keys,         text,   snprintf, sound, keep,
};

int main(void)
{
    const addon_app_t *app = addon_main(&api);
    uint32_t seed = 1;

    assert(app && app->enter && app->handle && app->draw);
    for (int round = 0; round < 5; round++) {
        app->enter();
        app->draw();
        assert(!timer); // waits for the first key
        for (int i = 0; i < 20000; i++) {
            addon_event_t ev = {ADDON_EVENT_KEY_PRESS, 0, 0};

            now += 10;
            seed = (seed * 1103515245u) + 12345u;
            ev.key = (uint8_t)((seed >> 16) % (ADDON_KEY_SIDE2 + 1));
            if (ev.key == ADDON_KEY_BACK) {
                ev = (addon_event_t){ADDON_EVENT_TIMER, ADDON_KEY_NONE, 0};
            }
            if (app->handle(&ev) && ((i % 8) == 0)) {
                app->draw();
            }
        }
        if (app->leave) {
            app->leave();
        }
    }
    assert(!closed && (over > 0) && (drawn > 0));
    assert(kept[0] > 0); // the best score, kept between the rounds
    app->handle(&(addon_event_t){ADDON_EVENT_KEY_PRESS, ADDON_KEY_BACK, 0});
    assert(closed);
    printf("ok: best %u\n", (unsigned)kept[0]);
    return 0;
}
