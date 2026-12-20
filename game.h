/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SHIBASTRIKE_GAME_H
#define SHIBASTRIKE_GAME_H

#include <stdbool.h>
#include <stdint.h>

/* Coordinates are in pixels from the top left of the scrolling playfield.
 * Actors are positioned by their centres. Durations are in 60 Hz ticks. */
enum {
    FIELD_W = 640, FIELD_H = 360, MAX_POWER = 5, MAX_BOMBS = 5,
    MAX_HULL = 5, MAX_ENEMIES = 40, MAX_SHOTS = 192, MAX_BULLETS = 384,
    MAX_ITEMS = 20, MAX_BURSTS = 80, BOMB_TICKS = 78,
    ROCKET_RADIUS = 64, SHOCK_TICKS = 12, DESCENT = 96,
    DRIVE_FULL = 100, DRIVE_TICKS = 300, DRIVE_RADIUS = 24
};

enum { AZURE_BAY, AMBER_SEA, GLACIER_STRAIT, NEON_DELTA, RIFT_CALDERA, HIGH_ORBIT, STAGES };
typedef enum { APPROACH, WAVES, WARNING, BATTLE, CLEAR, LOST, WON } Phase;
typedef enum { DART, SWEEPER, GUNSHIP, CARRIER, INTERCEPTOR, PRISM, LANCER } EnemyKind;
typedef enum { POWER, BEAM, SPREAD, MISSILES, SHIELD, BOMB, REPAIR, MEDAL, ITEM_TYPES } ItemKind;
typedef enum { ROUND, LASER, ROCKET, SIDE_LASER } ShotKind;
typedef enum { PELLET, ORB, NEEDLE } BulletKind;
typedef enum { SPARK, BLAST, PICKUP, DETONATION, SHOCK_RING } BurstKind;
typedef struct { int dx, dy; bool fire, focus, bomb, overdrive; } Controls;

typedef struct {
    float x, y;
    int hull, bombs, power, shield, missiles, invulnerable;
    int cooldown, missile_cooldown, bank, charge, overdrive;
    bool laser, focus;
} Pilot;

typedef struct {
    float x, y, vx, vy, origin;
    EnemyKind kind;
    int hp, age, flash, pattern;
} Enemy;
typedef struct { float x, y, vx, vy; ShotKind kind; int damage; } Shot;
typedef struct { float x, y, vx, vy; BulletKind kind; } Bullet;
typedef struct { float x, y, vx; ItemKind kind; int age; } Item;
typedef struct { float x, y; BurstKind kind; int age; } Burst;

/* Two breakable nacelles shield the central reactor. The renderer and hit
 * tests use exactly the same centres, including during the arrival sweep. */
typedef struct {
    float x, y;
    int hp, max_hp, wing[2], wing_max, flash[3], age;
    int beam_timer, beam_x;
} Boss;
enum { WING_DX = 200, WING_DY = 7, CORE_DY = 18, BEAM_W = 22, BEAM_ACTIVE = 30 };

typedef struct {
    Phase phase;
    int stage, age, tick, score, kills, combo, combo_time, bomb_timer;
    int pickup_timer, wave, next_wave;
    uint32_t rng;
    ItemKind last_item;
    Pilot player;
    Boss boss;
    int enemy_count, shot_count, bullet_count, item_count, burst_count;
    Enemy enemies[MAX_ENEMIES];
    Shot shots[MAX_SHOTS];
    Bullet bullets[MAX_BULLETS];
    Item items[MAX_ITEMS];
    Burst bursts[MAX_BURSTS];
} Game;

static inline int wave_duration(int stage) { return 3000 + 180 * stage; }

static inline bool in_combat(const Game *g)
{
    return g->phase == WAVES || (g->phase == BATTLE && g->age >= DESCENT);
}

static inline int beam_count(int stage)
{
    return stage == HIGH_ORBIT ? 3 : stage == NEON_DELTA ? 2 : 1;
}

/* Lane zero locks on the pilot. Fold the third lane inward near the edges
 * so the telegraph, active beam and hit test always agree. */
static inline int beam_lane_x(const Boss *b, int lane)
{
    if (!lane) return b->beam_x;
    int step = b->beam_x < FIELD_W / 2 ? 148 : -148;
    if (lane == 1) return b->beam_x + step;
    int outer = b->beam_x - step;
    return outer < 14 || outer >= FIELD_W - 14 ? b->beam_x + 2 * step : outer;
}

void game_start(Game *game, uint32_t seed);
void game_tick(Game *game, Controls input);

#endif
