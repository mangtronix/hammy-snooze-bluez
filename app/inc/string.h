/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Michael Ang */
/* The firmware's string.h: memset, memcpy and memcmp are felucca-bsp's (chip/libc.c), strlen is core/compat.c's.
 * The host build uses the system's. */
#pragma once
#include <stddef.h>
void *memset(void *d, int c, unsigned n);
void *memcpy(void *d, const void *s, unsigned n);
int memcmp(const void *a, const void *b, unsigned n);
size_t strlen(const char *s);
