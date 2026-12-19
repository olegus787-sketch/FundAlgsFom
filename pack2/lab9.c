#include "status.h"
#include <math.h>
#include <float.h>
#include <string.h>

// Берём кратчайшую десятичную запись, восстанавливающую исходный double.
static Status terminates(double x, int base, double eps, bool *answer) {
    if (!answer || !isfinite(eps) || eps <= 0 || !isfinite(x) || x <= 0 || x >= 1 || base < 2 || base > 36) return INVALID;
    char text[64];
    int precision;
    for (precision = 1; precision <= DBL_DECIMAL_DIG; precision++) {
        int len = snprintf(text, sizeof text, "%.*e", precision - 1, x);
        if (len < 0 || (size_t)len >= sizeof text) return RANGE;
        double restored = strtod(text, NULL);
        if (fabs(x - restored) <= eps * x) break;
    }
    if (precision > DBL_DECIMAL_DIG) return RANGE;
    char *marker = strchr(text, 'e');
    if (!marker) return INVALID;
    int power = precision - 1 - atoi(marker + 1);
    uintmax_t m = 0;
    for (char *p = text; p < marker; p++)
        if (*p != '.') {
            unsigned d = *p - '0';
            if (m > (UINTMAX_MAX - d) / 10) return RANGE;
            m = m * 10 + d;
        }
    // Знаменатель равен 10 в степени power. Сокращаем двойки и пятёрки отдельно.
    int twos = power, fives = power;
    while (twos > 0 && m % 2 == 0) {
        m /= 2;
        --twos;
    }
    while (fives > 0 && m % 5 == 0) {
        m /= 5;
        --fives;
    }
    *answer = (twos <= 0 || base % 2 == 0) && (fives <= 0 || base % 5 == 0);
    return OK;
}

static Status fractions(int base, double eps, bool *answers, int count, ...) {
    if (!answers || count <= 0 || base < 2 || base > 36) return INVALID;
    va_list ap;
    va_start(ap, count);
    Status st = OK;
    for (int i = 0; i < count && st == OK; i++)
        st = terminates(va_arg(ap, double), base, eps, &answers[i]);
    va_end(ap);
    return st;
}

int main(void) {
    bool flags[4];
    const double x[] = {0.5, 0.2, 0.125, 0.1};
    Status st = fractions(2, DBL_EPSILON / 4, flags, 4, x[0], x[1], x[2], x[3]);
    for (int i = 0; st == OK && i < 4; i++)
        if (printf("%g %s\n", x[i], flags[i] ? "yes" : "no") < 0) st = IO;
    return finish(st);
}
