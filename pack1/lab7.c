#include "file_input.h"
#include <string.h>

static void transform(FILE *out, const char *word, unsigned position) {
    for (; *word; ++word) {
        int c = (unsigned char)*word;
        if (position % 2 == 0) c = tolower(c);
        if (position == 5) fprintf(out, "%o", (unsigned)c);
        else if (position == 0) {
            char digits[4];
            int n = 0;
            do {
                digits[n++] = (char)('0' + c % 4);
                c /= 4;
            } while (c);
            while (n) fputc(digits[--n], out);
        } else fputc(c, out);
    }
}

int main(int argc, char **argv) {
    if (argc < 2 || strlen(argv[1]) != 2 ||
        (argv[1][0] != '-' && argv[1][0] != '/')) return INVALID;
    char mode = argv[1][1];
    if (!((mode == 'a' && argc == 4) || (mode == 'r' && argc == 5))) {
        fputs("./lab7 -r file1 file2 result  |  ./lab7 -a file result\n", stderr);
        return INVALID;
    }
    int count = mode == 'r' ? 2 : 1;
    FILE *inputs[2] = {NULL, NULL}, *out = NULL;
    Status error = OK;
    for (int i = 0; i < count; ++i) {
        inputs[i] = fopen(argv[2 + i], "r");
        if (!inputs[i] || same_file(argv[2 + i], argv[argc - 1])) error = IO_ERROR;
    }
    if (error == OK) out = fopen(argv[argc - 1], "w");
    if (!out) error = IO_ERROR;

    char *word = NULL;
    size_t capacity = 0;
    unsigned position = 0;
    int first = 1, found = 1;
    while (error == OK && found) {
        found = 0;
        for (int i = 0; i < count && error == OK; ++i) {
            Status status = read_word(inputs[i], &word, &capacity);
            if (status == END_OF_INPUT) continue;
            if (status != OK) { error = status; break; }
            found = 1;
            if (!first) fputc(' ', out);
            first = 0;
            position = (position + 1) % 10;
            if (mode == 'r') fputs(word, out);
            else transform(out, word, position);
            if (ferror(out)) error = IO_ERROR;
        }
    }
    free(word);
    for (int i = 0; i < count; ++i)
        if (inputs[i] && fclose(inputs[i]) != 0) error = IO_ERROR;
    if (out && fclose(out) != 0) error = IO_ERROR;
    report_error(error);
    return error;
}
