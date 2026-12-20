/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "app.h"
#include "art.h"
#include "sound.h"

#include <stdio.h>

typedef struct {
    int w, h;
    const Ink *colors;
    const uint8_t *pixels;
} Print;
#include "artwork.h"

enum { MID = WIDTH / 2 };
static const struct {
    const char *zone, *target, *launch, *warning, *clear;
} mission[STAGES] = {
    [AZURE_BAY] = {"AZURE BAY", "MANTA", "STAY ON MY WING!",
                   "TAKE OUT BOTH CANNONS!", "NICE FLYING, VIKU!"},
    [AMBER_SEA] = {"AMBER SEA", "COLOSSUS", "LOW AND FAST. FOLLOW ME!",
                   "SLIP THROUGH THE GAPS!", "ICE ON THE HORIZON!"},
    [GLACIER_STRAIT] = {"GLACIER STRAIT", "BOREAL", "KEEP THE ICEBREAKERS SAFE!",
                        "WATCH THE CROSS FIRE!", "THE STRAIT IS OPEN!"},
    [NEON_DELTA] = {"NEON DELTA", "KRAKEN", "LIGHTS OUT. WE GO LOW!",
                    "TWO BEAMS! STAY SHARP!", "CITY GRID BACK ONLINE!"},
    [RIFT_CALDERA] = {"RIFT CALDERA", "VULCAN", "IT'S HOT DOWN HERE!",
                      "FIND A GAP IN THE RAIN!", "NEXT STOP: HIGH ORBIT!"},
    [HIGH_ORBIT] = {"HIGH ORBIT", "SERAPH", "ONE LAST CLIMB. LET'S GO!",
                    "THREE BEAMS! SAVE A BOMB!", "WE'RE ALL COMING HOME!"}
};
static const struct { const char *mark, *name; Ink color; } supplies[ITEM_TYPES] = {
    [POWER] = {"P", "POWER UP", ORANGE}, [BEAM] = {"L", "LASER", CYAN},
    [SPREAD] = {"V", "SPREAD", 0xff7560}, [MISSILES] = {"M", "MISSILES", LILAC},
    [SHIELD] = {"S", "SHIELD", MINT}, [BOMB] = {"B", "SUPER BOMB", GOLD},
    [REPAIR] = {"+", "HULL +1", 0x94ff63}, [MEDAL] = {"$", "BONUS", 0xffdd68}
};

static void outline(int x, int y, const char *str, int size, Ink c)
{
    text(x - 1, y, str, size, NIGHT);
    text(x + 1, y, str, size, NIGHT);
    text(x, y - 1, str, size, NIGHT);
    text(x, y + 2, str, size, NIGHT);
    text(x, y, str, size, c);
}

static void stamp_region(const Print *img, int x, int y, int u, int v, int w, int h)
{
    int left = x < 0 ? -x : 0, top = y < 0 ? -y : 0;
    if (x + w > WIDTH) w = WIDTH - x;
    if (y + h > HEIGHT) h = HEIGHT - y;
    for (int j = top; j < h; ++j) {
        const uint8_t *src = img->pixels + (v + j) * img->w + u;
        for (int i = left; i < w; ++i) {
            unsigned index = src[i];
            if (index) canvas[y + j][x + i] = img->colors[index];
        }
    }
}

static void stamp(const Print *img, int x, int y)
{
    stamp_region(img, x, y, 0, 0, img->w, img->h);
}

/* Rows and columns of the crew portrait sheet. */
typedef enum { VIKU, LYRA, LUNA, CREW_COUNT } Aviator;
typedef enum { READY, TALK, BLINK, CELEBRATE, POSE_COUNT } Pose;
static const struct { const char *name, *role; Ink color; } squad[CREW_COUNT] = {
    [VIKU] = {"VIKU", "FLIGHT LEAD", CYAN},
    [LYRA] = {"LYRA", "SCOUT", ORANGE},
    [LUNA] = {"LUNA", "NAVIGATOR", GOLD}
};

static void portrait(int x, int y, Aviator who, Pose pose)
{
    int w = crew.w / POSE_COUNT, h = crew.h / CREW_COUNT;
    stamp_region(&crew, x, y, pose * w, who * h, w, h);
}

static void poster(unsigned t)
{
    stamp(&sky, 0, 0);
    for (unsigned i = 0; i < 52; ++i) {
        unsigned n = noise(6, i);
        int x = (int)(n % WIDTH), y = (int)((n >> 18) % 91);
        if (wave(t / 2 + i * 7) < 4) sparkle(x, y, 1, ICE);
    }
    for (int i = 0; i < 3; ++i) {
        int x = 587 - (int)((t * 2 + i * 53) % 980), y = 16 + (498 - x) / 3 + i * 7;
        if (x < 0) continue;
        for (int j = 0; j < 61; ++j) {
            int px = x + j, py = y - j / 3;
            if ((unsigned)px < WIDTH && (unsigned)py < HEIGHT)
                canvas[py][px] = tint(canvas[py][px], WHITE, 165 - 2 * j);
        }
        sparkle(x, y, 2, WHITE);
    }
    /* The cel dissolves into the city lights below the pilot's shoulders. */
    enum { PILOT_X = 371, CROP_TOP = 5 };
    for (int y = 0; y < pilot.h - CROP_TOP; ++y) {
        const uint8_t *row = &pilot.pixels[(y + CROP_TOP) * pilot.w];
        for (int x = PILOT_X; x < WIDTH; ++x) {
            unsigned index = row[x - PILOT_X];
            if (!index) continue;
            Ink c = pilot.colors[index];
            canvas[y][x] = y < 250 ? c : tint(c, canvas[y][x], (y - 250) * 5);
        }
    }
    /* Alternate a wink and a quick blink, behind the passing fighter. */
    unsigned beat = t % 240;
    bool wink = (t / 240) % 2 == 0;
    if (beat >= 120 && beat < (wink ? 150u : 127u)) {
        int w = expressions.w / 2;
        stamp_region(&expressions, PILOT_X + 24, 94 - CROP_TOP,
                     wink ? w : 0, 0, w, expressions.h);
        if (wink) sparkle(PILOT_X + 17, 103, 8 - magnitude((int)beat - 135) / 2, GOLD);
    }
    int drift = wave(t / 3) / 6;
    int fx = 201 + drift, fy = 166 + wave(t / 2) / 7;
    for (int i = 0; i < 15; ++i) {
        int x = (int)((t * 6 + noise(i, 1)) % 680) - 60;
        int y = 330 + (int)(noise(1, i) % 59) - x / 5;
        line(x, y, x + 20, y - 4, i % 2 ? 0xeb7b85 : 0xffbd87);
    }
    stamp(&falcon, fx, fy);
    glow(fx + 379, fy + 71, 12, CYAN, 130);
    sparkle(fx + 141, fy + 77, 3 + wave(t) / 7, WHITE);
    stamp(&logo, 14, 8);
    if (wave(t / 2) < 10) sparkle(132, 28, 10 - wave(t / 2), WHITE);
}

/* Slanted paint and cut lines echo the markings on the interceptor. */
static void stripe(int x, int y, int w, int h, Ink c)
{
    for (int i = 0; i < h; ++i) rect(x + (h - i) / 3, y + i, w, 1, c);
}

static void command(int x, int y, uint32_t key, Ink c)
{
    if (key == BTN_CROSS) {
        line(x - 3, y - 3, x + 3, y + 3, c);
        line(x - 3, y + 3, x + 3, y - 3, c);
    } else if (key == BTN_SQUARE) rim(x - 3, y - 3, 7, 7, c);
    else if (key == BTN_CIRCLE) ring(x, y, 4, c);
    else if (key == BTN_TRIANGLE) {
        line(x - 5, y + 3, x, y - 5, c);
        line(x, y - 5, x + 5, y + 3, c);
        rect(x - 5, y + 3, 11, 1, c);
    } else if (key == BTN_MENU) {
        for (int i = -3; i <= 3; i += 3) rect(x - 4, y + i, 9, 1, c);
    } else {
        rect(x - 4, y - 1, 9, 3, c);
        rect(x - 1, y - 4, 3, 9, c);
    }
}

static void options(const App *a, int x, int y, unsigned t)
{
    const char *rows[MENU_COUNT] = {
        a->screen == TITLE ? "PLAY" : "RESUME", "FLIGHT MANUAL",
        sound_enabled() ? "SOUND: ON" : "SOUND: OFF",
        a->screen == TITLE ? "QUIT GAME" : "BACK TO TITLE"
    };
    for (int i = 0; i < MENU_COUNT; ++i) {
        int top = y + i * 26;
        if (a->choice == i) {
            stripe(x - 5, top - 4, 198, 22, 0x971535);
            stripe(x - 4, top - 5, 196, 21, 0xed3438);
            stripe(x - 4, top - 5, 5, 21, GOLD);
            stripe(x + 181, top - 5, 3, 21, 0xff8d51);
            stripe(x + 187, top - 5, 2, 21, 0xff8d51);
            int cx = x + 8 + wave(t) / 8;
            for (int j = -5; j <= 5; ++j) rect(cx, top + 6 + j, 9 - magnitude(j) * 3 / 2, 1, WHITE);
            text(x + 24, top + 1, rows[i], 2, 0x761832);
            text(x + 24, top, rows[i], 2, WHITE);
        } else outline(x + 24, top, rows[i], 2, ICE);
    }
}

static void title_screen(const App *a, unsigned t)
{
    poster(t);
    options(a, 27, 210, t);
    command(31, 334, BTN_DIR, CYAN);
    text(43, 331, "SELECT", 1, ICE);
    command(106, 334, BTN_CROSS, CYAN);
    text(117, 331, "CONFIRM", 1, ICE);
    if (a->best) {
        char high[32];
        snprintf(high, sizeof(high), "HIGH SCORE %08d", a->best);
        outline(258, 338, high, 1, GOLD);
    }
}

static void supply(int x, int y, ItemKind kind, unsigned t)
{
    Ink c = supplies[kind].color;
    glow(x, y, 16, c, 116);
    if (kind == MEDAL) {
        disk(x, y, 7, NIGHT);
        disk(x, y, 6, GOLD);
        disk(x, y, 5, 0xb35128);
        diamond(x, y, 4, GOLD);
        sparkle(x, y, 2, WHITE);
    } else {
        int rad = kind == BOMB ? 10 : 8;
        for (int j = -rad; j <= rad; ++j) {
            int k = magnitude(j) > rad - 3 ? magnitude(j) - rad + 3 : 0;
            int dx = rad - k;
            rect(x - dx, y + j, 2 * dx + 1, 1, NIGHT);
            if (magnitude(j) < rad) rect(x - dx + 1, y + j, 2 * dx - 1, 1, j < 1 ? WHITE : c);
            if (magnitude(j) < rad - 2) rect(x - dx + 3, y + j, 2 * dx - 5, 1, NAVY);
        }
        center(x, y - 3, supplies[kind].mark, 1, c);
    }
    if (wave(t * 2) < 10) sparkle(x + 5, y - 6, 3, WHITE);
}

static void dialog(int x, int y, int w, int h, const char *heading)
{
    fade(0, 0, WIDTH, HEIGHT, NIGHT, 164);
    rect(x - 2, y + 4, w + 6, h + 1, NIGHT);
    rect(x, y, w, h, 0x0c1731);
    rim(x, y, w, h, STEEL);
    rect(x + 1, y + 1, w - 2, 30, 0x193359);
    rect(x, y, w, 2, CYAN);
    for (int i = 0; i < 4; ++i) stripe(x + 6 + i * 8, y + 2, 5, 29, 0x28517a);
    center(MID, y + 10, heading, 2, WHITE);
}

static void manual(unsigned t)
{
    dialog(58, 16, 524, 328, "FLIGHT MANUAL");
    static const struct { uint32_t key; const char *name, *keys; } controls[] = {
        {BTN_DIR, "MOVE", "LEFT STICK OR D-PAD"},
        {BTN_CROSS, "RAPID FIRE", "HOLD CROSS OR R1"},
        {BTN_SQUARE, "SUPER BOMB", "PRESS SQUARE TO CLEAR ENEMY FIRE"},
        {BTN_CIRCLE, "FOCUS", "HOLD CIRCLE OR L1 TO SLOW DOWN AND FOCUS FIRE"},
        {BTN_TRIANGLE, "SUN LANCE", "PRESS TRIANGLE WHEN THE DRIVE METER IS FULL"},
        {BTN_MENU, "PAUSE", "OPTIONS"}
    };
    for (unsigned i = 0; i < sizeof controls / sizeof *controls; ++i) {
        int y = 52 + i * 19;
        command(90, y + 6, controls[i].key, controls[i].key == BTN_SQUARE ? GOLD :
                controls[i].key == BTN_TRIANGLE ? MINT : CYAN);
        text(107, y, controls[i].name, 2, WHITE);
        text(269, y + 4, controls[i].keys, 1, ICE);
    }
    rect(80, 167, 480, 1, STEEL);
    center(MID, 177, "KILLS CHARGE THE DRIVE. THE LANCE BURNS THROUGH SHIPS AND BULLETS.", 1, MINT);
    for (int i = 0; i < ITEM_TYPES; ++i) {
        int x = 139 + (i % 4) * 120, y = 202 + (i / 4) * 40;
        supply(x, y, (ItemKind)i, t);
        center(x, y + 14, supplies[i].name, 1, WHITE);
    }
    rect(80, 274, 480, 1, STEEL);
    center(MID, 286, "BOSS: DESTROY BOTH CANNONS, THEN TARGET THE REACTOR.", 1, GOLD);
    center(MID, 300, "DODGE THE RED LINES. ONLY A BOMB CAN STOP THE BEAMS.", 1, WHITE);
    center(MID, 322, "CROSS OR CIRCLE   -   BACK", 1, CYAN);
}

static void glass(int x, int w, Ink edge)
{
    for (int i = 0; i < 30; ++i)
        fade(x + (29 - i) / 3, 10 + i, w, 1, NIGHT, 202);
    stripe(x, 10, 3, 30, edge);
    rect(x + 9, 10, w - 1, 1, edge);
    rect(x + 1, 39, w - 1, 1, STEEL);
}

static void meter(int x, int y, int w, int value, int total, Ink color)
{
    rect(x - 1, y - 1, w + 2, 6, NIGHT);
    rect(x, y, w, 4, 0x344263);
    rect(x, y, value * w / total, 4, color);
    rect(x, y, value * w / total, 1, tint(color, WHITE, 118));
}

static void instruments(const Game *g)
{
    const Pilot *p = &g->player;
    const Boss *b = &g->boss;
    char value[48];

    glass(14, 172, CYAN);
    text(30, 18, "1P", 1, CYAN);
    snprintf(value, sizeof(value), "%08d", g->score);
    text(48, 14, value, 2, WHITE);
    snprintf(value, sizeof(value), "x%d", 1 + g->combo / 10);
    label_right(183, 17, value, 1, GOLD);
    meter(152, 26, 29, g->combo_time, 180, GOLD);
    text(24, 31, "HULL", 1, ICE);
    for (int i = 0; i < MAX_HULL; ++i) {
        int x = 60 + 19 * i;
        Ink c = i >= p->hull ? STEEL : p->hull == 1 ? RED : CYAN;
        stripe(x, 31, 16, 6, c);
        if (i < p->hull) rect(x + 2, 31, 14, 1, WHITE);
    }
    if (p->shield) text(163, 31, "+S", 1, MINT);

    int x = WIDTH - 193;
    glass(x, 170, GOLD);
    text(x + 17, 16, "BOMBS", 1, GOLD);
    for (int i = 0; i < MAX_BOMBS; ++i) {
        int u = x + 78 + i * 19;
        diamond(u, 19, 5, i < p->bombs ? GOLD : STEEL);
        diamond(u, 19, 2, i < p->bombs ? WHITE : NAVY);
    }
    Ink weapon = p->laser ? CYAN : ORANGE;
    text(x + 12, 29, p->laser ? "LASER" : "SPREAD", 1, ICE);
    for (int i = 0; i < MAX_POWER; ++i)
        stripe(x + 60 + i * 16, 29, 13, 7, i < p->power ? weapon : STEEL);
    text(x + 146, 29, p->missiles == 2 ? "M2" : p->missiles ? "M1" : "M-", 1,
         p->missiles ? LILAC : STEEL);

    bool ready = p->charge == DRIVE_FULL;
    Ink drive = p->overdrive ? GOLD : ready ? MINT : CYAN;
    for (int i = 0; i < 14; ++i) fade(x + 12 - i / 3, 40 + i, 148, 1, NIGHT, 207);
    stripe(x + 8, 40, 3, 14, drive);
    command(x + 24, 47, BTN_TRIANGLE, ready || p->overdrive ? drive : STEEL);
    text(x + 35, 43, p->overdrive ? "LANCE" : ready ? "READY" : "DRIVE", 1, drive);
    meter(x + 72, 45, 77, p->overdrive ? p->overdrive : p->charge,
          p->overdrive ? DRIVE_TICKS : DRIVE_FULL, drive);
    if (ready) sparkle(x + 73 + wave(g->tick) * 2, 46, 3, WHITE);

    bool battle = g->phase == BATTLE || g->phase == CLEAR;
    glass(MID - 85, 162, battle ? ORANGE : CYAN);
    if (battle) {
        bool armored = b->wing[0] || b->wing[1];
        const char *target = armored ? "CANNONS" : b->beam_timer ? "BEAM!" : "REACTOR";
        snprintf(value, sizeof(value), "%s  /  %s", mission[g->stage].target, target);
        center(MID, 17, value, 1, b->beam_timer ? PINK : GOLD);
        if (armored) {
            meter(MID - 69, 29, 65, b->wing[0], b->wing_max, ORANGE);
            meter(MID + 4, 29, 65, b->wing[1], b->wing_max, ORANGE);
        } else meter(MID - 69, 29, 138, b->hp, b->max_hp, RED);
    } else {
        if (g->pickup_timer) {
            const int k = g->last_item;
            center(MID, 17, k == MISSILES && p->missiles == 2 ? "QUAD MISSILES" :
                   supplies[k].name, 1, supplies[k].color);
        } else {
            snprintf(value, sizeof(value), "0%d  /  %s", g->stage + 1, mission[g->stage].zone);
            center(MID, 17, value, 1, WHITE);
        }
        int total = wave_duration(g->stage);
        int n = g->phase == WAVES ? g->age : g->phase == APPROACH ? 0 : total;
        meter(MID - 69, 29, 138, n, total, CYAN);
        sparkle(MID - 69 + n * 138 / total, 30, 3, WHITE);
    }
}

static void projectile(const Shot *s, int muzzle_y)
{
    int x = (int)s->x, y = (int)s->y;
    if (s->kind == LASER) {
        int tail = y + 47 < muzzle_y ? y + 47 : muzzle_y;
        int h = tail - y + 9;
        fade(x - 10, y - 9, 21, h, 0x448aff, 84);
        rect(x - 6, y - 9, 13, h, 0x3654ea);
        rect(x - 4, y - 9, 9, h, CYAN);
        rect(x - 2, y - 9, 5, h, 0xffffff);
        for (int d = -1; d <= 1; d += 2) {
            line(x + d * 9, y - 3, x + d * 6, y + 4, WHITE);
            line(x + d * 6, y + 4, x + d * 8, tail, LILAC);
        }
        sparkle(x, y - 6, 10, WHITE);
    } else if (s->kind == SIDE_LASER) {
        int dx = (int)(s->vx * 2.6f);
        for (int i = -3; i <= 3; ++i) {
            Ink c = magnitude(i) == 3 ? 0x4831ba : magnitude(i) > 1 ? LILAC : WHITE;
            line(x + i, y - 6, x + i - dx, y + 33, c);
        }
        diamond(x, y - 6, 4, LILAC);
        sparkle(x, y - 6, 3, WHITE);
    } else if (s->kind == ROUND) {
        int dx = (int)(s->vx * 1.5f);
        int dy = (int)(-s->vy * 1.5f);
        for (int i = -2; i <= 2; ++i) {
            Ink c = i == 0 ? WHITE : magnitude(i) == 1 ? CYAN : 0x1554a2;
            line(x + i + dx / 3, y - dy / 3, x + i - dx, y + dy, c);
        }
        if (!s->vx) {
            rect(x - 1, y - 5, 3, 13, WHITE);
            diamond(x, y - 4, 3, WHITE);
        }
    } else {
        int dx = (int)s->vx, dy = (int)s->vy;
        for (int i = 5; i >= 2; --i) {
            int u = x - i * dx, v = y - i * dy;
            fade(u - 2, v - 2, 5, 5, LILAC, 144 - i * 24);
            line(u, v, u + dx, v + dy, i > 3 ? 0x897bdb : LILAC);
        }
        glow(x - dx, y - dy, 8, ORANGE, 194);
        line(x - dx, y - dy, x - dx * 2, y - dy * 2, GOLD);
        for (int i = -2; i <= 2; ++i)
            line(x + i, y, x + i - dx, y - dy, magnitude(i) == 2 ? 0x5647ab : WHITE);
        diamond(x, y, 3, LILAC);
        diamond(x, y, 1, WHITE);
    }
}

/* The rails mark the exact strip that catches hostile fire. The helix and
 * rising shards follow game time, so even the muzzle freezes on pause. */
static void lance(const Pilot *p, unsigned t)
{
    int x = (int)p->x, end = (int)p->y - 8;
    fade(x - DRIVE_RADIUS, 0, 2 * DRIVE_RADIUS + 1, end, 0x5c3ef9, 115);
    for (int s = -1; s <= 1; s += 2) {
        int edge = x + s * DRIVE_RADIUS;
        rect(edge, 0, 1, end, MINT);
        int offset = s * 19;
        for (int y = -(int)(t * 5 % 64); y < end; y += 32) {
            int v = y + 32 < end ? y + 32 : end;
            int u = x + offset, next = u - offset * (v - y) / 16;
            line(u, y, next, v, LILAC);
            line(u + s, y, next + s, v, CYAN);
            sparkle(u, y, 3, WHITE);
            offset = -offset;
        }
        for (unsigned i = 0; i < 12; ++i) {
            unsigned n = noise(i, s);
            int u = edge + s * (2 + (int)(n % 9));
            int y = end - (int)((t * (5 + n % 4) + (n >> 8)) % FIELD_H);
            rect(u, y - 12, 1, 12, i & 1 ? CYAN : LILAC);
        }
    }
    int core = 6 + wave(t * 5) / 8;
    rect(x - core - 4, 0, 2 * core + 9, end, 0x2582ff);
    rect(x - core, 0, 2 * core + 1, end, CYAN);
    rect(x - core + 3, 0, 2 * core - 5, end, 0xffffff);
    glow(x, end, 30, CYAN, 222);
    diamond(x, end - 2, 12, WHITE);
    sparkle(x, end - 4, 22, MINT);
}

static void hostile(const Bullet *b)
{
    int x = (int)b->x, y = (int)b->y;
    if (b->kind == NEEDLE) {
        int dx = (int)(b->vx * 3), dy = (int)(b->vy * 3);
        for (int i = -3; i <= 3; ++i) {
            Ink c = magnitude(i) == 3 ? NIGHT : i == 0 ? WHITE : 0xff4080;
            line(x + i, y, x - dx + i, y - dy, c);
        }
        disk(x, y, 2, WHITE);
    } else {
        int r = b->kind == ORB ? 4 : 3;
        disk(x, y, r + 1, 0x520f46);
        disk(x, y, r, 0xff1f3d);
        disk(x, y, r - 1, 0xff9229);
        disk(x, y, r - 2, 0xfffd9d);
        dot(x - 1, y - 1, WHITE);
    }
}

static void cannon(const Boss *b, int x, unsigned t)
{
    int top = (int)b->y + CORE_DY + 24;
    int w = BEAM_W / 2;
    line((int)b->x, top - 18, x, top, PINK);
    if (b->beam_timer > BEAM_ACTIVE) {
        fade(x - w, top, BEAM_W, HEIGHT - top, RED, 93);
        for (int y = top + 15; y < HEIGHT; y += 48) {
            for (int s = -1; s <= 1; s += 2) {
                int u = x + s * (w - 2);
                line(u, y, u - s * 5, y - 4, WHITE);
                line(u, y, u - s * 5, y + 4, WHITE);
            }
        }
        for (int y = top + t % 16; y < HEIGHT; y += 16) {
            rect(x - w, y, 1, 10, RED);
            rect(x + w, y, 1, 10, RED);
            rect(x, y, 1, 5, WHITE);
        }
        glow(x, top, 20, PINK, 140);
        ring(x, top, 4 + wave(t * 3) / 4, WHITE);
    } else {
        fade(x - w - 6, top, BEAM_W + 12, HEIGHT - top, RED, 110);
        rect(x - w, top, BEAM_W, HEIGHT - top, 0xff234f);
        rect(x - w + 2, top, BEAM_W - 4, HEIGHT - top, 0xff8942);
        rect(x - w + 5, top, BEAM_W - 10, HEIGHT - top, 0xfff9c2);
        for (int y = top; y < HEIGHT; y += 7) {
            int off = (int)(noise(t, y) % 4);
            rect(x - w - off, y, 2, 8, WHITE);
            rect(x + w + off, y, 2, 8, WHITE);
        }
        glow(x, top, 28, GOLD, 200);
        sparkle(x, top, 17, WHITE);
    }
}

static void burst_fx(const Burst *b)
{
    int x = (int)b->x, y = (int)b->y, t = b->age;
    if (b->kind == SPARK) {
        if (t < 4) {
            glow(x, y, 14, CYAN, 200 - 40 * t);
            diamond(x, y, 5 - t, WHITE);
        }
        sparkle(x, y, 9 - t, t < 4 ? WHITE : GOLD);
        for (int d = -1; d <= 1; d += 2) {
            int px = x + d * (3 + t);
            line(px, y - t, px + d * 4, y - t - 3, t < 5 ? WHITE : ORANGE);
            dot(px, y + t, GOLD);
        }
        return;
    }
    if (b->kind == SHOCK_RING) {
        int r = (t + 1) * ROCKET_RADIUS / SHOCK_TICKS;
        if (t < 6) {
            glow(x, y, 28, GOLD, 210 - t * 30);
            sparkle(x, y, 18 - 2 * t, WHITE);
        }
        ring(x, y, r, tint(WHITE, LILAC, t * 20));
        ring(x, y, r - 3, t < 5 ? GOLD : ORANGE);
        return;
    }
    if (b->kind == PICKUP) {
        ring(x, y, 10 + t, tint(CYAN, NAVY, t * 8));
        for (int i = -1; i <= 1; ++i)
            sparkle(x + 11 * i, y - t - (i ? 1 : 12), 3 - t / 9, MINT);
        return;
    }
    bool big = b->kind == DETONATION;
    int age = big ? t / 2 : t;
    int size = big ? 2 : 1;
    if (age < 15) {
        glow(x, y, size * 24, ORANGE, 200 - age * 10);
        ring(x, y, 4 + t, age < 7 ? WHITE : GOLD);
    }
    /* Fragments keep their heading as the initial fireball cools. */
    for (int i = 0; age < 22 && i < 6 * size; ++i) {
        unsigned n = noise(x + i, y);
        int dx = (int)(n % 41) - 20, dy = (int)((n >> 8) % 41) - 20;
        int px = x + dx * t / 10, py = y + dy * t / 10 + age * age / 32;
        if (age < 14) line(px, py, px - dx / 3, py - dy / 3, age < 6 ? WHITE : GOLD);
        rect(px - 1, py, 3, 2, NIGHT);
        line(px - 1, py, px + 1, py - ((age + i) & 1), age < 14 ? ORANGE : STEEL);
    }
    for (int i = 0; i < (big ? 22 : 10); ++i) {
        unsigned n = noise(i, x + y);
        int dx = (int)(n % 29) - 14, dy = (int)((n >> 8) % 29) - 14;
        int j = age - (int)((n >> 17) % 6);
        if (j < 0) continue;
        int px = x + dx * t / 12, py = y + dy * t / 12 - t / 3;
        int radius = (6 - j / 4) * size;
        if (radius < 1) continue;
        disk(px, py, radius, j < 10 ? RED : j < 15 ? 0xb52b38 : 0x452844);
        disk(px, py - 1, radius - 1, j < 5 ? WHITE : j < 12 ? GOLD : ORANGE);
        line(px + dx, py + dy, px + dx * 5 / 4, py + dy * 5 / 4, j < 9 ? WHITE : GOLD);
    }
}

static void shockwave(const Game *g)
{
    int age = BOMB_TICKS - g->bomb_timer;
    int x = (int)g->player.x, y = (int)g->player.y;
    if (age < 12) fade(0, 0, WIDTH, HEIGHT, 0xcdffff, (12 - age) * 13);
    for (int j = 0; j < 3; ++j) {
        int r = (age - j * 8) * 12;
        if (r <= 0 || r * r > WIDTH * WIDTH + HEIGHT * HEIGHT) continue;
        ring(x, y, r - 1, 0x266aff);
        ring(x, y, r, CYAN);
        ring(x, y, r + 1, WHITE);
        ring(x, y, r + 4, CYAN);
    }
    for (int i = 0; i < 68; ++i) {
        unsigned n = noise(i, 73);
        int dx = (int)(n % 65) - 32, dy = (int)((n >> 8) % 65) - 32;
        int u = age - (int)((n >> 20) % 32);
        if (u <= 0) continue;
        int px = x + dx * u / 3, py = y + dy * u / 3;
        if (px < -32 || px > WIDTH + 32 || py < -32 || py > HEIGHT + 32) continue;
        line(px, py, px + dx, py + dy, CYAN);
        sparkle(px + dx, py + dy, 2, WHITE);
    }
}

/* Age is relative to the transmission, so animations freeze with the game. */
static void radio_call(Aviator who, int age, const char *heading, const char *line)
{
    Ink c = squad[who].color;
    fade(0, 126, WIDTH, 98, NIGHT, 231);
    rect(0, 126, WIDTH, 1, c);
    rect(0, 223, WIDTH, 1, c);
    stripe(33, 118, 5, 108, c);
    stripe(42, 118, 144, 108, c);
    for (int j = 0; j < 104; ++j) {
        int x = 45 + (103 - j) / 3;
        rect(x, 120 + j, 138, 1, tint(NAVY, c, 12 + j + (j % 4 == 0 ? 20 : 0)));
    }
    Pose pose = age % 8 < 4 ? TALK : READY;
    if (age >= 60 && age < 66) pose = BLINK;
    else if (age > 75) pose = READY;
    portrait(68, 120, who, pose);
    stripe(39, 205, 75, 22, NIGHT);
    stripe(41, 207, 70, 18, c);
    text(56, 209, squad[who].name, 2, NIGHT);

    for (int i = 0; i < 4; ++i)
        rect(222 + i * 4, 142 - i * 2, 2, 3 + i * 2, c);
    text(245, 137, "SQUADRON 07   /", 1, ICE);
    text(335, 137, squad[who].role, 1, c);
    text(222, 155, heading, 3, c);
    text(222, 190, line, 2, WHITE);
    for (int i = 0; i < 4; ++i) stripe(565 + i * 10, 127, 5, 96, c);
}

static void transmission(const Game *g)
{
    int stage = g->stage;
    if (g->phase == APPROACH) {
        radio_call(VIKU, g->age, mission[stage].zone, mission[stage].launch);
    } else if (g->phase == WARNING) {
        char alert[32];
        snprintf(alert, sizeof(alert), "%s INBOUND", mission[stage].target);
        radio_call(LYRA, g->age, alert, mission[stage].warning);
    } else if (g->phase == CLEAR && g->age > 55) {
        const char *heading = stage == STAGES - 1 ? "MISSION COMPLETE" : "ZONE CLEAR";
        radio_call(LUNA, g->age - 56, heading, mission[stage].clear);
    }
}

static void flight(const App *a)
{
    const Game *g = &a->game;
    const Pilot *p = &g->player;
    const Boss *b = &g->boss;
    unsigned t = (unsigned)g->tick;
    draw_terrain(g->stage, t);
    if (p->overdrive && in_combat(g)) lance(p, t);
    if (g->phase == BATTLE || (g->phase == LOST && b->hp) ||
        (g->phase == CLEAR && g->age < 100)) {
        draw_boss(b, g->stage, t);
    }
    /* Keep the gauges readable through volleys, but give approaching
     * aircraft priority when the pilot flies up into the display. */
    bool near_hud = p->y < 70;
    if (near_hud) instruments(g);
    for (int i = 0; i < g->enemy_count; ++i) draw_enemy(&g->enemies[i], t);
    int muzzle_y = (int)p->y - 12;
    for (int i = 0; i < g->shot_count; ++i) projectile(&g->shots[i], muzzle_y);
    if (p->cooldown >= 3 && p->hull) {
        int x = (int)p->x;
        glow(x, muzzle_y, 16, CYAN, 148);
        if (p->laser) sparkle(x, muzzle_y - 5, 10, WHITE);
        else for (int d = -1; d <= 1; d += 2)
            sparkle(x + d * 4, muzzle_y - 2, p->cooldown, WHITE);
    }
    for (int i = 0; i < g->item_count; ++i) {
        const Item *item = &g->items[i];
        supply((int)item->x, (int)item->y, item->kind, t);
    }
    for (int i = 0; i < g->burst_count; ++i) burst_fx(&g->bursts[i]);
    if (g->bomb_timer) shockwave(g);
    if (b->beam_timer)
        for (int i = 0; i < beam_count(g->stage); ++i)
            cannon(b, beam_lane_x(b, i), t);
    if (!near_hud) instruments(g);
    if (p->hull) {
        int x = (int)p->x, y = (int)p->y;
        if (p->shield) {
            ring(x, y, 19, MINT);
            ring(x, y, 20, 0x2da0c5);
            sparkle(x + 14, y - 14, 3, WHITE);
        }
        if (!p->invulnerable || g->bomb_timer || t % 6 < 4) draw_fighter(p, t);
        if (p->focus || p->invulnerable) {
            disk(x, y, 4, NIGHT);
            disk(x, y, 3, p->focus ? WHITE : CYAN);
            disk(x, y, 1, p->focus ? RED : NIGHT);
        }
    }
    /* Never obscure a hostile round behind smoke, a bonus or a wing. */
    for (int i = 0; i < g->bullet_count; ++i) hostile(&g->bullets[i]);
    /* Radio cut-ins only between encounters, never over live fire. */
    transmission(g);
}

static void reunion(void)
{
    for (Aviator who = VIKU; who < CREW_COUNT; ++who) {
        int x = 138 + who * 126;
        Ink c = squad[who].color;
        rect(x, 63, 112, 104, tint(NAVY, c, 48));
        portrait(x, 63, who, CELEBRATE);
        rect(x, 167, 112, 2, c);
        center(x + 56, 174, squad[who].name, 1, c);
    }
}

void app_draw(const App *a, uint32_t *pixels, uint64_t now_ms)
{
    unsigned t = (unsigned)(now_ms * 60 / 1000);
    if (a->screen == TITLE) title_screen(a, t);
    else if (a->screen == GUIDE) {
        if (a->previous == TITLE) poster(t);
        else flight(a);
        manual(t);
    } else {
        flight(a);
        if (a->screen == PAUSED) {
            dialog(196, 76, 248, 208, "PAUSED");
            options(a, 222, 133, t);
            char stats[48];
            snprintf(stats, sizeof(stats), "KILLS %03d   /   HIGH SCORE %08d", a->game.kills, a->best);
            center(MID, 244, stats, 1, GOLD);
            center(MID, 263, "CIRCLE   -   RESUME", 1, CYAN);
        } else if (a->screen == RESULT) {
            const Game *g = &a->game;
            bool won = g->phase == WON;
            if (won) {
                dialog(120, 23, 400, 315, "VICTORY");
                reunion();
            } else dialog(185, 77, 270, 206, "SIGNAL LOST");
            int y = won ? 196 : 132;
            char stats[48];
            snprintf(stats, sizeof(stats), "ZONE 0%d    /    KILLS %d", g->stage + 1, g->kills);
            center(MID, y, stats, 1, ICE);
            snprintf(stats, sizeof(stats), "%08d", g->score);
            center(MID, y + 23, stats, 3, GOLD);
            center(MID, y + 65, won ? "THE SKIES ARE CLEAR!" : "YOUR SQUADRON NEEDS YOU.", 1, WHITE);
            if (!a->delay) {
                center(MID, y + 100, "CROSS   -   PLAY AGAIN", 1, CYAN);
                center(MID, y + 118, "CIRCLE   -   BACK TO TITLE", 1, ICE);
            }
        }
    }
    present_art(pixels);
}
