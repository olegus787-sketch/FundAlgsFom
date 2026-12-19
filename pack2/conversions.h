#ifndef CONVERSIONS_H
#define CONVERSIONS_H
#include "status.h"
#include <string.h>
#include <inttypes.h>
#include <stddef.h>
#include <wchar.h>
#include <sys/types.h>

static inline int radix(int base) { return base >= 2 && base <= 36 ? base : 10; }
static inline int digit(int c, bool upper) {
    if (c >= '0' && c <= '9') return c - '0';
    int a = upper ? 'A' : 'a';
    return c >= a && c <= a + 25 ? c - a + 10 : -1;
}

static inline Status parse_base(const char *s, int base, bool upper, int *out) {
    if (!s || !out) return INVALID;
    base = radix(base);
    bool neg = *s == '-';
    if (neg || *s == '+') ++s;
    if (!*s) return INVALID;
    int limit = neg ? INT_MIN : -INT_MAX, v = 0;
    while (*s) {
        int d = digit(*s++, upper);
        if (d < 0 || d >= base) return INVALID;
        if (v < (limit + d) / base) return RANGE;
        v = v * base - d;
    }
    *out = neg ? v : -v;
    return OK;
}

static inline int roman_digit(int c) {
    switch (c) {
    case 'I':
        return 1;
    case 'V':
        return 5;
    case 'X':
        return 10;
    case 'L':
        return 50;
    case 'C':
        return 100;
    case 'D':
        return 500;
    case 'M':
        return 1000;
    default:
        return 0;
    }
}

static inline size_t fibonacci(unsigned *f) {
    f[0] = 1;
    f[1] = 2;
    size_t n = 2;
    while (f[n - 1] <= UINT_MAX - f[n - 2]) {
        f[n] = f[n - 1] + f[n - 2];
        ++n;
    }
    return n;
}

typedef enum { NORMAL, HH, H, L, LL, J, Z, T, BIG_L } Length;
static inline Length modifier(const char **s) {
    const char *p = *s;
    switch (*p) {
    case 'h':
        *s += 1 + (p[1] == 'h');
        return p[1] == 'h' ? HH : H;
    case 'l':
        *s += 1 + (p[1] == 'l');
        return p[1] == 'l' ? LL : L;
    case 'j':
        ++*s;
        return J;
    case 'z':
        ++*s;
        return Z;
    case 't':
        ++*s;
        return T;
    case 'L':
        ++*s;
        return BIG_L;
    default:
        return NORMAL;
    }
}

static inline Status store_count(va_list *ap, Length len, int count) {
    if (!ap) return INVALID;
#define STORE(type)                                                                                \
    do {                                                                                           \
        type *p = va_arg(*ap, type *);                                                             \
        if (!p) return INVALID;                                                                    \
        *p = (type)count;                                                                          \
    } while (0)
    switch (len) {
    case HH:
        STORE(signed char);
        break;
    case H:
        STORE(short);
        break;
    case L:
        STORE(long);
        break;
    case LL:
        STORE(long long);
        break;
    case J:
        STORE(intmax_t);
        break;
    case Z:
        STORE(ssize_t);
        break;
    case T:
        STORE(ptrdiff_t);
        break;
    case NORMAL:
        STORE(int);
        break;
    default:
        return INVALID;
    }
#undef STORE
    return OK;
}
#endif
