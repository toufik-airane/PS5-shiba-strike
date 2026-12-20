/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "art.h"
#include <string.h>

/* World rows increase southwards. Unsigned coordinates let us fly north
 * through zero; all grids are powers of two and hash their actual corners. */
static int mix(int a, int b, int t) { return a + (b - a) * t / 256; }

static int smooth(unsigned t, unsigned size)
{
    int f = (int)((t & (size - 1)) * 256 / size);
    return f * f * (768 - 2 * f) / 65536;
}

static int sample(unsigned x, unsigned y) { return (int)(noise(x, y) >> 24) - 128; }

static int field(unsigned x, unsigned y, unsigned w, unsigned h)
{
    int u = smooth(x, w), v = smooth(y, h);
    x &= -w;
    y &= -h;
    int a = mix(sample(x, y), sample(x + w, y), u);
    int b = mix(sample(x, y + h), sample(x + w, y + h), u);
    return mix(a, b, v);
}

/* Shoals are the union of overlapping volcanic cones. The same chart also
 * locates the docks and shipping lanes; the smaller keys vary each pass. */
typedef struct { int x, radius, height; bool port; } Isle;
static const Isle chart[] = {
    {  30,  86, 104, true  }, { 265, 74,  93, false },
    { 202,  39,  45, false }, {  94, 63,  83, false },
    { 294, 100, 109, true  }, {  21, 37,  62, false },
    {  16, 111, 123, false }, {  76, 69,  74, true  },
    { 253,  47,  59, false }, { 315, 96, 115, false },
    {  64,  53,  63, false }, { 253, 84,  90, true  },
    {  -6,  69, 115, false }, { 181, 37,  41, false },
    { 269,  84, 100, false }, { 281, 58,  77, false }
};

/* Two staggered archipelagos. Terrain and shipping share the same anchors. */
static Isle island(unsigned base)
{
    bool east = (base & 128) != 0;
    Isle a = chart[((base >> 8) + (east ? 5 : 0)) & 15];
    a.x = a.x * 3 / 4;
    if (east) a.x = FIELD_W - 1 - a.x;
    return a;
}

static void cone(int *coast, int cx, int dy, int radius, int height)
{
    int v = dy * radius / height;
    int top = radius * radius - v * v;
    if (top < -144 * radius) return;
    int left = cx - radius - 72, right = cx + radius + 72;
    if (left < 0) left = 0;
    if (right >= FIELD_W) right = FIELD_W - 1;
    for (int x = left; x <= right; ++x) {
        int d = (top - (x - cx) * (x - cx)) / (2 * radius);
        if (coast[x] < d) coast[x] = d;
    }
}

static Ink reef(int depth, int swell, int fleck, int chop)
{
    if (depth < -24) {
        Ink sea = tint(0x092965, 0x07528d, 128 + swell);
        int shelf = depth + 64;
        return shelf <= 0 ? sea : tint(sea, 0x066b99, shelf * 6);
    }
    if (depth < -12) return swell + fleck / 2 > 88 ? 0x157894 : 0x087498;
    if (depth < -5) return chop < -67 ? 0x138599 : 0x129aab;
    if (depth < -1) return 0x34adb1;
    if (depth < 1) return fleck < -75 ? 0x56b8b1 : 0xa0d1c1;
    if (depth < 3) return 0xbaaa79;
    if (depth < 6 + chop / 48) return 0xd3bd84;
    if (depth < 9) return 0x788552;
    int crown = swell / 2 + chop + fleck / 4;
    if (crown < -83) return 0x103e46;
    if (crown < -31) return 0x155449;
    if (crown < 28) return 0x1b7052;
    if (crown < 76) return 0x368655;
    return crown < 120 ? 0x589653 : 0x81a65b;
}

static void ocean(Ink *row, unsigned y)
{
    int coast[FIELD_W];
    for (int x = 0; x < FIELD_W; ++x) coast[x] = -72;
    for (int j = -2; j <= 2; ++j) {
        unsigned base = (y & ~127u) + j * 128;
        Isle a = island(base);
        int dy = (int)(y & 127) - j * 128 - 64;
        int side = a.x < FIELD_W / 2 ? 1 : -1;
        int drift = sample(41, base) / 4;
        cone(coast, a.x, dy, a.radius, a.height);
        cone(coast, a.x + drift, dy - a.height * 3 / 4, a.radius / 2, 47);
        cone(coast, a.x + side * a.radius / 2, dy + 54, a.radius / 2, 53);
        if (drift > -12)
            cone(coast, a.x + side * (a.radius + 74 + drift), dy - 75, 27, 32);
    }
    for (int x = 0; x < FIELD_W; ++x) {
        int swell = field(x + 14, y, 64, 64);
        int ripple = field(x, y, 16, 16);
        int chop = field(x + 7, y, 4, 4);
        int fleck = sample(x, y);
        int d = coast[x] + (swell * 6 + ripple * 3 + chop + fleck / 3) / 32;
        Ink c = reef(d, swell, fleck, chop);
        if (d < -2) {
            /* Long wind streaks behind the shorter, broken whitecaps. */
            int crest = field(x + 2 * y, y, 64, 8) + ripple / 4;
            if (crest > 64) c = tint(c, 0x389dcc, crest - 50);
            else if (crest < -52) c = tint(c, 0x061c54, -crest - 40);
            int surf = d + 8 + ripple / 26;
            if (magnitude(surf) < 2 && chop > -38)
                c = tint(c, 0xafe3cd, surf ? 65 : 139);
            int froth = field(x + (y & 3), y, 8, 2) + fleck / 5;
            if (froth > 109) c = tint(c, 0x91e2dd, 104);
            else if (froth > 60) c = tint(c, 0x59bcda, 37);
            else if (froth < -77) c = tint(c, 0x072f5e, 42);
        }
        row[x] = c;
    }
}

static void palm(int x, int y)
{
    line(x, y, x + 6, y + 3, 0x24453a);
    line(x, y, x - 1, y - 7, 0x503f36);
    x--;
    y -= 7;
    for (int s = -1; s <= 1; s += 2) {
        line(x, y + 1, x + s * 4, y + 3, 0x103c37);
        line(x, y, x + s * 5, y - 1, 0x174f3a);
        line(x, y, x + s * 3, y - 4, 0x204d32);
        line(x, y, x + s * 3, y + 2, 0x5f963d);
        line(x, y - 1, x + s * 4, y - 2, 0x8caa43);
    }
}

static void port(int x, int y, int s)
{
    /* Stone quay, long finger piers and the travel rails of the cranes. */
    int apron = x - (s > 0 ? 46 : 0);
    rect(apron + 4, y - 44, 47, 100, 0x174965);
    rect(apron, y - 49, 47, 100, 0x454e5c);
    rect(apron + 2, y - 47, 43, 94, 0x777d7a);
    for (int i = -1; i <= 1; ++i) {
        int v = y + i * 35;
        int pier = x - (s < 0 ? 49 : 0);
        rect(pier + 2, v - 3, 51, 13, 0x124d67);
        rect(pier, v - 5, 50, 12, 0x424e5b);
        rect(pier, v - 5, 50, 9, 0x798285);
        rect(pier, v - 5, 50, 1, 0xb6b8a0);
        rect(pier, v, 50, 1, 0x525965);
        for (int k = 0; k < 5; ++k) rect(pier + 4 + k * 10, v + 3, 3, 2, 0x343e50);
        int h = x - s * 29;
        rect(h - 9, v - 10, 25, 28, 0x394553);
        rect(h - 11, v - 12, 23, 25, 0x647385);
        rect(h - 11, v - 12, 10, 25, 0x94a8aa);
        rect(h - 2, v - 12, 2, 25, 0xbfc1a9);
        for (int k = -9; k <= 10; k += 4) rect(h - 10, v + k, 21, 1, 0x778a96);
        for (int k = 0; k < 3; ++k) {
            rect(x - s * 9 - 4, v + k * 6, 9, 5, 0x3f4854);
            rect(x - s * 9 - 4, v + k * 6, 9, 3, k == 1 ? 0x4f8295 : 0xa35440);
        }
        int c = x + s * 10;
        rect(c - 3, v - 4, 8, 8, 0x394354);
        rect(c - 4, v - 5, 7, 7, 0xa26237);
        line(c, v - 2, c + s * 13, v - 14, 0x543f3f);
        line(c, v - 4, c + s * 13, v - 16, 0xd4a455);
        line(c - s * 5, v - 6, c + s * 13, v - 16, 0x784836);
    }
    /* A freighter berthed in the south slip. */
    int bow = x + s * 29;
    rect(bow - 17, y + 15, 36, 10, 0x19384e);
    rect(bow - 18, y + 13, 35, 10, 0x783b39);
    rect(bow - 19, y + 14, 37, 7, 0x575766);
    rect(bow - 16, y + 13, 6, 8, 0xbab6a0);
    rect(bow - 14, y + 15, 3, 4, 0x4d5059);
    for (int i = -8; i <= 10; i += 6) {
        rect(bow + i, y + 14, 5, 7, 0x3a3b46);
        rect(bow + i, y + 14, 4, 6, i == 4 ? 0xa86a40 : 0x44738b);
    }
    for (int i = -2; i <= 2; ++i) palm(x - s * (50 + (i & 1) * 5), y + i * 20);
}

static void cutter(int x, int y, unsigned tick)
{
    for (int i = 0; i < 47; ++i) {
        int w = 2 + i / 4;
        int k = (int)((tick / 3 - i) & 7);
        fade(x - w, y + i, w * 2 + 1, 1, 0x8edee0, 94 - 2 * i);
        fade(x - 1 + k / 4, y + i, 2, 1, 0xb0e7db, 153 - 3 * i);
        if (k < 6) {
            fade(x - w, y + i, 2, 1, 0x88d7dd, 201 - 4 * i);
            fade(x + w, y + i, 2, 1, 0x88d7dd, 201 - 4 * i);
        }
    }
    for (int i = -12; i <= 10; ++i) {
        int w = i < -4 ? (12 + i) / 2 : 3;
        rect(x - w + 2, y + i + 2, 2 * w + 1, 1, 0x123b5f);
        rect(x - w, y + i, 2 * w + 1, 1, 0x6e8292);
        dot(x - w, y + i, 0xb6c6bc);
    }
    rect(x - 2, y - 3, 5, 8, 0x36485b);
    rect(x - 2, y - 4, 4, 5, 0xabb5b1);
    rect(x - 1, y + 2, 2, 3, 0x944d3f);
    rect(x, y - 10, 1, 4, 0x445367);
}

static void lighthouse(int x, int y, unsigned tick)
{
    disk(x + 2, y + 3, 11, 0x214d53);
    disk(x, y, 10, 0x697572);
    ring(x, y, 9, 0xb4ac86);
    for (int i = -3; i <= 3; ++i) line(x, y + i, x + 18, y + i + 8, 0x284152);
    disk(x, y, 6, 0x413b46);
    for (int i = 0; i < 20; ++i) {
        int r = 5 - i / 8;
        rect(x - r, y - i, r * 2 + 1, 1, (i / 5) & 1 ? 0x963d3c : 0x858e92);
        rect(x - r + 1, y - i, r, 1, (i / 5) & 1 ? 0xca694b : 0xd0c7a5);
    }
    rect(x - 5, y - 21, 11, 3, 0x29364b);
    rect(x - 3, y - 25, 7, 4, 0xd5b564);
    rect(x - 4, y - 27, 9, 2, 0x853f3e);
    rect(x - 2, y - 29, 5, 2, 0xb05a41);
    glow(x, y - 23, 12, 0xffc777, wave(tick / 2) * 3);
}

/* A few broken wave crests catch the light as they pass. Sample the
 * water before drawing any structures so glints never skate over roofs. */
static void glints(unsigned scroll, unsigned tick, Ink light)
{
    for (int y = -(int)(-scroll & 15); y < HEIGHT; y += 16) {
        for (int i = 0; i < 10; ++i) {
            unsigned n = noise(i + 421, y - scroll);
            int x = (int)(n % (WIDTH - 12)) + 4;
            int b = y + (int)((n >> 12) & 15);
            if ((unsigned)b >= HEIGHT) continue;
            Ink c = canvas[b][x];
            if ((c & 255) <= ((c >> 8) & 255) || (c >> 16) > 44) continue;
            int k = wave(n + tick / 2);
            if (k > 12) fade(x - k / 12, b, k / 5, 1, light, (k - 12) * 6);
        }
    }
}

static void shipping(unsigned scroll, unsigned tick)
{
    glints(scroll, tick, 0x80cfe4);
    for (int y = (int)((scroll + 6) & 127) - 70; y < FIELD_H + 100; y += 128) {
        unsigned base = y - 64 - scroll;
        Isle a = island(base);
        int s = a.x < FIELD_W / 2 ? 1 : -1;
        int x = a.x;
        if (a.port) port(x + s * (a.radius - 10), y, s);
        else for (int j = -2; j <= 2; ++j)
            palm(x + s * (a.radius / 2 + sample(j, base) / 9), y + 10 * j);
        if (a.port || a.height > 92)
            lighthouse(x + s * (a.radius - 23), y - (a.port ? 66 : 18), tick);
        int lane = x + s * (a.radius + (a.port ? 61 : 40));
        cutter(lane, y - 13 + wave(tick / 5 + base / 32), tick);
        if (a.port) cutter(lane + s * 20, y - 50 + wave(tick / 6), tick);
    }
}

/* Main caldera channel and a tributary that forks away into the cliffs. */
static int vent(unsigned y)
{
    return WIDTH / 2 + field(91, y, 128, 256) + field(271, y, 64, 128) / 2;
}

/* Sample the same eroded contour at several depths to project ledges,
 * vertical strata and their shadows to the SE. */
static const int16_t *ridge(unsigned y, bool volcanic)
{
    static int16_t rows[64][FIELD_W];
    static unsigned key[64];
    unsigned slot = y & 63;
    int16_t *r = rows[slot];
    unsigned tag = (y >> 6) * 2 + 1 + volcanic;
    if (key[slot] == tag) return r;
    key[slot] = tag;
    if (volcanic) {
        int axis = vent(y), fork = axis + 2 * field(541, y, 64, 256);
        int width = 37 + field(53, y, 32, 64) / 7;
        for (int x = 0; x < WIDTH; ++x) {
            int main = magnitude(x - axis) - width, side = magnitude(x - fork) - 9;
            int rough = field(x, y, 32, 64) / 6 + field(x, y, 8, 8) / 12 + sample(x, y) / 39;
            r[x] = (int16_t)((main < side ? main : side) + rough);
        }
        return r;
    }
    int axis = FIELD_W / 2 + field(21, y, 64, 256);
    for (int x = 0; x < FIELD_W; ++x) {
        int fold = 6 * field(x + 19, y, 64, 128) + 3 * field(x, y, 32, 32)
                 + field(x, y, 8, 8) + sample(x, y) / 5;
        r[x] = (int16_t)(magnitude(x - axis) - 158 + fold / 8);
    }
    return r;
}

static Ink strata(int foot, int lip, int grain)
{
    static const Ink colors[] = { 0x4e2b39, 0x6b3339, 0x834035, 0x602f39,
                                  0x874137, 0x9b503b, 0x713536, 0xb3603e };
    int i = foot * 8 / (foot - lip);
    return grain < -68 && i ? colors[i - 1] : colors[i];
}

static int highway(unsigned y)
{
    unsigned base = (y + 128) & ~255u;
    int t = (int)((y + 128) & 255);
    t = t < 64 ? 0 : t > 192 ? 256 : (t - 64) * 2;
    return FIELD_W / 2 + mix(sample(73, base), sample(73, base + 256), t);
}

static void desert(Ink *row, unsigned y)
{
    const int16_t *floor = ridge(y, false), *bench = ridge(y + 11, false);
    const int16_t *cap = ridge(y + 26, false), *shadow = ridge(y - 12, false);
    int road = highway(y);
    for (int x = 0; x < FIELD_W; ++x) {
        int g = sample(x, y);
        int sand = field(x * 4 + y, y, 256, 16) + field(x, y, 16, 4) / 3 + g / 5;
        Ink c;
        if (cap[x] >= 32) {
            c = cap[x] < 36 ? 0xda8950 : sand < -40 ? 0xa95538 :
                sand < 14 ? 0xbc683d : sand < 82 ? 0xc87643 : 0xd5864c;
        } else if (bench[x] >= 32) c = strata(bench[x] - 32, cap[x] - 32, g);
        else if (bench[x] >= 0) {
            c = bench[x] < 4 ? 0xd18049 : sand < 0 ? 0x9b4d38 : 0xad5c38;
        } else if (floor[x] >= 0) c = strata(floor[x], bench[x], g);
        else if (shadow[x < 10 ? 0 : x - 10] >= 0) c = 0x60313d;
        else c = sand < -85 ? 0x894437 : sand < -31 ? 0x9d503b :
                 sand < 46 ? 0xab6040 : sand < 96 ? 0xb96f46 : 0xc47d4e;

        /* Crescent dune crests and the shaded lee of each ripple. */
        if (cap[x] > 38 || (floor[x] < -8 && bench[x] < -8)) {
            int wind = field(x, y, 64, 32) / 6 + field(x, y, 16, 8) / 25;
            int crest = (int)((y + x / 3 + wind) & 31);
            if (crest < 6) c = tint(c, 0x612f39, 84 - 14 * crest);
            if (crest == 31) c = tint(c, 0xf3ac58, 91);
            if (g > 118) c = tint(c, 0x68363a, 41);
        }
        int d = x - road, edge = magnitude(d);
        if (edge <= 9) {
            if (edge == 9) c = 0x482e35;
            else if (edge == 8) c = 0xa07758;
            else if (edge == 6) c = 0x997863;
            else if (!d && (y & 15) < 8) c = 0xc19b63;
            else c = g > 60 ? 0x614548 : 0x584045;
        } else if (d >= 10 && d <= 16) c = tint(c, 0x2c1c30, 104);
        /* Paired supply pipes, collars and the shadows of the supports. */
        if (d >= -31 && d <= -15) {
            static const Ink pipe[] = { 0x62393a, 0x917062, 0xb99371, 0x795052,
                                        0x593841, 0x432e39 };
            if ((y & 15) < 3) c = (y & 15) ? 0x49313b : 0x937059;
            else if (d >= -29 && d <= -18) c = pipe[(d + 29) % 6];
            else if (d > -18) c = tint(c, 0x34182b, 116);
        }
        row[x] = c;
    }
}

static void tank(int x, int y, int r)
{
    disk(x + 5, y + 6, r + 1, 0x432d39);
    disk(x, y + 3, r + 1, 0x573740);
    disk(x, y, r, 0x715154);
    disk(x - 1, y - 1, r - 1, 0xa5826b);
    ring(x - 1, y - 1, r - 3, 0x87605a);
    line(x - r + 1, y, x + r - 1, y, 0x634448);
    rect(x - 2, y - 2, 4, 4, 0x604049);
    rect(x - 2, y - 2, 3, 2, 0xc39976);
}

static void refinery(int x, int y, int side, unsigned seed)
{
    rect(x, y - 41, 87, 99, 0x54343a);
    rect(x - 3, y - 45, 86, 97, 0x805044);
    rim(x, y - 42, 80, 90, 0xab6b4b);
    int link = side > 0 ? x - 28 : x + 65;
    rect(link, y - 6, 45, 10, 0x47303b);
    rect(link, y - 6, 45, 2, 0xa57454);
    rect(link, y - 1, 45, 2, 0x936449);
    for (int i = 0; i < 4; ++i) {
        int a = x + i * 6 + 18, b = y + 20 - i * 6;
        rect(a, y - 32, 5, b - y + 34, 0x4e323a);
        rect(a + 1, y - 32, 2, b - y + 33, 0xb47955);
        rect(a, b, x + 67 - a, 4, 0x4e323a);
        rect(a + 1, b, x + 65 - a, 1, 0xcf9158);
    }
    tank(x + 15, y + 27, 13);
    tank(x + 44, y + 27, 10);
    tank(x + 60, y - 22, 15);
    if (seed & 1) tank(x + 22, y - 20, 16);
    for (int i = 0; i < 3; ++i) {
        int a = x + (i == 2 ? 65 : 8 + i * 17), b = y + (i == 2 ? 34 : -3);
        int h = 23 + (int)((seed >> (3 * i)) & 15);
        for (int k = 0; k < 8; ++k) line(a - 3 + k, b, a + h + k, b + h / 2, 0x492e37);
        rect(a - 5, b - h, 11, h, 0x553740);
        rect(a - 4, b - h, 7, h, 0x9c5945);
        rect(a - 3, b - h, 2, h, 0xc48656);
        for (int j = 0; j < h; j += 7) {
            rect(a - 6, b - h + j, 13, 3, 0x5f4045);
            rect(a - 6, b - h + j, 10, 1, 0xc99b6c);
        }
        rect(a - 4, b - h - 1, 8, 3, 0x362533);
    }
}

/* Tank farms alternate with the cracking towers. A rail spur bends
 * down towards the storage yard before joining the transfer manifold. */
static void storage(int x, int y, int side)
{
    rect(x, y - 50, 82, 107, 0x684039);
    rim(x + 2, y - 48, 78, 103, 0x9b6144);
    int edge = x + (side > 0 ? 3 : 76);
    for (int j = -64; j <= 62; ++j) {
        int a = edge - side * (j < -32 ? -32 - j : j > 32 ? j - 32 : 0) / 2;
        rect(a - 5, y + j, 11, 1, (j & 3) ? 0x784536 : 0x472c35);
        dot(a - 3, y + j, 0xb17f5f);
        dot(a + 3, y + j, 0xb17f5f);
    }
    for (int j = -1; j <= 1; ++j) {
        int b = y + j * 32;
        rect(edge, b - 12, 7, 25, 0x3c2a36);
        rect(edge - 4, b - 13, 9, 24, 0x523b3d);
        rect(edge - 3, b - 12, 7, 22, 0x946347);
        rect(edge - 2, b - 12, 2, 22, 0xb8835d);
        rect(x + 12, b, 62, 6, 0x43313a);
        rect(x + 12, b, 62, 2, 0xb27d50);
        tank(edge + side * 21, b, 11);
        tank(edge + side * 52, b, 14);
    }
}

static void pumpjack(int x, int y, unsigned tick)
{
    int swing = wave(tick / 4) / 3 - 5;
    rect(x - 19, y - 2, 37, 5, 0x794437);
    rect(x - 16, y - 3, 30, 3, 0x503239);
    line(x, y, x + 24, y + 10, 0x623339);
    line(x + 24, y + 10, x + 35, y + 19, 0x623339);
    for (int s = -1; s <= 1; s += 2) {
        line(x + s * 7, y, x, y - 17, 0x382734);
        line(x + s * 7 - 1, y, x - 1, y - 17, 0x5b3738);
    }
    line(x - 16, y, x - 16, y - 17 - swing, 0x482c34);
    disk(x + 13, y - 5, 6, 0x432c35);
    ring(x + 12, y - 6, 4, 0x995740);
    line(x + 12, y - 6, x + 14, y - 17 + swing, 0x432c35);
    for (int i = 0; i < 4; ++i)
        line(x - 16, y - 19 - swing + i, x + 15, y - 19 + swing + i, i ? 0x482b33 : 0xe09352);
    rect(x - 18, y - 21 - swing, 6, 10, 0x5b2d31);
    rect(x - 18, y - 21 - swing, 3, 9, 0xae5136);
}

static void grid(unsigned scroll, unsigned tick)
{
    for (int y = -(int)(-scroll & 511) + 128; y < FIELD_H + 96; y += 512) {
        unsigned row = y - scroll;
        int x = highway(row), side = x > FIELD_W / 2 ? -1 : 1;
        int site = x + (side > 0 ? 42 : -116);
        if ((row & 1536) == 512) storage(site, y, side);
        else refinery(site, y, side, noise(67, row));
    }
    /* Follow the highway centreline even through the switchbacks. */
    for (int s = -1; s <= 1; s += 2) {
        unsigned traffic = scroll + s * (tick / 2) + (s > 0 ? 96 : 0);
        for (int y = (int)((traffic + 12) & 255) - 12; y < HEIGHT + 12; y += 256) {
            for (int i = -9; i <= 9; ++i) {
                int b = y + s * i, x = highway(b - scroll) - s * 3;
                rect(x - 2, b, 7, 1, 0x382637);
                rect(x - 2, b, 5, 1, i < 2 ? 0x94705a : i == 5 ? 0x393241 : 0xbe6440);
                dot(x - 2, b, 0xc89a6e);
                if (i == 8) dot(x + 1, b, 0xe6b975);
            }
        }
    }
    for (int y = (int)((scroll + 20) & 255) - 20; y < HEIGHT + 28; y += 256) {
        unsigned base = y - scroll;
        int side = (base & 256) ? 1 : -1;
        int x = highway(base) + side * 95;
        pumpjack(x, y, tick);
        pumpjack(x + side * 51, y - 2, tick + 79);
    }
    for (int y = -(int)(-scroll & 63); y < FIELD_H + 64; y += 64) {
        int x = highway(y - scroll) + 32;
        int next = highway(y + 64 - scroll) + 32;
        for (int s = -1; s <= 1; s += 2) {
            line(x + s * 8, y - 17, next + s * 8, y + 47, 0x553641);
            line(x + s * 4, y, x - s * 2, y - 20, 0x432735);
            line(x + s * 4, y, x + s * 2, y - 20, 0x51303a);
            line(x + s * 4, y, x + 19, y + 11, 0x60353a);
        }
        rect(x - 9, y - 19, 19, 3, 0x462938);
        rect(x - 9, y - 19, 18, 1, 0xbd7951);
        rect(x - 6, y - 12, 13, 2, 0x50313b);
    }
}

/* Glacier Strait. The bisectors of jittered sites fracture a single
 * sheet into angular floes; the open channel breaks it up further. */
typedef struct { int x, y, radius; } Floe;

static Floe floe(int col, unsigned base)
{
    unsigned n = noise(col + 23, base);
    int x = col * 128 + 35 + (int)(n & 63);
    int radius = magnitude(x - WIDTH / 2) / 3 + sample(91, n) / 6 + 10;
    return (Floe){ x, 35 + (int)((n >> 6) & 63), radius };
}

typedef struct { int16_t edge; uint8_t tone; } Ice;

static const Ice *sheet(unsigned y)
{
    static Ice rows[32][WIDTH];
    static unsigned key[32];
    unsigned slot = y & 31, base = y & ~127u;
    Ice *row = rows[slot];
    if (key[slot] == (y >> 5) + 1) return row;
    key[slot] = (y >> 5) + 1;
    for (int block = 0; block < WIDTH; block += 128) {
        Floe sites[9];
        int count = 0;
        for (int j = -1; j <= 1; ++j) {
            for (int i = -1; i <= 1; ++i) {
                Floe f = floe(block / 128 + i, base + j * 128);
                f.y += j * 128 - (int)(y & 127);
                sites[count++] = f;
            }
        }
        for (int x = block; x < block + 128 && x < WIDTH; ++x) {
            int first = 999999, second = 999999, near = 0;
            for (int i = 0; i < count; ++i) {
                int dx = x - sites[i].x, dy = sites[i].y;
                int d = dx * dx + dy * dy;
                if (d < first) {
                    second = first;
                    first = d;
                    near = i;
                } else if (d < second) second = d;
            }
            Floe f = sites[near];
            int u = x - f.x, v = -f.y;
            int a = magnitude(u + v / 4), b = magnitude(v - u / 4);
            int outer = (a > b ? a : b) + (a > b ? b : a) / 3;
            int edge = (second - first) / 512 - 3;
            if (f.radius - outer < edge) edge = f.radius - outer;
            int grain = field(x, y, 16, 8);
            edge += grain / 39 + sample(x, y) / 86;
            /* The sunlit facets meet at a low snow ridge. A branching
             * hairline fracture widens towards the seaward edge. */
            int skew = (f.x & 31) - 16;
            int tone = u - skew < v * 2 ? 4 : 2;
            if (v < -magnitude(u) / 2 + skew) tone = 5;
            if (grain > 49) ++tone;
            if (f.x & 4) {
                int along = (f.x & 2) ? v : u;
                int across = (f.x & 2) ? u : v;
                if (f.x & 8) along = -along;
                int split = across - along / 3 + wave(along + f.x) / 2 + grain / 27;
                if (along > skew && (magnitude(split) <= along / 27 ||
                                      (along > 24 && split == 24 - along))) tone = 0;
            }
            row[x] = (Ice){ (int16_t)edge, (uint8_t)tone };
        }
    }
    return row;
}

static void glacier(Ink *row, unsigned y)
{
    static const Ink snow[] = { 0x275a8a, 0x4f8db1, 0x699ebf, 0x76a9c7,
                                0x80b4d1, 0x94c4db, 0xabcfdf };
    const Ice *top = sheet(y + 10), *foot = sheet(y), *shadow = sheet(y - 5);
    for (int x = 0; x < WIDTH; ++x) {
        int edge = top[x].edge, base = foot[x].edge;
        Ink c;
        if (edge > 0) {
            int drift = field(x * 2 + y, y, 64, 8);
            c = snow[top[x].tone];
            if (edge < 3) c = 0xbde0eb;
            else if (edge < 7 && drift < 34) c = 0x568eb9;
            else if (drift > 65) c = tint(c, 0xd0e6ec, 104);
            else if (drift < -82) c = tint(c, 0x337bac, 79);
        } else if (base > 0) {
            int vein = field(x, y, 4, 32);
            c = tint(0x14437d, 0x47c4d6, base * 210 / (base - edge + 1));
            if (vein > 45) c = tint(c, 0x9ed5e0, 104);
            if (vein < -41) c = tint(c, 0x102e60, 88);
        } else {
            int swell = field(x + y, y, 64, 32);
            int foam = field(x + (y & 3), y, 8, 2);
            c = tint(0x071d4e, 0x0a5988, 128 + swell);
            if (base > -14) c = tint(c, 0x138fae, (base + 14) * 13);
            if (shadow[x < 5 ? 0 : x - 5].edge > 0) c = tint(c, 0x051742, 137);
            if (base > -4 && foam > 14) c = 0x6cbacd;
            else if (base > -32 && field(x + y, y, 8, 8) > 91)
                c = foam > 12 ? 0x8fbcd4 : 0x588eaf;
            else if (foam > 60) c = tint(c, 0x89cbe1, foam - 29);
            else if (foam < -62) c = tint(c, 0x071640, 59);
        }
        row[x] = c;
    }
}

static void observatory(int x, int y)
{
    /* Raised orange prefab modules, covered catwalk and a radar dome. */
    rect(x - 16, y - 9, 47, 31, 0x44749b);
    rect(x - 19, y - 12, 43, 29, 0x324867);
    rim(x - 18, y - 11, 41, 26, 0x7796ab);
    for (int k = 0; k < 3; ++k) {
        int a = x - 15 + k * 13;
        rect(a, y - 9, 11, 20, 0x1d3659);
        rect(a, y - 10, 10, 16, 0xac4936);
        rect(a, y - 10, 5, 16, 0xd57346);
        rect(a, y - 10, 10, 2, 0xe4bc98);
        for (int b = -6; b < 6; b += 5) rect(a, y + b, 10, 1, 0x7a4344);
        rect(a + 2, y + 7, 6, 1, 0xd9af6a);
    }
    rect(x - 29, y - 4, 14, 7, 0x264564);
    rect(x - 29, y - 4, 14, 3, 0x7699ad);
    disk(x - 26, y - 4, 12, 0x263d61);
    disk(x - 26, y - 9, 11, 0x627c9e);
    disk(x - 28, y - 11, 8, 0xa6c3cf);
    disk(x - 30, y - 13, 5, 0xdee2d8);
    for (int i = 0; i < 4; ++i)
        line(x - 35 + i * 4, y - 14, x - 30 + i * 4, y - 4, 0x7d99b0);
    line(x + 25, y, x + 43, y + 12, 0x4b82a2);
    for (int s = -1; s <= 1; s += 2)
        line(x + 26 + s * 4, y, x + 26, y - 30, 0x25415e);
    for (int i = 0; i < 5; ++i) rect(x + 22, y - 28 + i * 5, 9, 1, 0x416886);
    rect(x + 26, y - 30, 7, 4, 0xe26d46);
    if (x > WIDTH / 2) {
        for (int k = 0; k < 3; ++k) {
            rect(x - 25 + k * 9, y + 17, 8, 6, 0x243854);
            rect(x - 26 + k * 9, y + 15, 7, 5, k == 1 ? 0x607997 : 0xbd613d);
        }
    } else {
        line(x + 24, y + 8, x + 39, y + 20, 0x4a7a9b);
        line(x + 24, y + 11, x + 38, y + 22, 0x4a7a9b);
        rect(x + 36, y + 15, 8, 11, 0x1d3659);
        rect(x + 35, y + 14, 8, 9, 0x596b84);
        rect(x + 36, y + 16, 6, 4, 0xd9883d);
    }
}

static void expedition(unsigned scroll, unsigned tick)
{
    glints(scroll, tick, 0x72bbdb);
    for (int y = (int)((scroll + 114) & 127) - 114; y < HEIGHT + 10; y += 128) {
        unsigned base = y - scroll;
        if (base & 128) continue;
        Floe f = floe((base & 256) ? 4 : 0, base);
        observatory(f.x, y + f.y - 10);
    }
    /* Slanting spindrift, at two heights above the sheet. */
    for (unsigned layer = 0; layer < 2; ++layer) {
        unsigned drift = tick * (layer + 3);
        for (int y = (int)((drift + 34) & 31) - 34; y < HEIGHT; y += 32) {
            for (int i = 0; i < 9; ++i) {
                unsigned n = noise(i + 37 * layer, y - drift);
                int x = (int)((n + tick * (layer + 1)) & 1023);
                int b = y + (int)((n >> 12) & 31);
                fade(x, b, 2 + layer, 1, 0xd5eafa, 74 + layer * 39);
                if (layer) fade(x + 2, b + 1, 2, 1, 0xd5eafa, 79);
            }
        }
    }
}

/* Neon Delta. The floodwall follows the river. Lights on the opposite
 * bank break into long reflected columns in the shipping channel. */
static int canal(unsigned y)
{
    return WIDTH / 2 + field(341, y, 128, 256) / 2;
}

static void delta(Ink *row, unsigned y)
{
    int axis = canal(y), width = 102 + field(101, y, 64, 128) / 4;
    int ripple = sample(42, y) / 27;
    for (int x = 0; x < WIDTH; ++x) {
        int d = magnitude(x - axis) - width;
        Ink c;
        if (d < 0) {
            int k = field(x + 43 + ripple, y, 16, 128);
            int chop = field(x, y, 8, 2);
            Ink neon = k < 0 ? 0xce3898 : 0x139ec3;
            int light = (magnitude(k) * (145 + chop) / 128) * (165 + d) / 115;
            c = tint(0x0c1641, neon, light > 230 ? 230 : light);
            if (chop > 68) c = tint(c, 0x6587bc, 29 + chop / 4);
            if (d > -17) c = tint(c, 0x6646a1, (d + 17) * 6);
        } else if (d < 15) {
            c = d < 3 ? 0x323967 : d == 3 ? 0x4483a1 : d == 6 ? 0x393564 : 0x111537;
            if (d < 2 && (y & 15) < 4) c = 0x579dbc;
        } else {
            /* Small city blocks, alleys and rooftop signs far below. */
            unsigned a = x & 31, b = y & 31, n = noise(x >> 5, y >> 5);
            if (a < 5 || b < 5) c = a == 2 || b == 2 ? 0x37305d : 0x11112b;
            else if (a > 26 || b > 25) c = (a + b + n) & 4 ? 0x101535 : 0x353472;
            else {
                c = n & 1 ? 0x292c5a : 0x222048;
                if (a == 6 || b == 6) c = n & 2 ? 0x335681 : 0x553977;
                if (n & 8) {
                    if (a > 11 && a < 21 && b > 9 && b < 18) c = 0x121836;
                } else if (a > 9 && a < 24 && (b & 3) == 1) c = 0x18153a;
                if ((n & 16) && a < 10 && b > 9 && b < 22) c = 0x743876;
            }
        }
        row[x] = c;
    }
}

static void flyway(int y, int slope, unsigned tick)
{
    static const Ink lanes[] = { 0x815189, 0x392251, 0x503057, 0x1b1e41, 0x1f2040,
        0x1f2040, 0x1f2040, 0x36355a, 0x1f2040, 0x1f2040, 0x1f2040, 0x1b1e41,
        0x403667, 0x4884a4, 0x25264a, 0x0e1027, 0x0e1027 };
    for (int x = 0; x < WIDTH; ++x) {
        int dx = x - WIDTH / 2;
        int b = y + slope * dx / 7 + dx * dx / 4096;
        if (b < -40 || b >= HEIGHT) continue;
        fade(x, b + 22, 1, 17, 0x05091e, 130);
        if ((x & 63) < 6) rect(x, b + 13, 1, 17, 0x10152f);
        for (int j = 0; j < (int)(sizeof(lanes) / sizeof(*lanes)); ++j)
            dot(x, b + j, lanes[j]);
        if ((x & 15) < 6) dot(x, b + 7, 0x796994);
        if ((x & 31) < 2) rect(x, b + 11, 1, 3, 0x6ccccf);
        for (int s = -1; s <= 1; s += 2) {
            unsigned pos = (s * x - tick * 2) & 127;
            unsigned car = pos < 48 ? pos : pos - 48;
            if (car < 15) {
                Ink c = s < 0 ? 0xf15a8e : 0x61cee2;
                fade(x, b + 7 + s * 3, 1, 2, c, car * 11);
                if (car >= 12) dot(x, b + 7 + s * 3, c);
            }
        }
    }
}

/* Project the upper floors outwards, away from the river. The return
 * wall is the slice of the preceding floors not hidden by the facade. */
static void tower(int x, int y, int s, unsigned n, unsigned tick)
{
    static const Ink signs[] = { 0x42cde0, 0xe25ea3, 0x8089e8, 0xd58c76 };
    Ink trim = signs[(n >> 4) & 3];
    int w = 34 + (int)(n & 15), depth = 24 + (int)((n >> 6) & 15);
    int h = 28 + (int)((n >> 10) & 63);
    if (y < -8 || y - h - depth - 21 >= HEIGHT) return;
    fade(x - w / 2 - s * 9, y - depth + 8, w, depth, 0x070b22, 174);
    int corner = x - s * (w / 2);
    for (int j = 0; j < h + depth; ++j) {
        int b = y - j;
        if ((unsigned)b >= HEIGHT) continue;
        int u = corner + s * (j / 3);
        int back = corner + s * (j < depth ? 0 : (j - depth) / 3);
        int side = magnitude(u - back);
        rect(s > 0 ? back : u, b, side + 1, 1, 0x111337);
        if ((j & 3) == 1 && side > 1)
            rect(s > 0 ? back : u, b, side, 1, (j & 8) ? 0x3d3f75 : 0x242659);
        dot(back, b, 0x41407e);
        if (j >= h) continue;
        int a = s > 0 ? u : u - w + 1;
        Ink glass = tint(0x141837, n & 2 ? 0x383671 : 0x214170, j * 225 / h);
        rect(a, b, w, 1, glass);
        if ((j & 3) == 0) {
            unsigned lights = noise(n, j);
            rect(a, b, w, 1, 0x111534);
            for (int k = 3; k < w - 3; k += 4, lights >>= 2) {
                if (lights & 3) {
                    Ink c = (lights & 3) == 1 ? 0x34477b : (lights & 3) == 2 ? 0x5574a9 : 0xc8869f;
                    rect(a + k, b, 3, 1, c);
                }
            }
        }
        rect(a + w / 2, b, 2, 1, 0x161737);
        if ((n & 1) && j > 6 && j < h - 3) rect(a + 2, b, 2, 1, trim);
        dot(u, b, 0x575191);
        if (j == h - 4 || (!(n & 1) && j == h - 9)) rect(a, b, w, 1, trim);
    }
    int a = x + s * (h / 3) - w / 2, b = y - h - depth;
    rect(a, b, w, depth + 1, 0x151633);
    rim(a, b, w, depth + 1, 0x4d5582);
    rect(a, b, w, 1, trim);
    rect(a + 3, b + 3, w - 6, depth - 6, 0x2c2c59);
    int cx = a + w / 2, cy = b + depth / 2;
    if ((n & 56) == 8) {
        ring(cx, cy, 9, 0x8172a7);
        rect(cx - 4, cy - 5, 2, 11, 0x78689c);
        rect(cx + 3, cy - 5, 2, 11, 0x78689c);
        rect(cx - 3, cy - 1, 6, 2, 0x78689c);
    } else if (n & 8) {
        /* A second setback with a lit crown and a dark service penthouse. */
        rect(a + 7, b + 2, w - 14, depth - 5, 0x141337);
        rect(a + 6, b - 4, w - 14, depth - 7, 0x313663);
        rim(a + 6, b - 4, w - 14, depth - 7, trim);
        rect(a + 10, b, w - 22, depth - 16, 0x171637);
        if (n & 256) {
            for (int k = 0; k < 3; ++k)
                rect(a + 12 + k * 4, b + 2, 2, depth - 21, 0x665885);
        } else {
            rect(cx - 4, b + 2, 8, 6, 0x76436c);
            rect(cx - 2, b + 3, 4, 4, trim);
        }
        glow(cx, b + 5, 19, trim, 50);
    } else {
        rect(a + 6, b + 7, w - 13, 14, 0x0e1230);
        rect(a + 6, b + 4, w - 13, 12, 0x444274);
        for (int k = 8; k < w - 10; k += 4) rect(a + k, b + 6, 2, 8, 0x212048);
        rect(a + 8, b - 14, 2, 22, 0x191535);
        rect(a + 7, b - 15, 3, 2, 0xd36092);
        glow(a + 8, b - 14, 7, 0xf359a4, 46 + wave(tick + n) * 3);
    }
    glow(cx, b + depth + 4, 26, trim, 83);
    if ((n & 5) == 4 && h >= 48) {
        /* Stacked chevrons of a vertical neon billboard. */
        int u = x + s * (h / 3 - w / 2 + 5), v = y - h + 8;
        rect(u - 6, v, 13, 34, 0x171234);
        rim(u - 5, v + 1, 11, 31, trim);
        for (int k = 0; k < 4; ++k) {
            int z = v + 5 + k * 6;
            line(u - 3, z + 3, u, z, trim);
            line(u, z, u + 3, z + 3, trim);
        }
        glow(u, v + 17, 20, trim, 76 + wave(tick / 2 + n));
    }
}

static void ferry(int x, int y)
{
    for (int k = -18; k < 45; ++k) {
        int w = 4 + (k + 18) / 5;
        fade(x - w, y + k, 2, 1, 0x54aacd, 112 - k * 2);
        fade(x + w, y + k, 2, 1, 0x54aacd, 112 - k * 2);
        if (k > 12) fade(x - 2, y + k, 5, 1, 0x7544a2, 128 - k * 2);
    }
    rect(x - 6, y - 16, 13, 36, 0x101024);
    rect(x - 5, y - 18, 11, 32, 0x384976);
    for (int i = 0; i < 4; ++i)
        rect(x - 3, y - 9 + i * 6, 7, 4, i & 1 ? 0x592955 : 0x161c3e);
    rect(x - 5, y - 14, 11, 2, 0x59b5cc);
    rect(x - 5, y + 15, 11, 2, 0xb45299);
    glow(x, y + 17, 14, 0xe44d9b, 74);
}

static void downtown(unsigned scroll, unsigned tick)
{
    glints(scroll, tick, 0x759cd6);
    unsigned traffic = scroll - tick / 2;
    for (int y = (int)((traffic + 200 + 48) & 511) - 48; y < HEIGHT + 19; y += 512)
        ferry(canal(y - scroll) + ((y - traffic) & 512 ? -43 : 43), y);
    for (int y = (int)((scroll + 96 + 112) & 255) - 112; y < HEIGHT + 48; y += 256)
        flyway(y, (y - scroll) & 256 ? 1 : -1, tick);
    for (int y = (int)((scroll + 56) & 127) - 56; y < HEIGHT + 152; y += 128) {
        unsigned base = y - scroll;
        int axis = canal(base);
        for (int s = -1; s <= 1; s += 2) {
            for (int k = 0; k < 4; ++k) {
                unsigned n = noise(17 + s * (k + 1), base);
                int x = axis + s * (132 + 65 * k) + sample(n, base) / 12;
                if (x < -25 || x > WIDTH + 25) continue;
                tower(x, y + (int)((n >> 16) & 47), s, n, tick);
            }
        }
    }
}

/* Rift Caldera. Each basalt terrace has a blue ash crust on top and
 * vertical red seams lit from below. The molten centre carries a raft
 * of cooling slag; narrow seams glow brighter than large open pools. */
static void caldera(Ink *row, unsigned y)
{
    const int16_t *foot = ridge(y, true), *shelf = ridge(y + 13, true);
    const int16_t *rimrock = ridge(y + 41, true);
    for (int x = 0; x < WIDTH; ++x) {
        int g = sample(x, y);
        int slab = field(x + 2 * y, y, 64, 64) + field(x, y, 16, 16) / 2 + g / 8;
        int lip = rimrock[x] + slab / 2 - 73;
        Ink c;
        if (lip > 0) {
            int seam = field(x, y, 32, 32) + field(x + y, y, 8, 8) / 3;
            c = slab < -69 ? 0x171322 : slab < -10 ? 0x211b2c :
                slab < 39 ? 0x302438 : slab < 89 ? 0x3a283c : 0x4b3040;
            if (magnitude(seam) < 5) c = tint(c, 0x0e0a19, 126);
            if (lip < 8) c = tint(c, 0xa34438, 145 - lip * 12);
            if (slab > 75 && magnitude(seam) < 3) c = 0xb0432c;
        } else if (shelf[x] > 42) {
            int veins = field(x, y, 4, 32);
            c = veins < -45 ? 0x180d1b : veins > 61 ? 0x652332 : 0x311223;
            if (lip > -6) c = tint(c, 0xad4033, 104);
        } else if (shelf[x] > 0) {
            int heat = 150 - shelf[x] * 3;
            c = slab > 20 ? 0x4b2330 : slab < -55 ? 0x1f1020 : 0x311628;
            c = tint(c, 0xc23622, heat);
            if (shelf[x] < 3) c = 0xbe4927;
        } else if (foot[x] > 0) {
            int fissure = field(x, y, 4, 16) + g / 4;
            c = tint(0x39111f, 0xe1431d, 188 - fissure / 3 - foot[x] * 90 / (foot[x] - shelf[x]));
        } else {
            int flow = field(x + 13, y, 16, 32) + field(x, y, 4, 8) / 2 + g / 8;
            int crust = magnitude(flow) + (foot[x] < -14 ? 0 : 22);
            c = crust < 12 ? 0xf8953c : crust < 29 ? 0xe96924 : crust < 61 ? 0xcd401e :
                crust < 90 ? 0x9c2922 : crust < 118 ? 0x6f1b23 : 0x381421;
            if (foot[x] > -3) c = tint(c, 0xf87422, 106);
        }
        row[x] = c;
    }
}

static void smelter(int x, int y, unsigned tick)
{
    rect(x - 44, y - 35, 94, 89, 0x130e1e);
    rect(x - 47, y - 41, 94, 87, 0x3a2936);
    rim(x - 45, y - 39, 90, 83, 0x765052);
    for (int k = -3; k <= 3; ++k) {
        int a = x + k * 12;
        rect(a, y - 37, 6, 75, 0x1a1223);
        rect(a, y - 37, 2, 75, 0x865052);
        rect(a + 3, y - 34, 1, 67, 0xb3462c);
    }
    for (int s = -1; s <= 1; s += 2) {
        int a = x + s * 34;
        rect(a - 7, y - 51, 16, 81, 0x1a1422);
        rect(a - 6, y - 51, 6, 79, 0x6a3a42);
        for (int j = -48; j < 25; j += 9) {
            rect(a - 9, y + j, 18, 3, 0x251a29);
            rect(a - 9, y + j, 17, 1, 0x985047);
        }
        disk(a, y - 53, 9, 0x241725);
        ring(a, y - 53, 8, 0xa05443);
        disk(a, y - 53, 5, 0xba321d);
        glow(a, y - 53, 15, 0xee6021, 70 + wave(tick + a) * 3);
    }
    disk(x, y + 6, 29, 0x1c1322);
    disk(x, y, 28, 0x4c3040);
    ring(x, y, 27, 0x93514a);
    disk(x, y, 23, 0x1c1020);
    ring(x, y, 21, 0xbc4426);
    disk(x, y, 17, 0xa42d20);
    disk(x, y + 1, 14, 0xe05a24);
    for (int i = -12; i <= 12; i += 6) {
        rect(x + i, y - 19, 3, 39, 0x3f1820);
        rect(x + i, y - 19, 1, 38, 0x813629);
    }
    glow(x, y, 35, 0xfa6a23, 45 + wave(tick / 2));
}

static void foundry(unsigned scroll, unsigned tick)
{
    for (int y = (int)((scroll + 160 + 64) & 511) - 64; y < HEIGHT + 70; y += 512) {
        unsigned base = y - scroll;
        int axis = vent(base);
        fade(0, y + 8, WIDTH, 34, 0x08091c, 151);
        rect(0, y - 12, WIDTH, 30, 0x1b1321);
        for (int x = 0; x < WIDTH; x += 24) {
            line(x, y - 10, x + 23, y + 14, 0x794248);
            line(x, y + 14, x + 23, y - 10, 0x5d3442);
            rect(x + 4, y - 11, 4, 27, 0x3d2937);
            rect(x + 5, y - 11, 1, 27, 0x7a4546);
        }
        for (int s = -1; s <= 1; s += 2) {
            int b = y + s * 12;
            rect(0, b, WIDTH, 4, 0x392633);
            rect(0, b, WIDTH, 1, 0xa05a48);
            for (int x = 0; x < WIDTH; x += 32) rect(x, b, 7, 2, 0xd36831);
        }
        rect(0, y - 6, WIDTH, 15, 0x171120);
        rect(0, y - 6, WIDTH, 10, 0x54313b);
        rect(0, y - 5, WIDTH, 2, 0x894544);
        rect(0, y - 1, WIDTH, 3, 0x341b27);
        for (int x = 0; x < WIDTH; x += 16) rect(x, y - 7, 3, 13, 0x211726);
        int s = (base & 512) ? 1 : -1;
        smelter(axis + s * 130, y, tick);
        for (int k = -1; k <= 1; ++k) {
            int x = axis - s * 129 + k * 29;
            rect(x - 13, y - 22, 26, 51, 0x211421);
            rect(x - 12, y - 22, 22, 44, 0x5b313b);
            for (int i = -19; i < 21; i += 6) {
                rect(x - 9, y + i, 16, 4, 0x261421);
                rect(x - 9, y + i, 16, 1, 0xb94026);
            }
        }
    }
    /* Cinders peel away from the flow and drift across the near bank. */
    unsigned rise = tick / 2;
    for (int y = (int)((rise + 40) & 31) - 40; y < HEIGHT + 7; y += 32) {
        int axis = vent(y - scroll);
        for (int j = 0; j < 6; ++j) {
            unsigned n = noise(j, y - rise);
            int x = axis + sample(n, j) * (j + 1) / 3 + wave(tick / 2 + n);
            int b = y + (int)((n >> 11) & 31);
            int heat = wave(tick + n);
            fade(x, b, 1, 4, 0xf1682d, 46 + heat * 5);
            if (heat > 18) {
                fade(x, b, 1, 2, 0xffb04a, (heat - 18) * 12);
                glow(x, b, 8, 0xf44d1e, (heat - 18) * 7);
            }
        }
    }
}

/* Distant orbit. A narrow luminous limb separates the sunward bands of
 * the planet from the nebula. Both scroll behind the nearer star layers. */
static void orbit(Ink *row, unsigned y)
{
    int dy = (int)((y + 256) & 1023) - 467;
    bool blue = !((y + 256) & 1024);
    int cx = blue ? FIELD_W - 18 : 18;
    Ink nebula = tint(0x294577, 0x553874, 128 + field(11, y, 64, 256));
    for (int x = 0; x < FIELD_W; ++x) {
        int dx = x - cx, g = sample(x, y);
        int z = (330 * 330 - dx * dx - dy * dy) / 660;
        Ink c;
        if (z < -5) {
            int gas = field(x * 2 + y, y, 256, 64) + field(x, y, 32, 32) / 2
                    + field(x, y, 8, 8) / 4 + g / 10;
            if (gas < 0) gas = -gas;
            c = tint(0x060c26, nebula, gas);
            if ((noise(x + 77, y) & 255) == 0) c = g < 32 ? 0x3d5688 : 0x6879a3;
            if (z > -32) c = tint(c, blue ? 0x317fb1 : 0xa35b86, (32 + z) * 5);
        } else if (z < 0) c = blue ? 0x397fba : 0xac668c;
        else if (z < 2) c = blue ? 0x8bc3d2 : 0xe9ad8a;
        else {
            int knot = field(x, y, 64, 64) / 5 + field(x, y, 16, 16) / 12;
            unsigned latitude = y + dx / 4 + dy * dy / 2048 + knot;
            int cloud = field(x, latitude, 64, 16) + field(x, latitude, 16, 4) / 2 + g / 8;
            c = blue ? (cloud > 65 ? 0x749ab2 : cloud > 21 ? 0x467ca2 : 0x28558d)
                     : (cloud > 65 ? 0xbf7c84 : cloud > 21 ? 0x985480 : 0x783a68);
            int night = z * 2 + dy / 4;
            c = tint(c, 0x10183b, night < 0 ? 0 : night > 238 ? 238 : night);
        }
        /* A tilted equatorial ring passes behind the northern limb,
         * casting a second, displaced band onto the atmosphere. */
        int v = dy * 3 + (blue ? dx : -dx);
        int belt = (dx * dx + v * v - 365 * 365) / 800;
        if (belt >= 0 && belt < 99 && (v > 0 || z < -1)) {
            int grain = sample(109, belt);
            Ink dust = blue ? 0x92a3c1 : 0xd79887;
            int alpha = 117 + grain / 2 + g / 7;
            if (belt < 14 || belt > 83) alpha /= 2;
            if ((belt > 57 && belt < 65) || belt == 24) alpha /= 6;
            if (belt == 16 || belt == 55 || belt == 66) alpha = 205;
            c = tint(c, dust, alpha);
        } else if (z > 0 && v > 0 && belt >= 99 && belt < 176)
            c = tint(c, 0x0b1336, 91);

        int mx = x - (blue ? 124 : WIDTH - 124), my = dy + 80;
        int moon = 50 * 50 - mx * mx - my * my;
        if (moon > 0) {
            int rock = field(x, y, 16, 16) + field(x, y, 4, 4) / 2;
            int light = (blue ? mx : -mx) * 3 - my * 2 + rock / 3;
            c = tint(0x161937, blue ? 0x90adc4 : 0xc48781,
                     light < -49 ? 8 : light > 170 ? 230 : light + 57);
            if (moon < 115 && light > 0) c = tint(c, 0xdecab2, 123);
        }
        row[x] = c;
    }
}

static void girder(int x, int y, int width)
{
    rect(x, y, width, 3, 0x465573);
    rect(x, y + 14, width, 4, 0x212845);
    for (int i = 0; i < width; i += 12) {
        line(x + i, y + 2, x + i + 11, y + 14, 0x53617b);
        line(x + i, y + 14, x + i + 11, y + 2, 0x344363);
    }
    rect(x, y, width, 1, 0x74879b);
}

static void solar(int x, int y)
{
    rect(x, y, 68, 37, 0x141d3f);
    rim(x, y, 68, 37, 0x586487);
    for (int j = 0; j < 3; ++j) {
        for (int i = 0; i < 6; ++i) {
            int u = x + 2 + 11 * i, v = y + 2 + 11 * j;
            rect(u, v, 9, 10, 0x2f427e);
            rect(u, v, 9, 1, 0x4961a1);
            rect(u, v + 5, 9, 1, 0x242e63);
            rect(u + 5, v, 1, 10, 0x414c88);
        }
    }
}

static void dock(int x, int y, unsigned seed)
{
    for (int s = -1; s <= 1; s += 2) {
        girder(x - 84, y + s * 52 - 8, 168);
        if (seed & 1) {
            solar(x - 91, y + s * 52 - 18);
            solar(x + 24, y + s * 52 - 18);
        } else {
            int b = y + s * 52;
            rect(x - 79, b - 6, 158, 13, 0x303952);
            for (int i = -72; i <= 72; i += 24) {
                rect(x + i - 8, b - 10, 16, 22, 0x1d2944);
                rect(x + i - 8, b - 10, 13, 17, 0x576682);
                rect(x + i - 8, b - 10, 13, 2, 0x77849b);
                rect(x + i - 6, b, 8, 5, 0x353656);
                rect(x + i - 6, b - 7, 3, 4, 0xa26545);
            }
        }
    }
    rect(x - 9, y - 106, 19, 213, 0x293451);
    rect(x - 8, y - 106, 5, 213, 0x657688);
    for (int i = -3; i <= 3; ++i) {
        int b = y + i * 26;
        rect(x - 16, b - 12, 32, 24, 0x151e37);
        rect(x - 16, b - 12, 28, 22, 0x45506b);
        rect(x - 13, b - 12, 7, 22, 0x697993);
        rect(x - 10, b - 10, 18, 3, 0x272e4b);
        rect(x, b - 4, 9, 12, 0x20233e);
        for (int k = 0; k < 3; ++k) rect(x + k * 3, b - 2, 1, 7, 0x485270);
        rect(x - 12, b + 5, 3, 2, 0x70abb8);
    }
    if (seed & 2) {
        disk(x, y, 34, 0x18213f);
        disk(x, y, 30, 0x495777);
        ring(x, y, 29, 0x79859c);
        disk(x, y, 23, 0x263654);
        for (int k = -1; k <= 1; ++k) {
            rect(x + k * 16 - 3, y - 17, 6, 34, 0x141836);
            rect(x - 17, y + k * 16 - 3, 34, 6, 0x141836);
        }
        disk(x, y, 13, 0x65708a);
        disk(x, y, 10, 0x283653);
        ring(x, y, 7, 0x4876a0);
        disk(x, y, 4, 0x6ea1ac);
    }
}

static void habitat(int x, int y)
{
    static const int anchors[][2] = {
        { 0, -68 }, { 48, -48 }, { 68, 0 }, { 48, 48 },
        { 0, 68 }, { -48, 48 }, { -68, 0 }, { -48, -48 }
    };
    for (int i = 0; i < 8; ++i) {
        int u = anchors[i][0], v = anchors[i][1];
        for (int j = -4; j <= 4; ++j) {
            int p = v * j / 68, q = -u * j / 68;
            line(x + p, y + q, x + u + p, y + v + q, j < 0 ? 0x4b5977 : 0x262c49);
        }
    }
    for (int r = 56; r <= 80; ++r) {
        Ink c = r < 60 ? 0x171f39 : r < 64 ? 0x384467 : r < 67 ? 0x171c36 :
                r < 74 ? 0x4f5b79 : r < 77 ? 0x717d91 : 0x2c3956;
        ring(x, y, r, c);
    }
    ring(x, y, 65, 0x4890ac);
    for (int i = 0; i < 8; ++i) {
        int u = x + anchors[i][0], v = y + anchors[i][1];
        rect(u - 11, v - 11, 24, 26, 0x18223f);
        rect(u - 11, v - 11, 21, 21, 0x526180);
        rect(u - 11, v - 11, 21, 3, 0x778399);
        rect(u - 9, v - 6, 8, 13, 0x28304d);
        for (int j = -4; j <= 4; j += 4) rect(u - 8, v + j, 6, 1, 0x636e84);
        rect(u + 3, v - 6, 4, 6, 0xb47750);
    }
    disk(x, y, 19, 0x263250);
    disk(x - 2, y - 2, 15, 0x606f89);
    disk(x, y, 10, 0x1b223b);
    ring(x, y, 8, 0x7498a6);
}

static void shipyard(unsigned tick)
{
    for (int i = 0; i < 2; ++i) {
        unsigned scroll = tick * (i + 1);
        for (int y = (int)((scroll + 35) & 31) - 35; y < FIELD_H + 3; y += 32) {
            for (int j = 0; j < 12; ++j) {
                unsigned n = noise(i * 12 + j, y - scroll);
                int x = (int)(n % FIELD_W);
                int b = y + (int)((n >> 9) & 31);
                Ink c = tint(0x4665a3, 0xc2dbea, wave(tick / 2 + n) * 5);
                rect(x, b, 1, 1 + i, c);
                if ((n & 127) == 1) sparkle(x, b, 2, c);
            }
        }
    }
    unsigned scroll = tick * 2;
    for (int y = -(int)(-scroll & 511) + 156; y < FIELD_H + 110; y += 512) {
        unsigned n = noise(711, y - scroll);
        int x = ((y - scroll) & 512 ? FIELD_W - 95 : 95) + sample(213, n) / 3;
        if (((y - scroll) & 1536) == 512) habitat(x - 28, y);
        else dock(x, y, n);
        for (int s = -1; s <= 1; s += 2) {
            int u = x + s * 12, v = y + s * 78;
            rect(u, v, 3, 2, 0xc58464);
            glow(u, v, 9, 0xf7865e, 64 + wave(tick + u) * 3);
        }
        if (n & 4) {
            int b = y + 132;
            girder(-4, b, FIELD_W + 8);
            girder(-4, b + 23, FIELD_W + 8);
            rect(0, b + 15, FIELD_W, 11, 0x1d2a47);
            for (int k = 0; k < FIELD_W; k += 48) {
                rect(k, b + 14, 22, 13, 0x454f67);
                rect(k, b + 14, 22, 2, 0x997146);
            }
        }
    }
}

/* Translucent foreground cels. Cache the billows' coverage, not the final
 * pixels: their shadows and wisps travel faster than the ground beneath. */
enum { CLOUD_W = 136, CLOUD_H = 64 };
static uint8_t clouds[6][CLOUD_H][CLOUD_W];

static void make_clouds(void)
{
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 24; ++j) {
            unsigned n = noise(i, j + 37);
            int cx = 23 + (int)(n % 89), cy = 22 + (int)((n >> 8) % 19);
            int r = 6 + (int)((n >> 16) % 14);
            for (int v = -r; v <= r; ++v) {
                for (int u = -r; u <= r; ++u) {
                    if (u * u + v * v > r * r) continue;
                    uint8_t *p = &clouds[i][cy + v][cx + u];
                    int bright = 2 * u + 3 * v < -r ? 3 : v < r / 2 ? 2 : 1;
                    if (*p < bright) *p = (uint8_t)bright;
                }
            }
        }
    }
}

static void weather(unsigned tick, bool dust)
{
    static bool ready;
    if (!ready) { make_clouds(); ready = true; }
    unsigned scroll = 3 * tick;
    for (int y = -(int)(-scroll & 127) - 128; y < FIELD_H; y += 128) {
        unsigned n = noise(931, y - scroll);
        int x = (int)(n % FIELD_W) - CLOUD_W / 2 + wave(tick / 6 + n) - 16;
        int b = y + 25 + (int)((n >> 16) & 63);
        uint8_t (*mask)[CLOUD_W] = clouds[n % 6];
        for (int v = 0; v < CLOUD_H; v += dust ? 3 : 1) {
            int sy = b + (dust ? v / 3 : v);
            if (sy < -29 || sy >= FIELD_H) continue;
            int sx = x + (dust ? v : 0);
            for (int u = 0; u < CLOUD_W; ++u) {
                int t = mask[v][u];
                if (!t) continue;
                int px = sx + u;
                if (sy + 29 < FIELD_H && (unsigned)(px + 18) < FIELD_W) {
                    Ink *p = &canvas[sy + 29][px + 18];
                    *p = dust ? tint(*p, 0x492639, 30) : tint(*p, 0x0d264e, 44);
                }
                if (sy >= 0 && (unsigned)px < FIELD_W) {
                    Ink *p = &canvas[sy][px];
                    *p = dust ? tint(*p, 0xe6ad68, t * 32) : tint(*p, 0xd4ecf1, 14 + t * 40);
                }
            }
        }
    }
}

void draw_terrain(int stage, unsigned tick)
{
    /* One tag per scanline, so a normal frame only synthesizes the newly
     * exposed rows. A seek or stage change needs no warm-up frames. */
    static Ink strip[512][FIELD_W];
    static unsigned tags[512];
    unsigned scroll = stage == HIGH_ORBIT ? tick / 2 : tick * 2;
    for (int y = 0; y < FIELD_H; ++y) {
        unsigned world = y - scroll, slot = world & 511;
        unsigned tag = (world >> 9) * STAGES + stage + 1;
        Ink *row = strip[slot];
        if (tags[slot] != tag) {
            switch (stage) {
            case AZURE_BAY: ocean(row, world); break;
            case AMBER_SEA: desert(row, world); break;
            case GLACIER_STRAIT: glacier(row, world); break;
            case NEON_DELTA: delta(row, world); break;
            case RIFT_CALDERA: caldera(row, world); break;
            case HIGH_ORBIT: orbit(row, world); break;
            }
            tags[slot] = tag;
        }
        memcpy(canvas[y], row, sizeof(strip[0]));
    }
    switch (stage) {
    case AZURE_BAY: shipping(scroll, tick); weather(tick, false); break;
    case AMBER_SEA: grid(scroll, tick); weather(tick, true); break;
    case GLACIER_STRAIT: expedition(scroll, tick); break;
    case NEON_DELTA: downtown(scroll, tick); break;
    case RIFT_CALDERA: foundry(scroll, tick); break;
    case HIGH_ORBIT: shipyard(tick); break;
    }
}
