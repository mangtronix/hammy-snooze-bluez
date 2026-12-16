/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Michael Ang */
/* The firmware's stdio.h: formatting only (core/compat.c) */
#pragma once
#include <stdarg.h>
#include <stddef.h>
int vsnprintf(char *b, size_t n, const char *f, va_list ap);
int snprintf(char *b, size_t n, const char *f, ...);
