/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "art.h"
#include <string.h>

Ink canvas[HEIGHT][WIDTH];

/* Scenery and particles never advance the simulation RNG. */
uint32_t noise(unsigned x, unsigned y)
{
    uint32_t n = x * 0x9e3779b1u + y * 0x85ebca77u;
    n = (n ^ (n >> 16)) * 0x7feb352du;
    n = (n ^ (n >> 15)) * 0x846ca68bu;
    return n ^ (n >> 16);
}

void rect(int x, int y, int w, int h, Ink c)
{
    int end_x = x + w, end_y = y + h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (end_x > WIDTH) end_x = WIDTH;
    if (end_y > HEIGHT) end_y = HEIGHT;
    for (int j = y; j < end_y; ++j)
        for (int i = x; i < end_x; ++i) canvas[j][i] = c;
}

void rim(int x, int y, int w, int h, Ink c)
{
    rect(x, y, w, 1, c);
    rect(x, y + h - 1, w, 1, c);
    rect(x, y, 1, h, c);
    rect(x + w - 1, y, 1, h, c);
}

void fade(int x, int y, int w, int h, Ink c, unsigned alpha)
{
    int x1 = x + w, y1 = y + h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x1 > WIDTH) x1 = WIDTH;
    if (y1 > HEIGHT) y1 = HEIGHT;
    for (int j = y; j < y1; ++j)
        for (int i = x; i < x1; ++i) canvas[j][i] = tint(canvas[j][i], c, alpha);
}

void glow(int x, int y, int radius, Ink c, unsigned alpha)
{
    int rr = radius * radius;
    for (int dy = -radius; dy <= radius; ++dy) {
        if ((unsigned)(y + dy) >= HEIGHT) continue;
        for (int dx = -radius; dx <= radius; ++dx) {
            int d = rr - dx * dx - dy * dy;
            if (d <= 0 || (unsigned)(x + dx) >= WIDTH) continue;
            unsigned k = (unsigned)(d * 256 / rr);
            Ink *pixel = &canvas[y + dy][x + dx];
            *pixel = tint(*pixel, c, (alpha * k * k) >> 16);
        }
    }
}

void sparkle(int x, int y, int r, Ink c)
{
    rect(x - r, y, r * 2 + 1, 1, c);
    rect(x, y - r - 1, 1, r * 2 + 3, c);
}

void diamond(int x, int y, int r, Ink c)
{
    for (int j = -r; j <= r; ++j) {
        int half = r - magnitude(j);
        rect(x - half, y + j, half * 2 + 1, 1, c);
    }
}

void line(int x0, int y0, int x1, int y1, Ink c)
{
    int dx = magnitude(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -magnitude(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int error = dx + dy;
    for (;;) {
        dot(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int twice = error * 2;
        if (twice >= dy) { error += dy; x0 += sx; }
        if (twice <= dx) { error += dx; y0 += sy; }
    }
}

void disk(int x, int y, int radius, Ink c)
{
    int dx = radius;
    for (int dy = 0; dy <= radius; ++dy) {
        while (dx * dx + dy * dy > radius * radius) --dx;
        rect(x - dx, y + dy, dx * 2 + 1, 1, c);
        if (dy) rect(x - dx, y - dy, dx * 2 + 1, 1, c);
    }
}

void ring(int x, int y, int radius, Ink c)
{
    for (int i = radius, j = 0, d = 1 - radius; i >= j; ++j) {
        dot(x + i, y + j, c); dot(x + i, y - j, c);
        dot(x - i, y + j, c); dot(x - i, y - j, c);
        dot(x + j, y + i, c); dot(x + j, y - i, c);
        dot(x - j, y + i, c); dot(x - j, y - i, c);
        if (d < 0) d += 2 * j + 3;
        else { d += 2 * (j - i) + 5; --i; }
    }
}

/* Five-bit glyph rows. */
static const uint8_t letters[128][7] = {
    ['A']={14,17,17,31,17,17,17}, ['B']={30,17,17,30,17,17,30},
    ['C']={15,16,16,16,16,16,15}, ['D']={30,17,17,17,17,17,30},
    ['E']={31,16,16,30,16,16,31}, ['F']={31,16,16,30,16,16,16},
    ['G']={15,16,16,23,17,17,14}, ['H']={17,17,17,31,17,17,17},
    ['I']={14,4,4,4,4,4,14}, ['J']={7,2,2,2,2,18,12},
    ['K']={17,18,20,24,20,18,17}, ['L']={16,16,16,16,16,16,31},
    ['M']={17,27,21,21,17,17,17}, ['N']={17,25,25,21,19,19,17},
    ['O']={14,17,17,17,17,17,14}, ['P']={30,17,17,30,16,16,16},
    ['Q']={14,17,17,17,21,18,13}, ['R']={30,17,17,30,20,18,17},
    ['S']={15,16,16,14,1,1,30}, ['T']={31,4,4,4,4,4,4},
    ['U']={17,17,17,17,17,17,14}, ['V']={17,17,17,17,17,10,4},
    ['W']={17,17,17,21,21,27,17}, ['X']={17,17,10,4,10,17,17},
    ['Y']={17,17,10,4,4,4,4}, ['Z']={31,1,2,4,8,16,31},
    ['a']={0,0,14,1,15,17,15}, ['b']={16,16,30,17,17,17,30},
    ['c']={0,0,15,16,16,16,15}, ['d']={1,1,15,17,17,17,15},
    ['e']={0,0,14,17,31,16,14}, ['f']={6,9,8,28,8,8,8},
    ['g']={0,15,17,17,15,1,14}, ['h']={16,16,30,17,17,17,17},
    ['i']={8,0,24,8,8,8,28}, ['j']={2,0,6,2,2,18,12},
    ['k']={16,16,18,20,24,20,18}, ['l']={24,8,8,8,8,8,28},
    ['m']={0,0,26,21,21,21,17}, ['n']={0,0,30,17,17,17,17},
    ['o']={0,0,14,17,17,17,14}, ['p']={0,30,17,17,30,16,16},
    ['q']={0,15,17,17,15,1,1}, ['r']={0,0,22,25,16,16,16},
    ['s']={0,0,15,16,14,1,30}, ['t']={8,8,30,8,8,9,6},
    ['u']={0,0,17,17,17,17,15}, ['v']={0,0,17,17,17,10,4},
    ['w']={0,0,17,17,21,21,10}, ['x']={0,0,17,10,4,10,17},
    ['y']={0,17,17,15,1,17,14}, ['z']={0,0,31,2,4,8,31},
    ['0']={14,17,19,21,25,17,14}, ['1']={4,12,4,4,4,4,14},
    ['2']={14,17,1,2,4,8,31}, ['3']={30,1,1,14,1,1,30},
    ['4']={2,6,10,18,31,2,2}, ['5']={31,16,16,30,1,1,30},
    ['6']={14,16,16,30,17,17,14}, ['7']={31,1,2,4,8,8,8},
    ['8']={14,17,17,14,17,17,14}, ['9']={14,17,17,15,1,1,14},
    ['!']={16,16,16,16,16,0,16}, ['?']={14,17,1,2,4,0,4},
    ['.']={0,0,0,0,0,0,16}, [',']={0,0,0,0,0,8,16},
    [':']={0,0,16,0,0,16,0}, [';']={0,0,8,0,0,8,16},
    ['-']={0,0,0,31,0,0,0}, ['+']={0,4,4,31,4,4,0},
    ['/']={1,1,2,4,8,16,16}, ['\'']={16,16,0,0,0,0,0},
    ['(']={8,16,16,16,16,16,8}, [')']={16,8,8,8,8,8,16},
    ['>']={0,16,8,4,8,16,0}, ['<']={0,4,8,16,8,4,0},
    ['%']={25,25,2,4,8,19,19}, ['&']={12,18,20,8,21,18,13},
    ['#']={10,31,10,10,10,31,10}, ['=']={0,0,31,0,31,0,0}
};

static int advance(unsigned char c)
{
    switch (c) {
    case '!': case '.': case ':': case '\'': return 2;
    case ',': case ';': case '(': case ')': return 3;
    case 'i': case 'l': case ' ': case '<': case '>': return 4;
    case 't': case 'f': case 'k': return 5;
    default: return 6;
    }
}

int text_width(const char *str, int scale)
{
    int width = 0;
    while (*str) width += advance((unsigned char)*str++);
    return width ? (width - 1) * scale : 0;
}

void text(int x, int y, const char *str, int scale, Ink ink)
{
    while (*str) {
        unsigned char c = (unsigned char)*str++;
        const uint8_t *glyph = letters[c < 128 ? c : '?'];
        for (int j = 0; j < 7; ++j) {
            int row = glyph[j];
            for (int i = 0; row; ++i, row >>= 1) {
                if (row & 1) rect(x + (4 - i) * scale, y + j * scale, scale, scale, ink);
            }
        }
        x += advance(c) * scale;
    }
}

void center(int cx, int y, const char *str, int scale, Ink ink)
{
    text(cx - text_width(str, scale) / 2, y, str, scale, ink);
}

void label_right(int right, int y, const char *str, int scale, Ink ink)
{
    text(right - text_width(str, scale), y, str, scale, ink);
}

void present_art(uint32_t *dst)
{
    for (int y = 0; y < HEIGHT; ++y) {
        for (int x = 0; x < WIDTH; ++x) {
            Ink color = 0xff000000u | canvas[y][x];
            dst[x * 3] = dst[x * 3 + 1] = dst[x * 3 + 2] = color;
        }
        memcpy(dst + WIDTH * 3, dst, WIDTH * 3 * sizeof(*dst));
        memcpy(dst + WIDTH * 6, dst, WIDTH * 3 * sizeof(*dst));
        dst += WIDTH * 9;
    }
}
