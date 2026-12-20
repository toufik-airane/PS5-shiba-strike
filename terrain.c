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
    for (int i = 0; i < 31; ++i) {
        int w = 2 + i / 4;
        int k = (int)((tick / 3 + 32 - i) & 7);
        fade(x - w, y + i, w * 2 + 1, 1, 0x8edee0, 80 - 2 * i);
        if (k < 6) {
            dot(x - w, y + i, 0x69bfcb);
            dot(x + w, y + i, 0x69bfcb);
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

static void shipping(unsigned scroll, unsigned tick)
{
    for (int y = -(int)(-scroll & 127) - 64; y < FIELD_H + 100; y += 128) {
        unsigned base = y - 64 - scroll;
        Isle a = island(base);
        int s = a.x < FIELD_W / 2 ? 1 : -1;
        int x = a.x;
        if (a.port) port(x + s * (a.radius - 10), y, s);
        else for (int j = -2; j <= 2; ++j)
            palm(x + s * (a.radius / 2 + sample(j, base) / 9), y + 10 * j);
        int lane = x + s * (a.radius + (a.port ? 61 : 40));
        cutter(lane, y - 13 + wave(tick / 5 + base / 32), tick);
        if (a.port) cutter(lane + s * 20, y - 50 + wave(tick / 6), tick);
    }
}

/* Copper gorge. Sample the same eroded contour at several depths to
 * project sandstone ledges, vertical strata and their shadows to the SE. */
static const int16_t *ridge(unsigned y)
{
    static int16_t rows[64][FIELD_W];
    static unsigned key[64];
    unsigned slot = y & 63;
    int16_t *r = rows[slot];
    if (key[slot] == (y >> 6) + 1) return r;
    key[slot] = (y >> 6) + 1;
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
    const int16_t *floor = ridge(y), *bench = ridge(y + 11);
    const int16_t *cap = ridge(y + 26), *shadow = ridge(y - 12);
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

static void grid(unsigned scroll)
{
    for (int y = -(int)(-scroll & 511) + 128; y < FIELD_H + 96; y += 512) {
        unsigned row = y - scroll;
        int x = highway(row), side = x > FIELD_W / 2 ? -1 : 1;
        int site = x + (side > 0 ? 42 : -116);
        if ((row & 1536) == 512) storage(site, y, side);
        else refinery(site, y, side, noise(67, row));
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
        for (int y = -(int)(-scroll & 31); y < FIELD_H; y += 32) {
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
    unsigned scroll = stage == 2 ? tick / 2 : tick * 2;
    for (int y = 0; y < FIELD_H; ++y) {
        unsigned world = y - scroll, slot = world & 511;
        unsigned tag = ((world >> 9) << 2) + stage + 1;
        Ink *row = strip[slot];
        if (tags[slot] != tag) {
            if (stage == 0) ocean(row, world);
            else if (stage == 1) desert(row, world);
            else orbit(row, world);
            tags[slot] = tag;
        }
        memcpy(canvas[y], row, sizeof(strip[0]));
    }
    if (stage == 0) shipping(scroll, tick);
    else if (stage == 1) grid(scroll);
    else shipyard(tick);
    if (stage != 2) weather(tick, stage == 1);
}
