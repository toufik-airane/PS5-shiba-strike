/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "game.h"
#include "sound.h"

enum { APPROACH_TIME = 90, WARNING_TIME = 144, CLEAR_TIME = 180 };

static float absf(float x) { return x < 0 ? -x : x; }
static float clamp(float x, float low, float high)
{
    return x < low ? low : x > high ? high : x;
}

static float distance2(float dx, float dy) { return dx * dx + dy * dy; }

/* Octagonal distance keeps aimed shots close to constant speed without libm. */
static float length(float x, float y)
{
    x = absf(x);
    y = absf(y);
    return x > y ? x + 0.375f * y : y + 0.375f * x;
}

/* Rounded triangular wave, starting at zero and peaking at a quarter period. */
static float sway(int t, int period)
{
    float u = 2 - absf(4.0f * ((t + period / 4) % period) / period - 2);
    u -= 1;
    return u * (2 - absf(u));
}

static int roll(Game *g, unsigned n)
{
    uint32_t x = g->rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g->rng = x;
    return (int)(x % n);
}

static void burst(Game *g, float x, float y, BurstKind kind)
{
    if (g->burst_count < MAX_BURSTS)
        g->bursts[g->burst_count++] = (Burst){x, y, kind, 0};
}

static void timers(Game *g)
{
    static const int lifetime[] = {
        [SPARK] = 10, [BLAST] = 30, [PICKUP] = 24, [DETONATION] = 60, [SHOCK_RING] = SHOCK_TICKS
    };
    for (int i = g->burst_count - 1; i >= 0; --i) {
        Burst *b = &g->bursts[i];
        if (++b->age >= lifetime[b->kind]) *b = g->bursts[--g->burst_count];
    }
    if (g->player.invulnerable) --g->player.invulnerable;
    if (g->player.cooldown) --g->player.cooldown;
    if (g->player.missile_cooldown) --g->player.missile_cooldown;
    /* A radio cut-in or fortress arrival must not burn the pilot's boost. */
    if (g->player.overdrive && in_combat(g)) --g->player.overdrive;
    if (g->bomb_timer) --g->bomb_timer;
    if (g->pickup_timer) --g->pickup_timer;
    if (g->combo_time && !--g->combo_time) g->combo = 0;
}

static void charge(Pilot *p, int amount)
{
    if (p->overdrive || p->charge == DRIVE_FULL) return;
    p->charge += amount;
    if (p->charge >= DRIVE_FULL) {
        p->charge = DRIVE_FULL;
        sound_play(SND_READY);
    }
}

static void award(Game *g, int value)
{
    if (g->combo < 99) ++g->combo;
    g->combo_time = 180;
    g->score += value * (1 + g->combo / 10);
    charge(&g->player, value >= 800 ? 8 : 3);
}

static void drop(Game *g, float x, float y, ItemKind kind)
{
    if (g->item_count == MAX_ITEMS) return;
    float drift = (roll(g, 2) ? 1 : -1) * 0.38f;
    g->items[g->item_count++] = (Item){clamp(x, 12, FIELD_W - 12), y, drift, kind, 0};
}

static void collect(Game *g, ItemKind kind)
{
    Pilot *p = &g->player;
    switch (kind) {
    case POWER: case BEAM: case SPREAD:
        if (kind != POWER) p->laser = kind == BEAM;
        if (p->power < MAX_POWER) ++p->power;
        else charge(p, 12);
        break;
    case MISSILES:
        if (p->missiles < 2) ++p->missiles;
        else charge(p, 12);
        break;
    case SHIELD: p->shield = 1; break;
    case BOMB: if (p->bombs < MAX_BOMBS) ++p->bombs; break;
    case REPAIR: if (p->hull < MAX_HULL) ++p->hull; break;
    case MEDAL: award(g, 1000); break;
    case ITEM_TYPES: return;
    }
    if (kind != MEDAL) g->score += 500;
    g->last_item = kind;
    g->pickup_timer = 96;
    burst(g, p->x, p->y, PICKUP);
    sound_play(SND_UPGRADE);
}

static void move_items(Game *g)
{
    for (int i = g->item_count - 1; i >= 0; --i) {
        Item *item = &g->items[i];
        ++item->age;
        item->x += item->vx;
        if (item->x < 10 || item->x > FIELD_W - 10) item->vx = -item->vx;
        item->y += 1.12f;
        float dx = g->player.x - item->x, dy = g->player.y - item->y;
        float d = distance2(dx, dy);
        if (d < 20 * 20) {
            collect(g, item->kind);
        } else if (item->y < FIELD_H + 12) {
            if (d < 46 * 46) {
                item->x += dx * 0.14f;
                item->y += dy * 0.14f;
            }
            continue;
        }
        *item = g->items[--g->item_count];
    }
}

/* Each cue launches a formation, optionally covering a supply plane. Bombs
 * are parachuted directly so the player can always earn a refill. */
typedef enum {
    VEE, TRAIN, WALL, SCISSORS, BANK, RAID, ESCORT, FORT, PINCER,
    PICKET, GLIDE, SLALOM, DIVE, SPEARHEAD
} Formation;
typedef struct { int at; Formation formation; int x; ItemKind cargo; } Cue;

static const Cue port[] = {
    {0, VEE, 320, POWER}, {150, TRAIN, 128, ITEM_TYPES},
    {285, VEE, 446, ITEM_TYPES}, {420, BANK, 125, BEAM},
    {575, ESCORT, 320, ITEM_TYPES}, {720, SCISSORS, 160, SHIELD},
    {855, TRAIN, 490, ITEM_TYPES}, {970, WALL, 320, BOMB},
    {1110, RAID, 90, ITEM_TYPES}, {1260, VEE, 216, MISSILES},
    {1395, VEE, 421, ITEM_TYPES}, {1530, PINCER, 185, ITEM_TYPES},
    {1680, BANK, 493, SPREAD}, {1815, SCISSORS, 320, ITEM_TYPES},
    {1935, FORT, 320, ITEM_TYPES}, {2085, TRAIN, 320, REPAIR},
    {2205, WALL, 135, ITEM_TYPES}, {2330, RAID, 510, BOMB},
    {2460, ESCORT, 320, ITEM_TYPES}, {2610, BANK, 156, POWER},
    {2730, PINCER, 438, ITEM_TYPES}, {2840, VEE, 320, ITEM_TYPES}
};
static const Cue refinery[] = {
    {0, SCISSORS, 176, SPREAD}, {120, BANK, 476, ITEM_TYPES},
    {235, ESCORT, 160, ITEM_TYPES}, {330, RAID, 545, SHIELD},
    {470, WALL, 320, ITEM_TYPES}, {605, FORT, 320, ITEM_TYPES},
    {720, TRAIN, 320, BOMB}, {830, PINCER, 160, ITEM_TYPES},
    {950, VEE, 237, MISSILES}, {1040, VEE, 446, ITEM_TYPES},
    {1170, SCISSORS, 190, ITEM_TYPES}, {1280, ESCORT, 433, REPAIR},
    {1420, RAID, 103, ITEM_TYPES}, {1540, RAID, 519, ITEM_TYPES},
    {1650, BANK, 175, BEAM}, {1760, WALL, 320, ITEM_TYPES},
    {1880, FORT, 320, ITEM_TYPES}, {1990, SCISSORS, 410, BOMB},
    {2110, TRAIN, 104, ITEM_TYPES}, {2210, PINCER, 320, ITEM_TYPES},
    {2340, ESCORT, 180, POWER}, {2430, ESCORT, 454, ITEM_TYPES},
    {2570, WALL, 320, REPAIR}, {2690, BANK, 460, ITEM_TYPES},
    {2800, RAID, 92, ITEM_TYPES}, {2910, SCISSORS, 320, ITEM_TYPES},
    {3010, PINCER, 320, ITEM_TYPES}
};
static const Cue glacier[] = {
    {0, PICKET, 320, BEAM}, {140, TRAIN, 202, ITEM_TYPES},
    {260, GLIDE, 492, SHIELD}, {365, VEE, 320, ITEM_TYPES},
    {480, SCISSORS, 184, ITEM_TYPES}, {600, ESCORT, 425, BOMB},
    {700, PICKET, 320, ITEM_TYPES}, {830, BANK, 455, MISSILES},
    {950, GLIDE, 140, ITEM_TYPES}, {1060, WALL, 320, ITEM_TYPES},
    {1190, TRAIN, 510, REPAIR}, {1300, PINCER, 320, ITEM_TYPES},
    {1400, FORT, 320, ITEM_TYPES}, {1500, SCISSORS, 178, SPREAD},
    {1610, PICKET, 320, ITEM_TYPES}, {1720, RAID, 98, BOMB},
    {1850, GLIDE, 460, ITEM_TYPES}, {1960, TRAIN, 320, SHIELD},
    {2070, GLIDE, 160, ITEM_TYPES}, {2170, VEE, 321, ITEM_TYPES},
    {2280, ESCORT, 464, POWER}, {2400, BANK, 125, ITEM_TYPES},
    {2510, PICKET, 320, MISSILES}, {2620, WALL, 320, ITEM_TYPES},
    {2740, SCISSORS, 320, BOMB}, {2850, GLIDE, 130, REPAIR},
    {2960, PINCER, 320, ITEM_TYPES}, {3070, BANK, 495, ITEM_TYPES},
    {3180, VEE, 320, ITEM_TYPES}
};
static const Cue delta[] = {
    {0, SLALOM, 148, SPREAD}, {120, SLALOM, 495, ITEM_TYPES},
    {220, BANK, 176, MISSILES}, {330, PICKET, 320, ITEM_TYPES},
    {440, RAID, 512, ITEM_TYPES}, {545, WALL, 320, BOMB},
    {665, DIVE, 120, ITEM_TYPES}, {770, GLIDE, 496, SHIELD},
    {880, SCISSORS, 320, ITEM_TYPES}, {985, SLALOM, 460, ITEM_TYPES},
    {1100, ESCORT, 226, REPAIR}, {1220, DIVE, 520, ITEM_TYPES},
    {1330, PINCER, 320, BEAM}, {1430, TRAIN, 168, ITEM_TYPES},
    {1540, FORT, 320, ITEM_TYPES}, {1650, BANK, 490, BOMB},
    {1760, PICKET, 320, ITEM_TYPES}, {1875, SLALOM, 155, POWER},
    {1990, TRAIN, 470, ITEM_TYPES}, {2090, GLIDE, 160, ITEM_TYPES},
    {2210, WALL, 320, MISSILES}, {2320, SCISSORS, 320, ITEM_TYPES},
    {2430, DIVE, 512, ITEM_TYPES}, {2535, RAID, 110, REPAIR},
    {2640, SLALOM, 444, ITEM_TYPES}, {2750, PICKET, 320, BOMB},
    {2860, BANK, 120, SHIELD}, {2970, DIVE, 490, ITEM_TYPES},
    {3080, ESCORT, 320, ITEM_TYPES}, {3190, WALL, 320, ITEM_TYPES},
    {3300, SLALOM, 196, ITEM_TYPES}
};
static const Cue caldera[] = {
    {0, SPEARHEAD, 320, SHIELD}, {110, BANK, 482, ITEM_TYPES},
    {210, SCISSORS, 320, POWER}, {315, DIVE, 100, ITEM_TYPES},
    {420, DIVE, 520, BOMB}, {520, ESCORT, 320, ITEM_TYPES},
    {630, GLIDE, 162, MISSILES}, {730, VEE, 450, ITEM_TYPES},
    {825, SLALOM, 180, ITEM_TYPES}, {940, SPEARHEAD, 464, BEAM},
    {1050, PICKET, 320, ITEM_TYPES}, {1160, WALL, 320, REPAIR},
    {1270, PINCER, 320, ITEM_TYPES}, {1380, BANK, 470, ITEM_TYPES},
    {1480, ESCORT, 175, BOMB}, {1590, SPEARHEAD, 175, ITEM_TYPES},
    {1690, DIVE, 512, ITEM_TYPES}, {1800, TRAIN, 320, SPREAD},
    {1900, FORT, 320, ITEM_TYPES}, {2000, GLIDE, 490, SHIELD},
    {2120, SCISSORS, 320, ITEM_TYPES}, {2230, SLALOM, 138, ITEM_TYPES},
    {2340, RAID, 92, MISSILES}, {2440, SPEARHEAD, 320, ITEM_TYPES},
    {2540, DIVE, 488, BOMB}, {2650, WALL, 320, ITEM_TYPES},
    {2750, PICKET, 320, ITEM_TYPES}, {2870, SLALOM, 142, REPAIR},
    {2990, ESCORT, 460, ITEM_TYPES}, {3100, DIVE, 115, ITEM_TYPES},
    {3200, BANK, 495, BOMB}, {3300, SPEARHEAD, 320, ITEM_TYPES},
    {3400, SCISSORS, 320, ITEM_TYPES}, {3510, PINCER, 320, ITEM_TYPES}
};
static const Cue orbit[] = {
    {0, PINCER, 320, BEAM}, {100, TRAIN, 485, ITEM_TYPES},
    {185, TRAIN, 146, ITEM_TYPES}, {295, FORT, 320, ITEM_TYPES},
    {405, WALL, 320, BOMB}, {515, VEE, 176, ITEM_TYPES},
    {595, VEE, 466, SHIELD}, {690, SCISSORS, 320, ITEM_TYPES},
    {795, PINCER, 178, ITEM_TYPES}, {900, BANK, 454, MISSILES},
    {1000, ESCORT, 185, ITEM_TYPES}, {1090, RAID, 520, ITEM_TYPES},
    {1190, WALL, 320, REPAIR}, {1300, FORT, 320, ITEM_TYPES},
    {1400, PINCER, 320, ITEM_TYPES}, {1510, TRAIN, 320, SPREAD},
    {1610, BANK, 140, ITEM_TYPES}, {1700, SCISSORS, 482, ITEM_TYPES},
    {1790, RAID, 100, BOMB}, {1900, RAID, 515, ITEM_TYPES},
    {2010, ESCORT, 454, ITEM_TYPES}, {2100, ESCORT, 180, SHIELD},
    {2220, WALL, 320, ITEM_TYPES}, {2330, PINCER, 320, ITEM_TYPES},
    {2420, VEE, 436, POWER}, {2500, SCISSORS, 176, ITEM_TYPES},
    {2610, FORT, 320, ITEM_TYPES}, {2710, TRAIN, 320, REPAIR},
    {2820, WALL, 320, ITEM_TYPES}, {2920, BANK, 127, ITEM_TYPES},
    {3010, PINCER, 448, BOMB}, {3120, SCISSORS, 320, ITEM_TYPES},
    {3200, RAID, 112, ITEM_TYPES}, {3290, GLIDE, 478, MISSILES},
    {3390, DIVE, 125, ITEM_TYPES}, {3490, PICKET, 320, BOMB},
    {3600, SPEARHEAD, 320, REPAIR}, {3710, SLALOM, 178, ITEM_TYPES}
};

static const struct { const Cue *cues; int count; } charts[STAGES] = {
#define CHART(a) {a, sizeof(a) / sizeof(*(a))}
    [AZURE_BAY] = CHART(port), [AMBER_SEA] = CHART(refinery),
    [GLACIER_STRAIT] = CHART(glacier), [NEON_DELTA] = CHART(delta),
    [RIFT_CALDERA] = CHART(caldera), [HIGH_ORBIT] = CHART(orbit)
#undef CHART
};

static const struct { int hp, half_w, half_h, points; float speed; } aircraft[] = {
    [DART]        = { 3,  9,  8,  100, 1.82f},
    [SWEEPER]     = { 6, 12, 10,  200, 1.27f},
    [GUNSHIP]     = {48, 21, 17,  800, 1.35f},
    [CARRIER]     = { 8, 16, 12,  400, 1.02f},
    [INTERCEPTOR] = { 7, 11, 11,  300, 1.80f},
    [PRISM]       = {68, 19, 14, 1200, 1.48f},
    [LANCER]      = {20, 12, 13,  450, 1.64f}
};

static void deploy(Game *g, EnemyKind kind, float x, float y, float vx, int pattern)
{
    if (g->enemy_count == MAX_ENEMIES) return;
    Enemy *e = &g->enemies[g->enemy_count++];
    *e = (Enemy){.x = x, .y = y, .origin = x, .kind = kind,
                 .vx = vx, .vy = aircraft[kind].speed, .hp = aircraft[kind].hp, .pattern = pattern};
    if (kind == GUNSHIP || kind == PRISM) e->hp += 12 * g->stage;
    else if (kind != CARRIER) e->vy += 0.09f * g->stage;
}

static void spawn(Game *g, EnemyKind kind, float x, int delay, float vx, int pattern)
{
    deploy(g, kind, x, -18 - delay, vx, pattern);
}

/* Flank the pilot below the HUD. Even a full spread trained on the top of
 * the screen leaves room for a crosswind flight to break through. */
static void flank(Game *g)
{
    int t = (g->age - 180) % (450 - 30 * g->stage);
    if (t > 42 || t % 14) return;
    int slot = t / 14;
    for (int s = -1; s <= 1; s += 2) {
        float x = s == 1 ? -12 : FIELD_W + 12;
        if (g->player.y < 160 && absf(g->player.x - x) < 104) continue;
        if (slot == 3 && g->stage >= NEON_DELTA)
            deploy(g, LANCER, x, 54, s * 4.4f, 0);
        else
            deploy(g, SWEEPER, x, 56 + slot * 6, s * 3.4f, 2);
    }
}

static void launch_wave(Game *g)
{
    if (g->stage != AZURE_BAY && g->age >= 180) flank(g);
    if (g->age != g->next_wave) return;
    const Cue *chart = charts[g->stage].cues;
    const Cue *c = &chart[g->wave++];
    g->next_wave = g->wave < charts[g->stage].count ? chart[g->wave].at : -1;
    int x = roll(g, 2) ? c->x : FIELD_W - c->x;
    int dir = x < FIELD_W / 2 ? 1 : -1;
    int lead = roll(g, 3);
    switch (c->formation) {
    case VEE:
        for (int i = -3; i <= 3; ++i)
            spawn(g, DART, x + i * 43, i * i * 9, -0.18f * i, (i + 3 + lead) % 3);
        break;
    case TRAIN:
        for (int i = 0; i < 6; ++i) spawn(g, DART, x, i * 34, 0, 3);
        break;
    case WALL:
        for (int i = 0; i < 17; ++i)
            if ((i + lead) % 6 != 3)
                spawn(g, DART, 24 + i * 37, (i % 2) * 24, 0, i % 3);
        break;
    case SCISSORS:
        for (int s = -1; s <= 1; s += 2)
            for (int i = 0; i < 4; ++i)
                spawn(g, SWEEPER, FIELD_W / 2 - s * 302, i * 47, s * 2.85f, i % 3);
        break;
    case BANK:
        for (int i = 0; i < 7; ++i)
            spawn(g, SWEEPER, FIELD_W / 2 - dir * (300 - 46 * i), i * 21, dir * 2.12f, i % 3);
        break;
    case RAID:
        for (int i = 0; i < 5; ++i) spawn(g, INTERCEPTOR, x + dir * i * 44, i * 36, 0, i);
        break;
    case ESCORT:
        spawn(g, GUNSHIP, x, 0, 0, lead);
        for (int s = -1; s <= 1; s += 2)
            for (int i = 0; i < 3; ++i) spawn(g, DART, x + s * (54 + 38 * i), i * 32, 0, i);
        break;
    case FORT:
        spawn(g, GUNSHIP, 132, 0, 0, lead);
        spawn(g, GUNSHIP, FIELD_W - 132, 24, 0, (lead + 1) % 3);
        if (g->stage) spawn(g, GUNSHIP, FIELD_W / 2, 50, 0, (lead + 2) % 3);
        break;
    case PINCER:
        for (int s = -1; s <= 1; s += 2) {
            spawn(g, INTERCEPTOR, FIELD_W / 2 + s * 280, 0, 0, 0);
            spawn(g, INTERCEPTOR, FIELD_W / 2 + s * 194, 46, 0, 1);
            spawn(g, INTERCEPTOR, FIELD_W / 2 + s * 100, 92, 0, 2);
        }
        break;
    case PICKET:
        for (int s = -1; s <= 1; s += 2) {
            spawn(g, PRISM, FIELD_W / 2 + s * 152, 0, 0, s);
            for (int i = 0; i < 3; ++i)
                spawn(g, DART, FIELD_W / 2 + s * (28 + i * 35), 22 * i, 0, i);
        }
        break;
    case GLIDE:
        spawn(g, PRISM, x, 21, 0, dir);
        for (int i = 0; i < 5; ++i)
            spawn(g, SWEEPER, FIELD_W - x - i * dir * 35, i * 29, -dir * 1.6f, i % 3);
        break;
    case SLALOM:
        for (int i = 0; i < 5; ++i) {
            spawn(g, DART, x, i * 35, 0, 3);
            spawn(g, LANCER, FIELD_W - x, i * 35 + 17, -dir * 1.25f, i);
        }
        break;
    case DIVE:
        for (int i = 0; i < 6; ++i)
            spawn(g, LANCER, x + dir * i * 69, 14 * i, dir * 0.6f, i);
        break;
    case SPEARHEAD:
        spawn(g, GUNSHIP, x, 54, 0, lead);
        for (int s = -1; s <= 1; s += 2)
            for (int i = 1; i <= 3; ++i)
                spawn(g, LANCER, x + s * 48 * i, 15 * i, -s * 0.55f, i);
        break;
    }
    if (c->cargo == BOMB) drop(g, x, -10, BOMB);
    else if (c->cargo != ITEM_TYPES) spawn(g, CARRIER, x, 45, 0, c->cargo);
}

static void destroy(Game *g, int i)
{
    Enemy *e = &g->enemies[i];
    award(g, aircraft[e->kind].points);
    ++g->kills;
    burst(g, e->x, e->y, BLAST);
    sound_play(SND_BLAST);
    if (e->kind == CARRIER) drop(g, e->x, e->y, (ItemKind)e->pattern);
    else if (e->kind == PRISM) drop(g, e->x, e->y, roll(g, 2) ? MISSILES : MEDAL);
    else if (e->kind == GUNSHIP) {
        static const ItemKind cargo[] = {POWER, REPAIR, SHIELD, MEDAL, MEDAL};
        drop(g, e->x, e->y, cargo[roll(g, 5)]);
    } else {
        int loot = roll(g, 64);
        if (loot < 9) drop(g, e->x, e->y, loot ? MEDAL : POWER);
    }
    *e = g->enemies[--g->enemy_count];
}

static void bullet(Game *g, float x, float y, float vx, float vy, BulletKind kind)
{
    if (!g->bomb_timer && g->bullet_count < MAX_BULLETS)
        g->bullets[g->bullet_count++] = (Bullet){x, y, vx, vy, kind};
}

static void fan(Game *g, float x, float y, int pairs, float gap, float speed, BulletKind kind)
{
    float dx = g->player.x - x, dy = g->player.y - y;
    if (distance2(dx, dy) < 48 * 48) return;
    float scale = speed / length(dx, dy);
    for (int i = -pairs; i <= pairs; ++i)
        bullet(g, x, y, (dx + i * gap * dy) * scale, (dy - i * gap * dx) * scale, kind);
}

static void move_enemies(Game *g)
{
    for (int i = g->enemy_count - 1; i >= 0; --i) {
        Enemy *e = &g->enemies[i];
        int t = ++e->age, k = e->pattern;
        if (e->flash) --e->flash;
        float old_y = e->y;
        e->y += e->vy;
        e->x += e->vx;
        float speed = 1.55f + 0.11f * g->stage;
        bool ahead = e->y < g->player.y - 20;
        switch (e->kind) {
        case DART: {
            if (k == 3) e->x = e->origin + 76 * sway((int)e->y + 240, 230);
            int line = 58 + 15 * k;
            if (ahead && old_y < line && e->y >= line && (k == 3 || k <= g->stage))
                fan(g, e->x, e->y, 0, 0, speed, PELLET);
            break;
        }
        case SWEEPER:
            if ((e->x < 12 && e->vx < 0) || (e->x > FIELD_W - 12 && e->vx > 0))
                e->vx = -e->vx;
            if (ahead && old_y < 64 + k * 18 && e->y >= 64 + k * 18)
                fan(g, e->x, e->y, g->stage >= GLACIER_STRAIT && k == 1, 0.32f, speed, ORB);
            break;
        case INTERCEPTOR:
            if (old_y < 70 && e->y >= 70) {
                e->vx = clamp((g->player.x - e->x) / 95, -3.5f, 3.5f);
                e->vy += 0.9f;
                if (ahead) fan(g, e->x, e->y, 1, 0.28f, speed + 0.65f, NEEDLE);
            }
            break;
        case GUNSHIP:
            e->x = e->origin + 51 * sway(t + k * 60, 240);
            if (t < 265 && e->y > 54 + k * 17) e->y = 54 + k * 17;
            if (t >= 265) e->vy = 2.1f;
            if (ahead && t > 70 && t < 270 && (t + k * 13) % (62 - 3 * g->stage) == 0)
                fan(g, e->x, e->y + 10, 1 + g->stage / 3, 0.26f, speed, ORB);
            break;
        case PRISM:
            /* Mirrored outriders hold a line, then break formation together. */
            e->x = e->origin + k * 94 * sway(t, 264);
            if (t < 238 && e->y > 68) e->y = 68;
            if (t >= 238) e->vy = 2.35f;
            if (ahead && t >= 81 && t <= 212 && (t - 81) % 32 == 0) {
                for (int j = -2; j <= 2; ++j)
                    bullet(g, e->x, e->y + 12, j * 0.72f + k * 0.25f, speed, j ? NEEDLE : ORB);
            }
            break;
        case LANCER:
            /* Commit to the dive at the muzzle flash. No mid-dive tracking. */
            if (old_y < 86 && e->y >= 86) {
                if (ahead) fan(g, e->x, e->y + 11, 0, 0, 3.6f, NEEDLE);
                e->vx = clamp((g->player.x - e->x) / 64, -3.2f, 3.2f);
                e->vy = 3.4f;
            }
            break;
        case CARRIER:
            e->x = e->origin + 36 * sway(t, 210);
            break;
        }
        if (e->y > FIELD_H + 22 || e->x < -20 || e->x > FIELD_W + 20)
            *e = g->enemies[--g->enemy_count];
    }
}

static float wing_x(const Boss *b, int i) { return b->x + (i ? WING_DX : -WING_DX); }
static bool armored(const Boss *b) { return b->wing[0] || b->wing[1]; }

static void start_beam(Game *g)
{
    g->boss.beam_x = (int)g->player.x;
    g->boss.beam_timer = BEAM_ACTIVE + 72 - 6 * g->stage;
    sound_play(SND_WARNING);
}

/* The outer guns share a shield interlock. Only the shot that breaks the
 * second one can start the reactor phase, never spill damage into it. */
static void hit_boss(Game *g, int part, int damage)
{
    Boss *b = &g->boss;
    int *hp = part == 2 ? &b->hp : &b->wing[part];
    b->flash[part] = 4;
    *hp -= damage;
    if (*hp > 0) return;
    *hp = 0;
    if (part == 2) return;
    award(g, 2000);
    burst(g, wing_x(b, part), b->y + WING_DY, DETONATION);
    sound_play(SND_BREAK);
    if (!armored(b)) {
        g->bullet_count = 0;
        if (!g->bomb_timer) start_beam(g);
    }
}

static void curtain(Game *g, int step, float speed)
{
    /* Missing lanes move across the field between salvos. */
    for (int i = 0; i < 21; ++i) {
        if ((i + step) % 4 == 0) continue;
        bullet(g, 20 + 30 * i, g->boss.y + 28, (step & 1) ? 0.18f : -0.18f, speed, NEEDLE);
    }
}

static void arc(Game *g, float x, float y, int step, float speed)
{
    float bias = 0.16f * (step % 3 - 1);
    for (int i = -7; i <= 7; ++i) {
        float dx = i * 0.24f + bias;
        float dy = 1 - absf(dx) * 0.43f;
        bullet(g, x, y, speed * dx, speed * dy, i & 1 ? PELLET : ORB);
    }
}

/* Each fortress has a pattern the pilot can learn during the cannon phase.
 * Seraph combines all five patterns at the top of the climb. */
static void salvo(Game *g, int step, float speed)
{
    Boss *b = &g->boss;
    float y = b->y + CORE_DY + 18;
    int pattern = g->stage == HIGH_ORBIT ? step % HIGH_ORBIT : g->stage;
    switch (pattern) {
    case AZURE_BAY:
        arc(g, b->x, y, step, speed);
        break;
    case AMBER_SEA:
        curtain(g, step, speed);
        break;
    case GLACIER_STRAIT:
        /* Two combs of icicles cross, alternating high and low. */
        for (int s = -1; s <= 1; s += 2)
            for (int j = -4; j <= 4; ++j)
                bullet(g, b->x + s * (157 + 23 * j), y - 4 * j,
                       -s * (0.92f + (step & 1) * 0.4f), speed, NEEDLE);
        break;
    case NEON_DELTA:
        /* Three staggered pulses from the tentacles, leaving diagonal alleys. */
        for (int s = -1; s <= 1; s += 2)
            for (int j = -3; j <= 3; ++j)
                for (int k = 0; k < 3; ++k)
                    bullet(g, b->x + s * (148 - k * 6), y - 12 * k,
                           s * (0.43f * j - 0.32f), speed - k * 0.09f, k ? PELLET : ORB);
        break;
    case RIFT_CALDERA: {
        int gap = (step * 5 + 3) % 15;
        for (int i = 0; i < 18; ++i) {
            if (i >= gap && i < gap + 3) continue;
            bullet(g, 14 + 36 * i, y - 8 * (i % 3), 0, speed + 0.4f * (i % 3), ORB);
        }
        break;
    }
    }
}

static void boss_attack(Game *g)
{
    Boss *b = &g->boss;
    int t = b->age - DESCENT;
    if (t < 0) return;
    if (g->bomb_timer) {
        if (g->bomb_timer == 1 && !armored(b)) start_beam(g);
        return;
    }
    float y = b->y + CORE_DY + 18;
    if (armored(b)) {
        int cycle = 92 - 5 * g->stage;
        for (int i = 0; i < 2; ++i) {
            if (!b->wing[i]) continue;
            int beat = (t + i * cycle / 2) % cycle;
            float x = wing_x(b, i);
            if (beat == 18)
                fan(g, x, b->y + WING_DY + 18, 1 + (g->stage + 1) / 2, 0.24f, 1.9f, ORB);
            if (g->stage && (beat == 30 || beat == 40))
                fan(g, x, b->y + WING_DY + 18, 0, 0, 2.65f, NEEDLE);
        }
        if (t % 120 == 54) salvo(g, t / 120, 1.55f);
        return;
    }

    bool frenzy = b->hp * 3 <= b->max_hp;
    int period = 232 - g->stage * 16 - (frenzy ? 32 : 0);
    if (b->beam_timer) {
        if (--b->beam_timer == BEAM_ACTIVE) sound_play(SND_CANNON);
    } else if (t % period == 0) start_beam(g);
    int cycle = 90 - 5 * g->stage - (frenzy ? 14 : 0);
    if (t % cycle == 0) salvo(g, t / cycle, frenzy ? 2.15f : 1.8f);
    if (t % cycle == cycle / 2)
        fan(g, b->x, y, 1 + (g->stage + 1) / 2, 0.21f, frenzy ? 2.65f : 2.25f, ORB);
    if (g->stage == HIGH_ORBIT && t % 42 == 21) {
        int offset = (t / 42) % 2 ? 156 : -156;
        fan(g, b->x + offset, b->y + 22, 1, 0.26f, 2.1f, NEEDLE);
    }
}

static void bomb(Game *g)
{
    Pilot *p = &g->player;
    if (!p->bombs || g->bomb_timer) return;
    --p->bombs;
    g->bomb_timer = BOMB_TICKS;
    if (p->invulnerable < BOMB_TICKS) p->invulnerable = BOMB_TICKS;
    g->bullet_count = 0;
    burst(g, p->x, p->y, DETONATION);
    sound_play(SND_BOMB);
    for (int i = g->enemy_count - 1; i >= 0; --i)
        if (g->enemies[i].y >= -8) destroy(g, i);
    if (g->phase != BATTLE) return;
    Boss *b = &g->boss;
    b->beam_timer = 0;
    if (armored(b)) {
        for (int i = 0; i < 2; ++i)
            if (b->wing[i]) hit_boss(g, i, 240);
    } else hit_boss(g, 2, 460);
}

static void shoot(Game *g, ShotKind kind, float dx, float vx, float vy, int damage)
{
    if (g->shot_count < MAX_SHOTS)
        g->shots[g->shot_count++] = (Shot){g->player.x + dx, g->player.y - 8,
                                           vx, vy, kind, damage};
}

static void fire(Game *g)
{
    Pilot *p = &g->player;
    if (p->missiles && !p->missile_cooldown) {
        for (int s = -1; s <= 1; s += 2) {
            shoot(g, ROCKET, s * 12, s * 2, -5, 14);
            if (p->missiles == 2) shoot(g, ROCKET, s * 16, s * 6, -1, 14);
        }
        p->missile_cooldown = 20;
        sound_play(SND_ROCKET);
    }
    if (p->cooldown) return;
    if (p->laser) {
        shoot(g, LASER, 0, 0, -15, 6 + 4 * p->power);
        if (p->power >= 3)
            for (int s = -1; s <= 1; s += 2)
                shoot(g, SIDE_LASER, s * 12, p->focus ? 0 : s * 1.95f, -15, p->power + 1);
        p->cooldown = 3;
        sound_play(SND_LASER);
    } else {
        float spread = p->focus ? 0.09f : 1.72f;
        for (int s = -1; s <= 1; s += 2) {
            shoot(g, ROUND, s * 4, 0, -12.5f, 4);
            for (int i = 1; i <= p->power + 1; ++i) {
                float vx = s * spread * i;
                int offset = p->focus ? 5 + i : 6 + 2 * i;
                shoot(g, ROUND, s * offset, vx, -12.5f + 0.04f * vx * vx, 3);
            }
        }
        p->cooldown = 4;
        sound_play(SND_FIRE);
    }
}

static void guide(Game *g, Shot *s)
{
    float dx = 0, dy = -1, nearest = FIELD_H * FIELD_H + FIELD_W * FIELD_W;
    if (g->phase == BATTLE) {
        Boss *b = &g->boss;
        if (armored(b)) {
            int i = !b->wing[0] || (b->wing[1] && s->x > b->x);
            dx = wing_x(b, i) - s->x;
            dy = b->y + WING_DY - s->y;
        } else {
            dx = b->x - s->x;
            dy = b->y + CORE_DY - s->y;
        }
    } else {
        for (int i = 0; i < g->enemy_count; ++i) {
            Enemy *e = &g->enemies[i];
            if (e->y > s->y || e->y < 0) continue;
            float d = distance2(e->x - s->x, e->y - s->y);
            if (d < nearest) {
                nearest = d;
                dx = e->x - s->x;
                dy = e->y - s->y;
            }
        }
    }
    float size = length(dx, dy);
    if (size < 1) return;
    s->vx += (8 * dx / size - s->vx) * 0.34f;
    s->vy += (8 * dy / size - s->vy) * 0.34f;
}

static bool damage_enemy(Game *g, int i, int damage)
{
    Enemy *e = &g->enemies[i];
    e->flash = 4;
    e->hp -= damage;
    if (e->hp > 0) return false;
    destroy(g, i);
    return true;
}

/* The Sun Lance is a continuous column, not a volley. Burn each target once
 * per pulse, even when the whole formation is stacked on the same lane. */
static void sun_lance(Game *g)
{
    Pilot *p = &g->player;
    if (p->overdrive % 4) return;
    int damage = 52;
    if (g->phase == WAVES) {
        for (int i = g->enemy_count - 1; i >= 0; --i) {
            Enemy *e = &g->enemies[i];
            if (e->y < 0 || e->y > p->y - 8 ||
                absf(e->x - p->x) > DRIVE_RADIUS + aircraft[e->kind].half_w) continue;
            burst(g, e->x, e->y, SPARK);
            damage_enemy(g, i, damage);
        }
    } else {
        Boss *b = &g->boss;
        if (armored(b)) {
            for (int i = 0; i < 2; ++i)
                if (b->wing[i] && absf(wing_x(b, i) - p->x) < DRIVE_RADIUS + 21)
                    hit_boss(g, i, damage);
        } else if (absf(b->x - p->x) < DRIVE_RADIUS + 27) hit_boss(g, 2, damage);
    }
}

static void rocket_blast(Game *g, const Shot *s)
{
    /* Include the direct target once. Never splash queued aircraft or boss parts. */
    for (int i = g->enemy_count - 1; i >= 0; --i) {
        const Enemy *e = &g->enemies[i];
        if (e->y >= 0 && distance2(e->x - s->x, e->y - s->y) <= ROCKET_RADIUS * ROCKET_RADIUS)
            damage_enemy(g, i, s->damage);
    }
    burst(g, s->x, s->y, SHOCK_RING);
    sound_play(SND_BLAST);
}

typedef enum { MISSED, PIERCED, STOPPED } Impact;

static Impact hit_target(Game *g, const Shot *s)
{
    float radius = s->kind == LASER ? 6 : s->kind == SIDE_LASER ? 3 : 2;
    if (g->phase == BATTLE && g->boss.age >= DESCENT) {
        Boss *b = &g->boss;
        for (int i = 0; i < 2; ++i) {
            if (b->wing[i] && absf(s->x - wing_x(b, i)) < 21 + radius &&
                absf(s->y - b->y - WING_DY) < 20 + radius) {
                hit_boss(g, i, s->damage);
                return STOPPED;
            }
        }
        if (absf(s->x - b->x) < 27 + radius && absf(s->y - b->y - CORE_DY) < 24 + radius) {
            if (!armored(b)) hit_boss(g, 2, s->damage);
            return STOPPED;
        }
    }
    Impact hit = MISSED;
    for (int i = g->enemy_count - 1; i >= 0; --i) {
        const Enemy *e = &g->enemies[i];
        if (e->y < 0 || absf(s->x - e->x) > aircraft[e->kind].half_w + radius ||
            absf(s->y - e->y) > aircraft[e->kind].half_h + radius) continue;
        if (s->kind == ROCKET) return STOPPED;  /* Damage comes from the blast. */
        if (!damage_enemy(g, i, s->damage) || s->kind == ROUND) return STOPPED;
        hit = PIERCED;
    }
    return hit;
}

static void move_shots(Game *g)
{
    bool impact = false;
    for (int i = g->shot_count - 1; i >= 0; --i) {
        Shot *s = &g->shots[i];
        if (s->kind == ROCKET) guide(g, s);
        s->x += s->vx;
        s->y += s->vy;
        Impact hit = hit_target(g, s);
        if (hit != MISSED) {
            if (s->kind == ROCKET) rocket_blast(g, s);
            else burst(g, s->x, s->y, SPARK);
            impact = true;
        }
        if (hit != STOPPED && s->y > -14 && s->y < FIELD_H + 10 &&
            s->x > -8 && s->x < FIELD_W + 8) continue;
        *s = g->shots[--g->shot_count];
    }
    if (impact) sound_play(SND_HIT);
}

static void hurt(Game *g)
{
    Pilot *p = &g->player;
    if (p->invulnerable) return;
    if (p->shield) {
        p->shield = 0;
        p->invulnerable = 90;
        sound_play(SND_BREAK);
    } else {
        --p->hull;
        p->invulnerable = 120;
        g->combo = g->combo_time = 0;
        sound_play(p->hull ? SND_HURT : SND_DEFEAT);
    }
    burst(g, p->x, p->y, BLAST);
    if (!p->hull) {
        g->phase = LOST;
        g->age = 0;
    }
}

static void hazards(Game *g)
{
    Pilot *p = &g->player;
    for (int i = g->bullet_count - 1; i >= 0; --i) {
        Bullet *b = &g->bullets[i];
        b->x += b->vx;
        b->y += b->vy;
        float r = 3.5f + (b->kind == ORB ? 4 : 2);
        if (p->overdrive && b->y <= p->y - 8 && absf(b->x - p->x) <= DRIVE_RADIUS)
            burst(g, b->x, b->y, SPARK);
        else if (distance2(p->x - b->x, p->y - b->y) < r * r) hurt(g);
        else if (b->x > -10 && b->x < FIELD_W + 10 && b->y > -10 && b->y < FIELD_H + 10)
            continue;
        *b = g->bullets[--g->bullet_count];
    }
    for (int i = 0; i < g->enemy_count && !p->invulnerable; ++i) {
        Enemy *e = &g->enemies[i];
        float dx = (p->x - e->x) / aircraft[e->kind].half_w;
        float dy = (p->y - e->y) / aircraft[e->kind].half_h;
        if (distance2(dx, dy) < 1) hurt(g);
    }
    Boss *b = &g->boss;
    if (b->beam_timer > 0 && b->beam_timer <= BEAM_ACTIVE && p->y >= b->y + CORE_DY + 24)
        for (int i = 0; i < beam_count(g->stage); ++i)
            if (absf(p->x - beam_lane_x(b, i)) < BEAM_W / 2 + 3.5f) hurt(g);
}

static void approach(Game *g)
{
    g->phase = APPROACH;
    g->age = g->wave = g->next_wave = 0;
    g->boss = (Boss){0};
    Pilot *p = &g->player;
    p->x = FIELD_W / 2;
    p->y = FIELD_H - 56;
    p->cooldown = p->missile_cooldown = p->invulnerable = p->bank = 0;
    p->focus = false;
    sound_play(SND_LAUNCH);
}

void game_start(Game *g, uint32_t seed)
{
    *g = (Game){.rng = seed ? seed : 1, .player = {.hull = MAX_HULL, .bombs = 2, .power = 1}};
    approach(g);
}

static void victory(Game *g)
{
    g->phase = CLEAR;
    g->age = 0;
    g->bullet_count = g->shot_count = g->item_count = 0;
    g->boss.beam_timer = 0;
    g->bomb_timer = 0;
    g->score += 10000 * (g->stage + 1) + g->player.hull * 1000;
    burst(g, g->boss.x, g->boss.y + CORE_DY, DETONATION);
    sound_play(SND_CLEAR);
}

static void phase_clock(Game *g)
{
    ++g->age;
    switch (g->phase) {
    case APPROACH:
        if (g->age == APPROACH_TIME) {
            g->phase = WAVES;
            g->age = 0;
        }
        break;
    case WAVES:
        if (g->age == wave_duration(g->stage)) {
            g->phase = WARNING;
            g->age = 0;
            g->enemy_count = g->bullet_count = 0;
            sound_play(SND_WARNING);
        }
        break;
    case WARNING:
        if (g->age == WARNING_TIME) {
            g->phase = BATTLE;
            g->age = 0;
            int hp = 1180 + 290 * g->stage, pod = 470 + 118 * g->stage;
            g->boss = (Boss){.hp = hp, .max_hp = hp, .wing = {pod, pod}, .wing_max = pod};
        }
        break;
    case CLEAR:
        if (g->age < 100 && g->age % 9 == 0) {
            burst(g, g->boss.x + roll(g, 520) - 260, g->boss.y + roll(g, 72) - 36, BLAST);
            sound_play(SND_BLAST);
        }
        if (g->age == CLEAR_TIME) {
            if (g->stage == STAGES - 1) {
                g->phase = WON;
                g->age = 0;
                sound_play(SND_VICTORY);
            } else {
                ++g->stage;
                if (g->player.hull < MAX_HULL) ++g->player.hull;
                if (!g->player.bombs) ++g->player.bombs;
                approach(g);
            }
        }
        break;
    default: break;
    }
}

void game_tick(Game *g, Controls input)
{
    if (g->phase == LOST || g->phase == WON) return;
    ++g->tick;
    timers(g);
    phase_clock(g);
    if (g->phase == CLEAR || g->phase == WON) return;

    float top = 16;
    if (g->phase == BATTLE) {
        Boss *b = &g->boss;
        b->age = g->age;
        b->x = FIELD_W / 2 + 12 * sway(b->age, 300 - g->stage * 20);
        b->y = b->age < DESCENT ? -80 + 156.0f * b->age / DESCENT : 76;
        for (int i = 0; i < 3; ++i) if (b->flash[i]) --b->flash[i];
        /* Sweep the pilot down with the hull; no damage or trapping on entry. */
        if (b->y + 68 > top) top = b->y + 68;
    }
    Pilot *p = &g->player;
    p->focus = input.focus;
    p->bank = input.dx;
    float speed = input.focus ? 1.7f : 4.6f;
    if (input.dx && input.dy) speed *= 0.70710678f;
    /* At rest the wings extend 14 pixels either side of the centre. */
    p->x = clamp(p->x + speed * input.dx, 14, FIELD_W - 15);
    p->y = clamp(p->y + speed * input.dy, top, FIELD_H - 14);

    if (g->phase == WAVES) {
        launch_wave(g);
        move_enemies(g);
    }
    if (in_combat(g)) {
        if (input.overdrive && p->charge == DRIVE_FULL) {
            p->charge = 0;
            p->overdrive = DRIVE_TICKS;
            burst(g, p->x, p->y - 12, SHOCK_RING);
            sound_play(SND_OVERDRIVE);
        }
        if (input.bomb) bomb(g);
        if (p->overdrive) sun_lance(g);
    }
    if (g->phase == BATTLE) boss_attack(g);
    if (input.fire) fire(g);
    move_shots(g);
    move_items(g);
    if (g->phase == BATTLE && g->boss.hp == 0) victory(g);
    else hazards(g);
}
