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

/*
 * OpenDMR, the list of the themes (themes.h) by id, and the order of Display options -> Theme (auto takes the first
 * light one by day, the first dark one at night). An id is never given to another theme: the radio's choice and the
 * CPS's block keep it.
 */

#include <stddef.h>
#include "themes.h"

const theme_t *const THEMES[] = {
    &theme_deep_sea,
    &theme_sunlight,
    &theme_clear_sky,
    &theme_graphite,
    &theme_night_amber,
    &theme_high_contrast,
    [6] = NULL, // Peperina's, retired: an entry of the CPS's block for it does nothing
    [THEME_ID_PASCAL_NIGHT] = &theme_pascal_night,
    [THEME_ID_PASCAL_DAY] = &theme_pascal_day,
};

const uint8_t THEMES_COUNT = sizeof(THEMES) / sizeof(THEMES[0]);

const uint8_t THEMES_MENU[] = {THEME_ID_PASCAL_NIGHT, THEME_ID_PASCAL_DAY, 0, 1, 2, 3, 4, 5};
const uint8_t THEMES_MENU_COUNT = sizeof(THEMES_MENU);
