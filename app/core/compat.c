/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Michael Ang */
/* The few C library calls Hammy makes, for the firmware (the FM-1 build links no C library; felucca-bsp chip/libc.c
 * gives memset, memcpy and memcmp). The host build uses the system's, so this file is empty there.
 *
 * Formatting: %d %i %u %x %X %c %s %p %%, with the flags - + 0 space, a width and a precision (numbers or *), and
 * l / h / z taken as int-sized (the FM-1 is 32-bit). */
#ifndef PLAT_HOST
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#include "inc/stdio.h"
#include "inc/string.h"

size_t strlen(const char *s)
{
    const char *p = s;
    while (*p)
        p++;
    return (size_t)(p - s);
}

/* ------------------------------------------------------------- formatting --- */
typedef struct {
    char *b;
    size_t n, at;                         /* buffer size, characters produced (also past the end) */
} out_t;

static void put(out_t *o, char c)
{
    if (o->at + 1u < o->n)
        o->b[o->at] = c;
    o->at++;
}

static void pad(out_t *o, char c, int k)
{
    while (k-- > 0)
        put(o, c);
}

int vsnprintf(char *b, size_t n, const char *f, va_list ap)
{
    out_t o = {b, n, 0};
    for (; *f; f++) {
        int left = 0, plus = 0, space = 0, zero = 0, width = 0, prec = -1, len = 0, i;
        char tmp[12], sign = 0;
        const char *s = tmp;
        if (*f != '%') {
            put(&o, *f);
            continue;
        }
        for (f++;; f++) {
            if (*f == '-')
                left = 1;
            else if (*f == '+')
                plus = 1;
            else if (*f == ' ')
                space = 1;
            else if (*f == '0')
                zero = 1;
            else
                break;
        }
        if (*f == '*') {
            width = va_arg(ap, int);
            if (width < 0)
                left = 1, width = -width;
            f++;
        }
        for (; *f >= '0' && *f <= '9'; f++)
            width = width * 10 + (*f - '0');
        if (*f == '.') {
            prec = 0;
            if (*++f == '*') {
                prec = va_arg(ap, int);
                f++;
            }
            for (; *f >= '0' && *f <= '9'; f++)
                prec = prec * 10 + (*f - '0');
        }
        while (*f == 'l' || *f == 'h' || *f == 'z')
            f++;
        switch (*f) {
        case 'd':
        case 'i':
        case 'u':
        case 'x':
        case 'X':
        case 'p': {
            uint32_t v, base = (*f == 'x' || *f == 'X' || *f == 'p') ? 16u : 10u;
            const char *dig = *f == 'X' ? "0123456789ABCDEF" : "0123456789abcdef";
            if (*f == 'd' || *f == 'i') {
                int32_t sv = va_arg(ap, int32_t);
                v = sv < 0 ? 0u - (uint32_t)sv : (uint32_t)sv;
                sign = sv < 0 ? '-' : plus ? '+' : space ? ' ' : 0;
            } else if (*f == 'p') {
                v = (uint32_t)(uintptr_t)va_arg(ap, void *);
            } else {
                v = va_arg(ap, uint32_t);
            }
            i = (int)sizeof tmp;
            do
                tmp[--i] = dig[v % base];
            while ((v /= base) != 0u);
            s = tmp + i;
            len = (int)sizeof tmp - i;
            break;
        }
        case 'c':
            tmp[0] = (char)va_arg(ap, int);
            len = 1;
            break;
        case 's':
            s = va_arg(ap, const char *);
            if (!s)
                s = "(null)";
            for (len = 0; s[len] && (prec < 0 || len < prec); len++)
                ;
            break;
        case '%':
            put(&o, '%');
            continue;
        default:                          /* not ours: shown as it was written */
            put(&o, '%');
            if (!*f)
                f--;
            else
                put(&o, *f);
            continue;
        }
        {
            int body = len + (sign ? 1 : 0), fill = width > body ? width - body : 0;
            if (!left && !zero)
                pad(&o, ' ', fill);
            if (sign)
                put(&o, sign);
            if (!left && zero)
                pad(&o, '0', fill);
            for (i = 0; i < len; i++)
                put(&o, s[i]);
            if (left)
                pad(&o, ' ', fill);
        }
    }
    if (n)
        b[o.at < n ? o.at : n - 1u] = 0;
    return (int)o.at;
}

int snprintf(char *b, size_t n, const char *f, ...)
{
    va_list ap;
    int r;
    va_start(ap, f);
    r = vsnprintf(b, n, f, ap);
    va_end(ap);
    return r;
}

#endif

/* 64-bit division (the core's clock is in frames, a uint64_t), which the link has no runtime for: shift and
 * subtract, a few times a block */
#ifndef PLAT_HOST
uint64_t __udivmoddi4(uint64_t n, uint64_t d, uint64_t *rem);
uint64_t __udivdi3(uint64_t n, uint64_t d);
uint64_t __umoddi3(uint64_t n, uint64_t d);
uint64_t __udivmoddi4(uint64_t n, uint64_t d, uint64_t *rem)
{
    uint64_t q = 0, r = 0;
    int i;
    if (d == 0u) {                        /* (never asked; no trap) */
        if (rem)
            *rem = 0;
        return ~(uint64_t)0;
    }
    if ((n >> 32) == 0u && (d >> 32) == 0u) {   /* the common case: 32 bits on both sides */
        uint32_t n32 = (uint32_t)n, d32 = (uint32_t)d;
        if (rem)
            *rem = n32 % d32;
        return n32 / d32;
    }
    for (i = 63; i >= 0; i--) {
        r = r << 1 | (n >> i & 1u);
        if (r >= d) {
            r -= d;
            q |= (uint64_t)1 << i;
        }
    }
    if (rem)
        *rem = r;
    return q;
}
uint64_t __udivdi3(uint64_t n, uint64_t d) { return __udivmoddi4(n, d, 0); }
uint64_t __umoddi3(uint64_t n, uint64_t d)
{
    uint64_t r;
    __udivmoddi4(n, d, &r);
    return r;
}
#endif
