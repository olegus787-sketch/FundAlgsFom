#ifndef FILE_INPUT_H
#define FILE_INPUT_H
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

static inline int same_file(const char *left, const char *right) {
    struct stat a, b;
    return stat(left, &a) == 0 && stat(right, &b) == 0 &&
           a.st_dev == b.st_dev && a.st_ino == b.st_ino;
}

static inline int read_word(FILE *in, char **word, size_t *capacity) {
    if (!in || !word || !capacity) return -1;
    int c;
    do { c = fgetc(in); } while (c != EOF && isspace(c));
    if (c == EOF) return ferror(in) ? -1 : 0;
    size_t n = 0;
    while (c != EOF && !isspace(c)) {
        if (!c) return -1;
        if (n + 1 >= *capacity) {
            if (*capacity > SIZE_MAX / 2) return -1;
            size_t next = *capacity ? *capacity * 2 : 32;
            char *tmp = realloc(*word, next);
            if (!tmp) return -1;
            *word = tmp;
            *capacity = next;
        }
        (*word)[n++] = (char)c;
        c = fgetc(in);
    }
    (*word)[n] = '\0';
    return ferror(in) ? -1 : 1;
}
#endif
