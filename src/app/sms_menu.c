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
 * OpenDMR, app: what the firmware keeps of the text messages' screens (sms_screen.h): the main menu's entry with the
 * unread count, the new message's notice and the options' DMR format. The screens themselves (sms_screen.c) are the add-on
 * "sms"; the messages are received, kept, sent and acknowledged without it (services/sms.c).
 */

#include <stdio.h>

#include "addon_screen.h"
#include "dmr_sms.h"
#include "lock_screen.h"
#include "sms.h"
#include "text.h"
#include "ui.h"
#include "sms_screen.h"

static void entry_format(char *buffer, size_t size)
{
    int unread = sms_unread();
    if (unread) {
        snprintf(buffer, size, "%d", unread);
    } else {
        buffer[0] = 0;
    }
}

const uint8_t sms_screen_newest = 1;

static void entry_open(void)
{
    addon_open("sms", NULL);
}

const ui_custom_t sms_menu_entry = {.format = entry_format, .select = entry_open};

// The new message's notice: its left key reads it (the newest of the inbox); not while the keypad is locked
static void notice_read(void)
{
    if (!lock_screen_is_keypad_locked() && (sms_count(SMS_INBOX) > 0)) {
        addon_open("sms", &sms_screen_newest);
    }
}

void sms_screen_init(void)
{
    ui_set_notice_action(UI_NOTICE_MAIL, notice_read, TEXT_SMS_READ);
}

static const text_id_t formats[DMR_SMS_FORMATS] = {TEXT_SMS_HYTERA, TEXT_SMS_MOTOROLA, TEXT_SMS_DMR};

static void format_format(char *buffer, size_t size)
{
    snprintf(buffer, size, "%s", text(formats[sms_dmr_format() % DMR_SMS_FORMATS]));
}

static void format_change(int direction, uint8_t modifiers)
{
    (void)modifiers;
    sms_set_dmr_format((uint8_t)((sms_dmr_format() + DMR_SMS_FORMATS + direction) % DMR_SMS_FORMATS));
}

const ui_custom_t sms_format_item = {.format = format_format, .change = format_change};
