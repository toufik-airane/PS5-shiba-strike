/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SHIBASTRIKE_APP_H
#define SHIBASTRIKE_APP_H

#include "game.h"

/* Match the public native Pad ABI on both hosts. */
enum {
    BTN_MENU = 0x0008, BTN_UP = 0x0010, BTN_RIGHT = 0x0020,
    BTN_DOWN = 0x0040, BTN_LEFT = 0x0080, BTN_L1 = 0x0400, BTN_R1 = 0x0800,
    BTN_TRIANGLE = 0x1000, BTN_CIRCLE = 0x2000, BTN_CROSS = 0x4000, BTN_SQUARE = 0x8000,
    BTN_DIR = 0x00f0, BTN_ALL = BTN_DIR | BTN_MENU | BTN_L1 | BTN_R1 | BTN_TRIANGLE |
                              BTN_CIRCLE | BTN_CROSS | BTN_SQUARE
};

typedef enum { TITLE, PLAY, PAUSED, GUIDE, RESULT } Screen;
typedef enum { PRIMARY, MANUAL, AUDIO, LEAVE, MENU_COUNT } MenuRow;
typedef struct {
    Game game;
    Screen screen, previous;
    uint64_t last_ms;
    uint32_t seed, pending;
    int fraction, choice, best, delay;
    bool quit;
} App;

void app_init(App *app, uint32_t seed);
void app_update(App *app, uint32_t pressed, uint32_t held, uint64_t now_ms);
void app_draw(const App *app, uint32_t *pixels, uint64_t now_ms);
uint32_t stick_direction(int x, int y);

#endif
