/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SHIBASTRIKE_SOUND_H
#define SHIBASTRIKE_SOUND_H

#include <stdbool.h>
#include <stdint.h>

enum { SOUND_RATE = 48000, SOUND_CHANNELS = 2 };
typedef enum {
    SND_MOVE, SND_ACCEPT, SND_LAUNCH, SND_FIRE, SND_LASER, SND_HIT,
    SND_BLAST, SND_UPGRADE, SND_BOMB, SND_HURT, SND_WARNING, SND_CANNON,
    SND_BREAK, SND_CLEAR, SND_DEFEAT, SND_VICTORY, SND_READY, SND_OVERDRIVE,
    SND_ROCKET, SND_COUNT
} Sound;
typedef enum {
    MUSIC_OFF, MUSIC_MENU, MUSIC_FLIGHT, MUSIC_ICE, MUSIC_NEON, MUSIC_BOSS, MUSIC_WIN
} Music;

/* Producers: main thread. Consumer: the native or SDL audio thread. */
void sound_play(Sound cue);
void sound_music(Music track);
void sound_enable(bool on);
bool sound_enabled(void);
void sound_render(int16_t *out, int frames);

#endif
