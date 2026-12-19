#include "records.h"
#include <inttypes.h>

typedef struct {
    char *name;
    size_t size;
    uintmax_t importance;
} File;
typedef struct {
    File *files;
    size_t count, size;
    uintmax_t importance;
} Backup;

static Status choose(const File *files, size_t n, size_t capacity, Backup *out) {
    if (!files || !n || !out) return INVALID;
    *out = (Backup){0};
    size_t bound = 0, unit = 0;
    bool all_fit = true;
    for (size_t i = 0; i < n; i++) {
        if (!files[i].name || !*files[i].name || !files[i].size) return INVALID;
        if (files[i].size <= capacity) {
            size_t b = files[i].size;
            while (b) {
                size_t rem = unit % b;
                unit = b;
                b = rem;
            }
            if (files[i].size > capacity - bound) {
                bound = capacity;
                all_fit = false;
            } else
                bound += files[i].size;
        }
    }
    if (!bound) return OK;
    if (n > SIZE_MAX / sizeof(File)) return RANGE;
    if (all_fit) {
        File *items = malloc(n * sizeof(File));
        if (!items) return MEMORY;
        size_t k = 0;
        uintmax_t value = 0;
        for (size_t i = 0; i < n; ++i) {
            if (files[i].size > capacity) continue;
            if (value > UINTMAX_MAX - files[i].importance) {
                free(items);
                return RANGE;
            }
            items[k++] = files[i];
            value += files[i].importance;
        }
        *out = (Backup){items, k, bound, value};
        return OK;
    }
    // Делим вместимость и размеры на их общую единицу.
    bound /= unit;
    if (bound == SIZE_MAX || bound + 1 > SIZE_MAX / n || bound + 1 > SIZE_MAX / sizeof(uintmax_t) ||
        n > SIZE_MAX / sizeof(File))
        return RANGE;
    size_t width = bound + 1;
    uintmax_t *best = calloc(width, sizeof(*best));
    unsigned char *take = calloc(n, width);
    File *selected = malloc(n * sizeof(File));
    Status st = (!best || !take || !selected) ? MEMORY : OK;
    for (size_t i = 0; i < n && st == OK; ++i) {
        if (files[i].size > capacity) continue;
        size_t size = files[i].size / unit;
        // Обход справа налево запрещает повторный выбор текущего файла.
        for (size_t j = bound; j >= size; --j) {
            if (best[j - size] > UINTMAX_MAX - files[i].importance) {
                st = RANGE;
                break;
            }
            uintmax_t candidate = best[j - size] + files[i].importance;
            if (candidate > best[j]) {
                best[j] = candidate;
                take[i * width + j] = 1;
            }
        }
    }
    if (st == OK) {
        size_t j = bound, k = n;
        for (size_t i = n; i-- > 0;)
            if (take[i * width + j]) {
                selected[--k] = files[i];
                j -= files[i].size / unit;
            }
        memmove(selected, selected + k, (n - k) * sizeof(*selected));
        *out = (Backup){selected, n - k, (bound - j) * unit, best[bound]};
    } else
        free(selected);
    free(best);
    free(take);
    return st;
}

static Status read_file(char **f, File *files, size_t i) {
    if (!f || !files) return INVALID;
    for (size_t j = 0; j < i; ++j)
        if (!strcmp(files[j].name, f[0])) return INVALID;
    uintmax_t size;
    Status st = natural(f[1], SIZE_MAX, &size);
    if (st != OK || !size) return INVALID;
    files[i].size = (size_t)size;
    st = natural(f[2], UINTMAX_MAX, &files[i].importance);
    return st == OK ? copy_text(f[0], &files[i].name) : st;
}

int main(int argc, char **argv) {
    (void)argv;
    if (argc != 1) return finish(INVALID);
    char *line = NULL, *f[3];
    size_t len = 0, used = 0;
    uintmax_t n = 0, capacity = 0;
    Status st = fields(stdin, &line, &len, f, 2);
    if (st == OK) st = natural(f[0], SIZE_MAX / sizeof(File), &n);
    if (st == OK && !n) st = INVALID;
    if (st == OK) st = natural(f[1], SIZE_MAX, &capacity);
    File *files = st == OK ? calloc(n, sizeof(File)) : NULL;
    if (st == OK && !files) st = MEMORY;
    while (st == OK && used < n) {
        st = fields(stdin, &line, &len, f, 3);
        if (st == OK) st = read_file(f, files, used);
        if (st == OK) ++used;
    }
    Backup b = {0};
    if (st == OK) st = choose(files, used, capacity, &b);
    if (st == OK && printf("TOTAL_SIZE %zu\nTOTAL_IMPORTANCE %" PRIuMAX "\nFILES %zu\n", b.size,
                           b.importance, b.count) < 0)
        st = IO;
    for (size_t i = 0; i < b.count && st == OK; i++)
        if (puts(b.files[i].name) == EOF) st = IO;
    free(b.files);
    for (size_t i = 0; i < used; i++)
        free(files[i].name);
    free(files);
    free(line);
    return finish(st);
}
