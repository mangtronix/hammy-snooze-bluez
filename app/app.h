/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Michael Ang */
/* Hammy Snooze Bluez as an fm1-base firmware: the core (hammy/) on the FM-1's own panel, screen, LEDs and sound.
 * This header is the app's half of fm1-base's contract (device/unity.c, host/plat_host.c). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "HAMMY"
#define APP_SPLASH_RGB RGB(255, 150, 190)
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_CANVAS_PX (240u * 240u)      /* the whole screen: hammy_draw paints a full frame (gfx.c's cv_px) */

/* the store: the platform's panel calibration, and what Hammy remembers (who is asleep, in which look). Offsets inside the data
 * area, two 4 KiB sectors each. OBJ_PANEL stays 0: an object's number is in its record */
enum { OBJ_PANEL, OBJ_STATE, OBJ_NOBJ };
#define APP_STORE_MAP {0xDC000u, 0xD0000u}

/* the contract: the platform calls these */
void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

/* the host simulator's checks: chord, preset, fx, look, character, key, minor, key_pick, playing, play_red,
 * underruns */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
