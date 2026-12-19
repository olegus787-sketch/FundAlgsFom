#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

typedef enum { OK, INVALID, NO_MEMORY } Status;

static Status parse_int(const char *s, int *out) {
    if (!s || !out) return INVALID;
    int negative = (*s == '-');
    if (negative || *s == '+') ++s;
    if (!*s) return INVALID;
    int value = 0, limit = negative ? INT_MIN : -INT_MAX;
    while (*s) {
        if (*s < '0' || *s > '9') return INVALID;
        int digit = *s++ - '0';
        if (value < (limit + digit) / 10) return INVALID;
        value = value * 10 - digit;
    }
    *out = negative ? value : -value;
    return OK;
}

static Status fill(int *values, size_t n, int low, int high) {
    if (!values || !n || low > high) return INVALID;
    long long width = (long long)high - low + 1;
    for (size_t i = 0; i < n; ++i) {
        long long sample = (long long)rand() * (RAND_MAX + 1LL) + rand();
        values[i] = (int)(low + sample % width);
    }
    return OK;
}

static Status swap_extremes(int *values, size_t n) {
    if (!values || !n) return INVALID;
    size_t smallest = 0, largest = 0;
    for (size_t i = 1; i < n; ++i) {
        if (values[i] < values[smallest]) smallest = i;
        if (values[i] > values[largest]) largest = i;
    }
    int temp = values[smallest];
    values[smallest] = values[largest];
    values[largest] = temp;
    return OK;
}

static Status build_c(const int *a, size_t na, const int *b, size_t nb, int *c) {
    if (!a || !b || !c || !na || !nb) return INVALID;
    for (size_t i = 0; i < na; ++i)
        if (a[i] < -1000 || a[i] > 1000) return INVALID;
    for (size_t j = 0; j < nb; ++j)
        if (b[j] < -1000 || b[j] > 1000) return INVALID;
    for (size_t i = 0; i < na; ++i) {
        int nearest = b[0];
        for (size_t j = 1; j < nb && nearest != a[i]; ++j) {
            if (abs(a[i] - b[j]) < abs(a[i] - nearest)) nearest = b[j];
        }
        c[i] = a[i] + nearest;
    }
    return OK;
}

static Status show(const char *name, const int *v, size_t n) {
    if (!name || !v || !n) return INVALID;
    printf("%s (%zu):", name, n);
    size_t shown = n < 10 ? n : 10;
    for (size_t i = 0; i < shown; ++i) printf(" %d", v[i]);
    puts(n > shown ? " ..." : "");
    return OK;
}

static Status dynamic_example(void) {
    size_t na = 10 + rand() % 9991, nb = 10 + rand() % 9991;
    int *a = malloc(na * sizeof *a);
    int *b = malloc(nb * sizeof *b);
    int *c = malloc(na * sizeof *c);
    Status status = NO_MEMORY;
    if (a && b && c) {
        status = fill(a, na, -1000, 1000);
        if (status == OK) status = fill(b, nb, -1000, 1000);
        if (status == OK) status = build_c(a, na, b, nb, c);
        if (status == OK) {
            show("A", a, na);
            show("B", b, nb);
            show("C", c, na);
        }
    }
    free(c);
    free(b);
    free(a);
    return status;
}

int main(int argc, char **argv) {
    int low, high, values[10];
    if (argc != 3 || parse_int(argv[1], &low) != OK ||
        parse_int(argv[2], &high) != OK || low > high) {
        fputs("Пример: ./lab1_9 -5 8 (левая граница <= правой)\n", stderr);
        return INVALID;
    }
    srand((unsigned)time(NULL));
    if (fill(values, 10, low, high) != OK) return INVALID;
    show("До обмена", values, 10);
    if (swap_extremes(values, 10) != OK) return INVALID;
    show("После обмена", values, 10);
    Status status = dynamic_example();
    if (status == NO_MEMORY) fputs("Недостаточно памяти.\n", stderr);
    return status;
}
