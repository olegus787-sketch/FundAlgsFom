#include "file_input.h"
#include <limits.h>

static Status convert(const char *word, int *base, unsigned long long *value) {
    if (!word || !*word || !base || !value) return INVALID;
    *base = 2;
    *value = 0;
    for (const char *p = word; *p; ++p) {
        int c = toupper((unsigned char)*p);
        if (!isalnum(c)) return INVALID;
        int digit = isdigit(c) ? c - '0' : c - 'A' + 10;
        if (*base <= digit) *base = digit + 1;
    }
    for (; *word; ++word) {
        int c = toupper((unsigned char)*word);
        unsigned digit = isdigit(c) ? c - '0' : c - 'A' + 10;
        if (*value > (ULLONG_MAX - digit) / *base) return OVERFLOW;
        *value = *value * *base + digit;
    }
    return OK;
}

int main(int argc, char **argv) {
    if (argc != 3 || same_file(argv[1], argv[2])) {
        fputs("Укажите разные входной и выходной файлы.\n", stderr);
        return INVALID;
    }
    FILE *in = fopen(argv[1], "r");
    FILE *out = in ? fopen(argv[2], "w") : NULL;
    char *word = NULL;
    size_t capacity = 0;
    Status error = out ? OK : IO_ERROR, status = OK;
    while (error == OK && (status = read_word(in, &word, &capacity)) == OK) {
        int negative = *word == '-';
        char *digits = word + (negative || *word == '+');
        while (*digits == '0' && digits[1]) ++digits;
        int base;
        unsigned long long value;
        error = convert(digits, &base, &value);
        if (error != OK) break;
        const char *sign = negative && value ? "-" : "";
        if (fprintf(out, "%s%s %d %s%llu\n", sign, digits, base, sign, value) < 0) error = IO_ERROR;
    }
    if (status != OK && status != END_OF_INPUT) error = status;
    free(word);
    if (in && fclose(in)) error = IO_ERROR;
    if (out && fclose(out)) error = IO_ERROR;
    report_error(error);
    return error;
}
