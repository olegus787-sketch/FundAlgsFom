#include "file_input.h"
#include <limits.h>
#include <string.h>

static int parse(const char *s, int base, long long *out) {
    if (!s || !out || base < 2 || base > 36) return 1;
    int negative = *s == '-';
    if (negative || *s == '+') ++s;
    if (!*s) return 1;
    long long value = 0, limit = negative ? LLONG_MIN : -LLONG_MAX;
    for (; *s; ++s) {
        int d;
        if (*s >= '0' && *s <= '9') d = *s - '0';
        else if (*s >= 'A' && *s <= 'Z') d = *s - 'A' + 10;
        else return 1;
        if (d >= base) return 1;
        if (value < (limit + d) / base) return 2;
        value = value * base - d;
    }
    *out = negative ? value : -value;
    return 0;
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
    int error = read_word(stdin, &word, &capacity) != 1 ||
                parse(word, 10, &base) || base < 2 || base > 36;
    while (!error) {
        if (read_word(stdin, &word, &capacity) != 1) { error = 1; break; }
        if (!strcmp(word, "Stop")) break;
        long long x;
        error = parse(word, (int)base, &x);
        if (error) break;
        if ((x > 0 && sum > LLONG_MAX - x) || (x < 0 && sum < LLONG_MIN - x)) {
            error = 2;
            break;
        }
        sum += x;
        if (!have_number || magnitude(x) > magnitude(max)) max = x;
        have_number = 1;
    }
    free(word);
    if (error) {
        fputs("Проверьте основание, числа, переполнение и наличие слова Stop.\n", stderr);
        return error;
    }
    if (!have_number) { puts("Нет чисел."); return 0; }
    int bases[] = {(int)base, 9, 18, 27, 36};
    puts("Основание | максимум по модулю | сумма");
    for (size_t i = 0; i < 5; ++i) {
        printf("%d | ", bases[i]);
        print_number(max, bases[i]);
        printf(" | ");
        print_number(sum, bases[i]);
        putchar('\n');
    }
    return 0;
}
