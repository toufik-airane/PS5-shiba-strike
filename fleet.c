/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "art.h"

/* Small airframes are hand-pixelled from the spine outwards. The banking
 * pose instead runs from the raised wingtip to the lowered one. */
static const Ink paint[128] = {
    ['#'] = NIGHT, ['-'] = NAVY, ['+'] = STEEL, ['='] = ICE, ['W'] = WHITE,
    ['G'] = GOLD, ['O'] = ORANGE, ['R'] = RED, ['r'] = 0xb81d42, ['m'] = 0x601c3e,
    ['C'] = CYAN, ['B'] = 0x1487df, ['P'] = PINK, ['L'] = LILAC,
    ['V'] = 0x9752c9, ['v'] = 0x4d2c8c, ['h'] = 0x98432a, ['H'] = 0xe99422,
    ['Y'] = MINT, ['T'] = 0x22bf8c, ['t'] = 0x106361,
    ['A'] = 0x46caff, ['a'] = 0x2e50b6, ['S'] = 0x472337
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

static const char *const prism[] = {
    "    ###      #",
    "   #=W=#    #C#",
    "   #-+-#    #A#",
    "  ##---##  #WAa#",
    "##CaBAaaC# #=AB#",
    "WAaaaBCCAA##CAa#",
    "Aaa==a-+--#WCAa##",
    "B=WCa#GOG#a=ABaa#",
    "=WCAB#ORr#WBaa=C# #",
    "WCAa-a###aAa=WCAB#C#",
    "CAa-==BAaa-WCAAaB#A#",
    "Ba-#AC=W=a=CAaaB-=B#",
    "--a+=CB=AaAAa--+aCA#",
    "PPm#a=CaBaa-+==+#CA#",
    "WWP#-a=Ba-#--++-#AB#",
    "PPm#aAaa#=#OGGO#ABa#",
    "--a=CAa#WB#hrrh#Aa#",
    "WAaCAB#=CB#----#Ba#",
    "CA-Aa#=CBa#=++=#a#",
    "Ba-a#=CAa#-+--+##",
    "--##WCAa# #B==a#",
    "++#=Caa#  #B--a#",
    "==#CAa#   #=++a#",
    "--#Aa#    #Aaaa#",
    "GG#a#     #C# #",
    "OR##      #A#",
    "--#       #a#",
    "##         #"
};

static const char *const lancer[] = {
    "###      #",
    "OGh#    #O#",
    "---#    #R#",
    "+=+#    #r#",
    "---#   #Oh#",
    "GGOh#  #Rh#",
    "OOhS# #GOR#",
    "rhS-##GOrS#",
    "S-+#GOOrSS##",
    "GOh#RhS-+SGO#",
    "OOhrS-+--hOr#",
    "SSS-+-##hOr#",
    "CG#-#  #OR#",
    "WC#G#  #Rh#",
    "CB#O#   #r#",
    "--hR#   #S#",
    "=+OS#    #",
    "GOh#",
    "WGS#",
    "GOh#",
    "Or#",
    "Or#",
    "G#",
    "O#",
    "R#",
    "#"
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

/* A short specular catch, not a persistent light that could pass for a shot. */
static void glint(int x, int y, unsigned tick)
{
    int r = 4 - magnitude((int)(tick & 127) - 4);
    if (r > 0) sparkle(x, y, r, WHITE);
}

static void exhaust(int x, int y, int length, unsigned tick)
{
    int h = length + (int)((tick ^ (tick >> 2)) & 3);
    glow(x, y, 7, ORANGE, 112);
    rect(x, y - h - 2, 1, h, RED);
    rect(x - 1, y - h, 3, h, ORANGE);
    rect(x - 2, y - 2, 5, 2, GOLD);
    rect(x, y - h, 1, h, GOLD);
    rect(x, y - 2, 1, 2, WHITE);
}

void draw_fighter(const Pilot *p, unsigned tick)
{
    int x = (int)p->x, y = (int)p->y;
    bool boost = p->overdrive > 0;
    Ink jet = boost ? GOLD : CYAN;
    for (int d = -1; d <= 1; d += 2) {
        int u = x + d * 3 - p->bank;
        int h = (boost ? 16 : 7) + (int)((tick * 3 + (unsigned)d) & 3);
        glow(u, y + 16, boost ? 14 : 10, boost ? ORANGE : 0x18aaff, 134);
        rect(u - 2, y + 12, 5, h / 2, boost ? RED : 0x135bff);
        rect(u - 1, y + 12, 3, h, boost ? ORANGE : 0x139fff);
        rect(u, y + 14, 1, h, jet);
        rect(u - 1, y + 12, 3, h / 2, jet);
        rect(u, y + 12, 1, h - 2, WHITE);
        if (boost) {
            int v = y + 4 + p->bank * d * 2;
            int tip = x + d * (p->bank ? 10 : 13) - p->bank;
            rect(tip - 1, v, 3, h / 2, ORANGE);
            rect(tip, v, 1, h, GOLD);
            rect(tip, v, 1, h / 2, WHITE);
        }
    }
    if (p->bank) sprite(x, y - 16, SPRITE(banking), p->bank, false);
    else sprite(x, y - 16, SPRITE(fighter), 0, false);
    glint(x + p->bank, y - 6, tick);
    for (int d = -1; d <= 1; d += 2) {
        int u = x + d * (p->bank ? 8 : 10) - p->bank;
        int v = y + 1 + p->bank * d * 2;
        if (p->power == MAX_POWER || boost) {
            int gun = u - d * 4;
            rect(gun - 1, v - 7, 3, 9, NIGHT);
            rect(gun, v - 6, 1, 5, jet);
            rect(gun - 1, v - 2, 3, 2, boost ? GOLD : STEEL);
            rect(gun, v - 2, 1, 3, WHITE);
            dot(gun, v - 6, WHITE);
        }
        if (!p->missiles) continue;
        bool twin = p->missiles > 1;
        rect(u - 2, v + 1, 5, 8, NIGHT);
        rect(u - 1, v - 1, 3, 11, NIGHT);
        rect(u - 1, v + 1, 3, 6, STEEL);
        rect(u - 1, v + 2, 2, 5, ICE);
        rect(u - 1, v + 1, 3, 2, twin ? GOLD : RED);
        rect(u, v, 1, 2, WHITE);
        dot(u, v + 8, jet);
        if (twin) {
            u += 3 * d;
            rect(u - 1, v - 1, 3, 9, NIGHT);
            rect(u, v, 1, 6, GOLD);
            rect(u, v + 1, 1, 2, RED);
            dot(u, v + 7, jet);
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
        glint(x - 1, y - 3, tick);
        for (int d = -1; d <= 1; d += 2)
            rect(x + 12 * d - 1, y + 1, 3, 2, tick & 16 ? GOLD : ORANGE);
        break;
    case CARRIER:
        exhaust(x - 11, y - 12, 3, tick);
        exhaust(x + 11, y - 12, 3, tick);
        sprite(x, y - 12, SPRITE(carrier), 0, hit);
        glint(x + 13, y - 8, tick);
        for (int d = -1; d <= 1; d += 2)
            rect(x + 14 * d - 1, y + 3, 3, 2, tick & 32 ? WHITE : GOLD);
        break;
    case INTERCEPTOR:
        exhaust(x, y - 11, 5, tick);
        sprite(x, y - 11, SPRITE(interceptor), 0, hit);
        break;
    case PRISM:
        for (int d = -1; d <= 1; d += 2) {
            int u = x + d * 5;
            int h = 3 + wave(tick * 2) / 8;
            rect(u - 1, y - 14 - h, 3, h, 0x328bff);
            rect(u, y - 13 - h, 1, h, CYAN);
        }
        sprite(x, y - 14, SPRITE(prism), 0, hit);
        rect(x - 1, y + 11, 3, 1, hit || (tick & 16) ? WHITE : ORANGE);
        glint(x - 12, y - 12, tick);
        glint(x + 16, y - 5, tick + 34);
        break;
    case LANCER:
        exhaust(x, y - 13, 7, tick);
        sprite(x, y - 13, SPRITE(lancer), 0, hit);
        rect(x, y + 7 + wave(tick * 3) / 8, 1, 2, WHITE);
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
static const Metal cobalt = {0x162162, 0x2849a9, 0x437fe1, 0xa1dcff};
static const Metal frost  = {0x3f55be, 0x45b9fa, 0x8af9ff, 0xf5ffff};
static const Metal orchid = {0x450e56, 0x932574, 0xe24292, 0xffaada};
static const Metal basalt = {0x211324, 0x422938, 0x725263, 0xc79288};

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

static void running_lights(Mount m, int x, int y, int n, Ink light, unsigned tick)
{
    strip(m, x-1,y-1, n*5+1,5, NIGHT);
    int lit = (int)(tick / 5 % n);
    for (int i = 0; i < n; ++i) {
        strip(m, x+i*5,y, 4,2, i == lit ? WHITE : light);
        strip(m, x+i*5,y+2, 4,1, STEEL);
    }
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
    glow(m.x, m.y - 2, 13, flame, 93);
    for (int i = -6; i <= 6; i += 6) {
        int h = 4 + wave(tick * 4 + i * 3) / 6;
        strip(m, i - 2, -h, 5, h, flame);
        strip(m, i, -h-2, 1, 2, flame);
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
    glint(pod.x + pod.d*83, pod.y - 19, tick);
    stroke(pod, 35,16, 52,16, ocean.dark);
    stroke(pod, 52,16, 63,5, ocean.dark);
    stroke(pod, 52,17, 63,6, jade.edge);
    running_lights(pod, 22,20, 4, CYAN, tick);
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
    plate(m, 83,7, 15,8,5, ocean);
    running_lights(m, 72,5, 5, CYAN, tick);
    stroke(m, 73,24, 86,24, ocean.dark);
    stroke(m, 86,24, 109,1, ocean.dark);
    stroke(m, 86,25, 109,2, jade.edge);
    for (int i = 0; i < 3; ++i) {
        stroke(m, 67+i*5,30, 72+i*5,25, ocean.dark);
        stroke(m, 68+i*5,30, 73+i*5,25, jade.lit);
    }
    SHELL(m, jade, {-36,40,56,62}, {-24,27,52,71}, {6,14,46,69},
          {23,22,45,61}, {44,33,43,53}, {58,37,41,46}, {62,39,40,42});
    SHELL(m, silver, {7,55,61,66}, {16,49,56,62}, {32,44,48,56},
          {43,41,43,49}, {51,40,41,44});
    glint(m.x + m.d*48, m.y + 32, tick + 68);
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
    running_lights(pod, 48,25, 4, ORANGE, tick);
    for (int i = -1; i <= 1; i += 2) {
        plate(pod, 91,i*7, 5,6,2, rust);
        strip(pod, 89,i*7-2, 5,5, NIGHT);
        strip(pod, 90,i*7-1, 3,3, iron.lit);
        strip(pod, 90,i*7-1, 3,1, ICE);
    }
    glint(pod.x + pod.d*76, pod.y - 21, tick + 20);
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
    running_lights(m, 76,-17, 4, GOLD, tick + 9);
    plate(m, 92,11, 8,12,4, brass);
    intake(m, 88,4, 9,5, brass.edge);
    glint(m.x + m.d*103, m.y + 55, tick + 79);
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

/* Boreal: a slab-sided polar carrier. The serrated keel is a row of
 * translucent cutters held in place by cobalt & brass locking collars. */
static void cutter(Mount m, unsigned tick)
{
    SHELL(m, cobalt, {-8,-18,-5,18}, {8,-16,1,19}, {20,-11,-2,14},
          {36,-9,-5,2}, {48,-10,-9,-8});
    SHELL(m, frost, {-3,-14,1,16}, {10,-13,8,14}, {27,-10,-3,6}, {46,-10,-9,-8});
    stroke(m, -11,6, -3,26, cobalt.lit);
    stroke(m, -3,26, -9,39, cobalt.lit);
    stroke(m, -10,6, -1,24, WHITE);
    stroke(m, -1,24, 13,10, WHITE);
    stroke(m, -6,16, 8,10, frost.base);
    plate(m, 0,0, 19,7,4, cobalt);
    plate(m, 0,-1, 10,5,3, iron);
    running_lights(m, -7,-2, 3, CYAN, tick);
    glint(m.x - m.d, m.y + 24, tick);
}

static void boreal(Mount m, unsigned tick)
{
    Mount pod = at(m, WING_DX, 0);
    SHELL(pod, cobalt, {-49,32,38,44}, {-28,-26,34,62}, {-5,-59,26,89},
          {16,-58,14,70}, {33,-25,6,36}, {43,-8,-4,5});
    SHELL(pod, frost, {-60,58,59,60}, {-41,33,51,56}, {-15,12,38,49},
          {2,24,31,41}, {12,27,28,32});
    stroke(pod, 52,-49, 49,-32, WHITE);
    stroke(pod, 49,-32, 28,-21, cobalt.lit);
    SHELL(pod, frost, {-30,98,99,100}, {-20,55,72,95}, {-8,29,59,89},
          {21,35,44,66}, {39,41,42,44});
    stroke(pod, 92,-24, 71,-11, WHITE);
    stroke(pod, 71,-11, 54,20, WHITE);
    stroke(pod, 71,-11, 79,2, cobalt.base);
    glint(pod.x + pod.d*71, pod.y - 11, tick + 37);
    drive(at(pod, -9,-55), cobalt, CYAN, tick);
    plate(pod, 0,-25, 25,11,6, cobalt);
    intake(pod, -14,-30, 29,4, frost.lit);
    plate(pod, 29,-5, 14,20,7, iron);
    running_lights(pod, 22,-17, 3, GOLD, tick);
    turbine(at(pod, 30,0), frost, tick);
    cutter(at(pod, 46,9), tick+52);
    plate(pod, 0,10, 31,25,9, cobalt);
    caution(pod, -14,28, 4);

    drive(at(m, 93,-42), cobalt, CYAN, tick);
    drive(at(m, 125,-42), cobalt, CYAN, tick+8);
    plate(m, 110,-1, 68,22,11, iron);
    plate(m, 111,-15, 57,9,7, cobalt);
    running_lights(m, 70,-16, 17, CYAN, tick);
    for (int i = 0; i < 3; ++i) {
        int u = 81 + i * 35;
        plate(m, u,2, 16,8,4, silver);
        intake(m, u-11,-2, 23,3, cobalt.lit);
        cutter(at(m, u, i == 1 ? 18 : 11), tick+18*i);
    }
    SHELL(m, cobalt, {-62,44,46,48}, {-41,22,48,61}, {-21,12,56,72},
          {18,16,39,71}, {40,31,41,53}, {55,35,37,40});
    SHELL(m, frost, {-61,45,46,47}, {-38,36,50,59}, {-18,40,56,66},
          {0,52,60,64}, {16,54,55,58});
    stroke(m, 46,-49, 43,-36, WHITE);
    stroke(m, 43,-36, 58,-15, cobalt.lit);
    stroke(m, 42,-47, 54,-29, cobalt.lit);
    stroke(m, 40,-42, 52,-33, WHITE);
    stroke(m, 52,-33, 58,-34, WHITE);
    plate(m, 43,-7, 17,19,8, cobalt);
    turbine(at(m, 44,-9), frost, tick);
    SHELL(m, frost, {4,35,45,63}, {16,31,53,65}, {37,34,45,54},
          {52,35,40,45}, {65,36,37,38});
    stroke(m, 34,18, 45,37, cobalt.lit);
    stroke(m, 45,37, 38,54, WHITE);
    plate(m, 47,14, 12,6,3, brass);
    running_lights(m, 40,12, 3, CYAN, tick);
    glint(m.x + m.d*45, m.y+37, tick+94);
    SHELL(m, cobalt, {-48,0,10,16}, {-27,0,17,29}, {5,0,24,33}, {38,0,19,23});
}

/* Kraken's arms are overlapping ball joints. The wave travels outwards
 * along each chain; the heavy cannon sockets stay on their fixed mounts. */
typedef struct { int x, y; } Joint;

static void arm(Mount m, const Joint chain[], int n, Metal p, Ink light, unsigned tick)
{
    for (int i = n-1; i >= 0; --i) {
        int r = n-i < 6 ? 5 + n-i : 11;
        Mount a = at(m, chain[i].x, chain[i].y);
        a = orbit(a, tick / 3 - i*2, i < 6 ? i : 6);
        disk(a.x, a.y, r, NIGHT);
        disk(a.x, a.y-1, r-2, p.base);
        disk(a.x, a.y+1, r-4, p.dark);
        strip(a, -2,2-r, 5,2, p.lit);
        strip(a, -1,2-r, 3,1, p.edge);
        bool pulse = (tick / 4 + n - i) % 6 == 0;
        diamond(a.x, a.y+1, r/3, pulse ? WHITE : light);
        if (r > 8) strip(a, -1,0, 3,3, pulse ? light : NIGHT);
    }
}

static void kraken(Mount m, unsigned tick)
{
    static const Joint crest[] = {
        {43,-12},{56,-18},{68,-25},{80,-33},{93,-39},{107,-42},{121,-42},
        {135,-39},{148,-34},{160,-26},{172,-19},{184,-12},{197,-7},{211,-5},
        {225,-8},{238,-14},{250,-21},{261,-30},{272,-39},{284,-44},{295,-43},
        {303,-36},{305,-27},{301,-19},{294,-16},{288,-20}
    };
    static const Joint coil[] = {
        {44,5},{58,8},{72,11},{86,11},{100,8},{113,2},{125,-5},{139,-8},
        {153,-7},{166,-2},{178,5},{190,13},{202,21},{212,31},{222,41},
        {235,47},{249,50},{263,49},{276,44},{286,36},{291,25},{290,14},
        {283,7},{274,6},{268,11},{268,18}
    };
    static const Joint curl[] = {
        {38,13},{51,20},{64,27},{77,33},{90,38},{104,42},{118,44},
        {132,44},{145,40},{156,33},{161,23},{158,14},{151,10},{144,13}
    };
    static const Joint jaw[] = {
        {25,22},{31,35},{40,45},{52,51},{65,51},{76,47},{84,39},{88,30},{85,23}
    };
    arm(m, crest, COUNT(crest), violet, CYAN, tick);
    arm(m, coil, COUNT(coil), orchid, MINT, tick+38);
    arm(m, curl, COUNT(curl), violet, PINK, tick+64);
    arm(m, jaw, COUNT(jaw), orchid, CYAN, tick+86);

    Mount pod = at(m, WING_DX, 0);
    SHELL(pod, violet, {-51,11,14,16}, {-40,-9,12,22}, {-22,-25,17,33},
          {-4,-40,18,46}, {14,-34,12,42}, {31,-17,-3,29}, {39,-8,-6,5});
    SHELL(pod, orchid, {-49,12,13,15}, {-32,-6,16,22}, {-11,-15,14,33},
          {1,21,25,36}, {15,26,28,31});
    for (int i = 0; i < 4; ++i) {
        Mount gem = at(pod, 10-i*5,-36+i*5);
        diamond(gem.x, gem.y, 4, NIGHT);
        diamond(gem.x, gem.y, 2, tick/6%4 == (unsigned)i ? WHITE : CYAN);
    }
    plate(pod, 0,6, 28,23,10, orchid);
    for (int i = -1; i <= 1; i += 2) {
        Mount eye = at(pod, 29*i,0);
        disk(eye.x, eye.y, 8, NIGHT);
        ring(eye.x, eye.y, 6, violet.lit);
        diamond(eye.x, eye.y, 4, MINT);
        strip(eye, 0,-3, 1,7, NIGHT);
    }

    SHELL(m, violet, {-46,60,62,64}, {-27,27,60,75}, {-9,22,54,87},
          {6,33,50,86}, {16,37,51,74}, {21,46,50,57});
    for (int i = 0; i < 4; ++i) {
        stroke(m, 63,-33, 68+i*4,-7+i*3, NIGHT);
        stroke(m, 68+i*4,-7+i*3, 65+i*3,2+i*3, CYAN);
    }
    SHELL(m, orchid, {-65,0,3,6}, {-57,0,9,21}, {-41,0,25,41},
          {-20,0,37,55}, {3,0,42,62}, {18,0,39,57}, {30,0,29,41}, {36,0,18,26});
    SHELL(m, violet, {-54,15,22,25}, {-39,18,32,40}, {-17,28,45,52},
          {-6,42,47,57}, {2,48,51,56});
    for (int i = 0; i < 5; ++i) {
        Mount node = at(m, 25+5*i,-44+7*i);
        diamond(node.x, node.y, 5, violet.dark);
        diamond(node.x, node.y, 3, tick/5%5 == (unsigned)i ? WHITE : CYAN);
    }
    Mount eye = at(m, 44,6);
    disk(eye.x, eye.y, 16, NIGHT);
    ring(eye.x, eye.y, 15, orchid.edge);
    disk(eye.x, eye.y, 12, 0x13baac);
    disk(eye.x, eye.y-2, 10, MINT);
    int pupil = wave(tick / 2) / 5 - 3;
    strip(eye, pupil-2,-9, 5,17, NIGHT);
    strip(eye, pupil-3,-5, 7,8, NIGHT);
    strip(eye, pupil+2,-6, 3,3, WHITE);
    for (int i = 0; i < 6; ++i)
        stroke(eye, -14,-2-i, 15,-13-i, i == 4 ? PINK : NIGHT);
    glint(eye.x, eye.y-12, tick+31);
}

/* Vulcan: the molten membranes sit behind articulated black iron spars.
 * Each recess has its own fluttering yellow-hot flame front. */
static void furnace(Mount m, int n, unsigned tick)
{
    plate(m, 0,0, n*3+4,13,5, basalt);
    strip(m, 1-n*3,-9, n*6-1,18, NIGHT);
    for (int i = 0; i < n; ++i) {
        int u = 2-n*3+i*6;
        int h = 6 + wave(tick*2 + i*13) / 4;
        strip(m, u,-8, 3,16, scarlet.dark);
        strip(m, u,8-h, 3,h, scarlet.base);
        strip(m, u,10-h, 3,h-2, ORANGE);
        strip(m, u+1,12-h, 1,h-4, GOLD);
        strip(m, u,8, 3,1, brass.edge);
    }
}

static void vulcan(Mount m, unsigned tick)
{
    Mount pod = at(m, WING_DX, 0);
    SHELL(pod, scarlet, {-53,22,25,30}, {-35,-7,28,51}, {-17,-68,27,73},
          {3,-90,14,84}, {16,-72,9,44}, {32,-37,-5,21}, {44,-24,-16,-10});
    SHELL(pod, basalt, {-57,22,26,30}, {-43,10,28,50}, {-17,27,54,78},
          {5,60,84,93}, {32,86,93,99}, {53,99,100,101});
    SHELL(pod, rust, {-42,39,41,43}, {-17,56,62,72}, {2,72,78,87},
          {27,87,91,94}, {38,94,95,96});
    stroke(pod, 43,-37, 71,-12, GOLD);
    stroke(pod, 71,-12, 88,18, ORANGE);
    SHELL(pod, basalt, {-40,24,26,29}, {-15,18,36,44}, {6,27,45,51},
          {24,43,53,59}, {49,53,56,58}, {61,55,56,57});
    SHELL(pod, brass, {8,38,44,49}, {24,46,52,56}, {49,54,56,57});
    furnace(at(pod, 40,-10), 3, tick);
    SHELL(pod, basalt, {-65,30,31,32}, {-48,7,24,30}, {-31,-16,11,25},
          {-11,-39,6,30}, {14,-43,5,28}, {32,-23,-3,19}, {47,-13,-9,-6});
    stroke(pod, 27,-56, 13,-32, ORANGE);
    stroke(pod, 13,-32, 11,-20, GOLD);
    for (int i = 0; i < 3; ++i) {
        int u = -6 + i*5;
        stroke(pod, u,-27, u+9,-36, basalt.dark);
        stroke(pod, u+1,-27, u+10,-36, basalt.edge);
    }
    running_lights(pod, -12,-22, 5, ORANGE, tick);
    plate(pod, 0,6, 29,25,9, basalt);
    for (int i = 0; i < 3; ++i) {
        strip(pod, -28,i*7-6, 4,4, NIGHT);
        strip(pod, -27,i*7-5, 2,2, GOLD);
    }

    SHELL(m, scarlet, {-37,148,152,155}, {-19,76,136,181}, {-2,44,124,183},
          {12,65,100,138}, {26,83,90,103}, {38,84,85,87});
    SHELL(m, basalt, {-43,146,154,158}, {-33,115,146,163}, {-23,72,133,171},
          {0,46,90,114}, {12,49,69,77});
    stroke(m, 65,-5, 114,-24, scarlet.base);
    stroke(m, 114,-24, 146,-31, GOLD);
    stroke(m, 64,-4, 114,-23, ORANGE);
    SHELL(m, basalt, {-40,146,149,156}, {-21,117,143,163}, {0,111,141,161},
          {20,123,140,156}, {39,141,148,157}, {57,155,157,158});
    SHELL(m, rust, {-4,117,132,136}, {18,128,136,140}, {37,143,147,153},
          {51,153,154,156});
    stroke(m, 129,14, 148,38, GOLD);
    stroke(m, 91,7, 99,11, scarlet.dark);
    stroke(m, 99,11, 103,22, scarlet.dark);
    stroke(m, 91,8, 98,12, GOLD);
    stroke(m, 98,12, 102,23, ORANGE);
    plate(m, 141,-13, 21,20,9, basalt);
    turbine(at(m, 141,-13), scarlet, tick);
    running_lights(m, 131,2, 4, ORANGE, tick);
    drive(at(m, 87,-48), basalt, ORANGE, tick);
    furnace(at(m, 87,-11), 6, tick+16);
    SHELL(m, basalt, {-10,37,48,69}, {1,29,61,76}, {25,27,62,76},
          {43,34,57,68}, {64,59,60,61});
    SHELL(m, brass, {14,34,43,52}, {28,32,41,47}, {44,33,36,40}, {55,32,33,34});
    stroke(m, 66,27, 55,36, basalt.dark);
    stroke(m, 55,36, 59,52, basalt.dark);
    stroke(m, 56,36, 60,52, basalt.edge);
    for (int i = 0; i < 3; ++i) {
        stroke(m, 49,19+i*6, 67,9+i*6, NIGHT);
        stroke(m, 49,20+i*6, 67,10+i*6, ORANGE);
        stroke(m, 49,21+i*6, 67,11+i*6, scarlet.base);
    }
    SHELL(m, basalt, {-51,0,6,11}, {-33,0,23,38}, {-19,0,38,64},
          {5,0,40,69}, {17,0,33,51}, {34,0,19,30});
    SHELL(m, brass, {-65,68,69,70}, {-44,42,58,64}, {-32,25,47,58},
          {-17,15,31,45}, {-8,12,18,23});
    stroke(m, 63,-54, 53,-38, brass.edge);
    stroke(m, 53,-38, 27,-20, rust.base);
    glint(m.x + m.d*53, m.y-38, tick+46);
    SHELL(m, basalt, {-33,18,26,33}, {-21,8,40,55}, {-11,6,39,61},
          {-4,12,28,52}, {3,26,29,40});
    for (int i = 0; i < 8; ++i) {
        Ink c = i == 3 ? WHITE : i == 2 || i == 4 ? GOLD : i == 5 ? RED : NIGHT;
        stroke(m, 16,-8+i, 54,-19+i, c);
    }
    strip(m, 35,-12, 3,5, NIGHT);
    strip(m, 36,-11, 1,3, RED);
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
        stroke(plume, 66,2, 47,16, brass.edge);
        stroke(plume, 47,16, 26,24, brass.edge);
        glint(plume.x + plume.d*47, plume.y+16, tick + i*13);
    }
    SHELL(pod, silver, {-39,-32,-28,-24}, {-22,-59,-40,-21}, {0,-69,-43,-17},
          {22,-57,-31,-15}, {48,-37,-32,-21}, {56,-33,-31,-29});
    stroke(pod, -30,-32, -53,-10, silver.dark);
    stroke(pod, -53,-10, -45,-13, silver.dark);
    stroke(pod, -42,29, -34,43, silver.dark);
    stroke(pod, -34,43, -27,28, brass.lit);
    stroke(pod, -34,43, -34,49, brass.lit);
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
    stroke(m, 100,-32, 84,-14, brass.lit);
    stroke(m, 84,-14, 72,-11, brass.lit);
    SHELL(m, violet, {-47,142,144,145}, {-26,106,130,141}, {-17,89,115,138},
          {4,74,106,128}, {20,85,110,117});
    SHELL(m, silver, {-45,141,142,144}, {-23,110,131,138}, {-16,103,121,132},
          {-4,92,101,116}, {3,87,90,98});
    SHELL(m, brass, {-22,123,130,134}, {-13,109,119,126}, {-2,100,105,110});
    SHELL(m, silver, {-9,138,140,142}, {4,114,131,136}, {18,101,119,130},
          {30,86,109,122}, {39,75,93,107}, {43,69,73,85});
    stroke(m, 135,1, 116,23, violet.dark);
    stroke(m, 116,23, 95,35, violet.dark);
    for (int i = 0; i < 4; ++i) {
        Mount pearl = at(m, 112-i*9,16+i*5);
        diamond(pearl.x, pearl.y, 4, violet.base);
        diamond(pearl.x, pearl.y, 2, (tick / 6) % 4 == (unsigned)i ? WHITE : GOLD);
    }
    glint(m.x + m.d*105, m.y - 42, tick + 88);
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
    glint(gem.x, gem.y, tick + 57);
    for (int i = 0; i < 3; ++i) {
        stroke(m, 48+i*4,14, 42+i*4,25, NIGHT);
        stroke(m, 49+i*4,14, 43+i*4,25, LILAC);
    }
    SHELL(m, violet, {-30,0,8,14}, {-12,0,19,31}, {18,0,25,39}, {45,0,18,25});
}

static void bridge(Mount m, int stage, unsigned tick)
{
    if (stage == AZURE_BAY) {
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
    } else if (stage == AMBER_SEA) {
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
    } else if (stage == GLACIER_STRAIT) {
        for (int d = -1; d <= 1; d += 2) {
            m.d = d;
            SHELL(m, frost, {-66,0,1,2}, {-45,0,5,14}, {-28,0,12,22}, {-12,0,9,15});
            strip(m, 17,-52, 3,21, NIGHT);
            strip(m, 18,-50, 1,19, ICE);
            strip(m, 17,-53, 3,3, tick & 16 ? GOLD : ORANGE);
        }
        m.d = 1;
        plate(m, 0,-35, 24,8,5, cobalt);
        running_lights(m, -17,-37, 7, GOLD, tick);
        plate(m, 0,-18, 20,14,9, iron);
        for (int i = 0; i < 3; ++i) {
            diamond(m.x,m.y-18, 12-i*3, i == 0 ? cobalt.lit : i == 1 ? NIGHT : CYAN);
        }
        sparkle(m.x,m.y-18, 3 + wave(tick) / 10, WHITE);
    } else if (stage == NEON_DELTA) {
        for (int d = -1; d <= 1; d += 2) {
            m.d = d;
            SHELL(m, orchid, {-56,0,4,6}, {-42,0,9,14}, {-25,0,12,25}, {-9,0,6,17});
            stroke(m, 5,-45, 14,-29, orchid.edge);
            stroke(m, 14,-29, 14,-23, orchid.edge);
        }
        m.d = 1;
        Mount lens = at(m, 0,-22);
        disk(lens.x,lens.y, 14, NIGHT);
        ring(lens.x,lens.y, 12, PINK);
        spokes(lens, tick/3, 4, 8,11, violet.lit);
        diamond(lens.x,lens.y, 7, MINT);
        diamond(lens.x,lens.y, 4, WHITE);
        glow(lens.x,lens.y, 10, MINT, (unsigned)wave(tick*2)*5);
    } else if (stage == RIFT_CALDERA) {
        furnace(at(m, 0,-37), 5, tick);
        for (int d = -1; d <= 1; d += 2) {
            m.d = d;
            SHELL(m, rust, {-32,0,6,11}, {-22,0,11,18}, {-7,0,6,11}, {0,0,1,4});
            stroke(m, 4,-24, 13,-20, NIGHT);
            stroke(m, 13,-20, 4,-9, NIGHT);
            stroke(m, 13,-19, 4,-8, GOLD);
        }
        m.d = 1;
        diamond(m.x,m.y-19, 8, basalt.dark);
        diamond(m.x,m.y-19, 6, RED);
        diamond(m.x,m.y-19, 3, GOLD);
    } else if (stage == HIGH_ORBIT) {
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

/* Drift spent fuel up behind the wound, away from the firing line. */
static void smoke(Mount m, unsigned tick)
{
    for (int i = 3; i >= 0; --i) {
        int age = (int)((tick + i*11) % 44);
        int drift = (wave(tick + i*19) - 16) * age / 56;
        int r = 3 + age / 7;
        Mount p = at(m, drift,-age);
        disk(p.x, p.y, r, 0x302039);
        disk(p.x-1, p.y-1, r-2, age < 8 ? rust.base : 0x624055);
        strip(p, 0,-r+1, 3,1, age < 8 ? GOLD : 0x966373);
    }
    strip(m, -1,-2, 3,3, tick & 4 ? ORANGE : RED);
    strip(m, 0,-3, 1,3, GOLD);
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
    smoke(at(m, 5,-2), tick);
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
        smoke(at(m, 15,-10), tick);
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
    if (b->hp <= b->max_hp / 3) smoke(at(m, -21,-12), tick);
}

void draw_boss(const Boss *b, int stage, unsigned tick)
{
    Mount centerline = { (int)b->x, (int)b->y, 1 };
    static const struct {
        void (*draw)(Mount, unsigned);
        const Metal *trim;
    } fleet[STAGES] = {
        [AZURE_BAY]      = {manta, &jade},
        [AMBER_SEA]      = {foundry, &brass},
        [GLACIER_STRAIT] = {boreal, &frost},
        [NEON_DELTA]     = {kraken, &orchid},
        [RIFT_CALDERA]   = {vulcan, &basalt},
        [HIGH_ORBIT]     = {seraph, &silver}
    };
    Metal trim = *fleet[stage].trim;
    if (stage == HIGH_ORBIT) {
        Mount halo = at(centerline, 0,-37);
        ring(halo.x, halo.y, 30, brass.dark);
        ring(halo.x, halo.y, 29, GOLD);
        ring(halo.x, halo.y, 25, brass.lit);
        spokes(halo, tick / 4, 2, 25,29, WHITE);
    }
    for (int side = 0; side < 2; ++side) {
        Mount wing = centerline;
        wing.d = side ? 1 : -1;
        fleet[stage].draw(wing, tick);
        cannon(at(wing, WING_DX, WING_DY), trim, b->flash[side] > 0,
               b->wing[side] <= 0, b->wing[side] <= b->wing_max / 3, tick);
    }
    bridge(centerline, stage, tick);
    reactor(at(centerline, 0,CORE_DY), trim, b, tick);
}
