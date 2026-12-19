#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

typedef enum { OK, USAGE_ERR, NUMBER_INPUT_ERR, RANGE_ERR, NO_CONVERGENCE_ERR } Status;

#define MAX_ITER 10000000L   
#define MAX_ITER_INT 22    
#define INIT_N 2

static Status parse_double(const char *s, double *out) {
    if (!s || !*s || !out) return NUMBER_INPUT_ERR;

    char *end = NULL;
    double v = strtod(s, &end);

    if (end == s) return NUMBER_INPUT_ERR;
    if (*end != '\0') return NUMBER_INPUT_ERR;
    if (!isfinite(v)) return NUMBER_INPUT_ERR;

    *out = v;
    return OK;
}

static Status series_ab(double x, double eps, int cosine, double *out) {
    if (!out || !isfinite(x) || !(eps > 0)) return RANGE_ERR;
    long double sum = 1, term = 1, absolute_sum = 1;
    for (long n = 1; n <= MAX_ITER; ++n) {
        long double ratio;
        if (cosine) ratio = -((long double)x/(2*n-1)) * (x/(2*n));
        else ratio = (long double)x/n;
        term *= ratio;
        sum += term;
        absolute_sum += fabsl(term);
        if (!isfinite(sum) || !isfinite(absolute_sum)) return NO_CONVERGENCE_ERR;
        if (fabsl(ratio) <= 0.5L && fabsl(term) < eps/2) {
            if (absolute_sum * (n+1) * LDBL_EPSILON > eps/2 ||
                fabsl(sum) * DBL_EPSILON > eps/2) return NO_CONVERGENCE_ERR;
            *out = (double)sum;
            return OK;
        }
    }
    return NO_CONVERGENCE_ERR;
}

static Status calc_sum_c(double x, double eps, double *out) {
    if (!out || fabs(x) >= 1) return RANGE_ERR;
    if (eps <= 0.0) return RANGE_ERR;

    double sum = 1.0;
    double term = 1.0;
    size_t n = 0;

    while (n < MAX_ITER) {
        n++;
        double nf = (double)n;
        double next = term * 27.0 * nf * nf * nf * x * x / ((3.0 * nf - 2.0) * (3.0 * nf - 1.0) * (3.0 * nf));
        double ratio = 27.0 * nf * nf * nf * x * x /
                       ((3*nf-2)*(3*nf-1)*(3*nf));
        if (ratio < 1 && fabs(next)/(1-ratio) < eps) break;
        term = next;
        sum += term;
        if (!isfinite(term) || !isfinite(sum)) {
            return NO_CONVERGENCE_ERR;
        }
    }

    if (n >= MAX_ITER) return NO_CONVERGENCE_ERR;
    *out = sum;
    return OK;
}

static Status calc_sum_d(double x, double eps, double *out) {
    if (!out) return RANGE_ERR;
    if (eps <= 0.0) return RANGE_ERR;

    if (fabs(x) > 1) return RANGE_ERR;
    double y = x*x;
    double ratio = y/(1+y);
    double term = 1/(1+y);
    double sum = -ratio;
    for (size_t n = 1; n <= MAX_ITER; ++n) {
        term *= ratio * (2*n-1)/(2*n);
        sum += term;
        if (fabs(term)*ratio/(1-ratio) < eps) { *out = sum; return OK; }
    }
    return NO_CONVERGENCE_ERR;

}

static double simpson(double (*f)(double), double a, double b, size_t n) {
    double h = (b - a) / (double)n;
    double s = f(a) + f(b);

    for (size_t i = 1; i < n; i++) {
        double x = a + (double)i * h;
        double y = f(x);
        s += (i % 2 == 0) ? 2.0 * y : 4.0 * y;
    }
    return s * h / 3.0;
}

static Status integrate(double (*f)(double), double a, double b, double eps, double *out) {
    if (!f || !out) return RANGE_ERR;
    if (eps <= 0.0) return RANGE_ERR;

    size_t n = INIT_N;
    double prev = simpson(f, a, b, n);

    for (long i = 0; i < MAX_ITER_INT; i++) {
        n *= 2;
        double cur = simpson(f, a, b, n);
        if (fabs(cur - prev) < eps) {
            *out = cur;
            return OK;
        }
        prev = cur;
    }
    return NO_CONVERGENCE_ERR;
}

static double f_a(double x) {
    if (fpclassify(x) == FP_ZERO) return 1.0;
    return log1p(x) / x;
}

static double f_b(double x) {
    return exp(-x * x / 2.0);
}

static double f_c(double x) {
    if (fpclassify(x) == FP_ZERO) return 0.0;
    return -4.0 * x * log(x);
}

static double f_d(double x) {
    if (fpclassify(x) == FP_ZERO) return 1.0;
    return pow(x, x);
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <eps> <x>\n", argv[0]);
        return USAGE_ERR;
    }

    double eps, x;
    if (parse_double(argv[1], &eps) != OK) {
        fprintf(stderr, "Warning: <eps> should be a number\n");
        return NUMBER_INPUT_ERR;
    }
    if (parse_double(argv[2], &x) != OK) {
        fprintf(stderr, "Warning: <x> should be a number\n");
        return NUMBER_INPUT_ERR;
    }
    if (eps <= 0.0) {
        fprintf(stderr, "Warning: <eps> should be positive\n");
        return RANGE_ERR;
    }

    printf("eps = %g, x = %g\n", eps, x);

    double v;
    Status s;

    printf("\n 5.1: sums \n");

    v = 0.0;
    s = series_ab(x, eps, 0, &v);
    if (s == OK) printf("a) sum x^n/n! = %.15f\n", v);
    else printf("a) error %d\n", s);

    v = 0.0;
    s = series_ab(x, eps, 1, &v);
    if (s == OK) printf("b) sum (-1)^n x^(2n)/(2n)! = %.15f\n", v);
    else printf("b) error %d\n", s);

    v = 0.0;
    s = calc_sum_c(x, eps, &v);
    if (s == OK) printf("c) sum 3^(3n)(n!)^3 x^(2n)/(3n)! = %.15f\n", v);
    else printf("c) error %d\n", s);

    v = 0.0;
    s = calc_sum_d(x, eps, &v);
    if (s == OK) printf("d) sum (-1)^n (2n-1)!! x^(2n)/(2n)!! = %.15f\n", v);
    else printf("d) error %d\n", s);

    printf("\n 5.2: integrals \n");

    v = 0.0;
    s = integrate(f_a, 0.0, 1.0, eps, &v);
    if (s == OK) printf("a) int_0^1 ln(1+x)/x dx = %.15f\n", v);
    else printf("a) error %d\n", s);

    v = 0.0;
    s = integrate(f_b, 0.0, 1.0, eps, &v);
    if (s == OK) printf("b) int_0^1 e^(-x^2/2) dx = %.15f\n", v);
    else printf("b) error %d\n", s);

    v = 0.0;
    s = integrate(f_c, 0.0, 1.0, eps, &v);
    if (s == OK) printf("c) int_0^1 ln(1/(1-x)) dx = %.15f\n", v);
    else printf("c) error %d\n", s);

    v = 0.0;
    s = integrate(f_d, 0.0, 1.0, eps, &v);
    if (s == OK) printf("d) int_0^1 x^x dx = %.15f\n", v);
    else printf("d) error %d\n", s);

    return OK;
}
