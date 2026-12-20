/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "native_platform.h"
#include "app.h"
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

extern uint64_t sceKernelGetProcessTime(void);
extern int shibastrike_native_log(const char *, size_t);

_Static_assert(FIELD_W * 3 == PLATFORM_WIDTH && FIELD_H * 3 == PLATFORM_HEIGHT &&
               PLATFORM_STRIDE == PLATFORM_WIDTH, "3x playfield must fill VideoOut");

static volatile sig_atomic_t stopping;
static void request_stop(int signal_number) { stopping = signal_number; }
static void log_message(const char *message)
{
    shibastrike_native_log(message, strlen(message));
    shibastrike_native_log("\n", 1);
}

int main(void)
{
    int result = 1;
    static App app;
    uint64_t frames = 0;
    log_message("Shiba Strike: native VideoOut");
    if (signal(SIGTERM, request_stop) == SIG_ERR) {
        log_message("Cannot install termination handler");
        return 1;
    }
    if (platform_open() < 0) {
        log_message(platform_error());
        goto cleanup;
    }
    app_init(&app, (uint32_t)time(NULL) ^ (uint32_t)sceKernelGetProcessTime());
    while (!stopping) {
        /* platform_present waits for each flip; no second pacing delay. */
        uint64_t now_ms = sceKernelGetProcessTime() / 1000;
        uint32_t pressed, held;
        if (platform_read_input(&pressed, &held) < 0) {
            log_message(platform_error());
            goto cleanup;
        }
        app_update(&app, pressed, held, now_ms);
        if (app.quit) break;
        app_draw(&app, platform_pixels(), now_ms);
        if (platform_present() < 0) {
            log_message(platform_error());
            goto cleanup;
        }
        if (++frames == 1) log_message("First Shiba Strike frame presented");
    }
    result = 0;
cleanup:
    platform_close();
    char message[96];
    snprintf(message, sizeof(message), "Shiba Strike exit: status=%d, frames=%llu",
             result, (unsigned long long)frames);
    log_message(message);
    return result;
}
