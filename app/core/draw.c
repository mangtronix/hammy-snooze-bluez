/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Michael Ang */
/* the core's screen, unchanged; on the device its small canvas (29 KB) goes in fm1-base's pool, not .bss */
#ifndef PLAT_HOST
#define HAMMY_BIG __attribute__((section(".pool")))
#endif
#include "../../hammy/src/draw.c"
