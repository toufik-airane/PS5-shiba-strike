/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "app.h"
#include "sound.h"

/* Both hosts normalize the stick around zero in units of 1/128. */
uint32_t stick_direction(int x, int y)
{
    uint32_t d = 0;
    if (x <= -46) d |= BTN_LEFT;
    if (x >= 46) d |= BTN_RIGHT;
    if (y <= -46) d |= BTN_UP;
    if (y >= 46) d |= BTN_DOWN;
    return d;
}

void app_init(App *a, uint32_t seed)
{
    *a = (App){ .screen = TITLE, .seed = seed };
    sound_music(MUSIC_MENU);
}

static Music flight_music(const Game *g)
{
    if (g->phase == CLEAR) return MUSIC_OFF;
    if (g->phase == WARNING || g->phase == BATTLE) return MUSIC_BOSS;
    if (g->stage == GLACIER_STRAIT) return MUSIC_ICE;
    if (g->stage == NEON_DELTA || g->stage == RIFT_CALDERA) return MUSIC_NEON;
    return MUSIC_FLIGHT;
}

static void play(App *a)
{
    a->screen = PLAY;
    a->fraction = 0;
    a->pending = 0;
    a->choice = PRIMARY;
    sound_music(flight_music(&a->game));
}

static void title(App *a)
{
    a->screen = TITLE;
    a->choice = PRIMARY;
    sound_music(MUSIC_MENU);
}

static void menu(App *a, uint32_t pressed)
{
    if (a->screen == GUIDE) {
        if (pressed & (BTN_CROSS | BTN_CIRCLE | BTN_MENU)) {
            a->screen = a->previous;
            sound_play(SND_MOVE);
        }
        return;
    }
    if (a->screen == PAUSED && (pressed & (BTN_MENU | BTN_CIRCLE))) {
        play(a);
        sound_play(SND_MOVE);
        return;
    }
    if (pressed & (BTN_UP | BTN_DOWN)) {
        int step = pressed & BTN_DOWN ? 1 : MENU_COUNT - 1;
        a->choice = (a->choice + step) % MENU_COUNT;
        sound_play(SND_MOVE);
    }
    if (a->choice == AUDIO && (pressed & (BTN_CROSS | BTN_LEFT | BTN_RIGHT))) {
        sound_enable(!sound_enabled());
        sound_play(SND_ACCEPT);
    } else if (pressed & BTN_CROSS) {
        sound_play(SND_ACCEPT);
        switch (a->choice) {
        case PRIMARY:
            if (a->screen == TITLE) game_start(&a->game, a->seed++);
            play(a);
            break;
        case MANUAL:
            a->previous = a->screen;
            a->screen = GUIDE;
            break;
        case LEAVE:
            if (a->screen == PAUSED) title(a);
            else a->quit = true;
            break;
        }
    }
}

static void advance(App *a, uint32_t held)
{
    Game *g = &a->game;
    /* Preserve short taps. Bombs and Overdrive consume the press only once,
     * even when advancing several ticks in the same frame. */
    uint32_t input = held | (a->pending & ~BTN_DIR);
    if (!(held & BTN_DIR)) input |= a->pending & BTN_DIR;
    Controls controls = {
        .dx = !!(input & BTN_RIGHT) - !!(input & BTN_LEFT),
        .dy = !!(input & BTN_DOWN) - !!(input & BTN_UP),
        .fire = (input & (BTN_CROSS | BTN_R1)) != 0,
        .focus = (input & (BTN_CIRCLE | BTN_L1)) != 0,
        .bomb = (a->pending & BTN_SQUARE) != 0,
        .overdrive = (a->pending & BTN_TRIANGLE) != 0
    };
    a->pending = 0;
    Phase old = g->phase;
    game_tick(g, controls);
    if (g->score > a->best) a->best = g->score;
    if (g->phase == old) return;
    switch (g->phase) {
    case WON: case LOST:
        a->screen = RESULT;
        a->delay = 500;
        sound_music(g->phase == WON ? MUSIC_WIN : MUSIC_OFF);
        break;
    case WARNING: case CLEAR: case APPROACH: sound_music(flight_music(g)); break;
    default: break;
    }
}

void app_update(App *a, uint32_t pressed, uint32_t held, uint64_t now_ms)
{
    uint64_t elapsed = now_ms - a->last_ms;
    a->last_ms = now_ms;
    if (a->screen == RESULT) {
        if (a->delay > 0) {
            a->delay = elapsed >= (unsigned)a->delay ? 0 : a->delay - (int)elapsed;
        } else if (pressed & BTN_CROSS) {
            game_start(&a->game, a->seed++);
            play(a);
        } else if (pressed & BTN_CIRCLE) title(a);
        return;
    }
    if (a->screen != PLAY) {
        menu(a, pressed);
        return;
    }
    /* A suspended application must not try to play the missing seconds. */
    if ((pressed & BTN_MENU) || elapsed > 500) {
        a->screen = PAUSED;
        a->choice = PRIMARY;
        sound_music(MUSIC_OFF);
        sound_play(SND_MOVE);
        return;
    }
    a->pending |= pressed;
    a->fraction += (int)(elapsed > 100 ? 100 : elapsed) * 60;
    while (a->fraction >= 1000 && a->screen == PLAY) {
        a->fraction -= 1000;
        advance(a, held);
    }
}
