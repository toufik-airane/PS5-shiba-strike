/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "game.h"
#include "sound.h"

enum { APPROACH_TIME = 90, WARNING_TIME = 144, DESCENT = 96, CLEAR_TIME = 180 };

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
    if (g->bomb_timer) --g->bomb_timer;
    if (g->pickup_timer) --g->pickup_timer;
    if (g->combo_time && !--g->combo_time) g->combo = 0;
}

static void award(Game *g, int value)
{
    if (g->combo < 99) ++g->combo;
    g->combo_time = 180;
    g->score += value * (1 + g->combo / 10);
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
        break;
    case MISSILES: p->missiles = 1; break;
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
typedef enum { VEE, TRAIN, WALL, SCISSORS, BANK, RAID, ESCORT, FORT, PINCER } Formation;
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
    {3200, RAID, 112, ITEM_TYPES}
};

static void spawn(Game *g, EnemyKind kind, float x, int delay, float vx, int pattern)
{
    static const int hp[] = {3, 6, 32, 8, 7};
    static const float speed[] = {1.82f, 1.27f, 1.35f, 1.02f, 1.8f};
    if (g->enemy_count == MAX_ENEMIES) return;
    Enemy *e = &g->enemies[g->enemy_count++];
    *e = (Enemy){.x = x, .y = -18 - delay, .origin = x, .kind = kind,
                 .vx = vx, .vy = speed[kind], .hp = hp[kind], .pattern = pattern};
    if (kind == GUNSHIP) e->hp += 7 * g->stage;
    else if (kind != CARRIER) e->vy += 0.14f * g->stage;
}

static void launch_wave(Game *g)
{
    static const Cue *const charts[] = {port, refinery, orbit};
    static const int counts[] = {sizeof port / sizeof *port, sizeof refinery / sizeof *refinery,
                                 sizeof orbit / sizeof *orbit};
    if (g->age != g->next_wave) return;
    const Cue *chart = charts[g->stage];
    const Cue *c = &chart[g->wave++];
    g->next_wave = g->wave < counts[g->stage] ? chart[g->wave].at : -1;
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
    }
    if (c->cargo == BOMB) drop(g, x, -10, BOMB);
    else if (c->cargo != ITEM_TYPES) spawn(g, CARRIER, x, 45, 0, c->cargo);
}

static void destroy(Game *g, int i)
{
    static const int points[] = {100, 200, 800, 400, 300};
    Enemy *e = &g->enemies[i];
    award(g, points[e->kind]);
    ++g->kills;
    burst(g, e->x, e->y, BLAST);
    sound_play(SND_BLAST);
    if (e->kind == CARRIER) drop(g, e->x, e->y, (ItemKind)e->pattern);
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
        float speed = 1.55f + 0.2f * g->stage;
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
            if (e->x < 12 || e->x > FIELD_W - 12) e->vx = -e->vx;
            if (ahead && old_y < 64 + k * 18 && e->y >= 64 + k * 18)
                fan(g, e->x, e->y, g->stage == 2 && k == 1, 0.32f, speed, ORB);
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
            if (ahead && t > 70 && t < 270 && (t + k * 13) % (62 - 6 * g->stage) == 0)
                fan(g, e->x, e->y + 10, 1 + g->stage / 2, 0.26f, speed, ORB);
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
    g->boss.beam_timer = BEAM_ACTIVE + 72 - 12 * g->stage;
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
        int cycle = 92 - 12 * g->stage;
        for (int i = 0; i < 2; ++i) {
            if (!b->wing[i]) continue;
            int beat = (t + i * cycle / 2) % cycle;
            float x = wing_x(b, i);
            if (beat == 18)
                fan(g, x, b->y + WING_DY + 18, 1 + g->stage, 0.24f, 1.9f, ORB);
            if (g->stage && (beat == 30 || beat == 40))
                fan(g, x, b->y + WING_DY + 18, 0, 0, 2.65f, NEEDLE);
        }
        if (g->stage == 1 && t % 132 == 60) curtain(g, t / 132, 1.55f);
        if (g->stage != 1 && t % 126 == 75) arc(g, b->x, y, t / 126, 1.52f);
        return;
    }

    bool frenzy = b->hp * 3 <= b->max_hp;
    int period = 232 - g->stage * 32 - (frenzy ? 32 : 0);
    if (b->beam_timer) {
        if (--b->beam_timer == BEAM_ACTIVE) sound_play(SND_CANNON);
    } else if (t % period == 0) start_beam(g);
    int cycle = 90 - 10 * g->stage - (frenzy ? 18 : 0);
    if (t % cycle == 0) {
        int step = t / cycle;
        if (g->stage == 1 || (g->stage == 2 && (step & 1)))
            curtain(g, step, frenzy ? 2.3f : 1.85f);
        else arc(g, b->x, y, step, frenzy ? 2.1f : 1.8f);
    }
    if (t % cycle == cycle / 2)
        fan(g, b->x, y, 1 + g->stage, 0.21f, frenzy ? 2.65f : 2.25f, ORB);
    if (g->stage == 2 && t % 42 == 21) {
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
            if (b->wing[i]) hit_boss(g, i, 105);
    } else hit_boss(g, 2, 170);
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
        shoot(g, ROCKET, -12, -2, -4, 10);
        shoot(g, ROCKET, 12, 2, -4, 10);
        p->missile_cooldown = 24;
    }
    if (p->cooldown) return;
    if (p->laser) {
        shoot(g, LASER, 0, 0, -14, 6 + 2 * p->power);
        p->cooldown = 4;
        sound_play(SND_LASER);
    } else {
        float spread = p->focus ? 0.25f : 1.8f;
        for (int s = -1; s <= 1; s += 2) {
            shoot(g, ROUND, s * 4, 0, -11, 3);
            for (int i = 1; i <= p->power; ++i) {
                float vx = s * spread * i;
                /* Curve the fan so its outer rounds keep pace with the centre. */
                shoot(g, ROUND, s * (6 + 2 * i), vx, -11 + 0.05f * vx * vx, 2);
            }
        }
        p->cooldown = 5;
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

static const int half_width[] = {9, 12, 21, 16, 11};
static const int half_height[] = {8, 10, 17, 12, 11};

static bool damage_enemy(Game *g, int i, int damage)
{
    Enemy *e = &g->enemies[i];
    e->flash = 4;
    e->hp -= damage;
    if (e->hp > 0) return false;
    destroy(g, i);
    return true;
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
    float radius = s->kind == LASER ? 6 : 2;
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
        if (e->y < 0 || absf(s->x - e->x) > half_width[e->kind] + radius ||
            absf(s->y - e->y) > half_height[e->kind] + radius) continue;
        if (s->kind == ROCKET) return STOPPED;  /* Damage comes from the blast. */
        if (!damage_enemy(g, i, s->damage) || s->kind != LASER) return STOPPED;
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
        if (distance2(p->x - b->x, p->y - b->y) < r * r) hurt(g);
        else if (b->x > -10 && b->x < FIELD_W + 10 && b->y > -10 && b->y < FIELD_H + 10)
            continue;
        *b = g->bullets[--g->bullet_count];
    }
    for (int i = 0; i < g->enemy_count && !p->invulnerable; ++i) {
        Enemy *e = &g->enemies[i];
        float dx = (p->x - e->x) / half_width[e->kind];
        float dy = (p->y - e->y) / half_height[e->kind];
        if (distance2(dx, dy) < 1) hurt(g);
    }
    Boss *b = &g->boss;
    if (b->beam_timer > 0 && b->beam_timer <= BEAM_ACTIVE &&
        absf(p->x - b->beam_x) < BEAM_W / 2 + 3.5f && p->y >= b->y + CORE_DY + 24) hurt(g);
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
            int hp = 500 + 160 * g->stage, pod = 210 + 50 * g->stage;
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
        b->x = FIELD_W / 2 + 12 * sway(b->age, 300 - g->stage * 48);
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
    if (input.bomb && (g->phase == WAVES || (g->phase == BATTLE && g->age >= DESCENT))) bomb(g);
    if (g->phase == BATTLE) boss_attack(g);
    if (input.fire) fire(g);
    move_shots(g);
    move_items(g);
    if (g->phase == BATTLE && g->boss.hp == 0) victory(g);
    else hazards(g);
}
