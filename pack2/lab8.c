#include "status.h"
#include <string.h>

static int value(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'z') return c - 'a' + 10;
    if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
    return -1;
}

static Status add(const char *a, const char *b, int base, char **out) {
    if (!a || !*a || !b || !*b || !out || base < 2 || base > 36) return INVALID;
    size_t i = strlen(a), j = strlen(b), n = i > j ? i : j;
    if (n > SIZE_MAX - 2) return RANGE;
    char *buf = malloc(n + 2);
    if (!buf) return MEMORY;
    size_t pos = n + 1;
    buf[pos] = 0;
    int carry = 0;
    while (i || j || carry) {
        int x = i ? value(a[--i]) : 0;
        int y = j ? value(b[--j]) : 0;
        if (x < 0 || y < 0 || x >= base || y >= base) {
            free(buf);
            return INVALID;
        }
        int sum = x + y + carry;
        buf[--pos] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"[sum % base];
        carry = sum / base;
    }
    while (buf[pos] == '0' && buf[pos + 1])
        ++pos;
    memmove(buf, buf + pos, n + 2 - pos);
    *out = buf;
    return OK;
}

static Status sum(char **out, int base, int count, ...) {
    if (!out || base < 2 || base > 36 || count <= 0) return INVALID;
    char *total = NULL;
    Status st = OK;
    va_list ap;
    va_start(ap, count);
    for (int i = 0; i < count && st == OK; i++) {
        char *next = NULL;
        const char *s = va_arg(ap, char *);
        st = add(total ? total : "0", s, base, &next);
        free(total);
        total = next;
    }
    va_end(ap);
    *out = total;
    return st;
}

int main(void) {
    char *s = NULL;
    Status st = sum(&s, 16, 3, "000FFFFFFFFFFFFFFFFFFFFFFFF", "1", "0");
    if (st == OK && puts(s) == EOF) st = IO;
    free(s);
    return finish(st);
}
