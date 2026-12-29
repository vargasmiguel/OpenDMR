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

#ifndef DM32_ADDON_SCREEN_H
#define DM32_ADDON_SCREEN_H

#include <stddef.h>
#include "ui.h"

// Tools -> Add-ons: the installed ones as large icons, like the menus (addon_screen.c, services/addon.h)
extern const ui_screen_t addon_menu_screen; // arg: anything but NULL
// On top: its place as "name=value" lines, as ui_list_describe(); false: another screen on top
bool addon_menu_describe(char *out, size_t size);

// The add-on installed with this id, its screens opened (UI task). arg: what a native one's entry takes (src/modules/),
// NULL as from the list. false: not installed or not for this firmware, and a notice says so
bool addon_open(const char *id, const void *arg);
// A large one, in the overlay RAM, with something running besides its screens: stop() is asked, once those are closed,
// until it returns true; then the RAM is the receivers' again
void addon_heavy_set_stop(bool (*stop)(void));
bool addon_installed(const char *id); // and for this build of the firmware

#endif /* DM32_ADDON_SCREEN_H */
