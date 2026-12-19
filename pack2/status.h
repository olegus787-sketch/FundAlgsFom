#ifndef STATUS_H
#define STATUS_H
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <limits.h>
#include <stdbool.h>
#include <ctype.h>
#include <stdarg.h>

typedef enum { OK, INVALID, RANGE, MEMORY, IO, END } Status;

static inline int finish(Status s) {
    if (fflush(stdout) == EOF) s = IO;
    switch (s) {
    case OK:
        return 0;
    case INVALID:
        fputs("Invalid input\n", stderr);
        break;
    case RANGE:
        fputs("Out of range\n", stderr);
        break;
    case MEMORY:
        fputs("Out of memory\n", stderr);
        break;
    case IO:
        fputs("I/O error\n", stderr);
        break;
    case END:
        fputs("Unexpected end of input\n", stderr);
        break;
    }
    return s;
}

static inline Status natural(const char *s, uintmax_t max, uintmax_t *out) {
    if (!s || !out) return INVALID;
    if (*s == '+') ++s;
    if (!*s) return INVALID;
    uintmax_t value = 0;
    for (; *s; ++s) {
        if (*s < '0' || *s > '9') return INVALID;
        unsigned d = *s - '0';
        if (d > max || value > (max - d) / 10) return RANGE;
        value = value * 10 + d;
    }
    *out = value;
    return OK;
}

static inline Status grow(void *old, size_t *cap, size_t size, void **out) {
    if (!cap || !out || !size) return INVALID;
    if (*cap > SIZE_MAX / 2) return RANGE;
    size_t next = *cap ? *cap * 2 : 16;
    if (next > SIZE_MAX / size) return RANGE;
    void *p = realloc(old, next * size);
    if (!p) return MEMORY;
    *out = p;
    *cap = next;
    return OK;
}
#endif
