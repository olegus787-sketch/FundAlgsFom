#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

typedef enum { OK, BAD_INPUT, NO_MEMORY, RANGE } Status;

typedef struct { double x, y; } Point;

static Status convex(double eps, int *answer, int count, ...) {
    if (!answer || count < 3 || !(eps > 0)) return BAD_INPUT;
    Point *p = calloc((size_t)count, sizeof *p);
    if (!p) return NO_MEMORY;
    va_list args;
    va_start(args, count);
    Status status = OK;
    for (int i = 0; i < count; ++i) {
        p[i] = va_arg(args, Point);
        if (!isfinite(p[i].x) || !isfinite(p[i].y)) status = BAD_INPUT;
    }
    va_end(args);
    int direction = 0;
    *answer = 1;
    for (int i = 0; i < count && *answer && status == OK; ++i) {
        int j = (i + 1) % count;
        for (int k = 0; k < count; ++k) {
            if (k != i && fabs(p[k].x-p[i].x) <= eps && fabs(p[k].y-p[i].y) <= eps) {
                status = BAD_INPUT;
                break;
            }
            long double dx = (long double)p[j].x - p[i].x;
            long double dy = (long double)p[j].y - p[i].y;
            long double cross = dx * ((long double)p[k].y - p[i].y)
                              - dy * ((long double)p[k].x - p[i].x);
            if (fabsl(cross) <= eps) continue;
            int side = cross > 0 ? 1 : -1;
            if (direction && direction != side) { *answer = 0; break; }
            direction = side;
        }
    }
    if (!direction) *answer = 0;
    free(p);
    return status;
}

static Status polynomial(double x, double *value, int degree, ...) {
    if (!value || degree < 0 || !isfinite(x)) return BAD_INPUT;
    va_list args;
    va_start(args, degree);
    *value = va_arg(args, double);
    for (int i = 0; i < degree; ++i) *value = *value * x + va_arg(args, double);
    va_end(args);
    return isfinite(*value) ? OK : RANGE;
}

static Status kaprekar_flags(int base, int *answers, int count, ...) {
    if (base < 2 || base > 36 || !answers || count < 1) return BAD_INPUT;
    Status status = OK;
    va_list args;
    va_start(args, count);
    for (int i = 0; i < count && status == OK; ++i) {
        const char *p = va_arg(args, const char *);
        if (!p || !*p) { status = BAD_INPUT; break; }
        unsigned long long n = 0;
        for (; *p; ++p) {
            int digit;
            if (*p >= '0' && *p <= '9') digit = *p - '0';
            else if (*p >= 'A' && *p <= 'Z') digit = *p - 'A' + 10;
            else if (*p >= 'a' && *p <= 'z') digit = *p - 'a' + 10;
            else { status = BAD_INPUT; break; }
            if (digit >= base) { status = BAD_INPUT; break; }
            if (n > (ULLONG_MAX - digit) / base) { status = RANGE; break; }
            n = n * base + digit;
        }
        if (status != OK) break;
        if (n && n > ULLONG_MAX / n) { status = RANGE; break; }
        unsigned long long square = n * n;
        answers[i] = n == 1;
        for (unsigned long long cut = base; cut <= square; cut *= base) {
            if (square % cut && square / cut + square % cut == n) answers[i] = 1;
            if (cut > square / base) break;
        }
    }
    va_end(args);
    return status;
}

static Status geometric(double *out, int count, ...) {
    if (!out || count <= 0) return BAD_INPUT;
    int zero = 0;
    Status status = OK;
    long double logs = 0;
    va_list args;
    va_start(args, count);
    for (int i = 0; i < count; ++i) {
        double x = va_arg(args, double);
        if (!isfinite(x) || x < 0) { status = BAD_INPUT; break; }
        if (x > 0) logs += logl(x);
        else zero = 1;
    }
    va_end(args);
    if (status == OK) *out = zero ? 0 : (double)expl(logs / count);
    return status;
}

static Status power(double x, int n, double *out) {
    if (!out || !isfinite(x)) return BAD_INPUT;
    if (n == 0) { *out = 1; return OK; }
    if (n < 0 && fpclassify(x) == FP_ZERO) return BAD_INPUT;
    double half;
    Status status = power(x, n / 2, &half);
    if (status != OK) return status;
    *out = half * half;
    if (n % 2) *out *= n < 0 ? 1 / x : x;
    return isfinite(*out) ? OK : RANGE;
}

static Status bisect(double left, double right, double eps,
                  double (*f)(double), double *root) {
    if (!f || !root || !(eps > 0) || !(left < right)) return BAD_INPUT;
    double a = f(left), b = f(right);
    if (!isfinite(a) || !isfinite(b)) return BAD_INPUT;
    if (fpclassify(a) == FP_ZERO) { *root = left; return OK; }
    if (fpclassify(b) == FP_ZERO) { *root = right; return OK; }
    if (signbit(a) == signbit(b)) return BAD_INPUT;
    while (right - left > 2 * eps) {
        double mid = left / 2 + right / 2, value = f(mid);
        if (!isfinite(value) || !(left < mid && mid < right)) return RANGE;
        if (fpclassify(value) == FP_ZERO) { *root = mid; return OK; }
        if (signbit(value) == signbit(a)) left = mid;
        else right = mid;
    }
    *root = left / 2 + right / 2;
    return OK;
}

static double square_minus_two(double x) { return x * x - 2; }

int main(void) {
    Status status;
    int yes, flags[3];
    double value;
    status = convex(1e-9, &yes, 4, (Point){0,0}, (Point){2,0},
               (Point){2,1}, (Point){0,1});
    if (status != OK) return status;
    printf("Прямоугольник выпуклый: %d\n", yes);
    status = polynomial(3, &value, 2, 2.0, 0.0, 1.0);
    if (status != OK) return status;
    printf("2x^2 + 1 при x=3: %g\n", value);
    const char *numbers[] = {"9", "10", "45"};
    status = kaprekar_flags(10, flags, 3, numbers[0], numbers[1], numbers[2]);
    if (status != OK) return status;
    for (int i = 0; i < 3; ++i) printf("Капрекар(%s): %d\n", numbers[i], flags[i]);
    status = geometric(&value, 2, 4.0, 9.0);
    if (status != OK) return status;
    printf("Среднее геометрическое 4 и 9: %g\n", value);
    status = power(2, -3, &value);
    if (status != OK) return status;
    printf("2^(-3): %g\n", value);
    status = bisect(1, 2, 1e-6, square_minus_two, &value);
    if (status != OK) return status;
    printf("Корень x^2-2: %.7f\n", value);
    status = bisect(3, 4, 1e-8, sin, &value);
    if (status != OK) return status;
    printf("Корень sin(x) в [3,4]: %.9f\n", value);
    return OK;
}
