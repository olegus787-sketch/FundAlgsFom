#include "status.h"
#include <string.h>
int overfprintf(FILE *, const char *, ...);
int oversprintf(char *, const char *, ...);
int overfscanf(FILE *, const char *, ...);
int oversscanf(const char *, const char *, ...);

static Status roundtrip(int x, unsigned y) {
    char s[4096];
    int a = 0, b = 0, c = 0;
    unsigned z = 0;
    int n = oversprintf(s, "%Ro|%Zr|%Cv|%CV", x, y, x, 36, x, 16);
    if (n < 0 || (size_t)n != strlen(s)) return INVALID;
    int k = oversscanf(s, "%Ro|%Zr|%Cv|%CV", &a, &z, &b, 36, &c, 16);
    return k == 4 && a == x && b == x && c == x && z == y ? OK : INVALID;
}

int main(void) {
    for (int i = -500; i <= 4000; i++)
        if (roundtrip(i, (unsigned)i) != OK) return finish(INVALID);
    char s[256], ref[256], word[8];
    int pos = -1, x = 0;
    unsigned u = 0;
    long long l = 0;
    double d = 0;
    int n = oversprintf(s, "%*.*f %% %Ro %lld %s %n%#x", 7, 2, 1.25, 4, 43LL, "abc", &pos, 16u);
    int m = snprintf(ref, sizeof ref, "%*.*f %% IV %lld %s %#x", 7, 2, 1.25, 43LL, "abc", 16u);
    if (n != m || strcmp(ref, s) || pos != m - 4) return finish(INVALID);
    if (oversscanf(s, "%lf %% %Ro %lld %7[a-z] %n%x", &d, &x, &l, word, &pos, &u) != 5 || x != 4 ||
        l != 43 || strcmp(word, "abc") || pos != m - 4 || u != 16)
        return finish(INVALID);
    if (oversscanf("123,ff", "%*d,%Cv", &x, 16) != 1 || x != 255) return finish(INVALID);
    if (oversscanf("", "%d", &x) != EOF || oversscanf("bad", "%d", &x) != 0) return finish(INVALID);
    if (oversprintf(s, "%to", "AB", 16) >= 0 || oversprintf(s, "%TO", "ab", 16) >= 0)
        return finish(INVALID);
    if (oversprintf(s, "%Cv", INT_MIN, 1) < 0 || oversscanf(s, "%Cv", &x, 1) != 1 || x != INT_MIN)
        return finish(INVALID);
    unsigned other;
    if (oversscanf("111011", "%Zr%Zr", &u, &other) != 2 || u != 1 || other != 4)
        return finish(INVALID);
    FILE *f = tmpfile();
    if (!f) return finish(IO);
    Status st = OK;
    if (overfprintf(f, "%d:%Ro %Zr!", -1, 49, UINT_MAX) < 0 || fseek(f, 0, SEEK_SET)) st = IO;
    int a;
    if (st == OK && (overfscanf(f, "%d:%Ro %Zr", &a, &x, &u) != 3 || a != -1 || x != 49 ||
                     u != UINT_MAX || fgetc(f) != '!'))
        st = INVALID;
    if (fclose(f)) st = IO;
    return finish(st);
}
