/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "app.h"
#include "sound.h"
#include <assert.h>
#include <stdio.h>

static App a;
static uint64_t ms;

static void update(int delta, unsigned pressed, unsigned held)
{
    ms += delta;
    app_update(&a, pressed, held, ms);
}

static void tap(unsigned button)
{
    update(17, button, 0);
}

static void flight(void)
{
    app_init(&a, 123);
    tap(BTN_CROSS);
    assert(a.screen == PLAY);
    for (int i = 0; i < 90; ++i) update(17, 0, 0);
    assert(a.game.phase == WAVES);
}

static void timing(void)
{
    flight();
    Game *g = &a.game;
    int start = g->tick, stock = g->player.bombs;
    float y = g->player.y, x = g->player.x;
    unsigned diagonal = stick_direction(73, -97);
    update(2, BTN_CROSS | BTN_SQUARE, 0);
    update(15, diagonal, diagonal);
    assert(g->player.y < y && g->player.x > x);
    assert(g->shot_count && g->player.bombs == stock - 1);
    for (int i = 0; i < 19; ++i) update(50, 0, BTN_SQUARE | BTN_R1 | BTN_L1);
    update(33, 0, BTN_SQUARE | BTN_R1);
    assert(g->tick == start + 60 && g->shot_count > 2 && !g->player.focus);
    update(100, 0, BTN_SQUARE);
    update(100, 0, BTN_SQUARE);
    update(100, 0, BTN_SQUARE);
    update(100, 0, BTN_SQUARE);
    assert(!g->bomb_timer && g->player.bombs == stock - 1);
    update(17, 0, 0);
    tap(BTN_SQUARE);
    assert(g->player.bombs == stock - 2);
}

static void overdrive(void)
{
    flight();
    Pilot *p = &a.game.player;
    update(17, BTN_TRIANGLE, BTN_TRIANGLE);
    p->charge = DRIVE_FULL;
    update(50, 0, BTN_TRIANGLE);
    assert(!p->overdrive && p->charge == DRIVE_FULL);
    update(17, 0, 0);
    update(1, BTN_TRIANGLE, 0);
    update(17, 0, BTN_R1);
    assert(p->overdrive && !p->charge && a.game.shot_count);
    int remaining = p->overdrive;
    tap(BTN_MENU);
    update(500, 0, 0);
    tap(BTN_MENU);
    assert(p->overdrive == remaining);
    update(50, 0, 0);
    assert(p->overdrive == remaining - 3);
}

static void menus(void)
{
    flight();
    int tick = a.game.tick;
    int bombs = a.game.player.bombs;
    update(6000, BTN_SQUARE, BTN_RIGHT);
    assert(a.screen == PAUSED && a.game.tick == tick);
    tap(BTN_DOWN);
    tap(BTN_CROSS);
    assert(a.screen == GUIDE);
    update(3000, 0, BTN_RIGHT);
    tap(BTN_CIRCLE);
    assert(a.screen == PAUSED && a.game.tick == tick);
    tap(BTN_DOWN);
    tap(BTN_CROSS);
    assert(!sound_enabled());
    tap(BTN_CROSS);
    assert(sound_enabled());
    tap(BTN_MENU);
    update(17, 0, 0);
    assert(a.screen == PLAY && a.game.tick == tick + 1 && a.game.player.bombs == bombs);
    a.game.player.hull = 1;
    a.game.bullets[0] = (Bullet){.x = a.game.player.x, .y = a.game.player.y};
    a.game.bullet_count = 1;
    tap(BTN_CROSS);
    assert(a.screen == RESULT && a.game.phase == LOST);
    update(600, 0, BTN_CROSS);
    assert(a.screen == RESULT);
    tap(BTN_CROSS);
    assert(a.screen == PLAY && a.game.phase == APPROACH && a.game.player.hull == MAX_HULL);
    tap(BTN_MENU);
    tap(BTN_UP);
    tap(BTN_CROSS);
    assert(a.screen == TITLE && !a.quit);
}

int main(void)
{
    timing();
    overdrive();
    menus();
    puts("app tests passed");
    return 0;
}
