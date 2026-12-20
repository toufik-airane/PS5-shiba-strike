/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "app.h"
#include "sound.h"

#include <SDL.h>
#include <stdio.h>
#include <time.h>

enum { WIDTH = 1920, HEIGHT = 1080 };
static uint32_t frame[WIDTH * HEIGHT];

/* Track each physical key separately: letting go of W while holding Up
 * must not cancel movement, or generate a second press. */
static struct { SDL_Keycode key; uint32_t button; bool down; } keys[] = {
    { SDLK_UP, BTN_UP, false },       { SDLK_w, BTN_UP, false },
    { SDLK_RIGHT, BTN_RIGHT, false }, { SDLK_d, BTN_RIGHT, false },
    { SDLK_DOWN, BTN_DOWN, false },   { SDLK_s, BTN_DOWN, false },
    { SDLK_LEFT, BTN_LEFT, false },   { SDLK_a, BTN_LEFT, false },
    { SDLK_RETURN, BTN_CROSS, false }, { SDLK_SPACE, BTN_CROSS, false },
    { SDLK_KP_ENTER, BTN_CROSS, false }, { SDLK_ESCAPE, BTN_CIRCLE, false },
    { SDLK_p, BTN_MENU, false }, { SDLK_b, BTN_SQUARE, false },
    { SDLK_v, BTN_TRIANGLE, false },
    { SDLK_LSHIFT, BTN_L1, false }, { SDLK_RSHIFT, BTN_L1, false }
};

static const uint32_t pad_buttons[SDL_CONTROLLER_BUTTON_MAX] = {
    [SDL_CONTROLLER_BUTTON_DPAD_UP] = BTN_UP,
    [SDL_CONTROLLER_BUTTON_DPAD_RIGHT] = BTN_RIGHT,
    [SDL_CONTROLLER_BUTTON_DPAD_DOWN] = BTN_DOWN,
    [SDL_CONTROLLER_BUTTON_DPAD_LEFT] = BTN_LEFT,
    [SDL_CONTROLLER_BUTTON_A] = BTN_CROSS,
    [SDL_CONTROLLER_BUTTON_B] = BTN_CIRCLE,
    [SDL_CONTROLLER_BUTTON_X] = BTN_SQUARE,
    [SDL_CONTROLLER_BUTTON_Y] = BTN_TRIANGLE,
    [SDL_CONTROLLER_BUTTON_LEFTSHOULDER] = BTN_L1,
    [SDL_CONTROLLER_BUTTON_RIGHTSHOULDER] = BTN_R1,
    [SDL_CONTROLLER_BUTTON_START] = BTN_MENU
};

typedef struct {
    SDL_GameController *pad;
    SDL_JoystickID id;
    int x, y;
    uint32_t buttons, keyboard, held, pressed;
    bool armed, interrupted;
} Input;

static void connect_pad(Input *in)
{
    int count = SDL_NumJoysticks();
    for (int i = 0; i < count; ++i) {
        if (!SDL_IsGameController(i)) continue;
        in->pad = SDL_GameControllerOpen(i);
        if (!in->pad) continue;
        in->id = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(in->pad));
        in->x = SDL_GameControllerGetAxis(in->pad, SDL_CONTROLLER_AXIS_LEFTX);
        in->y = SDL_GameControllerGetAxis(in->pad, SDL_CONTROLLER_AXIS_LEFTY);
        for (int b = 0; b < SDL_CONTROLLER_BUTTON_MAX; ++b)
            if (SDL_GameControllerGetButton(in->pad, (SDL_GameControllerButton)b))
                in->buttons |= pad_buttons[b];
        break;
    }
}

static uint32_t pad_state(Input *in)
{
    uint32_t state = in->buttons;
    if (!(state & BTN_DIR)) state |= stick_direction(in->x / 256, in->y / 256);
    if (!state) in->armed = true;
    return in->armed ? state : 0;
}

static bool poll_input(Input *in)
{
    SDL_Event event;
    in->pressed = 0;
    in->interrupted = false;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_QUIT:
            return false;
        case SDL_WINDOWEVENT:
            if (event.window.event == SDL_WINDOWEVENT_CLOSE) return false;
            if (event.window.event != SDL_WINDOWEVENT_FOCUS_LOST) continue;
            for (size_t i = 0; i < SDL_arraysize(keys); ++i) keys[i].down = false;
            in->interrupted = true;
            in->keyboard = in->pressed = 0;
            in->armed = false;
            break;
        case SDL_KEYDOWN:
        case SDL_KEYUP:
            if (event.key.repeat) continue;
            in->keyboard = 0;
            for (size_t i = 0; i < SDL_arraysize(keys); ++i) {
                if (event.key.keysym.sym == keys[i].key)
                    keys[i].down = event.type == SDL_KEYDOWN;
                if (keys[i].down) in->keyboard |= keys[i].button;
            }
            break;
        case SDL_CONTROLLERDEVICEREMOVED:
            if (!in->pad || event.cdevice.which != in->id) continue;
            in->interrupted = true;
            SDL_GameControllerClose(in->pad);
            in->pad = NULL;
            in->buttons = 0;
            in->x = in->y = 0;
            /* Fall through to select another connected controller. */
        case SDL_CONTROLLERDEVICEADDED:
            if (in->pad) continue;
            in->armed = false;
            connect_pad(in);
            break;
        case SDL_CONTROLLERAXISMOTION:
            if (!in->pad || event.caxis.which != in->id) continue;
            if (event.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX) in->x = event.caxis.value;
            else if (event.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY) in->y = event.caxis.value;
            else continue;
            break;
        case SDL_CONTROLLERBUTTONDOWN:
        case SDL_CONTROLLERBUTTONUP:
            if (!in->pad || event.cbutton.which != in->id ||
                event.cbutton.button >= SDL_CONTROLLER_BUTTON_MAX) continue;
            if (event.type == SDL_CONTROLLERBUTTONDOWN)
                in->buttons |= pad_buttons[event.cbutton.button];
            else
                in->buttons &= ~pad_buttons[event.cbutton.button];
            break;
        default:
            continue;
        }
        /* Consume each event, not just SDL's final snapshot: even a tap that
         * starts and ends within one frame has a rising edge. */
        uint32_t state = in->keyboard | pad_state(in);
        in->pressed |= state & ~in->held;
        in->held = state;
    }
    return true;
}

static void mix_audio(void *userdata, Uint8 *stream, int bytes)
{
    (void)userdata;
    sound_render((int16_t *)stream, bytes / (SOUND_CHANNELS * (int)sizeof(int16_t)));
}

static SDL_AudioDeviceID open_audio(void)
{
    SDL_AudioSpec format = {0};
    format.freq = SOUND_RATE;
    format.format = AUDIO_S16SYS;
    format.channels = SOUND_CHANNELS;
    format.samples = 512;
    format.callback = mix_audio;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0) return 0;
    SDL_AudioDeviceID id = SDL_OpenAudioDevice(NULL, 0, &format, NULL, 0);
    if (id) SDL_PauseAudioDevice(id, 0);
    return id;
}

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    static App app;
    Input input = {0};
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    SDL_Texture *texture = NULL;
    SDL_AudioDeviceID audio = 0;
    int status = 1;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) < 0) goto cleanup;
    window = SDL_CreateWindow("Shiba Strike", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!window) goto cleanup;
    renderer = SDL_CreateRenderer(window, -1, 0);
    if (!renderer || SDL_RenderSetLogicalSize(renderer, WIDTH, HEIGHT) < 0) goto cleanup;
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                                SDL_TEXTUREACCESS_STREAMING, WIDTH, HEIGHT);
    if (!texture) goto cleanup;

    audio = open_audio();
    if (!audio) fprintf(stderr, "Audio unavailable: %s\n", SDL_GetError());
    app_init(&app, (uint32_t)time(NULL) ^ (uint32_t)SDL_GetPerformanceCounter());
    /* Keep fractional milliseconds when pacing the 60 Hz loop. */
    uint64_t deadline = SDL_GetTicks64() * 60;
    while (poll_input(&input)) {
        uint64_t now = SDL_GetTicks64();
        if (input.interrupted && app.screen == PLAY) input.pressed = BTN_MENU;
        app_update(&app, input.pressed, input.held, now);
        if (app.quit) break;
        app_draw(&app, frame, now);
        if (SDL_UpdateTexture(texture, NULL, frame, WIDTH * sizeof(*frame)) < 0 ||
            SDL_RenderClear(renderer) < 0 || SDL_RenderCopy(renderer, texture, NULL, NULL) < 0)
            goto cleanup;
        SDL_RenderPresent(renderer);
        deadline += 1000;
        uint64_t end = SDL_GetTicks64() * 60;
        if (deadline > end) SDL_Delay((Uint32)((deadline - end) / 60));
        else deadline = end;
    }
    status = 0;
cleanup:
    if (status) fprintf(stderr, "Shiba Strike: %s\n", SDL_GetError());
    if (audio) SDL_CloseAudioDevice(audio);
    if (input.pad) SDL_GameControllerClose(input.pad);
    if (texture) SDL_DestroyTexture(texture);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return status;
}
