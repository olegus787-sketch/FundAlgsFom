#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

typedef enum { OK, INVALID, NO_CONVERGENCE } Status;

enum Constant { E, PI, LN2, SQRT2, GAMMA };

static Status by_limit(enum Constant c, long double eps, long double *out) {
    if (!out || !(eps > 0)) return INVALID;
    long double old = 0, value = 0, side = 1, harmonic = 0;
    unsigned last = 0;
    for (long double n = 1; ; n *= 2) {
        switch (c) {
        case E: value = expl(n * log1pl(1/n)); break;
        case LN2: value = n * (expm1l(logl(2)/n)); break;
        case SQRT2: value = old > 0 ? (old + 2/old)/2 : 1; break;
        case PI:
            value = 3*n*side;
            side /= sqrtl(2 + sqrtl(4 - side*side));
            break;
        case GAMMA:
            if (n > 16000000) return NO_CONVERGENCE;
            for (unsigned k = last + 1; k <= (unsigned)n; ++k) harmonic += 1.0L/k;
            last = (unsigned)n;
            value = harmonic - logl(n) - 1/(2*n);
            break;
        }
        if (n > 1 && fabsl(value-old) < eps/4) { *out = value; return OK; }
        old = value;
    }
}

static Status by_series(enum Constant c, long double eps, long double *out) {
    if (!out || !(eps > 0)) return INVALID;
    long double sum = 0, term = 1;
    if (c == SQRT2) {
        long double product = 1;
        for (long double exponent = 0.25L; ; exponent /= 2) {
            long double factor = exp2l(exponent);
            product *= factor;
            if (2 * (factor-1) < eps) { *out = product; return OK; }
        }
    }
    for (unsigned k = 1; k <= 16000000; ++k) {
        long double n = k;
        switch (c) {
        case E:
            sum += term;
            term /= n;
            break;
        case PI:
            if (k == 1) term = 3;
            sum += term;
            term *= (2*n-1)*(2*n-1)/(8*n*(2*n+1));
            break;
        case LN2:
            if (k == 1) term = 2.0L/3;
            sum += term;
            term *= (2*n-1)/(9*(2*n+1));
            break;
        case GAMMA:
            sum += 1/n - log1pl(1/n);
            if (1/(n*n) < eps/2) { *out = sum + 1/(2*n); return OK; }
            continue;
        default: return INVALID;
        }
        if (2*fabsl(term) < eps) { *out = sum; return OK; }
    }
    return NO_CONVERGENCE;
}

static Status by_equation(enum Constant c, long double eps, long double *out) {
    if (!out || !(eps > 0)) return INVALID;
    long double left = 0, right = 4, derivative = 0;
    if (c == GAMMA) {
        long double h = 0.25L;
        while (h*h > eps/8) h /= 2;
        derivative = (lgammal(1+h) - lgammal(1-h))/(2*h);
    }
    while (right-left > eps) {
        long double x = (left+right)/2, residual;
        switch (c) {
        case E: residual = logl(x)-1; break;
        case PI: residual = -sinl(x); break;
        case LN2: residual = expl(x)-2; break;
        case SQRT2: residual = x*x-2; break;
        case GAMMA: residual = x+derivative; break;
        default: return INVALID;
        }
        if (residual > 0) right = x;
        else left = x;
    }
    *out = (left+right)/2;
    return OK;
}

int main(int argc, char **argv) {
    if (argc != 2) { fputs("Пример: ./lab2 0.0001\n", stderr); return INVALID; }
    char *end;
    long double eps = strtold(argv[1], &end);
    if (*end || !isfinite(eps) || eps < 16*LDBL_EPSILON) {
        fputs("Точность должна быть положительной и достижимой.\n", stderr);
        return INVALID;
    }
    const char *names[] = {"e", "pi", "ln 2", "sqrt(2)", "gamma"};
    puts("Число       Предел                 Ряд                    Уравнение");
    for (int c = E; c <= GAMMA; ++c) {
        long double limit, series, root;
        Status status = by_limit(c, eps, &limit);
        if (status == OK) status = by_series(c, eps, &series);
        if (status == OK) status = by_equation(c, eps, &root);
        if (status != OK) {
            fprintf(stderr, "%s: предел числа итераций.\n", names[c]);
            return status;
        }
        printf("%-8s %22.18Lg %22.18Lg %22.18Lg\n", names[c], limit, series, root);
    }
    return OK;
}
