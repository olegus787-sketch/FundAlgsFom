#include "file_input.h"
#include <limits.h>
#include <string.h>

static Status parse(const char *s, int base, long long *out) {
    if (!s || !out || base < 2 || base > 36) return INVALID;
    int negative = *s == '-';
    if (negative || *s == '+') ++s;
    if (!*s) return INVALID;
    long long value = 0, limit = negative ? LLONG_MIN : -LLONG_MAX;
    for (; *s; ++s) {
        int d;
        if (*s >= '0' && *s <= '9') d = *s - '0';
        else if (*s >= 'A' && *s <= 'Z') d = *s - 'A' + 10;
        else return INVALID;
        if (d >= base) return INVALID;
        if (value < (limit + d) / base) return OVERFLOW;
        value = value * base - d;
    }
    *out = negative ? value : -value;
    return OK;
}

static unsigned long long magnitude(long long x) {
    return x < 0 ? 0ULL - (unsigned long long)x : (unsigned long long)x;
}

static void print_number(long long x, int base) {
    char digits[sizeof x * CHAR_BIT];
    size_t n = 0;
    unsigned long long value = magnitude(x);
    do {
        digits[n++] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"[value % base];
        value /= base;
    } while (value);
    if (x < 0) putchar('-');
    while (n) putchar(digits[--n]);
}

int main(void) {
    char *word = NULL;
    size_t capacity = 0;
    long long base = 0, sum = 0, max = 0;
    int have_number = 0;
    Status error = read_word(stdin, &word, &capacity);
    if (error == OK) error = parse(word, 10, &base);
    if (error == OK && (base < 2 || base > 36)) error = INVALID;
    while (error == OK) {
        error = read_word(stdin, &word, &capacity);
        if (error != OK) break;
        if (!strcmp(word, "Stop")) break;
        long long x;
        error = parse(word, (int)base, &x);
        if (error != OK) break;
        if ((x > 0 && sum > LLONG_MAX - x) || (x < 0 && sum < LLONG_MIN - x)) {
            error = OVERFLOW;
            break;
        }
        sum += x;
        if (!have_number || magnitude(x) > magnitude(max)) max = x;
        have_number = 1;
    }
    free(word);
    if (error != OK) {
        report_error(error);
        return error;
    }
    if (!have_number) { puts("Нет чисел."); return OK; }
    int bases[] = {(int)base, 9, 18, 27, 36};
    puts("Основание | максимум по модулю | сумма");
    for (size_t i = 0; i < 5; ++i) {
        printf("%d | ", bases[i]);
        print_number(max, bases[i]);
        printf(" | ");
        print_number(sum, bases[i]);
        putchar('\n');
    }
    return OK;
}
