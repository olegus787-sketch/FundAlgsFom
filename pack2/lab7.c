#include "status.h"
#include <math.h>

typedef struct {
    size_t n;
    const double *x;
} Vector;
typedef struct {
    double p;
    const double *matrix;
    size_t order;
} Parameters;
typedef Status (*Norm)(Vector, const Parameters *, double, double *);
typedef struct {
    Vector *items;
    size_t count;
} Winners;

static Status infinity_norm(Vector v, const Parameters *params, double eps, double *out) {
    (void)params;
    if (!v.x || !v.n || !out || !(eps > 0)) return INVALID;
    double m = 0;
    for (size_t i = 0; i < v.n; i++) {
        if (!isfinite(v.x[i])) return INVALID;
        m = fmax(m, fabs(v.x[i]));
    }
    *out = m;
    return OK;
}

static Status p_norm(Vector v, const Parameters *params, double eps, double *out) {
    if (!params || !isfinite(params->p) || params->p < 1 || !out) return INVALID;
    double scale;
    Status st = infinity_norm(v, params, eps, &scale);
    if (st != OK) return st;
    if (fpclassify(scale) == FP_ZERO) {
        *out = 0;
        return OK;
    }
    double sum = 0;
    for (size_t i = 0; i < v.n; i++)
        sum += pow(fabs(v.x[i]) / scale, params->p);
    *out = scale * pow(sum, 1 / params->p);
    return isfinite(*out) ? OK : RANGE;
}

// Проверяем симметрию и положительную определённость разложением Холецкого.
static Status matrix_norm(Vector v, const Parameters *params, double eps, double *out) {
    if (!params || !params->matrix || !out || !v.x || !v.n || params->order != v.n || !(eps > 0))
        return INVALID;
    size_t n = v.n;
    if (n > SIZE_MAX / n / sizeof(double)) return RANGE;
    const double *a = params->matrix;
    double *l = calloc(n * n, sizeof(double));
    if (!l) return MEMORY;
    Status st = OK;
    for (size_t i = 0; i < n && st == OK; i++) {
        if (!isfinite(v.x[i])) {
            st = INVALID;
            break;
        }
        for (size_t j = 0; j <= i; j++) {
            double s = a[i * n + j];
            if (!isfinite(s) || !isfinite(a[j * n + i]) || fabs(s - a[j * n + i]) > eps) {
                st = INVALID;
                break;
            }
            for (size_t k = 0; k < j; k++)
                s -= l[i * n + k] * l[j * n + k];
            if (!isfinite(s)) {
                st = RANGE;
                break;
            }
            if (i == j && s <= 0) {
                st = INVALID;
                break;
            }
            l[i * n + j] = i == j ? sqrt(s) : s / l[j * n + j];
        }
    }
    double norm = 0;
    if (st == OK)
        for (size_t j = 0; j < n; j++) {
            double dot = 0;
            for (size_t i = j; i < n; i++)
                dot += l[i * n + j] * v.x[i];
            norm = hypot(norm, dot);
        }
    free(l);
    if (st != OK) return st;
    *out = norm;
    return isfinite(norm) ? OK : RANGE;
}

static Status longest(size_t n, double eps, const Parameters *params, Winners *out, int nv, int nf,
                      ...) {
    if (!n || !isfinite(eps) || eps <= 0 || !params || !out || nv < 1 || nf < 1) return INVALID;
    if ((size_t)nv > SIZE_MAX / sizeof(Vector) || (size_t)nv > SIZE_MAX / sizeof(double))
        return RANGE;
    for (int k = 0; k < nf; k++)
        out[k] = (Winners){0};
    Vector *v = malloc(nv * sizeof(*v));
    double *values = malloc(nv * sizeof(double));
    Status st = v && values ? OK : MEMORY;
    va_list ap;
    va_start(ap, nf);
    for (int i = 0; i < nv && st == OK; i++) {
        v[i] = va_arg(ap, Vector);
        if (v[i].n != n || !v[i].x) st = INVALID;
    }
    for (int k = 0; k < nf && st == OK; k++) {
        Norm fn = va_arg(ap, Norm);
        if (!fn) {
            st = INVALID;
            break;
        }
        double max = 0;
        for (int i = 0; i < nv; i++) {
            st = fn(v[i], params, eps, &values[i]);
            if (st != OK) break;
            max = fmax(max, values[i]);
        }
        if (st != OK) break;
        out[k].items = malloc(nv * sizeof(Vector));
        if (!out[k].items) {
            st = MEMORY;
            break;
        }
        for (int i = 0; i < nv; i++)
            if (fabs(values[i] - max) <= eps) out[k].items[out[k].count++] = v[i];
    }
    va_end(ap);
    free(values);
    free(v);
    if (st != OK)
        for (int k = 0; k < nf; k++) {
            free(out[k].items);
            out[k] = (Winners){0};
        }
    return st;
}

int main(void) {
    const double x[] = {3, 4}, y[] = {-5, 0}, z[] = {0, 5}, a[] = {2, 0, 0, 1};
    Parameters params = {2, a, 2};
    Winners w[3];
    Status st = longest(2, 1e-9, &params, w, 3, 3, (Vector){2, x}, (Vector){2, y}, (Vector){2, z},
                        infinity_norm, p_norm, matrix_norm);
    if (st != OK) return finish(st);
    const char *names[] = {"inf", "p", "A"};
    for (int k = 0; k < 3; k++) {
        if (printf("%s", names[k]) < 0) st = IO;
        for (size_t i = 0; i < w[k].count; i++) {
            const double *p = w[k].items[i].x;
            if (printf(" (%g,%g)", p[0], p[1]) < 0) st = IO;
        }
        if (putchar('\n') == EOF) st = IO;
        free(w[k].items);
    }
    return finish(st);
}
