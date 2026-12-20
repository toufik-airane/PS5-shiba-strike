/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "game.h"
#include "sound.h"

#include <assert.h>
#include <stdio.h>

static const Controls idle = {0};
static const Controls detonate = {.bomb = true};

static void advance_to(Game *g, Phase phase, int limit)
{
    while (g->phase != phase && limit-- > 0) game_tick(g, idle);
    assert(g->phase == phase);
}

static void flight(Game *g)
{
    game_start(g, 5721);
    advance_to(g, WAVES, 120);
    g->enemy_count = 0;
}

static void contact(Game *g, BulletKind kind, float offset)
{
    g->bullets[g->bullet_count++] = (Bullet){.x = g->player.x + offset,
                                             .y = g->player.y, .kind = kind};
}

static void pickup(Game *g, ItemKind kind)
{
    g->items[g->item_count++] = (Item){.x = g->player.x, .y = g->player.y, .kind = kind};
    game_tick(g, idle);
}

static void test_flight(void)
{
    Game g;
    flight(&g);
    Pilot *p = &g.player;
    float x = p->x, y = p->y;
    game_tick(&g, (Controls){.dx = 1});
    float speed = p->x - x;
    x = p->x;
    game_tick(&g, (Controls){.dx = 1, .dy = -1});
    float dx = p->x - x, dy = p->y - y;
    float diff = speed * speed - dx * dx - dy * dy;
    assert(dx > 0 && dy < 0 && diff > -0.01f && diff < 0.01f);
    x = p->x;
    game_tick(&g, (Controls){.dx = -1, .focus = true});
    assert(x > p->x && x - p->x < speed && p->bank == -1);

    pickup(&g, BEAM);
    assert(p->laser && p->power == 2);
    pickup(&g, SPREAD);
    pickup(&g, POWER);
    pickup(&g, POWER);
    assert(!p->laser && p->power == MAX_POWER);
    pickup(&g, MISSILES);
    /* A tap launches missiles even between salvos. Focus rounds cannot reach this flank. */
    g.enemies[g.enemy_count++] = (Enemy){.x = p->x + 120, .y = 154, .hp = 6, .kind = DART};
    game_tick(&g, (Controls){.fire = true, .focus = true});
    for (int i = 0; i < 40; ++i) game_tick(&g, idle);
    assert(g.kills == 1 && g.score > 0);
}

static void test_spread(void)
{
    Game g;
    for (int focus = 0; focus <= 1; ++focus) {
        flight(&g);
        for (int i = -1; i <= 1; ++i)
            g.enemies[g.enemy_count++] = (Enemy){.x = g.player.x + 30 * i, .y = 166,
                                                .kind = DART, .hp = 3};
        for (int t = 0; t < 22; ++t)
            game_tick(&g, (Controls){.fire = t < 6, .focus = focus});
        assert(g.kills == (focus ? 1 : 3));
    }
}

static void test_laser(void)
{
    Game g;
    flight(&g);
    pickup(&g, BEAM);
    /* One pulse goes through both kills, but stops at the surviving target. */
    for (int i = 0; i < 4; ++i)
        g.enemies[g.enemy_count++] = (Enemy){.x = g.player.x, .y = 230 - 60 * i,
                                            .kind = DART, .hp = i == 2 ? 18 : 3};
    game_tick(&g, (Controls){.fire = true});
    for (int t = 0; t < 24; ++t) game_tick(&g, idle);
    assert(g.kills == 2 && g.enemy_count == 2 && !g.shot_count);
    for (int i = 0; i < g.enemy_count; ++i) {
        const Enemy *e = &g.enemies[i];
        if (e->y == 110) assert(e->hp > 0 && e->hp < 18);
        else assert(e->y == 50 && e->hp == 3);
    }
}

static void test_rocket(void)
{
    Game g;
    flight(&g);
    g.enemies[g.enemy_count++] = (Enemy){.x = 100, .y = 25, .kind = DART, .hp = 18};
    g.enemies[g.enemy_count++] = (Enemy){.x = 137, .y = 25, .kind = DART, .hp = 3};
    g.enemies[g.enemy_count++] = (Enemy){.x = 63, .y = 25, .kind = DART, .hp = 3};
    g.enemies[g.enemy_count++] = (Enemy){.x = 100 + ROCKET_RADIUS, .y = 25, .kind = DART, .hp = 3};
    g.enemies[g.enemy_count++] = (Enemy){.x = 101 + ROCKET_RADIUS, .y = 25, .kind = DART, .hp = 3};
    g.enemies[g.enemy_count++] = (Enemy){.x = 100, .y = -5, .kind = DART, .hp = 3};
    g.shots[g.shot_count++] = (Shot){.x = 100, .y = 25, .kind = ROCKET, .damage = 10};
    game_tick(&g, idle);
    assert(g.kills == 3 && g.enemy_count == 3 && !g.shot_count);
    for (int i = 0; i < g.enemy_count; ++i) {
        const Enemy *e = &g.enemies[i];
        if (e->y < 0 || e->x == 101 + ROCKET_RADIUS) assert(e->hp == 3);
        else assert(e->x == 100 && e->hp == 8);
    }
}

static void test_upgrades(void)
{
    Game g;
    flight(&g);
    pickup(&g, BEAM);
    pickup(&g, POWER);
    /* Off-axis targets need the new side lances. Focus keeps them parallel. */
    for (int s = -1; s <= 1; s += 2)
        g.enemies[g.enemy_count++] = (Enemy){.x = g.player.x + 20 * s, .y = 154,
                                            .kind = DART, .hp = 3};
    game_tick(&g, (Controls){.fire = true, .focus = true});
    for (int i = 0; i < 12; ++i) game_tick(&g, idle);
    assert(g.kills == 2);
    pickup(&g, MISSILES);
    pickup(&g, MISSILES);
    int charge = g.player.charge;
    pickup(&g, MISSILES);
    assert(g.player.charge > charge);
    game_tick(&g, (Controls){.fire = true});
    int rockets = 0;
    for (int i = 0; i < g.shot_count; ++i) rockets += g.shots[i].kind == ROCKET;
    assert(rockets == 4);
}

static void test_drive(void)
{
    Game g;
    flight(&g);
    Pilot *p = &g.player;
    const Controls activate = {.overdrive = true};
    p->charge = DRIVE_FULL - 1;
    game_tick(&g, activate);
    assert(!p->overdrive && p->charge == DRIVE_FULL - 1);
    pickup(&g, MEDAL);
    assert(p->charge == DRIVE_FULL);
    /* A single column sweeps stacked ships and bullets, not the next lane. */
    for (int i = 0; i < 3; ++i)
        g.enemies[g.enemy_count++] = (Enemy){.x = p->x + (i == 2 ? 60 : 0),
                                            .y = 80 + i * 42, .hp = 3, .kind = DART};
    for (int i = 0; i < 2; ++i)
        g.bullets[g.bullet_count++] = (Bullet){.x = p->x + DRIVE_RADIUS + i, .y = 232};
    game_tick(&g, activate);
    assert(g.kills == 2 && g.enemy_count == 1 && g.enemies[0].x == p->x + 60);
    assert(g.bullet_count == 1 && g.bullets[0].x == p->x + DRIVE_RADIUS + 1);
    assert(p->overdrive == DRIVE_TICKS && !p->charge);
    g.age = wave_duration(g.stage) - 1;
    game_tick(&g, idle);
    int remaining = p->overdrive;
    advance_to(&g, BATTLE, 180);
    for (int i = 0; i < DESCENT; ++i) game_tick(&g, idle);
    assert(p->overdrive == remaining && g.boss.hp == g.boss.max_hp);
    p->x = g.boss.x - WING_DX;
    for (int i = 0; i < 12; ++i) game_tick(&g, idle);
    assert(g.boss.wing[0] < g.boss.wing_max && g.boss.wing[1] == g.boss.wing_max);
    for (int i = 12; i < remaining; ++i) game_tick(&g, idle);
    assert(!p->overdrive && g.boss.hp == g.boss.max_hp);
}

static void test_full_width(void)
{
    Game g;
    flight(&g);
    int centre = FIELD_W / 2;
    assert(centre * 2 * 9 == FIELD_H * 16 && g.player.x == centre);
    for (int i = 0; i < 85; ++i) game_tick(&g, (Controls){.dx=-1});
    assert(g.player.x < 16 && g.player.x > 0);
    for (int i = 0; i < 160; ++i) game_tick(&g, (Controls){.dx=1});
    assert(g.player.x > FIELD_W - 16 && g.player.x < FIELD_W);
    bool left = false, right = false;
    for (int t = 0; t < 800 && !(left && right); ++t) {
        game_tick(&g, idle);
        for (int i = 0; i < g.enemy_count; ++i) {
            const Enemy *e = &g.enemies[i];
            if (e->y < 0 || e->y > FIELD_H) continue;
            if (e->x < FIELD_W / 5) left = true;
            if (e->x > FIELD_W * 4 / 5) right = true;
        }
    }
    assert(left && right);
}

static void test_damage(void)
{
    Game g;
    flight(&g);
    Pilot *p = &g.player;
    pickup(&g, SHIELD);
    pickup(&g, MEDAL);
    assert(g.combo == 1 && p->shield);
    contact(&g, PELLET, 6);
    game_tick(&g, idle);
    assert(p->shield);
    contact(&g, ORB, 6);
    contact(&g, PELLET, 0);
    game_tick(&g, idle);
    assert(!p->shield && p->hull == MAX_HULL && g.combo == 1);
    contact(&g, ORB, 0);
    game_tick(&g, idle);
    assert(p->hull == MAX_HULL);
    while (p->invulnerable > 1) game_tick(&g, idle);
    contact(&g, ORB, 6);
    game_tick(&g, idle);
    assert(p->hull == MAX_HULL - 1 && !g.combo);
    pickup(&g, REPAIR);
    pickup(&g, REPAIR);
    assert(p->hull == MAX_HULL);
    p->invulnerable = 0;
    p->hull = 1;
    contact(&g, PELLET, 0);
    game_tick(&g, idle);
    assert(g.phase == LOST && !p->hull);
    int tick = g.tick;
    game_tick(&g, detonate);
    assert(g.phase == LOST && g.tick == tick);
}

static void test_bomb(void)
{
    Game g;
    flight(&g);
    contact(&g, ORB, 0);
    contact(&g, PELLET, 100);
    g.enemies[g.enemy_count++] = (Enemy){.origin = 50, .y = 80, .kind = CARRIER,
                                        .pattern = SHIELD, .hp = 8};
    g.enemies[g.enemy_count++] = (Enemy){.x = 80, .y = -90, .kind = DART, .hp = 3};
    game_tick(&g, detonate);
    assert(!g.bullet_count && g.player.hull == MAX_HULL);
    assert(g.player.bombs == 1 && g.bomb_timer == BOMB_TICKS);
    assert(g.enemy_count == 1 && g.enemies[0].y < 0);
    assert(g.item_count == 1 && g.items[0].kind == SHIELD);
    game_tick(&g, detonate);
    assert(g.player.bombs == 1);
    pickup(&g, BOMB);
    assert(g.player.bombs == 2);
}

static void encounter(Game *g)
{
    game_start(g, 852);
    g->phase = WARNING;
    advance_to(g, BATTLE, 180);
    for (int i = 0; i < DESCENT; ++i) game_tick(g, idle);
}

static void test_interlock(void)
{
    Game g;
    encounter(&g);
    Boss *b = &g.boss;
    int full = b->hp;
    b->wing[0] = 1;
    game_tick(&g, detonate);
    assert(!b->wing[0] && b->wing[1] > 0 && b->hp == full);
    g.shots[g.shot_count++] = (Shot){.x = b->x, .y = b->y + CORE_DY, .damage = 100};
    game_tick(&g, idle);
    assert(b->hp == full);
    while (g.bomb_timer > 1) game_tick(&g, idle);
    b->wing[1] = 1;
    contact(&g, PELLET, 0);
    game_tick(&g, detonate);
    assert(!b->wing[1] && !g.bullet_count && b->hp == full);
    while (g.bomb_timer > 1) game_tick(&g, idle);
    g.player.bombs = 1;
    b->beam_timer = BEAM_ACTIVE;
    b->beam_x = (int)g.player.x;
    game_tick(&g, detonate);
    assert(b->hp < full && b->hp > 0 && !b->beam_timer && g.player.hull == MAX_HULL);
}

static void test_beam(void)
{
    Game g;
    encounter(&g);
    Boss *b = &g.boss;
    for (int side = -1; side <= 1; side += 2)
        g.shots[g.shot_count++] = (Shot){.x = b->x + side * WING_DX,
                                         .y = b->y + WING_DY, .damage = b->wing_max};
    game_tick(&g, idle);
    assert(b->beam_timer > BEAM_ACTIVE && b->beam_x == (int)g.player.x);
    while (b->beam_timer > BEAM_ACTIVE + 1) game_tick(&g, idle);
    assert(g.player.hull == MAX_HULL);
    game_tick(&g, idle);
    assert(b->beam_timer == BEAM_ACTIVE && g.player.hull == MAX_HULL - 1);
    while (b->beam_timer > 0) game_tick(&g, idle);
    assert(g.player.hull == MAX_HULL - 1);
}

static void test_split_beams(void)
{
    /* At either edge the outer lanes fold back onto the field. The double
     * beam must leave the third lane safe, even during Overdrive. */
    for (int side = 0; side < 2; ++side) {
        for (int lane = 1; lane <= 2; ++lane) {
            for (int triple = 0; triple <= 1; ++triple) {
                Game g;
                encounter(&g);
                g.stage = triple ? HIGH_ORBIT : NEON_DELTA;
                g.boss.wing[0] = g.boss.wing[1] = 0;
                g.boss.beam_x = side ? FIELD_W - 15 : 14;
                g.boss.beam_timer = BEAM_ACTIVE + 2;
                g.player.x = g.boss.beam_x + (side ? -148 : 148) * lane;
                g.player.charge = DRIVE_FULL;
                game_tick(&g, (Controls){.overdrive = true});
                assert(g.player.hull == MAX_HULL);
                game_tick(&g, idle);
                assert(g.player.hull == MAX_HULL - (triple || lane == 1));
            }
        }
    }
}

static void test_campaign(void)
{
    Game g;
    game_start(&g, 0);
    for (int stage = 0; stage < STAGES; ++stage) {
        assert(g.stage == stage && g.phase == APPROACH);
        assert(!g.bullet_count && !g.enemy_count && !g.boss.beam_timer);
        /* Isolate progression and base-weapon damage from pilot skill. */
        g.player.invulnerable = 12000;
        advance_to(&g, WAVES, 120);
        int refills = 0;
        for (int t = 0; t < wave_duration(stage) && g.phase == WAVES; ++t) {
            for (int i = 0; i < g.item_count; ++i)
                if (g.items[i].kind == BOMB && g.items[i].age == 1) ++refills;
            game_tick(&g, idle);
        }
        assert(g.phase == WARNING && refills >= 2 && !g.bullet_count && !g.enemy_count);
        advance_to(&g, BATTLE, 180);
        g.player.power = 1;
        g.player.laser = false;
        g.player.missiles = 0;
        Boss *b = &g.boss;
        for (int t = 0; t < 3000 && g.phase == BATTLE; ++t) {
            float target = b->x + (b->wing[0] ? -WING_DX : b->wing[1] ? WING_DX : 0);
            float dx = target - g.player.x;
            game_tick(&g, (Controls){.dx = (dx > 2) - (dx < -2), .fire = true});
        }
        assert(g.phase == CLEAR && !b->hp && !b->wing[0] && !b->wing[1]);
        assert(!g.bullet_count && !g.shot_count && !b->beam_timer);
        advance_to(&g, stage == STAGES - 1 ? WON : APPROACH, 240);
    }
    int tick = g.tick;
    game_tick(&g, detonate);
    assert(g.phase == WON && g.tick == tick);
}

int main(void)
{
    sound_enable(false);
    test_flight();
    test_spread();
    test_laser();
    test_rocket();
    test_upgrades();
    test_drive();
    test_full_width();
    test_damage();
    test_bomb();
    test_interlock();
    test_beam();
    test_split_beams();
    test_campaign();
    puts("game tests passed");
    return 0;
}
