/* tests/dump.c <file> [separator]: its rows - fields split by \x1f, rows by \x1e */
#define PC_IMPLEMENTATION
#include "../pocketcsv.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char **argv) {
    FILE *f = fopen(argv[1], "rb");
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *buf = (char *)malloc((size_t)n + 1);
    if (fread(buf, 1, (size_t)n, f) != (size_t)n) return 2;
    pc_options o = pc_defaults();
    if (argc > 2) o.separator = argv[2][0];
    pc_error e;
    pc_doc *d = pc_parse(buf, (size_t)n, &o, &e);
    if (!d) { printf("ERROR"); return 0; }
    for (size_t r = 0; r < pc_rows(d); r++) {
        for (size_t c = 0; c < pc_cols(d, r); c++) {
            size_t len;
            const char *s = pc_field(d, r, c, &len);
            if (c) putchar(0x1f);
            fwrite(s, 1, len, stdout);
        }
        putchar(0x1e);
    }
    pc_free(d);
    return 0;
}
