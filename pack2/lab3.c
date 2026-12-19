#include "status.h"
#include <string.h>

typedef struct {
    size_t line, column;
} Position;
typedef Status (*Visitor)(const char *, Position);

static Status show(const char *path, Position pos) {
    if (!path) return INVALID;
    return printf("%s %zu %zu\n", path, pos.line, pos.column) < 0 ? IO : OK;
}

static Status search_file(FILE *in, const char *path, const char *pattern, size_t n,
                          const size_t *prefix, Position *ring, Visitor visit) {
    if (!in || !path || !pattern || !n || !prefix || !ring || !visit) return INVALID;
    size_t k = 0, next = 0;
    Position pos = {1, 1};
    int c;
    while ((c = fgetc(in)) != EOF) {
        ring[next] = pos;
        next = (next + 1) % n;
        while (k && c != (unsigned char)pattern[k])
            k = prefix[k - 1];
        if (c == (unsigned char)pattern[k]) ++k;
        if (k == n) {
            Status st = visit(path, ring[next]);
            if (st != OK) return st;
            k = prefix[k - 1];
        }
        if (c == '\n') {
            if (pos.line == SIZE_MAX) return RANGE;
            ++pos.line;
            pos.column = 1;
        } else {
            if (pos.column == SIZE_MAX) return RANGE;
            ++pos.column;
        }
    }
    return ferror(in) ? IO : OK;
}

static Status search(Visitor visit, const char *pattern, int count, ...) {
    if (!visit || !pattern || !*pattern || count < 1) return INVALID;
    size_t n = strlen(pattern);
    if (n > SIZE_MAX / sizeof(Position)) return RANGE;
    Position *ring = malloc(n * sizeof(*ring));
    size_t *prefix = calloc(n, sizeof(*prefix));
    if (!ring || !prefix) {
        free(ring);
        free(prefix);
        return MEMORY;
    }
    // Префиксная функция КМП позволяет найти и пересекающиеся совпадения.
    for (size_t i = 1, k = 0; i < n; i++) {
        while (k && pattern[i] != pattern[k])
            k = prefix[k - 1];
        if (pattern[i] == pattern[k]) ++k;
        prefix[i] = k;
    }
    Status result = OK;
    va_list ap;
    va_start(ap, count);
    for (int i = 0; i < count; i++) {
        const char *path = va_arg(ap, char *);
        if (!path || !*path) {
            result = INVALID;
            continue;
        }
        FILE *in = fopen(path, "rb");
        if (!in) {
            result = IO;
            continue;
        }
        Status st = search_file(in, path, pattern, n, prefix, ring, visit);
        if (fclose(in)) st = IO;
        if (st != OK) result = st;
    }
    va_end(ap);
    free(prefix);
    free(ring);
    return result;
}

int main(int argc, char **argv) {
    if (argc < 3) return finish(INVALID);
    Status result = OK;
    int i = 2;
    while (i < argc) {
        Status st;
        if (argc - i >= 2) {
            st = search(show, argv[1], 2, argv[i], argv[i + 1]);
            i += 2;
        } else {
            st = search(show, argv[1], 1, argv[i]);
            ++i;
        }
        if (st != OK) result = st;
    }
    return finish(result);
}
