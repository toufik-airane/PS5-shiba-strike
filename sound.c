/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "sound.h"

#include <stdatomic.h>
#include <string.h>

/* A burst of identical hits in one audio grain is one impact. Different cues
 * never steal each other's voices, even if the audio device is suspended. */
enum { CLEAR_FX = 1u << SND_COUNT, MUTED = CLEAR_FX << 1 };
static atomic_uint requests;
static atomic_int selection;

void sound_play(Sound cue)
{
    if (sound_enabled()) atomic_fetch_or(&requests, 1u << cue);
}

void sound_music(Music track)
{
    atomic_store(&selection, track);
}

void sound_enable(bool on)
{
    if (on) atomic_fetch_and(&requests, ~(unsigned)MUTED);
    else atomic_store(&requests, MUTED | CLEAR_FX);
}

bool sound_enabled(void)
{
    return !(atomic_load(&requests) & MUTED);
}

/* Everything below belongs to the render thread. Pitch numbers are MIDI;
 * oscillators advance in cycles/sample and keep their phase across notes. */
static float pitch(int key)
{
    static const float octave[] = {
        8.17580f, 8.66196f, 9.17702f, 9.72272f, 10.30086f, 10.91338f,
        11.56233f, 12.24986f, 12.97827f, 13.75000f, 14.56762f, 15.43385f
    };
    return octave[key % 12] * (1u << (key / 12)) / SOUND_RATE;
}

static float triangle(float *phase, float rate)
{
    float p = *phase + rate;
    if (p >= 1) p -= 1;
    *phase = p;
    return p < 0.5f ? 4 * p - 1 : 3 - 4 * p;
}

static float pulse(float x)
{
    return x > 1 ? 1 : x < -1 ? -1 : x;
}

static float noise(uint32_t *seed)
{
    *seed = *seed * 1664525u + 1013904223u;
    return (float)(*seed >> 8) * (1.0f / 8388608) - 1;
}

/* One character per sixteenth. Uppercase = fourth octave, lowercase = fifth;
 * Q = C sharp, R = E flat, X = G sharp, T = B flat, + = high C.
 * A dash ties, a dot lifts the key. */
static const unsigned char keys[128] = {
    ['C']=60, ['D']=62, ['E']=64, ['F']=65, ['G']=67, ['X']=68, ['A']=69, ['T']=70, ['B']=71,
    ['c']=72, ['d']=74, ['e']=76, ['f']=77, ['g']=79, ['x']=80, ['a']=81, ['t']=82, ['b']=83, ['+']=84,
    ['Q']=61, ['R']=63, ['q']=73, ['r']=75
};

enum { C, Dm, Em, F, G, Am, Bb, E7, D7, Eb, Gm, A7 };
static const struct { int root, third, seventh; } chords[] = {
    {36,4,11}, {38,3,10}, {40,3,10}, {41,4,11}, {43,4,10},
    {33,3,10}, {34,4,11}, {40,4,10}, {38,4,10}, {39,4,11}, {43,3,10}, {33,4,10}
};

enum { OPEN, DRIVE, RUSH, HALF, GLIDE, PUMP };
/* Bass: root, octave, fifth. Kit: kick, snare. Plucks: chord degrees. */
static const struct { char bass[17], kit[17], pluck[17]; } groove[] = {
    {"r---o-f-r-o-f-o-", "k...s..kk...s...", "..3.5.7...5.3.5."},
    {"r-or.-f-r-or.f-o", "k...s.k.k.k.s..k", ".1.3..5..7.5..3."},
    {"rr.or.rfrr.or.fo", "k.kkS.k.k.kkS.k.", "1513.1517153.153"},
    {"r-----f-o---f-o-", "k.....k.s..k....", "1.3.5.7.8.7.5.3."},
    {"r-----o-f---o-f-", "k...s..k..k.s...", "5..7..8..3..5.7."},
    {"r.or.rf.r.or.rfo", "k...S...k..kS...", "..5..13...7..53."}
};

typedef struct { int chord; char lead[17]; } Bar;
typedef struct { int rhythm; Bar bar[4]; } Phrase;

/* Cloudbreak — brass calls, then a softer rising answer. */
static const Phrase menu[] = {
    {OPEN,  {{C, "G--.c--.e-d-c---"}, {G, "B---G-d-----B-G-"},
             {Am,"A--.c--.e-g-e-c-"}, {F, "d---c-A-----G-A-"}}},
    {DRIVE, {{Dm,"F-A-d---f--.e-d-"}, {Em,"e--.B-G-B-d-e-g-"},
             {F, "a---g-e-f---e-c-"}, {G, "d-------..G-A-B-"}}},
    {HALF,  {{Am,"c-----B-A---E-G-"}, {Em,"B---G---e---d-B-"},
             {F, "A-----c-f-----e-"}, {G, "d---B-c-d---g---"}}},
    {DRIVE, {{F, "a--.g--.e-f-e-c-"}, {G, "d---B-G-d-f-g-d-"},
             {C, "e---c---G---E-C-"}, {G, "D-G-B-d-g--.d-B-"}}}
};

/* Slipstream — two passes at the hook, a half-time climb, then a solo. */
static const Phrase flight[] = {
    {DRIVE, {{Am,"A-E-A--.c-B-A-E-"}, {F, "F-A-c---e--.d-c-"},
             {G, "B-G-d--.B-c-d-g-"}, {Em,"e-----B-G---E-G-"}}},
    {DRIVE, {{Am,"A-E-A--.c-B-c-e-"}, {F, "f---e-c-A---c-f-"},
             {Dm,"e-d-A-F-d--.c-A-"}, {E7,"B---X-B-e---d-B-"}}},
    {OPEN,  {{C, "c---G-c-e-----g-"}, {G, "d-----B-d---g-d-"},
             {Am,"e--.c--.A-c-e-a-"}, {Em,"g---e-d-B-----G-"}}},
    {DRIVE, {{F, "A-c-f---e-d-c-A-"}, {G, "B-d-g---f-e-d-B-"},
             {Am,"c-e-a-----g-e-c-"}, {E7,"B-X-E-X-B-d-e-x-"}}},
    {HALF,  {{Am,"a-------e-----c-"}, {G, "d-------B---G-d-"},
             {F, "c-----A-c---e---"}, {Em,"B-----G-E---G-B-"}}},
    {OPEN,  {{Dm,"A---F-A-d--.A-c-"}, {Em,"B---G-B-e--.B-d-"},
             {F, "c-A-c-e-f---e-c-"}, {E7,"B-d-e-x-b---x-e-"}}},
    {RUSH,  {{Am,"a.e.c.A.cdefe-c-"}, {C, "G-ceg-e-c-G-E-G-"},
             {D7,"A-dea-g-e-d-A-d-"}, {F, "f-e-d-c-A-F-A-c-"}}},
    {DRIVE, {{Dm,"d---A-d-f-a-f-d-"}, {G, "g--.d--.B-d-f-g-"},
             {Am,"a-----g-e---c-A-"}, {E7,"X-B-d-e-x--.B-X-"}}}
};

/* Glass Horizon — a long, arching call over a high bell ostinato. */
static const Phrase ice[] = {
    {GLIDE, {{F, "A-----c-g-----e-"}, {C, "d---c-------G---"},
             {G, "B-----d-a-----g-"}, {Am,"e---------c-d-e-"}}},
    {GLIDE, {{F, "a-----g-e---c---"}, {Em,"B-----G-d-----B-"},
             {Dm,"A---d---f---a-g-"}, {G, "g-------..d-e-g-"}}},
    {OPEN,  {{C, "e---g-e-d---c-G-"}, {G, "B-d-g-----d---B-"},
             {Am,"c---e-c-A---G-A-"}, {Em,"B-----e-g---e-d-"}}},
    {DRIVE, {{F, "c-A-c---e-g-a---"}, {G, "g-d-B---d-e-g---"},
             {Am,"a---g-e-c---B-A-"}, {C, "G---c---e---d-c-"}}},
    {HALF,  {{Bb,"T-------d-----c-"}, {F, "A-------F---A---"},
             {Dm,"d-------f-----e-"}, {C, "c---------G-c-e-"}}},
    {GLIDE, {{Bb,"f-----d-t-----a-"}, {F, "g---f-------c---"},
             {Dm,"A---d-f-a-----g-"}, {G, "d---B---d-e-g-B-"}}},
    {DRIVE, {{F, "A-----c-g-----e-"}, {C, "d---c---e---g---"},
             {G, "B-----d-a-----g-"}, {Am,"+-------a---g-e-"}}},
    {GLIDE, {{Dm,"f-----e-d---A---"}, {Em,"B---e-g-b-----g-"},
             {F, "a-------e---c---"}, {G, "d-----B-G---d-B-"}}}
};

/* Black Current — clipped octave answers, a flat-second turn and a siren bridge. */
static const Phrase neon[] = {
    {PUMP,  {{Dm,"D..A.d..c-A.F-E."}, {Eb,"R..T.r..d-T.G-R."},
             {Dm,"D..A.d..A-d.e-f."}, {A7,"e-q.A..G.E..Q-E."}}},
    {PUMP,  {{Dm,"D..A.d..c-A.F-E."}, {Bb,"T..F.T..d-c.T-A."},
             {Gm,"G..D.G..T-d.f-d."}, {A7,"q---A.q.e..g.e-q"}}},
    {RUSH,  {{Dm,"d.A.F.A.d.A.f-e-"}, {C, "c.G.E.G.c.G.e-d-"},
             {Bb,"T.F.D.F.T.F.d-c-"}, {A7,"A.E.Q.E.A.q.e-g-"}}},
    {PUMP,  {{Gm,"g--.d-T.G..T.d-f"}, {Eb,"r--.T-G.R..G.T-d"},
             {Dm,"d--.A-F.D..F.A-c"}, {A7,"q-e.A-q.e-g.a-e."}}},
    {HALF,  {{Bb,"d-------f---d-c-"}, {Gm,"T-------g---f-d-"},
             {Eb,"r---d-r-g-----r-"}, {A7,"e-------..q-e-g-"}}},
    {DRIVE, {{Dm,"a---d-a-f-e-d-A-"}, {F, "c---F-c-f-g-a-c-"},
             {Gm,"d---G-d-g-a-t-g-"}, {A7,"a---e---q-A-G-E-"}}},
    {PUMP,  {{Dm,"D..A.d..c-A.F-E."}, {Eb,"R..T.r..g-r.T-G."},
             {Dm,"D..A.d..A-d.f-a."}, {C, "g-e.c..G.E..G-c."}}},
    {RUSH,  {{Bb,"T.d.f.d.T.d.f-a-"}, {Gm,"g.d.T.d.G.T.d-f-"},
             {Eb,"r.T.G.T.R.G.T-r-"}, {A7,"q.A.e.q.g.e.A-Q-"}}}
};

/* Red Vector — pedal tones against falling minor seconds. */
static const Phrase boss[] = {
    {RUSH,  {{Am,"A.A.E-A.c-A-B-A."}, {Bb,"T.T.F-T.d-T-c-T."},
             {Am,"A.A.E-A.c-e-d-c."}, {E7,"B-X-B-d-e-d-B-X-"}}},
    {RUSH,  {{Am,"A-e-A-e-c-e-A-e-"}, {G, "G-d-G-d-B-d-G-d-"},
             {F, "F-c-F-c-A-c-F-c-"}, {E7,"E.B.X.E.B.d.e.x."}}},
    {HALF,  {{Dm,"a-----f-d---f-a-"}, {Bb,"t---a-f-d-----T-"},
             {F, "A-c-f---a---g-f-"}, {E7,"e---x---b-x-e-B-"}}},
    {DRIVE, {{Am,"c---A-c-e-A-c-e-"}, {Em,"g---B-d-e-G-B-d-"},
             {F, "f---c-A-F-A-c-f-"}, {Dm,"a---f-d-A-d-f-a-"}}},
    {RUSH,  {{Bb,"t.a.f.d.T-d-f-t-"}, {Am,"a.e.c.A.E-A-c-e-"},
             {Bb,"f-d-T-d-f-a-t-f-"}, {E7,"e-B-X-E-X-B-d-x-"}}}
};

/* Home Beacon */
static const Phrase win[] = {
    {OPEN,  {{C, "C.G.c---e-g-c---"}, {F, "A.c.f---a---g-f-"},
             {G, "B.d.g---b---g-d-"}, {C, "e---g---+-------"}}},
    {HALF,  {{Am,"a-----e-c---A-c-"}, {F, "f-----e-c---A-F-"},
             {G, "G-B-d-g-b---g---"}, {C, "+---------------"}}}
};

#define SONG(score, bpm, shift) {score, sizeof(score) / sizeof(Phrase), SOUND_RATE * 15 / (bpm), shift}
typedef struct { const Phrase *score; int phrases, step, shift; } Song;
static const Song songs[] = {
    [MUSIC_MENU] = SONG(menu, 144, 2), [MUSIC_FLIGHT] = SONG(flight, 160, 0),
    [MUSIC_ICE] = SONG(ice, 150, 2), [MUSIC_NEON] = SONG(neon, 168, 0),
    [MUSIC_BOSS] = SONG(boss, 180, -3), [MUSIC_WIN] = SONG(win, 120, 5)
};

typedef struct { float phase, rate, level, gain; } Tone;
static struct {
    Music track;
    int tick, left;
    Tone lead, echo, bass, pluck, low, high;
    float vibrato, double_phase, kick, skin, hat, kick_phase, skin_phase, prev;
    uint32_t seed;
} band;

static void strike(Tone *tone, int key)
{
    tone->rate = pitch(key);
    tone->level = 1;
}

static void melody(Tone *tone, unsigned char note, int shift)
{
    if (note == '.') tone->level = 0;
    else if (note != '-') strike(tone, keys[note] + shift);
}

static void sequence(void)
{
    const Song *song = &songs[band.track];
    int t = band.tick, i = t % 16;
    const Phrase *phrase = &song->score[t / 64];
    const Bar *bar = &phrase->bar[t / 16 % 4];
    int mode = phrase->rhythm, chord = bar->chord;
    int root = chords[chord].root + song->shift;
    int third = chords[chord].third;
    melody(&band.lead, bar->lead[i], song->shift);
    if (t >= 3) {
        int d = t - 3;
        melody(&band.echo, song->score[d / 64].bar[d / 16 % 4].lead[d % 16], song->shift);
    } else band.echo.level = 0;

    char bass = groove[mode].bass[i];
    if (bass == '.') band.bass.level = 0;
    else if (bass != '-') strike(&band.bass, root + (bass == 'o' ? 12 : bass == 'f' ? 7 : 0));
    char n = groove[mode].pluck[i];
    if (n != '.') {
        int offset = n == '3' ? third : n == '5' ? 7 : n == '7' ? chords[chord].seventh : n == '8' ? 12 : 0;
        int octave = band.track == MUSIC_ICE ? 36 : band.track == MUSIC_NEON ? 12 : 24;
        strike(&band.pluck, root + octave + offset);
    }
    if (mode == PUMP ? i % 4 == 2 : i == 0 || i == 10 || (mode == DRIVE && i == 6)) {
        strike(&band.low, root + 24 + third);
        strike(&band.high, root + 31);
    }
    char drum = groove[mode].kit[i];
    if (drum == 'k' || drum == 'S') band.kick = 1;
    if (drum == 's' || drum == 'S') band.skin = 1;
    if (t % 64 >= 61) band.skin = i == 15 ? 1 : 0.64f;
    if (!(i & 1) || mode == RUSH || mode == PUMP)
        band.hat = i & 1 ? 0.35f : i & 2 ? 1 : 0.65f;
    band.left = song->step;
    if (++band.tick == song->phrases * 64) band.tick = 0;
}

static float voice(Tone *tone, float bend, float decay, float drive)
{
    if (!tone->level && tone->gain < 0.0001f) return 0;
    tone->gain += 0.009f * (tone->level - tone->gain);
    tone->level *= decay;
    return tone->gain * pulse(drive * triangle(&tone->phase, tone->rate * bend));
}

typedef struct { float l, r; } Mix;

static Mix music_sample(void)
{
    if (!band.left) sequence();
    --band.left;
    float bend = 1 + 0.004f * triangle(&band.vibrato, 5.7f / SOUND_RATE);
    /* A clear octave above the ice lead; a growling sub-octave on Neon. */
    bool ice_lead = band.track == MUSIC_ICE, dark = band.track == MUSIC_NEON;
    float octave = ice_lead ? 2.003f : dark ? 0.502f : 1.004f;
    float lead = 2750 * voice(&band.lead, bend, ice_lead ? 0.999985f : 0.99996f, ice_lead ? 1.6f : 2.6f);
    lead += 1140 * band.lead.gain * triangle(&band.double_phase, band.lead.rate * octave);
    float echo = 1040 * voice(&band.echo, 1, ice_lead ? 0.99994f : 0.99987f, 1.5f);
    float arp = 1540 * voice(&band.pluck, 1, 0.99960f, ice_lead ? 1.1f : 1.9f);
    float decay = ice_lead ? 0.99996f : dark ? 0.99972f : 0.99991f;
    float low = 1300 * voice(&band.low, 0.998f, decay, 2);
    float high = 1300 * voice(&band.high, 1.002f, decay, 2);
    float bass = 4300 * voice(&band.bass, 1, 0.99990f, dark ? 2.6f : 1.65f);
    if (dark) bass *= 1 - 0.6f * band.kick;

    float white = noise(&band.seed);
    float hat = (white - band.prev) * 1070 * band.hat;
    band.prev = white;
    float snare = band.skin * (3950 * white + 2160 * triangle(&band.skin_phase, 191.0f / SOUND_RATE));
    float kick = 6700 * band.kick * triangle(&band.kick_phase, (48 + 125 * band.kick * band.kick) / SOUND_RATE);
    band.kick *= 0.99966f;
    band.skin *= 0.99954f;
    band.hat *= 0.99880f;
    float center = bass + kick + snare;
    return (Mix){center + lead + low + 0.42f * (echo + high + hat) + 0.68f * arp,
                 center + echo + high + hat + arp + 0.76f * lead + 0.42f * low};
}

/* Swept body, detuned edge and coloured exhaust. For pitched UI sounds the
 * duration is per note; an instrument can ring over the other cue types. */
typedef struct {
    int ms, from, to, body, exhaust;
    float filter;
    const char *notes;
} Patch;
static const Patch patches[SND_COUNT] = {
    [SND_MOVE]    = { 42,    0,    0, 3900,     0, 0,     "cg"},
    [SND_ACCEPT]  = { 65,    0,    0, 5100,     0, 0,     "Gceg"},
    [SND_LAUNCH]  = {740,   56,  660, 4400, 13400, 0.15f, NULL},
    [SND_FIRE]    = { 60,  570,   82, 4300,  3700, 0.30f, NULL},
    [SND_LASER]   = { 66, 1110,  156, 4050,  1750, 0.48f, NULL},
    [SND_HIT]     = { 58,  310,   72, 2600,  7400, 0.52f, NULL},
    [SND_BLAST]   = {340,  172,   45, 5450, 16800, 0.19f, NULL},
    [SND_UPGRADE] = { 55,    0,    0, 5700,     0, 0,     "CEGceg+"},
    [SND_BOMB]    = {1340, 268,   32, 8900, 39000, 0.09f, NULL},
    [SND_HURT]    = {395,  475,   66, 7600, 10600, 0.32f, NULL},
    [SND_WARNING] = {165,    0,    0, 6100,     0, 0,     "AeAeAe"},
    [SND_CANNON]  = {560,  780,   51, 7300, 14000, 0.23f, NULL},
    [SND_BREAK]   = {850,  395,   39, 6750, 26500, 0.16f, NULL},
    [SND_CLEAR]   = { 98,    0,    0, 5700,     0, 0,     "Gcegace+"},
    [SND_DEFEAT]  = {185,    0,    0, 6000,     0, 0,     "ecAXEC"},
    [SND_VICTORY] = {110,    0,    0, 5850,     0, 0,     "CFACFcfa+"},
    [SND_READY]   = {108,    0,    0, 5350,     0, 0,     "g+"},
    [SND_OVERDRIVE] = {565, 55,  880, 6600, 12100, 0.15f, NULL},
    [SND_ROCKET]  = {230,  315,   54, 5150, 11200, 0.24f, NULL}
};

typedef struct {
    int left, age;
    const char *next;
    float rate, phase, edge, filtered, pan, gain, inv_length;
    uint32_t seed;
} Effect;
static Effect fx[SND_COUNT];
static Sound active[SND_COUNT];
static int voices;

static void start(Sound cue)
{
    const Patch *p = &patches[cue];
    Effect *e = &fx[cue];
    int frames = p->ms * (SOUND_RATE / 1000);
    if (e->left) {
        /* A repeated alert or pickup must get past its first note. */
        if (e->next && *e->next) return;
        if (e->age < frames / 3 || e->age < SOUND_RATE / 36) return;
    } else {
        active[voices++] = cue;
        e->gain = 0;
    }
    e->left = frames;
    e->inv_length = 1.0f / frames;
    e->age = 0;
    e->next = p->notes;
    if (e->next) e->rate = pitch(keys[(unsigned char)*e->next++]);
    if (!e->pan) {
        e->pan = cue & 1 ? 0.15f : -0.15f;
        e->seed = 12345u + 7523u * cue;
    } else e->pan = -e->pan;
}

static float effect_sample(Sound cue, Effect *e)
{
    const Patch *p = &patches[cue];
    float r = e->left * e->inv_length;
    float envelope = r * r;
    float ratio = p->notes ? 2.006f : 1.516f;
    float hiss = 0;
    if (!p->notes) {
        float sweep = envelope;
        if (p->ms > 200 && p->from > p->to) sweep *= sweep * sweep;
        if (cue == SND_OVERDRIVE) {
            /* Spin up under the volley, cresting just before the pitch tops out. */
            float rise = (1 - r) * (1 - r);
            sweep = 1 - rise;
            envelope = 1 - rise * rise;
            ratio = 0.502f;
        } else if (cue == SND_ROCKET) {
            ratio = 1.5f + 8 * (1 - r);
        } else if (cue == SND_LASER || cue == SND_BOMB) {
            ratio = 0.503f;
        }
        e->rate = (p->to + (p->from - p->to) * sweep) / SOUND_RATE;
        e->filtered += p->filter * (noise(&e->seed) - e->filtered);
        hiss = p->exhaust * e->filtered;
        if (cue == SND_OVERDRIVE) hiss *= r * r;
    }
    float body = triangle(&e->phase, e->rate);
    float edge = triangle(&e->edge, e->rate * ratio);
    e->gain += 0.035f * (envelope - e->gain);
    ++e->age;
    if (!--e->left && e->next && *e->next) {
        e->rate = pitch(keys[(unsigned char)*e->next++]);
        e->left = p->ms * (SOUND_RATE / 1000);
    }
    return e->gain * (p->body * (0.72f * pulse(1.65f * body) + 0.28f * edge) + hiss);
}

/* Smooth knee; unity through 16k, asymptotically bounded at 30k. */
static int16_t output(float x)
{
    float extra = (x < 0 ? -x : x) - 16000;
    if (extra <= 0) return (int16_t)x;
    float y = 16000 + 14000 * extra / (14000 + extra);
    return (int16_t)(x < 0 ? -y : y);
}

void sound_render(int16_t *out, int frames)
{
    unsigned events = atomic_fetch_and(&requests, MUTED);
    if (events & CLEAR_FX) {
        voices = 0;
        memset(fx, 0, sizeof(fx));
    }
    if (events & MUTED) {
        memset(out, 0, (size_t)frames * SOUND_CHANNELS * sizeof(*out));
        return;
    }
    for (int i = 0; i < SND_COUNT; ++i)
        if (events & (1u << i)) start((Sound)i);

    Music track = (Music)atomic_load(&selection);
    if (track != MUSIC_OFF && track != band.track) {
        memset(&band, 0, sizeof(band));
        band.track = track;
    }
    for (int frame = 0; frame < frames; ++frame) {
        Mix mix = track == MUSIC_OFF ? (Mix){0, 0} : music_sample();
        for (int i = 0; i < voices;) {
            Sound cue = active[i];
            Effect *e = &fx[cue];
            float x = effect_sample(cue, e);
            mix.l += x * (1 - e->pan);
            mix.r += x * (1 + e->pan);
            if (e->left) ++i;
            else active[i] = active[--voices];
        }
        *out++ = output(mix.l);
        *out++ = output(mix.r);
    }
}
