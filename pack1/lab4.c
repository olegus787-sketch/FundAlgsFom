#include "file_input.h"
#include <string.h>

static Status process(FILE *in, FILE *out, char mode) {
    if (!in || !out) return IO_ERROR;
    size_t count = 0;
    int c, has_text = 0;
    while ((c = fgetc(in)) != EOF) {
        if (mode == 'd') {
            if (!isdigit(c)) fputc(c, out);
        } else if (mode == 'a') {
            if (isdigit(c)) fputc(c, out);
            else fprintf(out, "%02X", (unsigned)c);
        } else if (c == '\n') {
            fprintf(out, "%zu\n", count);
            count = 0;
            has_text = 0;
        } else {
            has_text = 1;
            if (mode == 'i' && isalpha(c)) ++count;
            if (mode == 's' && !isalnum(c) && c != ' ' && c != '\r') ++count;
        }
    }
    if (has_text) fprintf(out, "%zu\n", count);
    return ferror(in) || ferror(out) ? IO_ERROR : OK;
}

int main(int argc, char **argv) {
    if (argc < 3) return INVALID;
    const char *flag = argv[1];
    int named = flag[0] && flag[1] == 'n';
    if ((*flag != '-' && *flag != '/') || strlen(flag) != (size_t)(2 + named)
        || argc != 3 + named || !strchr("disa", flag[1 + named])) {
        fputs("Пример: ./lab4 -d input.txt или ./lab4 -nd input.txt result.txt\n", stderr);
        return INVALID;
    }
    const char *input = argv[2], *output = argv[3];
    char *name = NULL;
    if (!named) {
        const char *slash = strrchr(input, '/');
        size_t dir = slash ? (size_t)(slash + 1 - input) : 0;
        name = malloc(strlen(input) + 5);
        if (!name) {
            report_error(NO_MEMORY);
            return NO_MEMORY;
        }
        memcpy(name, input, dir);
        strcpy(name + dir, "out_");
        strcat(name, input + dir);
        output = name;
    }
    FILE *in = fopen(input, "rb");
    FILE *out = in && !same_file(input, output) ? fopen(output, "wb") : NULL;
    Status error = process(in, out, flag[1 + named]);
    if (in && fclose(in) != 0) error = IO_ERROR;
    if (out && fclose(out) != 0) error = IO_ERROR;
    free(name);
    report_error(error);
    return error;
}
