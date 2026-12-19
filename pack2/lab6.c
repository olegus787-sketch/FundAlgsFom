#define _POSIX_C_SOURCE 200809L
#include "conversions.h"

static int skip_space(FILE *in, int *count) {
    int c;
    while ((c = fgetc(in)) != EOF && isspace(c)) {
        if (*count == INT_MAX) return EOF;
        ++*count;
    }
    if (c != EOF) ungetc(c, in);
    return c;
}

static Status read_special(FILE *in, char kind, bool upper, va_list *ap, int *count) {
    unsigned *z = NULL;
    int *out = NULL, base = 10;
    if (kind == 'Z')
        z = va_arg(*ap, unsigned *);
    else
        out = va_arg(*ap, int *);
    if (!out && !z) return INVALID;
    if (kind == 'C') base = radix(va_arg(*ap, int));
    if (skip_space(in, count) == EOF) return END;
    int c = fgetc(in);
    bool neg = false;
    if (!z && (c == '-' || c == '+')) {
        neg = c == '-';
        if (*count == INT_MAX) return RANGE;
        ++*count;
        c = fgetc(in);
    }
    unsigned fib[2 * sizeof(unsigned) * CHAR_BIT];
    size_t nf = z ? fibonacci(fib) : 0, n = 0;
    unsigned value = 0, limit = neg ? 0u - (unsigned)INT_MIN : INT_MAX;
    int prev = 0;
    while (c != EOF) {
        int d = digit(c, upper);
        if (kind == 'C') {
            if (d < 0 || d >= base) break;
            if (value > (limit - (unsigned)d) / (unsigned)base) return RANGE;
            value = value * base + d;
        } else if (z) {
            if (c != '0' && c != '1') break;
            if (n >= nf + 1) return RANGE;
            if (prev) {
                if (value > UINT_MAX - fib[n - 1]) return RANGE;
                value += fib[n - 1];
            }
            // Две единицы подряд завершают ненулевой код.
            if (prev && c == '1') {
                if (*count == INT_MAX) return RANGE;
                ++*count;
                *z = value;
                return OK;
            }
            prev = c == '1';
        } else {
            int v = roman_digit(c);
            if (!v && !(c == 'N' && !n)) break;
            if (prev < v) {
                value -= (unsigned)prev;
                v -= prev;
            }
            if (value > limit - (unsigned)v) return RANGE;
            value += v;
            if (value > limit) return RANGE;
            prev = roman_digit(c);
        }
        if (*count == INT_MAX) return RANGE;
        ++*count;
        ++n;
        c = fgetc(in);
    }
    if (c != EOF) ungetc(c, in);
    if (!n) return INVALID;
    if (z) {
        if (!prev) return INVALID;
        *z = value;
    } else if (neg && value == 0u - (unsigned)INT_MIN)
        *out = INT_MIN;
    else
        *out = neg ? -(int)value : (int)value;
    return OK;
}

// %n после одной спецификации даёт число прочитанных байтов, включая пробелы.
static Status standard(FILE *in, const char **fmt, va_list *ap, int *count, int *assigned) {
    const char *start = *fmt - 1, *s = *fmt;
    bool suppress = *s == '*';
    if (suppress) ++s;
    s += strspn(s, "0123456789");
    Length len = modifier(&s);
    if (!*s) return INVALID;
    char c = *s++;
    if (c == '[') {
        if (*s == '^') ++s;
        if (*s == ']') ++s;
        s = strchr(s, ']');
        if (!s) return INVALID;
        ++s;
    }
    *fmt = s;
    if (c == 'n') return suppress ? OK : store_count(ap, len, *count);
    if (!strchr("diouxXaAeEfFgGcsp[", c)) return INVALID;
    size_t n = s - start;
    if (n > SIZE_MAX - 3) return RANGE;
    char *spec = malloc(n + 3);
    if (!spec) return MEMORY;
    memcpy(spec, start, n);
    memcpy(spec + n, "%n", 3);
    int used = -1, rc = 0;
#define READ(type)                                                                                 \
    do {                                                                                           \
        type *p = va_arg(*ap, type *);                                                             \
        if (p) rc = fscanf(in, spec, p, &used);                                                    \
    } while (0)
    if (suppress)
        rc = fscanf(in, spec, &used);
    else if (c == 'p')
        READ(void *);
    else if (c == 's' || c == 'c' || c == '[') {
        if (len == L)
            READ(wchar_t);
        else
            READ(char);
    } else if (strchr("aAeEfFgG", c)) {
        if (len == BIG_L)
            READ(long double);
        else if (len == L)
            READ(double);
        else
            READ(float);
    } else {
        bool sign = c == 'd' || c == 'i';
#define INTEGER(a, b)                                                                              \
    do {                                                                                           \
        if (sign)                                                                                  \
            READ(a);                                                                               \
        else                                                                                       \
            READ(b);                                                                               \
    } while (0)
        switch (len) {
        case HH:
            INTEGER(signed char, unsigned char);
            break;
        case H:
            INTEGER(short, unsigned short);
            break;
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
        case NORMAL:
            INTEGER(int, unsigned);
            break;
        default:
            break;
        }
#undef INTEGER
    }
#undef READ
    free(spec);
    if (rc == EOF) return END;
    if (used < 0) return INVALID;
    if (used > INT_MAX - *count) return RANGE;
    *count += used;
    *assigned += rc;
    return OK;
}

static int scan(FILE *in, const char *fmt, va_list *ap) {
    if (!in || !fmt) return EOF;
    int assigned = 0, count = 0;
    Status st = OK;
    bool converted = false;
    while (*fmt && st == OK) {
        if (isspace((unsigned char)*fmt)) {
            skip_space(in, &count);
            ++fmt;
            continue;
        }
        if (*fmt != '%' || fmt[1] == '%') {
            if (*fmt == '%') ++fmt;
            int c = fgetc(in);
            if (c == EOF) {
                st = END;
                break;
            }
            if (c != (unsigned char)*fmt) {
                ungetc(c, in);
                break;
            }
            if (count == INT_MAX) break;
            ++count;
            ++fmt;
            continue;
        }
        ++fmt;
        if (!strncmp(fmt, "Ro", 2) || !strncmp(fmt, "Zr", 2) || !strncmp(fmt, "Cv", 2) ||
            !strncmp(fmt, "CV", 2)) {
            st = read_special(in, *fmt, fmt[1] == 'V', ap, &count);
            if (st == OK) ++assigned;
            fmt += 2;
        } else
            st = standard(in, &fmt, ap, &count, &assigned);
        if (st == OK) converted = true;
    }
    return st == END && !converted ? EOF : assigned;
}

int overfscanf(FILE *stream, const char *format, ...) {
    va_list ap;
    va_start(ap, format);
    int n = scan(stream, format, &ap);
    va_end(ap);
    return n;
}
int oversscanf(const char *text, const char *format, ...) {
    if (!text || !format) return EOF;
    FILE *in = fmemopen((void *)text, strlen(text), "r");
    if (!in) return EOF;
    va_list ap;
    va_start(ap, format);
    int n = scan(in, format, &ap);
    va_end(ap);
    return fclose(in) ? EOF : n;
}

#ifndef NO_DEMO
int main(void) {
    int r, a, b;
    unsigned z;
    if (oversscanf("MCMXCIV 010011 ff FF", "%Ro %Zr %Cv %CV", &r, &z, &a, 16, &b, 16) != 4)
        return finish(INVALID);
    if (printf("%d %u %d %d\n", r, z, a, b) < 0) return finish(IO);
    FILE *in = tmpfile();
    if (!in) return finish(IO);
    Status st = OK;
    if (fputs("XIV 1011 101 1F", in) == EOF || fseek(in, 0, SEEK_SET)) st = IO;
    if (st == OK && overfscanf(in, "%Ro %Zr %Cv %CV", &r, &z, &a, 2, &b, 16) != 4) st = INVALID;
    if (fclose(in)) st = IO;
    if (st == OK && printf("%d %u %d %d\n", r, z, a, b) < 0) st = IO;
    return finish(st);
}
#endif
