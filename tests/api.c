/* tests/api.c: the API - & writing, then reading back */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* (an allocator that fails, when told to) */
static long allowed = -1;
static int allow(void) { if (allowed < 0) return 1; if (!allowed) return 0; allowed--; return 1; }
static void *test_malloc(size_t n) { return allow() ? malloc(n) : NULL; }
static void *test_realloc(void *p, size_t n) { return allow() ? realloc(p, n) : NULL; }
#define PC_MALLOC(n)     test_malloc(n)
#define PC_REALLOC(p, n) test_realloc(p, n)
#define PC_FREE(p)       free(p)
#define PC_IMPLEMENTATION
#include "../pocketcsv.h"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { printf("%s:%d: %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static int field_is(const pc_doc *d, size_t r, size_t c, const char *want) {
    size_t n;
    const char *s = pc_field(d, r, c, &n);
    return s && n == strlen(want) && memcmp(s, want, n) == 0 && s[n] == 0;
}

static unsigned long long seed = 88172645463325252ULL;
static unsigned rnd(void) { seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17; return (unsigned)seed; }

int main(void) {
    {
        pc_doc *d = pc_parse("name,age\r\n\"Doe, J\",42\n\n\"say \"\"hi\"\"\",\n", (size_t)-1, NULL, NULL);
        CHECK(d && pc_rows(d) == 3);
        CHECK(pc_cols(d, 0) == 2 && field_is(d, 0, 0, "name") && field_is(d, 0, 1, "age"));
        CHECK(field_is(d, 1, 0, "Doe, J") && field_is(d, 1, 1, "42"));
        CHECK(pc_cols(d, 2) == 2 && field_is(d, 2, 0, "say \"hi\"") && field_is(d, 2, 1, ""));
        CHECK(pc_column(d, "age", (size_t)-1) == 1 && pc_column(d, "x", 1) == -1);
        CHECK(pc_field(d, 3, 0, NULL) == NULL && pc_field(d, 0, 2, NULL) == NULL);
        pc_free(d);
    }
    {
        pc_options o = pc_defaults();
        o.separator = ';';
        o.skip_space = 1;
        o.keep_blank = 1;
        pc_doc *d = pc_parse("a;  b\n\n \"c;d\"", (size_t)-1, &o, NULL);
        CHECK(d && pc_rows(d) == 3 && field_is(d, 0, 1, "b") && pc_cols(d, 1) == 1 && field_is(d, 1, 0, "") && field_is(d, 2, 0, "c;d"));
        pc_free(d);
    }
    {
        pc_error e;
        CHECK(pc_parse("a,b\n\"x\"y,z", (size_t)-1, NULL, &e) == NULL && e.line == 2 && e.column == 4);
        CHECK(pc_parse("a,\"b", (size_t)-1, NULL, &e) == NULL && e.line == 1 && e.column == 3);
        pc_options o = pc_defaults();
        o.lenient = 1;
        pc_doc *d = pc_parse("\"x\"y,z", (size_t)-1, &o, NULL);
        CHECK(d && field_is(d, 0, 0, "xy"));
        pc_free(d);
        o = pc_defaults();
        o.escape = '\\';
        d = pc_parse("\"a\\\"b\",c", (size_t)-1, &o, NULL);
        CHECK(d && field_is(d, 0, 0, "a\"b") && field_is(d, 0, 1, "c"));
        pc_free(d);
        o = pc_defaults();
        o.quote = 0;
        d = pc_parse("\"a,b\"", (size_t)-1, &o, NULL);
        CHECK(d && pc_cols(d, 0) == 2 && field_is(d, 0, 0, "\"a"));
        pc_free(d);
    }
    {
        /* row by row, in place */
        char buf[] = "1,2,3\n4,\"5\n6\",7";
        pc_reader rd;
        pc_reader_init_insitu(&rd, buf, strlen(buf), NULL);
        int rows = 0;
        size_t total = 0;
        while (pc_next_row(&rd) > 0) { rows++; total += rd.count; }
        CHECK(rows == 2 && total == 6);
        pc_reader_free(&rd);
    }
    /* skip_space: not the separator, even if it's a tab */
    {
        pc_options o = pc_defaults();
        o.separator = '\t';
        o.skip_space = 1;
        pc_doc *d = pc_parse("a\t\tc\n\t b\t\n", (size_t)-1, &o, NULL);
        CHECK(d && pc_rows(d) == 2 && pc_cols(d, 0) == 3 && field_is(d, 0, 1, "") && field_is(d, 0, 2, "c"));
        CHECK(pc_cols(d, 1) == 3 && field_is(d, 1, 0, "") && field_is(d, 1, 1, "b") && field_is(d, 1, 2, ""));
        pc_free(d);
    }
    /* a row with just an empty field: not a blank line */
    {
        pc_writer w;
        pc_writer_init(&w, NULL);
        pc_write_field(&w, "", 0); pc_end_row(&w);
        pc_write_field(&w, "a", 1); pc_end_row(&w);
        pc_write_field(&w, "", 0); pc_end_row(&w);
        pc_write_field(&w, "", 0); pc_write_field(&w, "", 0); pc_end_row(&w);
        pc_end_row(&w);
        char *csv = pc_writer_finish(&w, NULL);
        CHECK(csv && strcmp(csv, "\"\"\na\n\"\"\n,\n\n") == 0);
        pc_doc *d = pc_parse(csv, (size_t)-1, NULL, NULL);
        CHECK(d && pc_rows(d) == 4 && field_is(d, 0, 0, "") && field_is(d, 2, 0, "") && pc_cols(d, 3) == 2);
        pc_free(d);
        free(csv);
    }
    /* no memory, at each & every point: NULL, & nothing left behind */
    {
        size_t n = 0, i;
        char *big = (char *)malloc(20000);
        for (i = 0; i < 300; i++) n += (size_t)snprintf(big + n, 20000 - n, "%d,\"b\",c,d\n", (int)i);
        for (i = 0; i < 100; i++) n += (size_t)snprintf(big + n, 20000 - n, "e,");
        for (i = 0; i < 1000; i++) {
            pc_error e;
            allowed = (long)i;
            pc_doc *d = pc_parse(big, n, NULL, &e);
            allowed = -1;
            if (d) { CHECK(pc_rows(d) == 301 && field_is(d, 299, 0, "299")); pc_free(d); break; }
            CHECK(e.msg && strcmp(e.msg, "out of memory") == 0);
        }
        CHECK(i > 5 && i < 1000);
        free(big);
        pc_options o = pc_defaults();
        pc_writer w;
        o.separator = ';';
        pc_writer_init(&w, &o);
        allowed = 0;
        pc_write_field(&w, "a", 1);
        CHECK(pc_writer_finish(&w, &n) == NULL && n == 0);
        allowed = -1;
        pc_write_field(&w, "a", 1); pc_write_field(&w, "b", 1);
        char *csv = pc_writer_finish(&w, NULL);
        CHECK(csv && strcmp(csv, "a;b") == 0);
        free(csv);
    }
    /* writing random fields, & reading them back: the very same */
    for (int round = 0; round < 3000; round++) {
        const char *bits[] = {"a", " ", ",", ";", "\"", "\n", "\r\n", "é", "\\", "xyz", "\t"};
        pc_options o = pc_defaults();
        if (round % 3 == 1) o.separator = ';';
        if (round % 5 == 2) o.escape = '\\';
        o.crlf = round % 2;
        o.keep_blank = round % 4 < 2;
        size_t nrows = 1 + rnd() % 8, ncols = 1 + rnd() % 5;
        char fields[8][5][64];
        pc_writer w;
        pc_writer_init(&w, &o);
        for (size_t r = 0; r < nrows; r++) {
            for (size_t c = 0; c < ncols; c++) {
                fields[r][c][0] = 0;
                for (unsigned k = rnd() % 5; k; k--) strcat(fields[r][c], bits[rnd() % 11]);
                /* (a row of one empty field: a blank line with keep_blank, "" without) */
                pc_write_field(&w, fields[r][c], (size_t)-1);
            }
            pc_end_row(&w);
        }
        size_t len;
        char *csv = pc_writer_finish(&w, &len);
        pc_doc *d = pc_parse(csv, len, &o, NULL);
        int ok = d && pc_rows(d) == nrows;
        for (size_t r = 0; ok && r < nrows; r++) {
            ok = pc_cols(d, r) == ncols;
            for (size_t c = 0; ok && c < ncols; c++) {
                /* (\r\n inside a field: read back as \n) */
                char want[64], *q = want;
                for (const char *p = fields[r][c]; *p; p++) if (!(p[0] == '\r' && p[1] == '\n')) *q++ = *p;
                *q = 0;
                ok = field_is(d, r, c, want);
            }
        }
        if (!ok && failures++ < 3) printf("round trip failed:\n%s\n", csv);
        pc_free(d);
        free(csv);
    }
    printf("%s: %d failures\n", failures ? "FAILED" : "ok", failures);
    return failures != 0;
}
