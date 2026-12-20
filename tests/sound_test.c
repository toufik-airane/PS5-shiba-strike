/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "sound.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { TICK = SOUND_RATE / 60, SAMPLES = TICK * SOUND_CHANNELS };
static int16_t pcm[SAMPLES];

static int peak(const int16_t *buf)
{
    int loudest = 0;
    for (int i = 0; i < SAMPLES; ++i) {
        int a = buf[i] < 0 ? -buf[i] : buf[i];
        if (a > loudest) loudest = a;
    }
    return loudest;
}

static void silence(void)
{
    memset(pcm, 1, sizeof(pcm));
    sound_render(pcm, TICK);
    assert(peak(pcm) == 0);
}

static void mute(void)
{
    assert(sound_enabled());
    sound_music(MUSIC_OFF);
    silence();
    sound_play(SND_BOMB);
    sound_render(pcm, TICK);
    assert(peak(pcm) > 1000);
    sound_play(SND_WARNING);
    sound_play(SND_OVERDRIVE);
    sound_enable(false);
    assert(!sound_enabled());
    sound_music(MUSIC_NEON);
    sound_play(SND_BLAST);
    sound_play(SND_READY);
    silence();
    sound_music(MUSIC_OFF);
    sound_enable(true);
    silence();
    /* Even a toggle shorter than one audio callback discards old cues. */
    sound_play(SND_ACCEPT);
    sound_play(SND_ROCKET);
    sound_enable(false);
    sound_enable(true);
    silence();
}

static void individual_cues(void)
{
    for (int i = 0; i < SND_COUNT; ++i) {
        sound_play((Sound)i);
        sound_render(pcm, TICK);
        assert(peak(pcm) > 600);
        for (int j = 0; j < 90; ++j) sound_render(pcm, TICK);
        silence();
    }
}

static void music(void)
{
    static int16_t start[MUSIC_WIN + 1][SAMPLES];
    for (int i = MUSIC_MENU; i <= MUSIC_WIN; ++i) {
        sound_music((Music)i);
        sound_render(start[i], TICK);
        assert(peak(start[i]) > 1000);
        for (int j = MUSIC_MENU; j < i; ++j)
            assert(memcmp(start[i], start[j], sizeof(pcm)) != 0);
        sound_music(MUSIC_OFF);
        silence();
    }
}

static void volley(Music track, Sound gun, int interval, int rockets)
{
    /* Compare uninterrupted output with repeated requests and callbacks
     * split across beat boundaries, including a pause in the middle. */
    static int16_t reference[30][SAMPLES];
    sound_music(track);
    for (int i = 0; i < 30; ++i) sound_render(reference[i], TICK);
    sound_music(MUSIC_MENU);
    sound_render(pcm, TICK);
    for (int i = 0; i < 30; ++i) {
        if (i == 13) {
            sound_music(MUSIC_OFF);
            silence();
        }
        sound_music(track);
        sound_render(pcm, 257);
        sound_render(pcm + 257 * SOUND_CHANNELS, TICK - 257);
        assert(!memcmp(reference[i], pcm, sizeof(pcm)));
    }

    /* Rapid fire must stay audible without drowning out the backing. */
    sound_music(MUSIC_MENU);
    sound_render(pcm, TICK);
    sound_music(track);
    int64_t backing = 0, shots = 0;
    for (int i = 0; i < 30; ++i) {
        if (i % interval == 0) sound_play(gun);
        if (rockets && i % rockets == 0) sound_play(SND_ROCKET);
        sound_render(pcm, TICK);
        int changed = 0;
        for (int j = 0; j < SAMPLES; ++j) {
            int64_t delta = pcm[j] - reference[i][j];
            if (delta < -400 || delta > 400) ++changed;
            shots += delta * delta;
            backing += reference[i][j] * reference[i][j];
        }
        if (i % interval == 0) assert(changed > SAMPLES / 3);
    }
    assert(shots < backing);
    sound_music(MUSIC_OFF);
    for (int i = 0; i < 15; ++i) sound_render(pcm, TICK);
    silence();
}

static void heavy_mix(void)
{
    int stereo = 0, loudest = 0;
    for (int tick = 0; tick < 60 * 6; ++tick) {
        sound_music(tick < 120 ? MUSIC_FLIGHT : MUSIC_BOSS);
        for (int i = 0; i < SND_COUNT; ++i) sound_play((Sound)i);
        for (int i = 0; i < 100; ++i) sound_play(SND_HIT);
        sound_render(pcm, TICK);
        int top = peak(pcm);
        assert(top > 1000 && top < 32000);
        if (top > loudest) loudest = top;
        for (int i = 0; i < SAMPLES; i += 2)
            if (pcm[i] != pcm[i + 1]) ++stereo;
    }
    assert(stereo > SOUND_RATE && loudest > 12000);
    sound_music(MUSIC_OFF);
    for (int i = 0; i < 90; ++i) sound_render(pcm, TICK);
    silence();
}

int main(void)
{
    mute();
    individual_cues();
    music();
    volley(MUSIC_FLIGHT, SND_FIRE, 3, 0);
    volley(MUSIC_ICE, SND_FIRE, 4, 20);
    volley(MUSIC_NEON, SND_LASER, 3, 20);
    heavy_mix();
    puts("sound tests passed");
    return 0;
}
