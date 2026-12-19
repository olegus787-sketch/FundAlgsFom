#include "status.h"
#include <math.h>

static Status shift(double eps, double a, double **out, int degree, ...) {
    if (!out || !isfinite(eps) || eps <= 0 || !isfinite(a) || degree < 0) return INVALID;
    size_t n = (size_t)degree + 1;
    if (n > SIZE_MAX / sizeof(double)) return RANGE;
    double *g = malloc(n * sizeof(*g));
    if (!g) return MEMORY;
    Status st = OK;
    va_list ap;
    va_start(ap, degree);
    for (size_t i = 0; i < n; ++i) {
        g[i] = va_arg(ap, double);
        if (!isfinite(g[i])) {
            st = INVALID;
            break;
        }
    }
    va_end(ap);
    // Вложенная схема Горнера для x = (x - a) + a.
    for (size_t i = 1; i < n && st == OK; ++i) {
        for (size_t j = n - 1; j >= i; --j) {
            g[j - 1] = fma(a, g[j], g[j - 1]);
            if (!isfinite(g[j - 1])) {
                st = RANGE;
                break;
            }
        }
    }
    if (st != OK) {
        free(g);
        return st;
    }
    for (size_t i = 0; i < n; i++)
        if (fabs(g[i]) < eps) g[i] = 0;
    *out = g;
    return OK;
}
int main(void) {
    double *g = NULL;
    Status st = shift(1e-9, 2, &g, 3, 1.0, 2.0, 3.0, 4.0);
    for (int i = 0; i <= 3 && st == OK; i++)
        if (printf("g%d = %g\n", i, g[i]) < 0) st = IO;
    free(g);
    return finish(st);
}
