#include "conversions.h"

typedef struct {
    FILE *stream;
    char *buffer;
    int count;
} Output;

static Status emit(Output *o, const char *s, size_t n) {
    if (!o || !s) return INVALID;
    if (n > (size_t)(INT_MAX - o->count)) return RANGE;
    if (o->stream) {
        if (fwrite(s, 1, n, o->stream) != n) return IO;
    } else
        memcpy(o->buffer + o->count, s, n);
    o->count += (int)n;
    return OK;
}

static Status roman(Output *o, int x) {
    const unsigned value[] = {1000, 900, 500, 400, 100, 90, 50, 40, 10, 9, 5, 4, 1};
    const char *symbols[] = {"M", "CM", "D", "CD", "C", "XC", "L", "XL", "X", "IX", "V", "IV", "I"};
    if (!x) return emit(o, "N", 1);
    unsigned m = x < 0 ? 0u - (unsigned)x : (unsigned)x;
    Status st = x < 0 ? emit(o, "-", 1) : OK;
    for (size_t i = 0; m && st == OK; i++) {
        while (m >= value[i] && st == OK) {
            st = emit(o, symbols[i], strlen(symbols[i]));
            m -= value[i];
        }
    }
    return st;
}

static Status zeckendorf(Output *o, unsigned x) {
    unsigned f[2 * sizeof(unsigned) * CHAR_BIT];
    char bits[sizeof(f) / sizeof(*f) + 1];
    size_t n = fibonacci(f);
    while (n > 1 && f[n - 1] > x)
        --n;
    for (size_t i = n; i-- > 0;) {
        bits[i] = f[i] <= x ? '1' : '0';
        if (bits[i] == '1') x -= f[i];
    }
    bits[n] = '1';
    return emit(o, bits, n + 1);
}

static Status number(Output *o, int x, int base, bool upper) {
    const char *digits =
        upper ? "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ" : "0123456789abcdefghijklmnopqrstuvwxyz";
    char buf[sizeof(int) * CHAR_BIT + 1];
    unsigned m = x < 0 ? 0u - (unsigned)x : (unsigned)x;
    size_t i = sizeof buf;
    base = radix(base);
    do {
        buf[--i] = digits[m % base];
        m /= base;
    } while (m);
    if (x < 0) buf[--i] = '-';
    return emit(o, buf + i, sizeof buf - i);
}

static Status dump(Output *o, const void *ptr, size_t size) {
    if (!ptr) return INVALID;
    const unsigned char *p = ptr;
    for (size_t i = 0; i < size; i++) {
        char bits[CHAR_BIT + 1];
        for (int j = 0; j < CHAR_BIT; j++)
            bits[j] = '0' + ((p[i] >> (CHAR_BIT - 1 - j)) & 1);
        bits[CHAR_BIT] = ' ';
        Status st = emit(o, bits, CHAR_BIT + (i + 1 < size));
        if (st != OK) return st;
    }
    return OK;
}

static Status custom(Output *o, const char *s, va_list *ap) {
    if (!strncmp(s, "Ro", 2)) return roman(o, va_arg(*ap, int));
    if (!strncmp(s, "Zr", 2)) return zeckendorf(o, va_arg(*ap, unsigned));
    if (!strncmp(s, "Cv", 2) || !strncmp(s, "CV", 2)) {
        int x = va_arg(*ap, int);
        int base = va_arg(*ap, int);
        return number(o, x, base, s[1] == 'V');
    }
    if (!strncmp(s, "to", 2) || !strncmp(s, "TO", 2)) {
        const char *text = va_arg(*ap, char *);
        int base = va_arg(*ap, int), x;
        Status st = parse_base(text, base, s[0] == 'T', &x);
        return st == OK ? number(o, x, 10, false) : st;
    }
    if (*s == 'm') {
        switch (s[1]) {
        case 'i': {
            int v = va_arg(*ap, int);
            return dump(o, &v, sizeof v);
        }
        case 'u': {
            unsigned v = va_arg(*ap, unsigned);
            return dump(o, &v, sizeof v);
        }
        case 'd': {
            double v = va_arg(*ap, double);
            return dump(o, &v, sizeof v);
        }
        case 'f': {
            float v = (float)va_arg(*ap, double);
            return dump(o, &v, sizeof v);
        }
        }
    }
    return END;
}

// Продвигаем исходный список ровно на аргументы одной стандартной спецификации.
static Status advance(va_list *ap, Length len, char c) {
    if (strchr("diouxX", c)) {
        bool sign = c == 'd' || c == 'i';
#define INTEGER(a, b)                                                                              \
    do {                                                                                           \
        if (sign)                                                                                  \
            (void)va_arg(*ap, a);                                                                  \
        else                                                                                       \
            (void)va_arg(*ap, b);                                                                  \
    } while (0)
        switch (len) {
        case L:
            INTEGER(long, unsigned long);
            break;
        case LL:
            INTEGER(long long, unsigned long long);
            break;
        case J:
            INTEGER(intmax_t, uintmax_t);
            break;
        case Z:
            INTEGER(ssize_t, size_t);
            break;
        case T:
            INTEGER(ptrdiff_t, size_t);
            break;
        case HH:
        case H:
            (void)va_arg(*ap, int);
            break;
        case NORMAL:
            INTEGER(int, unsigned);
            break;
        default:
            return INVALID;
        }
#undef INTEGER
    } else if (strchr("aAeEfFgG", c)) {
        if (len == BIG_L)
            (void)va_arg(*ap, long double);
        else
            (void)va_arg(*ap, double);
    } else if (c == 's') {
        if (len == L)
            (void)va_arg(*ap, wchar_t *);
        else
            (void)va_arg(*ap, char *);
    } else if (c == 'c') {
        if (len == L)
            (void)va_arg(*ap, wint_t);
        else
            (void)va_arg(*ap, int);
    } else if (c == 'p')
        (void)va_arg(*ap, void *);
    else
        return INVALID;
    return OK;
}

static Status standard(Output *o, const char **fmt, va_list *ap) {
    const char *start = *fmt - 1, *s = *fmt;
    s += strspn(s, "-+ #0");
    int stars = 0;
    if (*s == '*') {
        ++stars;
        ++s;
    } else
        s += strspn(s, "0123456789");
    if (*s == '.') {
        ++s;
        if (*s == '*') {
            ++stars;
            ++s;
        } else
            s += strspn(s, "0123456789");
    }
    Length len = modifier(&s);
    if (!*s) return INVALID;
    char c = *s++;
    *fmt = s;
    if (c == 'n') return store_count(ap, len, o->count);
    size_t n = s - start;
    char *spec = malloc(n + 1);
    if (!spec) return MEMORY;
    memcpy(spec, start, n);
    spec[n] = 0;
    va_list copy;
    va_copy(copy, *ap);
    for (int i = 0; i < stars; i++)
        (void)va_arg(*ap, int);
    Status st = advance(ap, len, c);
    if (st == OK) {
        int written = o->stream ? vfprintf(o->stream, spec, copy)
                                : vsprintf(o->buffer + o->count, spec, copy);
        if (written < 0)
            st = IO;
        else if (written > INT_MAX - o->count)
            st = RANGE;
        else
            o->count += written;
    }
    va_end(copy);
    free(spec);
    return st;
}

static int format_output(Output o, const char *fmt, va_list *ap) {
    if (!fmt || (!o.stream && !o.buffer)) return -1;
    Status st = OK;
    while (*fmt && st == OK) {
        if (*fmt != '%') {
            size_t n = strcspn(fmt, "%");
            st = emit(&o, fmt, n);
            fmt += n;
            continue;
        }
        ++fmt;
        if (*fmt == '%') {
            st = emit(&o, fmt++, 1);
            continue;
        }
        st = custom(&o, fmt, ap);
        if (st == END)
            st = standard(&o, &fmt, ap);
        else
            fmt += 2;
    }
    if (o.buffer) o.buffer[o.count] = 0;
    return st == OK ? o.count : -1;
}

int overfprintf(FILE *stream, const char *format, ...) {
    va_list ap;
    va_start(ap, format);
    int n = format_output((Output){stream, NULL, 0}, format, &ap);
    va_end(ap);
    return n;
}
int oversprintf(char *buffer, const char *format, ...) {
    va_list ap;
    va_start(ap, format);
    int n = format_output((Output){NULL, buffer, 0}, format, &ap);
    va_end(ap);
    return n;
}

#ifndef NO_DEMO
int main(void) {
    char buf[256];
    int n = oversprintf(buf, "%Ro %Zr %Cv %CV %to %TO", 1994, 10u, 255, 16, 255, 16, "ff", 16, "FF",
                        16);
    if (n < 0 || overfprintf(stdout, "%s\n%mi\n%mu\n%md\n%mf\n", buf, -1, 42u, 1.0, 1.0) < 0)
        return finish(IO);
    return finish(OK);
}
#endif
