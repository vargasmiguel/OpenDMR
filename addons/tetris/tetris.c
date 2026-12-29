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
 * Add-on (docs/addons.md): Tetris. The seven tetrominoes fall on a 10 x 20 board; lines clear, the pace picks up and the
 * stack ends the game when it reaches the top. Left/Right move, Down drops a row, Up (or 2, or Green) turns, 5 drops
 * the piece, Red (BACK) returns to the menu. Green also starts again after a game over, as does any arrow. Drawn like
 * Pac-Man and Snake: black playfield, the status and key bars, a next-piece box and a game over card. Written for this
 * UI from the classic rules (no code from another firmware).
 */

#include <string.h>
#include "addon_api.h"

static const addon_api_t *api;

#define COLS         10
#define ROWS         20
#define TYPES        7
#define CELL         10
#define PLAY_X       16
#define PLAY_Y       54
#define HUD_Y        36
#define INFO_Y       (PLAY_Y + (ROWS * CELL) + 6)
#define PANEL_CX     180
#define NEXT_LABEL_Y 56
#define NEXT_BOX_Y   72
#define NEXT_BOX     64
#define NEXT_CELL    12
#define START_DROP   700 // ms per row at level 1
#define MIN_DROP     140
#define DROP_STEP    55
#define LEVEL_LINES  10
#define MAX_LEVEL    15

#define BOX_W 188
#define BOX_H 112
#define BOX_X ((api->width - BOX_W) / 2)
#define BOX_Y (PLAY_Y + (((ROWS * CELL) - BOX_H) / 2))

enum {
    ST_READY = 0,
    ST_PLAY,
    ST_OVER
};

// The seven pieces and their four turns; each turn is four rows of four cells.
static const uint8_t shapes[TYPES][4][4][4] =
    {
        [0] =
            {
                // I
                {{0, 0, 0, 0}, {1, 1, 1, 1}, {0, 0, 0, 0}, {0, 0, 0, 0}},
                {{0, 0, 1, 0}, {0, 0, 1, 0}, {0, 0, 1, 0}, {0, 0, 1, 0}},
                {{0, 0, 0, 0}, {0, 0, 0, 0}, {1, 1, 1, 1}, {0, 0, 0, 0}},
                {{0, 1, 0, 0}, {0, 1, 0, 0}, {0, 1, 0, 0}, {0, 1, 0, 0}},
            },
        [1] =
            {
                // O
                {{0, 1, 1, 0}, {0, 1, 1, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
                {{0, 1, 1, 0}, {0, 1, 1, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
                {{0, 1, 1, 0}, {0, 1, 1, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
                {{0, 1, 1, 0}, {0, 1, 1, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
            },
        [2] =
            {
                // T
                {{0, 1, 0, 0}, {1, 1, 1, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
                {{0, 1, 0, 0}, {0, 1, 1, 0}, {0, 1, 0, 0}, {0, 0, 0, 0}},
                {{0, 0, 0, 0}, {1, 1, 1, 0}, {0, 1, 0, 0}, {0, 0, 0, 0}},
                {{0, 1, 0, 0}, {1, 1, 0, 0}, {0, 1, 0, 0}, {0, 0, 0, 0}},
            },
        [3] =
            {
                // S
                {{0, 1, 1, 0}, {1, 1, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
                {{0, 1, 0, 0}, {0, 1, 1, 0}, {0, 0, 1, 0}, {0, 0, 0, 0}},
                {{0, 0, 0, 0}, {0, 1, 1, 0}, {1, 1, 0, 0}, {0, 0, 0, 0}},
                {{1, 0, 0, 0}, {1, 1, 0, 0}, {0, 1, 0, 0}, {0, 0, 0, 0}},
            },
        [4] =
            {
                // Z
                {{1, 1, 0, 0}, {0, 1, 1, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
                {{0, 0, 1, 0}, {0, 1, 1, 0}, {0, 1, 0, 0}, {0, 0, 0, 0}},
                {{0, 0, 0, 0}, {1, 1, 0, 0}, {0, 1, 1, 0}, {0, 0, 0, 0}},
                {{0, 1, 0, 0}, {1, 1, 0, 0}, {1, 0, 0, 0}, {0, 0, 0, 0}},
            },
        [5] =
            {
                // J
                {{1, 0, 0, 0}, {1, 1, 1, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
                {{0, 1, 1, 0}, {0, 1, 0, 0}, {0, 1, 0, 0}, {0, 0, 0, 0}},
                {{0, 0, 0, 0}, {1, 1, 1, 0}, {0, 0, 1, 0}, {0, 0, 0, 0}},
                {{0, 1, 0, 0}, {0, 1, 0, 0}, {1, 1, 0, 0}, {0, 0, 0, 0}},
            },
        [6] =
            {
                // L
                {{0, 0, 1, 0}, {1, 1, 1, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
                {{0, 1, 0, 0}, {0, 1, 0, 0}, {0, 1, 1, 0}, {0, 0, 0, 0}},
                {{0, 0, 0, 0}, {1, 1, 1, 0}, {1, 0, 0, 0}, {0, 0, 0, 0}},
                {{1, 1, 0, 0}, {0, 1, 0, 0}, {0, 1, 0, 0}, {0, 0, 0, 0}},
            },
};

static const uint32_t piece_rgb[TYPES] = {
    0x00E6FF, // I
    0xFFE600, // O
    0xB04CFF, // T
    0x00E676, // S
    0xFF3B30, // Z
    0x2979FF, // J
    0xFF9500, // L
};

static const uint16_t line_score[5] = {0, 40, 100, 300, 1200};

static uint16_t c_bg, c_wall, c_grid, c_text, c_dim, c_score, c_ready, c_card, c_ghost;
static uint16_t c_block[TYPES];

static uint8_t board[ROWS][COLS];
static int piece_type, piece_rot, piece_x, piece_y, next_type;
static uint32_t score, lines;
static int level;
static int state;
static uint32_t *best; // api->keep(): it outlives the add-on in the RAM
static uint32_t rng_state;

static void game_over(void);

static void fill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t colour)
{
    api->fill(x, y, w, h, colour, ADDON_ALPHA_OPAQUE);
}

// ---- colours ----

static void colours_init(void)
{
    c_bg = api->colour(0x000000);
    c_wall = api->colour(0x2128BE);
    c_grid = api->colour(0x161616);
    c_text = api->colour(0xFFFFFF);
    c_dim = api->colour(0x8E8E93);
    c_score = api->colour(0xFFCC00);
    c_ready = api->colour(0xFFE600);
    c_card = api->colour(0x1C1C1E);
    c_ghost = api->colour(0x2C2C2E);

    for (int i = 0; i < TYPES; i++) {
        c_block[i] = api->colour(piece_rgb[i]);
    }
}

// ---- the game ----

static uint32_t next_random(uint32_t n)
{
    rng_state = (rng_state * 1103515245u) + 12345u;
    return (rng_state >> 16) % n;
}

static uint32_t drop_ms(void)
{
    uint32_t ms = START_DROP - ((uint32_t)(level - 1) * DROP_STEP);
    return (ms < MIN_DROP) ? MIN_DROP : ms;
}

static bool cell_set(int type, int rot, int row, int col)
{
    return shapes[type][rot][row][col] != 0;
}

static bool can_place(int type, int rot, int px, int py)
{
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (!cell_set(type, rot, row, col)) {
                continue;
            }
            int x = px + col;
            int y = py + row;

            if ((x < 0) || (x >= COLS) || (y >= ROWS)) {
                return false;
            }
            if ((y >= 0) && (board[y][x] != 0)) {
                return false;
            }
        }
    }
    return true;
}

static void update_best(void)
{
    if (score > *best) {
        *best = score;
    }
}

static void add_score(uint32_t points)
{
    score += points;
    update_best();
}

static int level_now(void)
{
    int value = 1 + (int)(lines / LEVEL_LINES);
    return (value > MAX_LEVEL) ? MAX_LEVEL : value;
}

static bool spawn_piece(void)
{
    piece_type = next_type;
    next_type = (int)next_random(TYPES);
    piece_rot = 0;
    piece_x = 3;
    piece_y = 0;

    if (!can_place(piece_type, piece_rot, piece_x, piece_y)) {
        game_over();
        return false;
    }
    return true;
}

static void reset_game(void)
{
    memset(board, 0, sizeof(board));
    score = 0;
    lines = 0;
    level = 1;
    state = ST_READY;
    api->timer_stop();

    next_type = (int)next_random(TYPES);
    spawn_piece();
}

static int clear_lines(void)
{
    int cleared = 0;

    for (int y = ROWS - 1; y >= 0;) {
        bool full = true;

        for (int x = 0; x < COLS; x++) {
            if (board[y][x] == 0) {
                full = false;
                break;
            }
        }
        if (!full) {
            y--;
            continue;
        }
        for (int row = y; row > 0; row--) {
            memcpy(board[row], board[row - 1], COLS);
        }
        memset(board[0], 0, COLS);
        cleared++;
    }
    return cleared;
}

static void lock_piece(void)
{
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (!cell_set(piece_type, piece_rot, row, col)) {
                continue;
            }
            int x = piece_x + col;
            int y = piece_y + row;
            if ((x >= 0) && (x < COLS) && (y >= 0) && (y < ROWS)) {
                board[y][x] = (uint8_t)(piece_type + 1);
            }
        }
    }

    int cleared = clear_lines();

    if (cleared > 0) {
        add_score((uint32_t)line_score[cleared] * (uint32_t)level);
        lines += (uint32_t)cleared;
        level = level_now();
        api->sound(ADDON_SOUND_ACK);
    }
    update_best();
    spawn_piece();
}

static void start_play(void)
{
    if (state != ST_READY) {
        return;
    }
    state = ST_PLAY;
    api->timer_start(drop_ms());
}

static void move_piece(int dx)
{
    if (can_place(piece_type, piece_rot, piece_x + dx, piece_y)) {
        piece_x += dx;
    }
}

static void rotate_piece(void)
{
    static const int8_t kicks[6][2] = {{0, 0}, {-1, 0}, {1, 0}, {-2, 0}, {2, 0}, {0, -1}};
    int rot = (piece_rot + 1) & 3;

    for (int i = 0; i < 6; i++) {
        int x = piece_x + kicks[i][0];
        int y = piece_y + kicks[i][1];

        if (y < 0) {
            continue; // never above the board
        }
        if (can_place(piece_type, rot, x, y)) {
            piece_rot = rot;
            piece_x = x;
            piece_y = y;
            api->sound(ADDON_SOUND_KEY);
            return;
        }
    }
}

static void soft_drop(void)
{
    if (can_place(piece_type, piece_rot, piece_x, piece_y + 1)) {
        piece_y++;
        add_score(1);
        api->timer_start(drop_ms());
        return;
    }
    lock_piece();
    if (state == ST_PLAY) {
        api->timer_start(drop_ms());
    }
}

static void hard_drop(void)
{
    while (can_place(piece_type, piece_rot, piece_x, piece_y + 1)) {
        piece_y++;
        add_score(2);
    }
    lock_piece();
    if (state == ST_PLAY) {
        api->timer_start(drop_ms());
    }
}

static bool timer_tick(void)
{
    if (state != ST_PLAY) {
        return false;
    }
    if (can_place(piece_type, piece_rot, piece_x, piece_y + 1)) {
        piece_y++;
    } else {
        lock_piece();
    }
    if (state == ST_PLAY) {
        api->timer_start(drop_ms());
    }
    return true;
}

static void game_over(void)
{
    state = ST_OVER;
    update_best();
    api->timer_stop();
    api->sound(ADDON_SOUND_ERROR);
}

// ---- drawing ----

static void draw_hud(void)
{
    char buffer[32];

    api->format(buffer, sizeof(buffer), "%s %lu", api->text("TEXT_GAME_SCORE", "Score"), (unsigned long)score);
    api->draw_text(api->margin, HUD_Y, buffer, ADDON_FONT_14, ADDON_ALIGN_LEFT, c_score);

    api->format(buffer, sizeof(buffer), "%s %lu", api->text("TEXT_GAME_BEST", "Best"), (unsigned long)*best);
    api->draw_text(api->width - api->margin, HUD_Y, buffer, ADDON_FONT_14, ADDON_ALIGN_RIGHT, c_dim);
}

static void draw_cell(int32_t x, int32_t y, int size, uint16_t colour)
{
    api->round_rect(x + 1, y + 1, size - 2, size - 2, 2, colour, ADDON_ALPHA_OPAQUE);
}

static void draw_piece(int type, int rot, int px, int py, int size, uint16_t colour)
{
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (cell_set(type, rot, row, col)) {
                draw_cell(px + (col * size), py + (row * size), size, colour);
            }
        }
    }
}

static void draw_playfield(void)
{
    const int32_t width = COLS * CELL;
    const int32_t height = ROWS * CELL;

    api->round_rect(PLAY_X - 4, PLAY_Y - 4, width + 8, height + 8, 8, c_wall, ADDON_ALPHA_OPAQUE);
    api->round_rect(PLAY_X, PLAY_Y, width, height, 5, c_bg, ADDON_ALPHA_OPAQUE);

    for (int x = 1; x < COLS; x++) {
        fill(PLAY_X + (x * CELL), PLAY_Y + 1, 1, height - 2, c_grid);
    }
    for (int y = 1; y < ROWS; y++) {
        fill(PLAY_X + 1, PLAY_Y + (y * CELL), width - 2, 1, c_grid);
    }

    for (int y = 0; y < ROWS; y++) {
        for (int x = 0; x < COLS; x++) {
            if (board[y][x] != 0) {
                draw_cell(PLAY_X + (x * CELL), PLAY_Y + (y * CELL), CELL, c_block[board[y][x] - 1]);
            }
        }
    }

    if (state != ST_OVER) {
        int ghost_y = piece_y;

        while (can_place(piece_type, piece_rot, piece_x, ghost_y + 1)) {
            ghost_y++;
        }
        if (ghost_y > piece_y) {
            draw_piece(piece_type, piece_rot, PLAY_X + (piece_x * CELL), PLAY_Y + (ghost_y * CELL), CELL, c_ghost);
        }
        draw_piece(piece_type, piece_rot, PLAY_X + (piece_x * CELL), PLAY_Y + (piece_y * CELL), CELL,
                   c_block[piece_type]);
    }
}

static void draw_panel(void)
{
    char buffer[24];
    const int32_t box_x = PANEL_CX - (NEXT_BOX / 2);

    api->draw_text(PANEL_CX, NEXT_LABEL_Y, api->text("TEXT_GAME_NEXT", "Next"), ADDON_FONT_12, ADDON_ALIGN_CENTER,
                   c_dim);

    api->round_rect(box_x - 2, NEXT_BOX_Y - 2, NEXT_BOX + 4, NEXT_BOX + 4, 10, c_wall, ADDON_ALPHA_OPAQUE);
    api->round_rect(box_x, NEXT_BOX_Y, NEXT_BOX, NEXT_BOX, 8, c_card, ADDON_ALPHA_OPAQUE);

    const int32_t preview = (NEXT_CELL * 4);
    draw_piece(next_type, 0, PANEL_CX - (preview / 2), NEXT_BOX_Y + ((NEXT_BOX - preview) / 2), NEXT_CELL,
               c_block[next_type]);

    api->draw_text(PANEL_CX, 152, api->text("TEXT_GAME_LEVEL", "Level"), ADDON_FONT_12, ADDON_ALIGN_CENTER, c_dim);
    api->format(buffer, sizeof(buffer), "%d", level);
    api->draw_text(PANEL_CX, 166, buffer, ADDON_FONT_20, ADDON_ALIGN_CENTER, c_score);

    api->draw_text(PANEL_CX, 196, api->text("TEXT_GAME_LINES", "Lines"), ADDON_FONT_12, ADDON_ALIGN_CENTER, c_dim);
    api->format(buffer, sizeof(buffer), "%lu", (unsigned long)lines);
    api->draw_text(PANEL_CX, 210, buffer, ADDON_FONT_20, ADDON_ALIGN_CENTER, c_score);
}

static void draw_info(void)
{
    api->draw_text(api->margin, INFO_Y, api->text("TEXT_GAME_DROP", "5: drop"), ADDON_FONT_12, ADDON_ALIGN_LEFT, c_dim);
    api->draw_text(api->width - api->margin, INFO_Y, api->text("TEXT_GAME_ROTATE", "OK: rotate"), ADDON_FONT_12,
                   ADDON_ALIGN_RIGHT, c_dim);
}

static void draw_ready(void)
{
    const int32_t centre = PLAY_Y + ((ROWS * CELL) / 2);

    api->round_rect(PLAY_X - 8, centre - 17, (COLS * CELL) + 16, 34, 8, c_card, ADDON_ALPHA_OPAQUE);
    api->draw_text(PLAY_X + ((COLS * CELL) / 2), centre - 10, api->text("TEXT_GAME_READY", "Ready!"), ADDON_FONT_20,
                   ADDON_ALIGN_CENTER, c_ready);
}

static void draw_game_over(void)
{
    char buffer[32];

    api->round_rect(BOX_X - 2, BOX_Y - 2, BOX_W + 4, BOX_H + 4, 10, c_wall, ADDON_ALPHA_OPAQUE);
    api->round_rect(BOX_X, BOX_Y, BOX_W, BOX_H, 8, c_card, ADDON_ALPHA_OPAQUE);

    api->draw_text(api->width / 2, BOX_Y + 14, api->text("TEXT_GAME_OVER", "Game over"), ADDON_FONT_20,
                   ADDON_ALIGN_CENTER, c_ready);

    api->format(buffer, sizeof(buffer), "%s %lu", api->text("TEXT_GAME_SCORE", "Score"), (unsigned long)score);
    api->draw_text(api->width / 2, BOX_Y + 46, buffer, ADDON_FONT_17, ADDON_ALIGN_CENTER, c_text);
    api->draw_text(api->width / 2, BOX_Y + 76, api->text("TEXT_GAME_RESTART", "OK: restart"), ADDON_FONT_12,
                   ADDON_ALIGN_CENTER, c_dim);
}

static void draw(void)
{
    fill(0, 0, api->width, api->height, c_bg);
    api->draw_status_bar();
    draw_hud();
    draw_playfield();
    if (state != ST_OVER) {
        draw_panel();
    }
    draw_info();
    if (state == ST_READY) {
        draw_ready();
    }
    if (state == ST_OVER) {
        draw_game_over();
    }
    api->draw_keys(NULL, api->text("TEXT_UI_BACK", "Back"));
}

// ---- the screen ----

static bool is_direction(uint8_t key)
{
    return (key == ADDON_KEY_LEFT) || (key == ADDON_KEY_RIGHT) || (key == ADDON_KEY_UP) || (key == ADDON_KEY_DOWN) ||
           (key == 2) || (key == 4) || (key == 6) || (key == 8);
}

static bool handle(const addon_event_t *ev)
{
    if (ev->type == ADDON_EVENT_TIMER) {
        return timer_tick();
    }
    if (ev->type != ADDON_EVENT_KEY_PRESS) {
        return false;
    }

    if (ev->key == ADDON_KEY_BACK) {
        api->sound(ADDON_SOUND_KEY);
        api->close();
        return true;
    }

    if (state == ST_OVER) {
        if ((ev->key == ADDON_KEY_OK) || (ev->key == 5) || is_direction(ev->key)) {
            reset_game();
            return true;
        }
        return false;
    }

    if (state == ST_READY) {
        if ((ev->key != ADDON_KEY_OK) && (ev->key != 5) && !is_direction(ev->key)) {
            return false;
        }
        start_play();
    }

    switch (ev->key) {
        case ADDON_KEY_LEFT:
        case 4:
            move_piece(-1);
            break;
        case ADDON_KEY_RIGHT:
        case 6:
            move_piece(1);
            break;
        case ADDON_KEY_DOWN:
        case 8:
            soft_drop();
            break;
        case ADDON_KEY_UP:
        case 2:
        case ADDON_KEY_OK:
            rotate_piece();
            break;
        case 5:
            hard_drop();
            break;
        default:
            break;
    }
    return true;
}

static void enter(void)
{
    best = (uint32_t *)api->keep();
    rng_state = api->millis();
    colours_init();
    reset_game();
}

static const addon_app_t app = {
    .enter = enter,
    .handle = handle,
    .draw = draw,
};

const addon_app_t *addon_main(const addon_api_t *firmware)
{
    api = firmware;
    return &app;
}
