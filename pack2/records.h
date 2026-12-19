#ifndef RECORDS_H
#define RECORDS_H
#include "status.h"
#include <string.h>

static inline Status fields(FILE *in, char **line, size_t *cap, char **parts, size_t count) {
    if (!in || !line || !cap || !parts || !count) return INVALID;
    size_t n = 0;
    int c;
    while ((c = fgetc(in)) != EOF && c != '\n') {
        if (!c) return INVALID;
        if (n + 1 >= *cap) {
            void *p;
            Status st = grow(*line, cap, 1, &p);
            if (st != OK) return st;
            *line = p;
        }
        (*line)[n++] = (char)c;
    }
    if (ferror(in)) return IO;
    if (!n) return c == EOF ? END : INVALID;
    (*line)[n] = 0;
    char *p = *line;
    size_t k = 0;
    while (*p) {
        while (isspace((unsigned char)*p))
            ++p;
        if (!*p) break;
        if (k == count) return INVALID;
        parts[k++] = p;
        while (*p && !isspace((unsigned char)*p))
            ++p;
        if (*p) *p++ = 0;
    }
    return k == count ? OK : INVALID;
}

static inline Status copy_text(const char *s, char **out) {
    if (!s || !out) return INVALID;
    *out = malloc(strlen(s) + 1);
    if (!*out) return MEMORY;
    strcpy(*out, s);
    return OK;
}
#endif
