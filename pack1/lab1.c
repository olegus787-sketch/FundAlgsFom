#include <limits.h>
#include <stdio.h>
#include <string.h>

static int read_number(const char *s, unsigned long long *x) {
    if (!s || !x) return 1;
    if (*s == '+') ++s;
    if (!*s) return 1;
    *x = 0;
    while (*s) {
        if (*s < '0' || *s > '9') return 1;
        unsigned digit = *s++ - '0';
        if (*x > (ULLONG_MAX - digit) / 10) return 2;
        *x = *x * 10 + digit;
    }
    return 0;
}

static int is_prime(unsigned long long x) {
    if (x < 2) return 0;
    if (x % 2 == 0) return x == 2;
    for (unsigned long long d = 3; d <= x / d; d += 2)
        if (x % d == 0) return 0;
    return 1;
}

int main(int argc, char **argv) {
    if (argc != 3 || strlen(argv[2]) != 2 ||
        (argv[2][0] != '-' && argv[2][0] != '/')) {
        fputs("Пример: ./lab1 25 -h\n", stderr);
        return 1;
    }
    const char *number = argv[1];
    int negative = *number == '-';
    unsigned long long x;
    if (negative && number[1] == '+') { fputs("Лишний знак.\n", stderr); return 1; }
    int status = read_number(number + negative, &x);
    char flag = argv[2][1];
    if (status || (negative && flag != 's' && flag != 'p')) {
        fputs("Недопустимое число.\n", stderr);
        return 1;
    }

    switch (flag) {
    case 'h':
        if (x == 0) { fputs("Делитель должен быть положительным.\n", stderr); return 1; }
        if (x > 100) puts("Нет кратных от 1 до 100.");
        for (unsigned long long i = x; i <= 100; i += x)
            printf("%llu%c", i, i + x > 100 ? '\n' : ' ');
        break;
    case 'p':
        if (negative || x < 2) puts("Ни простое, ни составное.");
        else puts(is_prime(x) ? "Простое." : "Составное.");
        break;
    case 's': {
        char digits[sizeof x * CHAR_BIT + 1];
        snprintf(digits, sizeof digits, "%llX", x);
        if (negative && x) printf("- ");
        for (int i = 0; digits[i]; ++i)
            printf("%c%c", digits[i], digits[i + 1] ? ' ' : '\n');
        break;
    }
    case 'e':
        if (x < 1 || x > 10) { fputs("Нужно число от 1 до 10.\n", stderr); return 1; }
        for (unsigned base = 1; base <= 10; ++base) {
            unsigned long long power = 1;
            printf("%2u |", base);
            for (unsigned exponent = 1; exponent <= x; ++exponent) {
                power *= base;
                printf(" %llu", power);
            }
            putchar('\n');
        }
        break;
    case 'a': {
        unsigned long long a = x, b = x / 2 + 1;
        if (x % 2 == 0) {
            a = x / 2;
            b = x + 1;
        }
        if (a > ULLONG_MAX / b) { fputs("Переполнение суммы.\n", stderr); return 2; }
        printf("%llu\n", a * b);
        break;
    }
    case 'f': {
        unsigned long long product = 1;
        for (unsigned long long i = 2; i <= x; ++i) {
            if (product > ULLONG_MAX / i) { fputs("Переполнение факториала.\n", stderr); return 2; }
            product *= i;
        }
        printf("%llu\n", product);
        break;
    }
    default: fputs("Неизвестный флаг.\n", stderr); return 1;
    }
    return 0;
}
