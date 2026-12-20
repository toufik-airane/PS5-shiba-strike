/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "art.h"

/* Small airframes are hand-pixelled from the spine outwards. The banking
 * pose instead runs from the raised wingtip to the lowered one. */
static const Ink paint[128] = {
    ['#'] = NIGHT, ['-'] = NAVY, ['+'] = STEEL, ['='] = ICE, ['W'] = WHITE,
    ['G'] = GOLD, ['O'] = ORANGE, ['R'] = RED, ['r'] = 0xb81d42, ['m'] = 0x601c3e,
    ['C'] = CYAN, ['B'] = 0x1487df, ['P'] = PINK, ['L'] = LILAC,
    ['V'] = 0x9752c9, ['v'] = 0x4d2c8c, ['h'] = 0x98432a, ['H'] = 0xe99422,
    ['Y'] = MINT, ['T'] = 0x22bf8c, ['t'] = 0x106361
};

static const char *const fighter[] = {
    "#",
    "W#",
    "W#",
    "W=#",
    "W=#",
    "WW#",
    "WW+#",
    "W==#",
    "-#W#",
    "CB#W#",
    "WC#W#",
    "WC#W+#",
    "CC#WW#",
    "CB#W=W#",
    "BB#W=WW#",
    "-#WW=+WW#   #",
    "WW=W+-=WW#  W#",
    "W=W=---=WW##WO#",
    "WWW-++--=WW##R#",
    "=W=+WW+==WWW#R#",
    "WW#WWW=+=WWWRR#",
    "W=#+WW#==WORRr#",
    "=#W=WW#=WORRr##",
    "+#W=W=O#ORr###",
    "-#=+WOR#r##",
    "##=+WOR##",
    " #---Rr#",
    " #+==+r#",
    " #####r#",
    "      ##"
};

static const char *const banking[] = {
    "              #",
    "             #W#",
    "             #W#",
    "            #WW#",
    "            #W=#",
    "            #WW=#",
    "           #WWW=#",
    "           #W--=#",
    "           #WCB+#",
    "          #WWWC+#",
    "          #W#WC+#",
    "         #WW#CC+#",
    "        #WW=#CB+#",
    " #     #WW==#BB+=#",
    "#W#   #WW=-W#-+W=#",
    "#O#  #WW=-=WW=W+=+#",
    "#R# #WW=+-=WW=W--+#",
    "#R##WW=--+=WW=W++=+#",
    "#RWWW==-WW#=W=+W=+=# #",
    "#rRWW=+WWW#=W=+WW==##R#",
    "#mORRWWW=W#W=++WW=+ORr#",
    " ##rROGW=W#W=+#W=+ORr#",
    "   ##RO==W#=++#=+ORr#",
    "     #O==+#==+#=ORr#",
    "     #R=++#-++#=Rr#",
    "     #R=++#-#=+=R#",
    "     #r---###+=-r#",
    "     #r+==+# #=++#",
    "     #r####  #####",
    "     ##"
};

static const char *const dart[] = {
    "##      #",
    "++#    #R#",
    "--##   #r#",
    "ROGR###Or#",
    "RRRRrROrr#",
    "--rRRRGrr#",
    "CG#Rr-rrm#",
    "WC#ORrmm#",
    "BB#RRrm#",
    "--RRrr#",
    "GOrRm#",
    "ORrm#",
    "Rrm#",
    "Rr#",
    "r#",
    "#"
};

static const char *const sweeper[] = {
    "     ###",
    "    #+=+#",
    "    #---#",
    "  ###LvV#",
    "##VVVVPV##",
    "PLvVvVPVLL#",
    "LVv-vVLVvVL#",
    "--v=-VLV-vVL#",
    "CG#VVPLv-GvV#",
    "WC#vVv-vOGvV#",
    "BB#VL# vGvVP#",
    "vvVVL# #vvVP#",
    "PLVv#   #vPV#",
    "LVv#    #VPv#",
    "Gv#      #Pv#",
    "v#       #Vv#",
    "#         #v#",
    "          #v#",
    "          #v#",
    "           #"
};

static const char *const gunship[] = {
    "         ######",
    "   ##   #+====+#",
    "  #Y#   #------#",
    "  #T#   #=++=++#",
    "  #t## ##TTTYTT##",
    "##-tT##YTTtTTYTTt#",
    "+==+tTYTttttTTYTT#",
    "-++-tTTt----tYYTT#",
    "TYTt-TT-++++-tYTt# ##",
    "TTTt-tt------tYTt##Y#",
    "-ttt--t-TTTT-tTTt#YTt#",
    "+=+--tTt----tTTtt#YTt#",
    "---TTtYTTTTTTTttt#TTt#",
    "CCB#YtYt--t---ttt#OGh#",
    "WWC#TtT-+=-+++-tt#OGh#",
    "CCB#Ttt+--+===+-t#TTt#",
    "BB#TT--#YTYTTTY+t#Ttt#",
    "--TtT=+#TTtOGtTt-#ttt#",
    "YYTtT-+#YtOrrOtYt#-t#",
    "TTTtt--#TtRmmRtTt#-#",
    "-ttt-+=#TttRRttTt##",
    "-++--tt#tTttttTt-#",
    "TTTTYTt#-TTTTTt--#",
    "OGhTYTt-#--++--##",
    "GGhTtt# #++==++#",
    "ttttt#  #--++--#",
    "YTTt#   #=+##=+#",
    "TTt#    #=+##=+#",
    "tt#     #++##++#",
    "-#      #--##--#",
    "#       #++##++#",
    "        #RR##RR#",
    "        #--##--#",
    "         ##  ##"
};

static const char *const carrier[] = {
    "         #####",
    "  ####  #+===+#",
    " #GGGH# #-----#",
    "##HHHh##HGGGGHh#",
    "GWh-hhHGGH++hGWh#",
    "GGh-++-hGh--hGGh#",
    "Hhh-++-hHh--hHhh#",
    "--hh--hHhh--hHhh#",
    "HHGGGGHhh---hGGh#",
    "------hHHh++hGGh#",
    "RRRRRr-hHh--hHHh#",
    "WWRRRr-GHh++hGWh#",
    "WWRRRr-GHh--hGGh#",
    "WWWWRr-GHh++hHHh#",
    "WWWWRr-GHh--hOOm#",
    "WWRRRr-Hhh--hOOm#",
    "WWRRRr-hHHhhhGGh#",
    "rrrrrm-hhHHhhHHh#",
    "------hHHh##hhh#",
    "WGGGGGHhh#  ###",
    "HHhhhhhH#",
    "-CCB#GH#",
    "-BB#Hh#",
    "HHhhh#",
    "#####"
};

static const char *const interceptor[] = {
    "###   #",
    "-++#  #P#",
    "---#  #R#",
    "Lvv## #Rr#",
    "VVvPR#ROr#",
    "vmvPRrGrr#",
    "--vVRrGrr##",
    "Yt#VOrRrm+##",
    "WY#vrrrm+--#",
    "Tt#RVvmm-GG#",
    "VvVRPvvrOGh#",
    "Prvrrm#Rrhh#",
    "RrvVm# #rrm#",
    "vVvr#  #Rrm#",
    "Vvr#    #Rm#",
    "vr#     #Rm#",
    "r#      #rm#",
    "#       #rm#",
    "         #r#",
    "         #r#",
    "         #r#",
    "          #"
};

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))
#define SPRITE(a) (a), COUNT(a)

static void sprite(int x, int y, const char *const rows[], int height, int bank, bool flash)
{
    for (int j = 0; j < height; ++j) {
        const char *row = rows[j];
        for (int i = 0; row[i]; ++i) {
            if (row[i] == ' ') continue;
            Ink c = paint[(unsigned char)row[i]];
            if (flash && c != NIGHT) c = tint(c, WHITE, 186);
            if (bank) dot(x + bank * (i - 12), y + j, c);
            else {
                dot(x + i, y + j, c);
                if (i) dot(x - i, y + j, c);
            }
        }
    }
}

static void exhaust(int x, int y, int length, unsigned tick)
{
    int h = length + (int)((tick ^ (tick >> 2)) & 3);
    glow(x, y, 7, ORANGE, 112);
    rect(x - 1, y - h, 3, h, RED);
    rect(x - 2, y - 2, 5, 2, ORANGE);
    rect(x, y - h + 1, 1, h, GOLD);
    dot(x, y - 1, WHITE);
}

void draw_fighter(const Pilot *p, unsigned tick)
{
    int x = (int)p->x, y = (int)p->y;
    for (int d = -1; d <= 1; d += 2) {
        int u = x + d * 3;
        int h = 7 + (int)((tick * 3 + (unsigned)d) & 3);
        glow(u, y + 15, 10, 0x18aaff, 134);
        rect(u - 2, y + 12, 5, 4, 0x135bff);
        rect(u - 1, y + 12, 3, h - 1, 0x139fff);
        rect(u, y + 14, 1, h, CYAN);
        rect(u - 1, y + 12, 3, 4, CYAN);
        rect(u, y + 12, 1, h - 2, WHITE);
    }
    if (p->bank) sprite(x, y - 16, SPRITE(banking), p->bank, false);
    else sprite(x, y - 16, SPRITE(fighter), 0, false);
    if (p->missiles) {
        for (int d = -1; d <= 1; d += 2) {
            int u = x + d * (p->bank ? 8 : 10) - p->bank;
            int v = y + 1 + p->bank * d * 2;
            rect(u - 2, v + 1, 5, 8, NIGHT);
            rect(u - 1, v - 1, 3, 11, NIGHT);
            rect(u - 1, v + 1, 3, 6, STEEL);
            rect(u - 1, v + 2, 2, 5, ICE);
            rect(u - 1, v + 1, 3, 2, RED);
            rect(u, v, 1, 2, GOLD);
            dot(u, v + 8, CYAN);
        }
    }
}

void draw_enemy(const Enemy *e, unsigned tick)
{
    int x = (int)e->x, y = (int)e->y;
    bool hit = e->flash > 0;
    tick += (unsigned)e->age;
    switch (e->kind) {
    case DART:
        exhaust(x, y - 8, 2, tick);
        sprite(x, y - 8, SPRITE(dart), 0, hit);
        break;
    case SWEEPER:
        exhaust(x - 6, y - 10, 3, tick);
        exhaust(x + 6, y - 10, 3, tick);
        sprite(x, y - 10, SPRITE(sweeper), 0, hit);
        break;
    case GUNSHIP:
        exhaust(x - 12, y - 17, 5, tick);
        exhaust(x + 12, y - 17, 5, tick);
        sprite(x, y - 17, SPRITE(gunship), 0, hit);
        for (int d = -1; d <= 1; d += 2)
            rect(x + 12 * d - 1, y + 1, 3, 2, tick & 16 ? GOLD : ORANGE);
        break;
    case CARRIER:
        exhaust(x - 11, y - 12, 3, tick);
        exhaust(x + 11, y - 12, 3, tick);
        sprite(x, y - 12, SPRITE(carrier), 0, hit);
        for (int d = -1; d <= 1; d += 2)
            rect(x + 14 * d - 1, y + 3, 3, 2, tick & 32 ? WHITE : GOLD);
        break;
    case INTERCEPTOR:
        exhaust(x, y - 11, 5, tick);
        sprite(x, y - 11, SPRITE(interceptor), 0, hit);
        break;
    }
}

/* Fortress parts use local coordinates, with x running outboard on either
 * wing. The four enamel shades run from the underside to the specular edge. */
typedef struct { int x, y, d; } Mount;
typedef struct { Ink dark, base, lit, edge; } Metal;
static const Metal iron   = {0x172444, 0x31456a, 0x597098, 0x90afce};
static const Metal silver = {0x4a5592, 0x93a9da, 0xdce8fa, WHITE};
static const Metal ocean  = {0x103766, 0x145986, 0x198eaa, 0x62d5dc};
static const Metal jade   = {0x115070, 0x16888f, 0x38bbb1, 0x95f4d9};
static const Metal rust   = {0x55203a, 0x9d3b36, 0xd95c2c, 0xffab51};
static const Metal brass  = {0x7c392d, 0xcf741f, 0xffbd3e, 0xffed90};
static const Metal violet = {0x312054, 0x543491, 0x9755cf, 0xe29aff};
static const Metal scarlet = {0x791431, 0xe62932, 0xff6723, 0xffdc62};

static Mount at(Mount m, int x, int y)
{
    return (Mount){m.x + m.d * x, m.y + y, m.d};
}

static void strip(Mount m, int x, int y, int w, int h, Ink c)
{
    rect(m.x + (m.d < 0 ? 1 - x - w : x), m.y + y, w, h, c);
}

static void stroke(Mount m, int x, int y, int u, int v, Ink c)
{
    line(m.x + x * m.d, m.y + y, m.x + u * m.d, m.y + v, c);
}

/* Loft a faceted shell through a series of horizontal ribs. Each rib
 * specifies the inboard edge, highlight ridge and outboard edge. */
typedef struct { int y, lo, ridge, hi; } Rib;

static void shell(Mount m, Metal p, const Rib *r, int n)
{
    int bottom = r[n - 1].y;
    for (int i = 1; i < n; ++i) {
        Rib a = r[i - 1], b = r[i];
        int h = b.y - a.y;
        for (int j = 0; j < h; ++j) {
            int y = a.y + j;
            int l = a.lo + (b.lo - a.lo) * j / h;
            int k = a.ridge + (b.ridge - a.ridge) * j / h;
            int u = a.hi + (b.hi - a.hi) * j / h;
            strip(m, l, y, u - l + 1, 1, p.dark);
            if (y >= bottom - 3) continue;
            if (u > k + 2) strip(m, k, y, u - k - 2, 1, p.base);
            if (k > l) strip(m, l, y, k - l, 1, p.lit);
            if (k > l + 1) strip(m, k - 1, y, 1, 1, p.edge);
        }
        if (a.lo || b.lo) stroke(m, a.lo, a.y, b.lo, b.y, NIGHT);
        stroke(m, a.hi, a.y, b.hi, b.y, NIGHT);
    }
    stroke(m, r[0].lo, r[0].y, r[0].hi, r[0].y, NIGHT);
    stroke(m, r[n-1].lo, bottom, r[n-1].hi, bottom, NIGHT);
}

#define SHELL(m, p, ...) do { \
    static const Rib ribs[] = { __VA_ARGS__ }; \
    shell((m), (p), ribs, COUNT(ribs)); \
} while (0)

static void plate(Mount m, int x, int y, int w, int h, int cut, Metal p)
{
    for (int i = -h; i <= h; ++i) {
        int inset = magnitude(i) - h + cut;
        int a = w - (inset > 0 ? inset : 0);
        strip(m, x - a, y + i, a * 2 + 1, 1, NIGHT);
        if (i == -h || i == h) continue;
        Ink c = i == 1 - h ? p.edge : i < 3 - h ? p.lit : i > h - 3 ? p.dark : p.base;
        strip(m, x - a + 1, y + i, a * 2 - 1, 1, c);
        if (i > 1 - h && i < h - 2) {
            strip(m, x - a + 1, y + i, 2, 1, p.lit);
            strip(m, x + a - 1, y + i, 1, 1, p.dark);
        }
    }
}

static void intake(Mount m, int x, int y, int w, int rows, Ink edge)
{
    strip(m, x - 1, y + 1, w + 2, rows * 3 + 1, edge);
    strip(m, x - 1, y - 1, w + 2, rows * 3 + 2, NIGHT);
    for (int i = 0; i < rows; ++i) {
        strip(m, x, y + 3 * i, w, 1, STEEL);
        strip(m, x, y + 3 * i + 1, w, 1, NAVY);
    }
}

static void caution(Mount m, int x, int y, int bars)
{
    strip(m, x, y, 6 * bars + 4, 6, NIGHT);
    for (int i = 0; i < bars; ++i)
        for (int j = 0; j < 4; ++j)
            strip(m, x + 4 + i * 6 - j, y + j + 1, 3, 1, GOLD);
}

/* One turn in 32 steps, radius 32. */
static Mount orbit(Mount m, unsigned a, int r)
{
    static const int sin32[] = {
        0,6,12,18,23,27,30,31,32,31,30,27,23,18,12,6,
        0,-6,-12,-18,-23,-27,-30,-31,-32,-31,-30,-27,-23,-18,-12,-6
    };
    return at(m, sin32[(a + 8) & 31] * r / 32, sin32[a & 31] * r / 32);
}

static void spokes(Mount m, unsigned angle, int step, int inner, int outer, Ink c)
{
    for (int i = 0; i < 32; i += step) {
        Mount a = orbit(m, angle + i, inner), b = orbit(m, angle + i, outer);
        line(a.x, a.y, b.x, b.y, c);
    }
}

static void turbine(Mount m, Metal p, unsigned tick)
{
    disk(m.x, m.y, 13, NIGHT);
    ring(m.x, m.y, 12, p.lit);
    ring(m.x, m.y, 11, p.dark);
    for (int i = 0; i < 32; i += 4) {
        unsigned a = tick / 2 + i;
        Mount hub = orbit(m, a, 3), tip = orbit(m, a + 3, 10);
        line(hub.x, hub.y, tip.x, tip.y, p.lit);
        tip = orbit(m, a + 2, 9);
        line(hub.x, hub.y, tip.x, tip.y, p.base);
    }
    disk(m.x, m.y, 4, p.dark);
    disk(m.x, m.y, 3, p.lit);
    disk(m.x, m.y, 1, NIGHT);
}

static void drive(Mount m, Metal p, Ink flame, unsigned tick)
{
    int h = 4 + (int)(wave(tick * 4) / 6);
    glow(m.x, m.y - 2, 13, flame, 93);
    for (int i = -6; i <= 6; i += 6) {
        strip(m, i - 2, -h, 5, h, flame);
        strip(m, i - 1, 2 - h, 3, h - 2, WHITE);
    }
    plate(m, 0, 4, 11, 5, 3, iron);
    strip(m, -8, 2, 17, 2, NIGHT);
    for (int i = -6; i <= 6; i += 6) strip(m, i - 1, 2, 3, 1, flame);
    plate(m, 0, 14, 14, 9, 5, p);
    intake(m, -9, 10, 19, 3, p.lit);
}

/* Tidefoil: a turquoise flying drydock with folding manta tips, paired
 * lift fans and a long plunging bow on either side of the reactor. */
static void manta(Mount m, unsigned tick)
{
    Mount pod = at(m, WING_DX, 0);
    SHELL(pod, ocean, {-58,93,99,103}, {-29,35,77,101}, {-18,-74,38,95},
          {-8,-112,24,88}, {9,-104,15,68}, {26,-81,12,44}, {40,-36,3,23}, {47,-15,-4,6});
    SHELL(pod, jade, {-56,94,97,101}, {-32,47,76,95}, {-19,31,66,87},
          {0,22,45,71}, {20,14,24,49}, {34,10,14,24});
    SHELL(pod, silver, {-38,67,75,83}, {-25,46,60,69}, {-15,37,46,58}, {-6,31,33,42});
    stroke(pod, 95,-46, 83,-19, jade.edge);
    stroke(pod, 83,-19, 67,-2, jade.edge);
    strip(pod, 94,-43, 5,2, tick & 8 ? CYAN : WHITE);
    drive(at(pod, -34,-43), jade, CYAN, tick);
    plate(pod, -39,4, 25,19,7, ocean);
    turbine(at(pod, -40,3), jade, tick);
    turbine(at(pod, 43,-2), ocean, tick);
    intake(pod, -54,26, 31,2, jade.lit);
    caution(pod, -12,33, 4);
    SHELL(m, ocean, {-43,139,141,143}, {-23,109,131,145}, {-18,56,109,144},
          {-5,18,89,140}, {14,20,80,128}, {27,30,82,115}, {39,46,68,93}, {42,53,59,72});
    SHELL(m, jade, {-41,140,141,142}, {-16,112,131,141}, {-6,112,126,138},
          {9,119,122,129}, {16,120,121,124});
    stroke(m, 140,-34, 136,-14, ocean.dark);
    stroke(m, 136,-14, 127,-1, ocean.dark);
    stroke(m, 141,-34, 137,-14, ICE);
    strip(m, 137,-23, 4, 2, tick & 8 ? CYAN : WHITE);
    SHELL(m, silver, {-22,120,125,128}, {-16,99,119,126}, {-7,96,110,117},
          {6,100,104,107});
    SHELL(m, ocean, {-31,58,66,78}, {-24,40,63,105}, {-7,15,57,113},
          {17,10,51,94}, {34,19,47,78}, {41,33,40,55});
    drive(at(m, 50,-53), jade, CYAN, tick);
    plate(m, 83,-22, 12,7,3, ocean);
    intake(m, 75,-26, 17,3, jade.edge);
    stroke(m, 103,-12, 89,-12, ICE);
    stroke(m, 89,-12, 83,-6, ICE);
    SHELL(m, jade, {-36,40,56,62}, {-24,27,52,71}, {6,14,46,69},
          {23,22,45,61}, {44,33,43,53}, {58,37,41,46}, {62,39,40,42});
    SHELL(m, silver, {7,55,61,66}, {16,49,56,62}, {32,44,48,56},
          {43,41,43,49}, {51,40,41,44});
    stroke(m, 34,7, 39,31, ocean.dark);
    stroke(m, 39,31, 39,45, ocean.dark);
    for (int i = 0; i < 4; ++i) {
        strip(m, 53 - i, 15 + i * 4, 4, 2, NIGHT);
        strip(m, 53 - i, 15 + i * 4, 3, 1, i == (int)(tick / 5 % 4) ? WHITE : CYAN);
    }
    turbine(at(m, 50,-17), ocean, tick);
    caution(m, 40, 0, 3);
    SHELL(m, ocean, {-59,12,14,17}, {-37,5,18,23}, {-20,0,21,35},
          {8,0,24,37}, {26,0,22,32}, {39,0,12,22});
    strip(m, 14,-52, 2, 12, ICE);
    strip(m, 14,-51, 1, 9, jade.base);
    intake(m, 16,-33, 7,3, jade.lit);
}

/* Smelter: exposed connecting rods, piston knuckles and serrated pincers.
 * The negative spaces between the boiler and claws are intentional. */
static void foundry(Mount m, unsigned tick)
{
    Mount pod = at(m, WING_DX, 0);
    for (int i = -1; i <= 1; i += 2) {
        int y = i * 18;
        plate(pod, -24,y, 79,9,5, iron);
        strip(pod, -74,y-5, 55,10, NIGHT);
        strip(pod, -74,y-4, 55,8, STEEL);
        strip(pod, -74,y-4, 55,3, ICE);
        for (int j = 0; j < 7; ++j) strip(pod, -55+j*4,y-4, 1,8, NAVY);
    }
    drive(at(pod, -9,-61), brass, ORANGE, tick);
    plate(pod, 0,-2, 32,37,11, rust);
    plate(pod, 0,-25, 25,10,4, brass);
    intake(pod, -19,-29, 39,3, brass.lit);
    caution(pod, -14,27, 4);
    SHELL(pod, rust, {-50,47,63,69}, {-37,34,71,85}, {-12,24,68,103},
          {16,43,78,100}, {37,55,75,91}, {54,47,57,74}, {63,38,41,51});
    SHELL(pod, brass, {-36,62,70,79}, {-17,53,77,96}, {7,60,75,99},
          {34,63,70,88}, {51,53,59,73}, {61,42,44,52});
    plate(pod, 62,-1, 23,22,8, iron);
    turbine(at(pod, 62,-1), brass, tick);
    intake(pod, 49,-35, 18,3, rust.edge);
    for (int j = 0; j < 4; ++j) {
        stroke(pod, 84-j*4,21+j*6, 79-j*4,24+j*6, NIGHT);
        stroke(pod, 84-j*4,22+j*6, 79-j*4,25+j*6, GOLD);
    }
    plate(m, 71,-13, 52,12,7, iron);
    plate(m, 65, 12, 38,10,5, iron);
    for (int j = 0; j < 2; ++j) {
        int y = j ? 11 : -16;
        strip(m, 45,y-3, 31,8, NIGHT);
        strip(m, 45,y-2, 31,6, STEEL);
        strip(m, 45,y-2, 31,2, ICE);
        for (int i = 0; i < 4; ++i) strip(m, 54 + i*4,y-2, 1,6, NAVY);
    }
    SHELL(m, rust, {-48,106,115,124}, {-40,95,113,134}, {-28,92,111,142},
          {-6,100,121,145}, {13,115,127,144}, {23,121,127,138});
    SHELL(m, brass, {-34,127,132,135}, {-21,123,135,143},
          {-7,120,136,146}, {4,125,135,146}, {12,129,133,143});
    plate(m, 111,-33, 14,11,5, rust);
    intake(m, 102,-40, 19,4, rust.edge);
    plate(m, 126,-2, 17,16,8, rust);
    turbine(at(m, 126,-2), brass, tick);
    SHELL(m, rust, {9,119,137,141}, {17,115,136,146}, {34,118,132,143},
          {47,111,121,133}, {58,97,103,117}, {63,95,96,102});
    SHELL(m, brass, {15,120,134,142}, {22,117,128,141}, {34,121,130,138},
          {47,112,122,129}, {58,98,103,111}, {60,98,99,102});
    for (int i = 0; i < 3; ++i) {
        int u = 118 - 4*i, v = 31 + 7*i;
        stroke(m, u,v, u-5,v+2, NIGHT);
        stroke(m, u-5,v+2, u,v+5, NIGHT);
        stroke(m, u,v+1, u-3,v+2, ICE);
        stroke(m, u-3,v+2, u,v+3, STEEL);
        stroke(m, 131+i*3,19, 127+i*3,28, NIGHT);
    }
    plate(m, 85,-20, 15,15,5, rust);
    caution(m, 74,-30, 3);
    strip(m, 75,-21, 21,2, NIGHT);
    drive(at(m, 35,-57), brass, ORANGE, tick);
    SHELL(m, rust, {-44,0,36,46}, {-30,0,44,55}, {20,0,43,55},
          {32,0,38,49}, {46,0,28,37});
    plate(m, 44,-11, 15,22,7, brass);
    intake(m, 36,-26, 16,5, brass.edge);
    plate(m, 46, 1, 11,9,4, rust);
    for (int i = 0; i < 4; ++i)
        strip(m, 40+i*4,-4, 2,10, i == (int)(tick / 6 % 4) ? WHITE : GOLD);
    SHELL(m, brass, {14,33,46,54}, {24,31,47,53}, {33,29,42,47},
          {50,26,32,37}, {56,25,26,30});
    stroke(m, 48,19, 44,31, rust.dark);
    stroke(m, 44,31, 31,48, rust.dark);
    strip(m, 37,21, 8,3, NIGHT);
    strip(m, 37,26, 6,3, NIGHT);
}

/* Perihelion: long split porcelain feathers around a gilded orbital crown. */
static void seraph(Mount m, unsigned tick)
{
    Mount pod = at(m, WING_DX, 0);
    SHELL(pod, violet, {-48,-21,-14,-11}, {-26,-60,-6,23}, {-6,-119,15,56},
          {11,-115,25,53}, {30,-66,1,28}, {49,-37,-25,-18});
    for (int i = 0; i < 3; ++i) {
        Mount plume = at(pod, 7 - i * 19, -i * 16);
        SHELL(plume, violet, {-31,93,95,97}, {-9,43,68,88}, {13,5,43,72},
              {35,-5,18,43}, {47,-9,-3,16});
        SHELL(plume, silver, {-30,93,95,96}, {-5,40,66,83}, {13,10,42,65},
              {34,-2,15,39}, {44,-5,0,15});
        stroke(plume, 87,-20, 57,1, violet.base);
        stroke(plume, 57,1, 36,9, violet.base);
        SHELL(plume, brass, {-2,66,70,72}, {18,24,40,55}, {31,4,13,32});
    }
    SHELL(pod, silver, {-39,-32,-28,-24}, {-22,-59,-40,-21}, {0,-69,-43,-17},
          {22,-57,-31,-15}, {48,-37,-32,-21}, {56,-33,-31,-29});
    for (int i = 0; i < 3; ++i) {
        Mount lens = at(pod, -51 + 7*i, -4 + i*11);
        diamond(lens.x, lens.y, 6, violet.dark);
        diamond(lens.x, lens.y, 4, (tick / 8) % 3 == (unsigned)i ? WHITE : PINK);
    }
    SHELL(m, violet, {-58,109,111,113}, {-34,83,99,108}, {-14,55,76,107},
          {0,24,56,111}, {22,14,58,103}, {31,27,46,72});
    SHELL(m, silver, {-62,111,112,113}, {-42,90,105,111}, {-37,76,95,109},
          {-15,65,74,101}, {5,57,61,78}, {12,57,58,63});
    stroke(m, 106,-49, 91,-26, violet.base);
    stroke(m, 91,-26, 80,-20, violet.base);
    SHELL(m, violet, {-47,142,144,145}, {-26,106,130,141}, {-17,89,115,138},
          {4,74,106,128}, {20,85,110,117});
    SHELL(m, silver, {-45,141,142,144}, {-23,110,131,138}, {-16,103,121,132},
          {-4,92,101,116}, {3,87,90,98});
    SHELL(m, brass, {-22,123,130,134}, {-13,109,119,126}, {-2,100,105,110});
    SHELL(m, silver, {-9,138,140,142}, {4,114,131,136}, {18,101,119,130},
          {30,86,109,122}, {39,75,93,107}, {43,69,73,85});
    stroke(m, 135,1, 116,23, violet.dark);
    stroke(m, 116,23, 95,35, violet.dark);
    SHELL(m, violet, {-14,26,44,57}, {-6,20,52,87}, {20,17,44,81},
          {41,17,36,67}, {59,25,29,40});
    SHELL(m, silver, {13,59,66,76}, {36,51,58,70}, {58,43,46,57}, {65,43,44,46});
    SHELL(m, brass, {15,41,52,57}, {32,34,45,53}, {45,31,37,45}, {59,29,30,32});
    SHELL(m, violet, {-65,44,45,46}, {-34,29,49,56}, {-19,21,44,66},
          {5,23,46,65}, {24,24,37,57}, {36,28,31,42});
    SHELL(m, silver, {-64,45,46,47}, {-34,35,49,54}, {-20,28,42,59},
          {-4,31,39,57}, {7,36,38,48});
    SHELL(m, brass, {-31,42,45,48}, {-16,36,45,55}, {-8,40,44,50}, {-3,44,45,46});
    Mount gem = at(m, 45,-16);
    diamond(gem.x, gem.y, 7, violet.dark);
    diamond(gem.x, gem.y, 5, PINK);
    diamond(gem.x, gem.y, 2, WHITE);
    glow(gem.x, gem.y, 12, PINK, (unsigned)wave(tick * 3) * 4);
    for (int i = 0; i < 3; ++i) {
        stroke(m, 48+i*4,14, 42+i*4,25, NIGHT);
        stroke(m, 49+i*4,14, 43+i*4,25, LILAC);
    }
    SHELL(m, violet, {-30,0,8,14}, {-12,0,19,31}, {18,0,25,39}, {45,0,18,25});
}

static void bridge(Mount m, int stage, unsigned tick)
{
    if (stage == 0) {
        plate(m, 0,-26, 15,18,6, ocean);
        plate(m, 0,-36, 10,6,3, jade);
        strip(m, -6,-38, 13,3, NIGHT);
        strip(m, wave(tick) / 3 - 6,-37, 3,1, CYAN);
        intake(m, -8,-27, 17,3, jade.lit);
        plate(m, 0,-12, 29,10,7, ocean);
        plate(m, 0,-12, 23,6,4, iron);
        for (int i = -3; i <= 3; ++i) {
            int v = -13 - magnitude(i);
            strip(m, i*6-2,v, 5,5, NIGHT);
            strip(m, i*6-2,v+1, 5,2, CYAN);
            strip(m, i*6-2,v+3, 5,1, jade.base);
        }
    } else if (stage == 1) {
        plate(m, 0,-32, 24,21,8, rust);
        for (int i = -2; i <= 2; ++i) {
            plate(m, i*8,-42, 4,12,2, iron);
            strip(m, i*8-1,-50, 3,15, NIGHT);
            strip(m, i*8-1,-44 + wave(tick * 2 + (unsigned)i * 10) / 6, 3,4, ORANGE);
        }
        plate(m, 0,-17, 28,15,6, rust);
        caution(m, -20,-27, 6);
        plate(m, 0,-13, 19,6,3, iron);
        strip(m, -15,-16, 31,5, NIGHT);
        strip(m, -14,-15, 29,3, RED);
        strip(m, wave(tick) * 3 / 4 - 14,-15, 5,3, WHITE);
    } else {
        for (int d = -1; d <= 1; d += 2) {
            m.d = d;
            SHELL(m, brass, {-47,24,25,26}, {-29,12,19,22}, {-20,2,12,20},
                  {-10,0,6,12}, {-3,0,1,5});
            SHELL(m, silver, {-33,0,5,8}, {-20,0,11,22}, {-8,0,8,17}, {0,0,4,9});
            for (int i = 0; i < 5; ++i)
                stroke(m, 3,-14+i, 17,-19+i, i == 2 ? PINK : NIGHT);
        }
        m.d = 1;
        diamond(m.x, m.y-25, 9, violet.dark);
        diamond(m.x, m.y-25, 7, GOLD);
        diamond(m.x, m.y-25, 5, violet.base);
        diamond(m.x, m.y-25, 3, PINK);
    }
}

static Metal flashed(Metal p)
{
    return (Metal){tint(p.dark, WHITE, 125), tint(p.base, WHITE, 186),
                   tint(p.lit, WHITE, 214), WHITE};
}

static void wreck(Mount m, unsigned tick)
{
    disk(m.x, m.y, 19, NIGHT);
    ring(m.x, m.y, 18, 0x512a42);
    spokes(m, 0, 2, 14,18, STEEL);
    for (int i = -2; i <= 2; ++i) {
        int y = 12 + (i*i + i*3 + 7) % 6;
        strip(m, 6*i-2,y, 5,9, NIGHT);
        strip(m, 6*i-1,y, 3,7, STEEL);
        strip(m, 6*i-1,y, 1,5, iron.lit);
    }
    for (int i = 0; i < 12; ++i) {
        Mount p = orbit(m, i*5, 11 + (i*7 % 6));
        disk(p.x, p.y, 3, i & 1 ? NAVY : 0x472439);
        rect(p.x-1, p.y-1, 3,2, i & 1 ? STEEL : rust.dark);
        if ((tick / 4 + i) % 5 == 0) dot(p.x, p.y, ORANGE);
    }
    stroke(m, -14,-9, -7,-6, STEEL);
    stroke(m, -7,-6, -4,3, STEEL);
    stroke(m, 15,3, 9,2, rust.base);
    stroke(m, 9,2, 5,7, rust.base);
    strip(m, -6,2, 3,2, tick & 8 ? GOLD : ORANGE);
}

static void cannon(Mount m, Metal trim, bool hit, bool broken, bool cracked, unsigned tick)
{
    plate(m, 0,0, 23,21,9, iron);
    plate(m, 0,0, 21,20,8, trim);
    if (broken) {
        wreck(m, tick);
        return;
    }
    Metal hot = hit ? flashed(scarlet) : scarlet;
    plate(m, 0,0, 19,19,7, hot);
    for (int d = -1; d <= 1; d += 2) {
        plate(m, d*14,0, 5,12,3, hot);
        for (int i = 0; i < 3; ++i)
            strip(m, 14*d-2, i*4-5, 5, 2, NIGHT);
        plate(m, d*5,13, 4,9,2, iron);
        strip(m, d*5-2,12, 5,5, hot.lit);
        strip(m, d*5-2,18, 5,2, NIGHT);
        strip(m, d*5-1,19, 3,1, tick & 8 ? GOLD : ORANGE);
    }
    Mount hub = at(m, 0,-3);
    disk(hub.x, hub.y, 13, NIGHT);
    disk(hub.x, hub.y, 12, hot.dark);
    ring(hub.x, hub.y, 11, hot.edge);
    spokes(hub, tick / 4, 4, 9,12, NIGHT);
    disk(hub.x, hub.y, 9, NIGHT);
    disk(hub.x, hub.y, 7, hot.base);
    disk(hub.x, hub.y, 5, hot.lit);
    disk(hub.x, hub.y, 3 + wave(tick * 3) / 19, GOLD);
    diamond(hub.x, hub.y, 2, WHITE);
    glow(hub.x, hub.y, 13, ORANGE, (unsigned)wave(tick * 3) * 3);
    if (cracked) {
        stroke(m, 18,-11, 10,-8, NIGHT);
        stroke(m, 10,-8, 13,-4, NIGHT);
        stroke(m, 13,-4, 8,1, NIGHT);
        stroke(m, -15,10, -11,4, NIGHT);
        stroke(m, -11,4, -7,6, NIGHT);
    }
}

static void reactor(Mount m, Metal trim, const Boss *b, unsigned tick)
{
    bool sealed = b->wing[0] > 0 || b->wing[1] > 0;
    bool hit = b->flash[2] > 0;
    bool firing = b->beam_timer > 0;
    Metal armor = sealed ? iron : scarlet;
    if (hit) armor = flashed(armor);
    plate(m, 0,0, 30,25,12, trim);
    plate(m, 0,0, 27,24,10, armor);
    for (int d = -1; d <= 1; d += 2) {
        for (int i = -2; i <= 2; ++i) {
            strip(m, d*24-1,i*4-1, 3,3, NIGHT);
            strip(m, d*24-1,i*4, 3,1, sealed ? CYAN : GOLD);
        }
    }
    disk(m.x, m.y, 22, NIGHT);
    ring(m.x, m.y, 21, armor.lit);
    ring(m.x, m.y, 19, armor.base);
    spokes(m, tick / 3, 2, 17,20, armor.edge);
    if (sealed) {
        disk(m.x, m.y, 16, ocean.dark);
        ring(m.x, m.y, 15, CYAN);
        spokes(m, tick / 4, 4, 6,14, ocean.lit);
        disk(m.x, m.y, 9, NAVY);
        diamond(m.x, m.y, 7, CYAN);
        diamond(m.x, m.y, 4, WHITE);
        for (int i = -2; i <= 2; ++i) {
            int a = 13 - i*i;
            strip(m, -a,i*5-2, 2*a+1,2, NIGHT);
            strip(m, -a,i*5-2, 2*a+1,1, iron.lit);
        }
    } else {
        int r = 6 + wave(tick * 3) / 9;
        disk(m.x, m.y, 16, armor.dark);
        ring(m.x, m.y, 15, armor.edge);
        spokes(m, 32 - tick / 2, 4, 9,15, ORANGE);
        disk(m.x, m.y, 12, hit ? WHITE : RED);
        disk(m.x, m.y, 10, ORANGE);
        disk(m.x, m.y, r, GOLD);
        diamond(m.x, m.y, firing ? 11 : r - 2, WHITE);
        glow(m.x, m.y, 20, firing ? WHITE : GOLD, firing ? 180 : 72);
    }
    plate(m, 0,24, 13,4,2, iron);
    strip(m, -10,24, 21,3, NIGHT);
    strip(m, -9,25, 19,1, firing ? WHITE : sealed ? CYAN : ORANGE);
}

void draw_boss(const Boss *b, int stage, unsigned tick)
{
    Mount centerline = { (int)b->x, (int)b->y, 1 };
    Metal trim = stage == 0 ? jade : stage == 1 ? brass : silver;
    if (stage == 2) {
        Mount halo = at(centerline, 0,-37);
        ring(halo.x, halo.y, 30, brass.dark);
        ring(halo.x, halo.y, 29, GOLD);
        ring(halo.x, halo.y, 25, brass.lit);
        spokes(halo, tick / 4, 2, 25,29, WHITE);
    }
    for (int side = 0; side < 2; ++side) {
        Mount wing = centerline;
        wing.d = side ? 1 : -1;
        if (stage == 0) manta(wing, tick);
        else if (stage == 1) foundry(wing, tick);
        else seraph(wing, tick);
        cannon(at(wing, WING_DX, WING_DY), trim, b->flash[side] > 0,
               b->wing[side] <= 0, b->wing[side] <= b->wing_max / 3, tick);
    }
    bridge(centerline, stage, tick);
    reactor(at(centerline, 0,CORE_DY), trim, b, tick);
}
