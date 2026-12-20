/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SHIBASTRIKE_ART_H
#define SHIBASTRIKE_ART_H

#include "game.h"

enum { WIDTH = FIELD_W, HEIGHT = FIELD_H };
typedef uint32_t Ink; /* 0xRRGGBB, made opaque on presentation */
enum {
    NIGHT = 0x070e24, NAVY = 0x101d3a, STEEL = 0x40577e, ICE = 0xafdafa,
    WHITE = 0xfff7de, GOLD = 0xffcb56, ORANGE = 0xff7836, RED = 0xff3851,
    CYAN = 0x53f5ff, MINT = 0x74ffbc, PINK = 0xff75ba, LILAC = 0xb3a5ff
};
extern Ink canvas[HEIGHT][WIDTH];
static inline Ink tint(Ink a, Ink b, unsigned strength)
{
    unsigned back = 256u - strength;
    return ((((a & 0xff00ffu) * back + (b & 0xff00ffu) * strength) >> 8) & 0xff00ffu)
         | ((((a & 0x00ff00u) * back + (b & 0x00ff00u) * strength) >> 8) & 0x00ff00u);
}
static inline void dot(int x, int y, Ink c)
{
    if ((unsigned)x < WIDTH && (unsigned)y < HEIGHT) canvas[y][x] = c;
}
static inline int magnitude(int a) { return a < 0 ? -a : a; }
static inline int wave(unsigned n) { return magnitude((int)(n % 64) - 32); }
uint32_t noise(unsigned x, unsigned y);
void rect(int x, int y, int w, int h, Ink c);
void rim(int x, int y, int w, int h, Ink c);
void fade(int x, int y, int w, int h, Ink c, unsigned alpha);
void glow(int x, int y, int radius, Ink c, unsigned alpha);
void sparkle(int x, int y, int r, Ink c);
void diamond(int x, int y, int r, Ink c);
void line(int x0, int y0, int x1, int y1, Ink c);
void disk(int x, int y, int radius, Ink c);
void ring(int x, int y, int radius, Ink c);
int text_width(const char *text, int scale);
void text(int x, int y, const char *str, int scale, Ink ink);
void center(int cx, int y, const char *str, int scale, Ink ink);
void label_right(int right, int y, const char *str, int scale, Ink ink);
void present_art(uint32_t *dst);

void draw_terrain(int stage, unsigned tick);
void draw_fighter(const Pilot *pilot, unsigned tick);
void draw_enemy(const Enemy *enemy, unsigned tick);
void draw_boss(const Boss *boss, int stage, unsigned tick);

#endif
