#include "status.h"

static Status length(const char *s, size_t *n) {
    if (!s || !n) return INVALID;
    *n = 0;
    while (s[*n])
        ++*n;
    return OK;
}

static Status prepare(const char *s, char **out, size_t *n) {
    if (!out || length(s, n) != OK) return INVALID;
    *out = malloc(*n + 1);
    if (!*out) return MEMORY;
    (*out)[*n] = 0;
    return OK;
}

static Status reverse(const char *s, char **out) {
    size_t n;
    Status st = prepare(s, out, &n);
    if (st != OK) return st;
    for (size_t i = 0; i < n; ++i)
        (*out)[i] = s[n - i - 1];
    return OK;
}

static Status uppercase(const char *s, char **out) {
    size_t n;
    Status st = prepare(s, out, &n);
    if (st != OK) return st;
    for (size_t i = 0; i < n; ++i)
        (*out)[i] = i % 2 ? (char)toupper((unsigned char)s[i]) : s[i];
    return OK;
}

static Status group(const char *s, char **out) {
    size_t n, pos = 0;
    Status st = prepare(s, out, &n);
    if (st != OK) return st;
    for (int pass = 0; pass < 3; ++pass) {
        for (size_t i = 0; i < n; ++i) {
            unsigned char c = s[i];
            int kind = isdigit(c) ? 0 : isalpha(c) ? 1 : 2;
            if (kind == pass) (*out)[pos++] = s[i];
        }
    }
    return OK;
}

static Status shuffle(char *const *args, size_t count, unsigned seed, char **out) {
    if (!args || !count || !out) return INVALID;
    if (count > SIZE_MAX / sizeof(char *)) return RANGE;
    const char **order = malloc(count * sizeof(*order));
    if (!order) return MEMORY;
    size_t total = 0;
    for (size_t i = 0; i < count; ++i) {
        size_t len;
        order[i] = args[i ? i + 1 : 0];
        Status st = length(order[i], &len);
        if (st != OK || len >= SIZE_MAX - total) {
            free(order);
            return st == OK ? RANGE : st;
        }
        total += len;
    }
    srand(seed);
    for (size_t i = count; i > 1; --i) {
        size_t j = (size_t)rand() % i;
        const char *tmp = order[j];
        order[j] = order[i - 1];
        order[i - 1] = tmp;
    }
    *out = malloc(total + 1);
    if (*out) {
        char *p = *out;
        for (size_t i = 0; i < count; ++i)
            for (const char *q = order[i]; *q; ++q)
                *p++ = *q;
        *p = 0;
    }
    free(order);
    return *out ? OK : MEMORY;
}

int main(int argc, char **argv) {
    if (argc < 3 || argv[1][0] != '-' || !argv[1][1] || argv[1][2]) return finish(INVALID);
    char flag = argv[1][1];
    if (flag == 'c' ? argc < 4 : argc != 3) return finish(INVALID);
    char *result = NULL;
    Status st;
    size_t n;
    uintmax_t seed;
    switch (flag) {
    case 'l':
        st = length(argv[2], &n);
        if (st == OK && printf("%zu\n", n) < 0) st = IO;
        break;
    case 'r':
        st = reverse(argv[2], &result);
        break;
    case 'n':
        st = group(argv[2], &result);
        break;
    case 'u':
        st = uppercase(argv[2], &result);
        break;
    case 'c':
        st = natural(argv[3], UINT_MAX, &seed);
        if (st == OK) st = shuffle(argv + 2, argc - 3, (unsigned)seed, &result);
        break;
    default:
        st = INVALID;
    }
    if (st == OK && result && puts(result) == EOF) st = IO;
    free(result);
    return finish(st);
}
