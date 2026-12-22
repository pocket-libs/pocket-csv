/* tests/bench.c <file>...: how fast PocketCSV reads them (row by row, & all at once) */
#define _POSIX_C_SOURCE 199309L
#define PC_IMPLEMENTATION
#include "../pocketcsv.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
#define BEST(label, mb, body) do { double best = 1e9; for (int r = 0; r < 7; r++) { double t0 = now(); body; double t = now() - t0; if (t < best) best = t; } printf("  %-22s %8.0f MB/s\n", label, (mb) / best); } while (0)

int main(int argc, char **argv) {
    for (int a = 1; a < argc; a++) {
        FILE *f = fopen(argv[a], "rb");
        fseek(f, 0, SEEK_END); size_t n = (size_t)ftell(f); fseek(f, 0, SEEK_SET);
        char *text = (char *)malloc(n + 1);
        if (fread(text, 1, n, f) != n) return 1;
        fclose(f);
        double mb = n / 1e6;
        printf("%s (%.1f MB)\n", argv[a], mb);
        size_t fields = 0;
        BEST("pocketcsv rows", mb, { pc_reader rd; pc_reader_init(&rd, text, n, NULL); fields = 0; while (pc_next_row(&rd) > 0) fields += rd.count; pc_reader_free(&rd); });
        BEST("pocketcsv parse", mb, { pc_doc *d = pc_parse(text, n, NULL, NULL); pc_free(d); });
        printf("  (%zu fields)\n", fields);
        free(text);
    }
    return 0;
}
