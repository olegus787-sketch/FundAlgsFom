#ifndef FILE_INPUT_H
#define FILE_INPUT_H
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

typedef enum { OK, INVALID, OVERFLOW, NO_MEMORY, IO_ERROR, END_OF_INPUT } Status;

static inline void report_error(Status status) {
    switch (status) {
    case OK: break;
    case INVALID: fputs("Некорректные входные данные.\n", stderr); break;
    case OVERFLOW: fputs("Переполнение.\n", stderr); break;
    case NO_MEMORY: fputs("Недостаточно памяти.\n", stderr); break;
    case IO_ERROR: fputs("Ошибка чтения или записи файла.\n", stderr); break;
    case END_OF_INPUT: fputs("Неожиданный конец ввода.\n", stderr); break;
    }
}

static inline int same_file(const char *left, const char *right) {
    struct stat a, b;
    return stat(left, &a) == 0 && stat(right, &b) == 0 &&
           a.st_dev == b.st_dev && a.st_ino == b.st_ino;
}

static inline Status read_word(FILE *in, char **word, size_t *capacity) {
    if (!in || !word || !capacity) return INVALID;
    int c;
    do { c = fgetc(in); } while (c != EOF && isspace(c));
    if (c == EOF) return ferror(in) ? IO_ERROR : END_OF_INPUT;
    size_t n = 0;
    while (c != EOF && !isspace(c)) {
        if (!c) return INVALID;
        if (n + 1 >= *capacity) {
            if (*capacity > SIZE_MAX / 2) return OVERFLOW;
            size_t next = *capacity ? *capacity * 2 : 32;
            char *tmp = realloc(*word, next);
            if (!tmp) return NO_MEMORY;
            *word = tmp;
            *capacity = next;
        }
        (*word)[n++] = (char)c;
        c = fgetc(in);
    }
    (*word)[n] = '\0';
    return ferror(in) ? IO_ERROR : OK;
}
#endif
