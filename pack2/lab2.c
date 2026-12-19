#include "records.h"
#include <math.h>
#include <inttypes.h>
#include <sys/stat.h>

typedef struct {
    uintmax_t id;
    char *name, *surname;
    long double salary, key;
} Employee;

static bool latin(const char *s) {
    if (!s || !*s) return false;
    for (; *s; s++)
        if (!isalpha((unsigned char)*s)) return false;
    return true;
}

static Status parse(char **f, Employee *e, long double eps) {
    if (!f || !e || !latin(f[1]) || !latin(f[2]) || eps <= 0) return INVALID;
    Status st = natural(f[0], UINTMAX_MAX, &e->id);
    if (st != OK) return st;
    char *end;
    if (strspn(f[3], "+-0123456789.eE") != strlen(f[3])) return INVALID;
    e->salary = strtold(f[3], &end);
    if (end == f[3] || *end || !isfinite(e->salary) || e->salary < 0) return INVALID;
    // Общая сетка точности сохраняет транзитивность сравнения в qsort.
    e->key = roundl(e->salary / eps);
    if (!isfinite(e->key)) return RANGE;
    st = copy_text(f[1], &e->name);
    if (st == OK) st = copy_text(f[2], &e->surname);
    if (st != OK) free(e->name);
    return st;
}

static int ascending(const void *x, const void *y) {
    const Employee *a = x, *b = y;
    if (a->key != b->key) return a->key > b->key ? 1 : -1;
    int cmp = strcmp(a->surname, b->surname);
    if (!cmp) cmp = strcmp(a->name, b->name);
    return cmp ? cmp : (a->id > b->id) - (a->id < b->id);
}
static int descending(const void *x, const void *y) { return ascending(y, x); }

static Status read_all(FILE *in, Employee **list, size_t *count) {
    if (!in || !list || !count) return INVALID;
    size_t cap = 0, len = 0;
    char *line = NULL, *f[4];
    Status st;
    while ((st = fields(in, &line, &len, f, 4)) == OK) {
        if (*count == cap) {
            void *p;
            st = grow(*list, &cap, sizeof(Employee), &p);
            if (st != OK) break;
            *list = p;
        }
        st = parse(f, &(*list)[*count], 1e-9L);
        if (st != OK) break;
        ++*count;
    }
    free(line);
    return st == END ? OK : st;
}

int main(int argc, char **argv) {
    if (argc != 4 || !strchr("-/", argv[2][0]) || !argv[2][0] || !argv[2][1] || argv[2][2] ||
        !strchr("ad", argv[2][1]))
        return finish(INVALID);
    struct stat a, b;
    if (stat(argv[1], &a) != 0) return finish(IO);
    if (stat(argv[3], &b) == 0 && a.st_dev == b.st_dev && a.st_ino == b.st_ino)
        return finish(INVALID);
    FILE *in = fopen(argv[1], "r");
    if (!in) return finish(IO);
    Employee *list = NULL;
    size_t n = 0;
    Status st = read_all(in, &list, &n);
    if (fclose(in)) st = IO;
    if (st == OK && n > 1)
        qsort(list, n, sizeof(*list), argv[2][1] == 'a' ? ascending : descending);
    FILE *out = st == OK ? fopen(argv[3], "w") : NULL;
    if (st == OK && !out) st = IO;
    for (size_t i = 0; i < n; ++i) {
        Employee e = list[i];
        if (st == OK &&
            fprintf(out, "%" PRIuMAX " %s %s %.18Lg\n", e.id, e.name, e.surname, e.salary) < 0)
            st = IO;
        free(e.name);
        free(e.surname);
    }
    if (out && fclose(out)) st = IO;
    free(list);
    return finish(st);
}
