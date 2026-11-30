#include "file_input.h"
#include <limits.h>

static int convert(const char *word, int *base, unsigned long long *value) {
    if (!word || !*word || !base || !value) return 1;
    *base = 2;
    *value = 0;
    for (const char *p = word; *p; ++p) {
        int c = toupper((unsigned char)*p);
        if (!isalnum(c)) return 1;
        int digit = isdigit(c) ? c - '0' : c - 'A' + 10;
        if (*base <= digit) *base = digit + 1;
    }
    for (; *word; ++word) {
        int c = toupper((unsigned char)*word);
        unsigned digit = isdigit(c) ? c - '0' : c - 'A' + 10;
        if (*value > (ULLONG_MAX - digit) / *base) return 2;
        *value = *value * *base + digit;
    }
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 3 || same_file(argv[1], argv[2])) {
        fputs("Укажите разные входной и выходной файлы.\n", stderr);
        return 1;
    }
    FILE *in = fopen(argv[1], "r");
    FILE *out = in ? fopen(argv[2], "w") : NULL;
    char *word = NULL;
    size_t capacity = 0;
    int error = !out, status = 0;
    while (!error && (status = read_word(in, &word, &capacity)) == 1) {
        int negative = *word == '-';
        char *digits = word + (negative || *word == '+');
        while (*digits == '0' && digits[1]) ++digits;
        int base;
        unsigned long long value;
        error = convert(digits, &base, &value);
        if (error) break;
        const char *sign = negative && value ? "-" : "";
        if (fprintf(out, "%s%s %d %s%llu\n", sign, digits, base, sign, value) < 0) error = 1;
    }
    if (status < 0) error = 1;
    free(word);
    if (in && fclose(in)) error = 1;
    if (out && fclose(out)) error = 1;
    if (error) fputs("Ошибка файла, некорректное число или переполнение.\n", stderr);
    return error;
}
