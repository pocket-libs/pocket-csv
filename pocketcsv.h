/*
 * PocketCSV - a small, fast, portable CSV reader & writer in C.
 * Single header, stb-style.
 *
 * Usage:
 *     #define PC_IMPLEMENTATION       // in exactly ONE .c file
 *     #include "pocketcsv.h"
 *
 * Reading (all at once):
 *     pc_error err;
 *     pc_doc *doc = pc_parse(text, len, NULL, &err);     // NULL: the defaults
 *     for (size_t r = 0; r < pc_rows(doc); r++)
 *         for (size_t c = 0; c < pc_cols(doc, r); c++) {
 *             size_t n;
 *             const char *field = pc_field(doc, r, c, &n);
 *         }
 *     pc_free(doc);
 *
 * Reading (row by row, nothing kept):
 *     pc_reader rd;
 *     pc_reader_init(&rd, text, len, NULL);
 *     while (pc_next_row(&rd) > 0)
 *         for (size_t c = 0; c < rd.count; c++) ... rd.fields[c], rd.lengths[c] ...
 *     pc_reader_free(&rd);
 *
 * Writing:
 *     pc_writer w;
 *     pc_writer_init(&w, NULL);
 *     pc_write_field(&w, "a, b", 4); pc_write_field(&w, "c", 1); pc_end_row(&w);
 *     char *csv = pc_writer_finish(&w, &len);    // free() it
 *
 * Options (define before including):
 *     PC_STATIC           make every function static (single-TU use)
 *     PC_MALLOC, PC_REALLOC, PC_FREE   the allocator (default: stdlib's)
 *
 * MIT License
 * Copyright (c) 2026 Yanis Zafirópulos
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#ifndef POCKETCSV_H
#define POCKETCSV_H

#include <stddef.h>
#include <stdint.h>

#define PC_VERSION "0.1.0"

#ifdef PC_STATIC
#  define PC_API static
#  define PC_DEF static
#else
#  define PC_API extern
#  define PC_DEF
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct pc_options {
    char     separator;     /* default ','                                    */
    char     quote;         /* default '"' - '\0': no quoting at all          */
    char     escape;        /* default '\0': a quote is written twice ("")    */
    uint8_t  skip_space;    /* spaces & tabs right before a field: skipped    */
    uint8_t  keep_blank;    /* blank lines: a row each (one empty field) -
                               otherwise, skipped (as Nim's parsecsv)         */
    uint8_t  lenient;       /* "a"b: fine (ab) - otherwise, an error          */
    uint8_t  crlf;          /* writing: lines end with \r\n                   */
} pc_options;

/* the defaults: , " no-escape - blank lines skipped - strict */
PC_API pc_options pc_defaults(void);

typedef struct pc_error {
    const char *msg;    /* NULL: no error                                   */
    size_t offset, line, column;    /* (the column: in bytes, from 1)       */
} pc_error;

/*----------------------------------------------------------------------------
 * Reading, row by row
 *--------------------------------------------------------------------------*/

typedef struct pc_reader {
    /* the row just read: count fields, each NUL-terminated */
    const char **fields;
    size_t      *lengths;
    size_t       count;
    /* (the rest: private) */
    size_t       cap;
    char        *text, *at, *end;
    char        *owned;
    pc_options   o;
    pc_error     err;
    size_t       row;
    size_t       line;
    char        *line_at;
} pc_reader;

/* text: len bytes (or (size_t)-1: up to the NUL) - copied (pc_reader_init)
 * or read right in it (..._insitu: it's changed - quoted fields unquoted in
 * place, fields NUL-terminated - & text[len] must be writable) */
PC_API int  pc_reader_init(pc_reader *rd, const char *text, size_t len, const pc_options *o);
PC_API void pc_reader_init_insitu(pc_reader *rd, char *text, size_t len, const pc_options *o);
/* 1: a row (in rd->fields) - 0: the end - -1: an error (in rd->err) */
PC_API int  pc_next_row(pc_reader *rd);
PC_API void pc_reader_free(pc_reader *rd);

/*----------------------------------------------------------------------------
 * Reading, all at once
 *--------------------------------------------------------------------------*/

typedef struct pc_doc pc_doc;

PC_API pc_doc *pc_parse(const char *text, size_t len, const pc_options *o, pc_error *err);
PC_API void    pc_free(pc_doc *doc);
PC_API size_t  pc_rows(const pc_doc *doc);
PC_API size_t  pc_cols(const pc_doc *doc, size_t row);
/* a field (NUL-terminated): NULL, if there's no such row/column */
PC_API const char *pc_field(const pc_doc *doc, size_t row, size_t col, size_t *len);
/* the first column of row 0 (the headers) with that name: -1 if none */
PC_API long pc_column(const pc_doc *doc, const char *name, size_t len);

/*----------------------------------------------------------------------------
 * Writing
 *--------------------------------------------------------------------------*/

typedef struct pc_writer {
    char      *buf;
    size_t     len, cap;
    pc_options o;
    int        failed;
    int        rowStarted;
} pc_writer;

PC_API void  pc_writer_init(pc_writer *w, const pc_options *o);
/* a field - quoted, if it has to be (a separator, a quote, a line break, or
 * spaces at either end, in it; or if it's empty & the only one in its row:
 * that'd be a blank line) */
PC_API void  pc_write_field(pc_writer *w, const char *s, size_t len);
PC_API void  pc_end_row(pc_writer *w);
/* what's been written (NUL-terminated, malloc'ed: free() it) - NULL: out of
 * memory */
PC_API char *pc_writer_finish(pc_writer *w, size_t *len);

#ifdef __cplusplus
}
#endif

#endif /* POCKETCSV_H */

/*============================================================================
 *
 * Implementation
 *
 *==========================================================================*/

#if defined(PC_IMPLEMENTATION) && !defined(PC__IMPLEMENTED)
#define PC__IMPLEMENTED

#include <string.h>
#include <stdlib.h>

#ifndef PC_MALLOC
#  define PC_MALLOC(n)     malloc(n)
#  define PC_REALLOC(p, n) realloc(p, n)
#  define PC_FREE(p)       free(p)
#endif

#if defined(__GNUC__) || defined(__clang__)
#  define PC__LIKELY(x) __builtin_expect(!!(x), 1)
#  define PC__INLINE    static inline __attribute__((always_inline))
#else
#  define PC__LIKELY(x) (x)
#  define PC__INLINE    static inline
#endif

PC_DEF pc_options pc_defaults(void) {
    pc_options o;
    memset(&o, 0, sizeof o);
    o.separator = ',';
    o.quote = '"';
    return o;
}

/* (8 bytes at a time: one of these bytes in there? as SWAR: x has a zero byte) */
#define PC__ONES  0x0101010101010101ULL
#define PC__HIGHS 0x8080808080808080ULL
PC__INLINE uint64_t pc__has(uint64_t v, uint8_t c) {
    uint64_t x = v ^ (PC__ONES * c);
    return (x - PC__ONES) & ~x & PC__HIGHS;
}

static void pc__setup(pc_reader *rd, char *text, size_t len, const pc_options *o) {
    memset(rd, 0, sizeof *rd);
    rd->o = o ? *o : pc_defaults();
    rd->text = rd->at = rd->line_at = text;
    rd->end = len ? text + len : text;
    rd->line = 1;
}

PC_DEF int pc_reader_init(pc_reader *rd, const char *text, size_t len, const pc_options *o) {
    if (len == (size_t)-1) len = strlen(text);
    char *copy = (char *)PC_MALLOC(len + 8);
    pc__setup(rd, copy, copy ? len : 0, o);
    if (!copy) { rd->err.msg = "out of memory"; return 0; }
    memcpy(copy, text, len);
    memset(copy + len, 0, 8);
    rd->owned = copy;
    return 1;
}

PC_DEF void pc_reader_init_insitu(pc_reader *rd, char *text, size_t len, const pc_options *o) {
    if (len == (size_t)-1) len = strlen(text);
    pc__setup(rd, text, len, o);
}

PC_DEF void pc_reader_free(pc_reader *rd) {
    PC_FREE((void *)rd->fields);
    PC_FREE(rd->lengths);
    PC_FREE(rd->owned);
    rd->fields = NULL;
    rd->lengths = NULL;
    rd->owned = NULL;
}

static int pc__add(pc_reader *rd, const char *s, size_t len) {
    if (rd->count == rd->cap) {
        size_t cap = rd->cap ? rd->cap * 2 : 16;
        const char **f = (const char **)PC_REALLOC((void *)rd->fields, cap * sizeof(char *));
        if (!f) return 0;
        rd->fields = f;
        size_t *l = (size_t *)PC_REALLOC(rd->lengths, cap * sizeof(size_t));
        if (!l) return 0;
        rd->lengths = l;
        rd->cap = cap;
    }
    rd->fields[rd->count] = s;
    rd->lengths[rd->count] = len;
    rd->count++;
    return 1;
}

/* (a line break: \n, \r\n or \r - past it, counted) */
PC__INLINE char *pc__newline(pc_reader *rd, char *p, const char *end) {
    if (*p == '\r') { p++; if (p < end && *p == '\n') p++; }
    else p++;
    rd->line++;
    rd->line_at = p;
    return p;
}

static int pc__fail(pc_reader *rd, const char *at, const char *msg) {
    rd->err.msg = msg;
    rd->err.offset = (size_t)(at - rd->text);
    rd->err.line = rd->line;
    rd->err.column = (size_t)(at - rd->line_at) + 1;
    return -1;
}

PC_DEF int pc_next_row(pc_reader *rd) {
    char *p = rd->at, *end = rd->end;
    const char sep = rd->o.separator, q = rd->o.quote, esc = rd->o.escape;
    rd->count = 0;
    if (rd->err.msg) return -1;
    /* (blank lines: skipped - or a row with nothing in it) */
    if (!rd->o.keep_blank) {
        while (p < end && (*p == '\n' || *p == '\r')) p = pc__newline(rd, p, end);
    } else if (p < end && (*p == '\n' || *p == '\r')) {
        rd->at = pc__newline(rd, p, end);
        *p = 0;
        if (!pc__add(rd, p, 0)) return pc__fail(rd, p, "out of memory");
        rd->row++;
        return 1;
    }
    if (p >= end) { rd->at = p; return 0; }
    for (;;) {
        char *start;
        size_t len;
        if (rd->o.skip_space) while (p < end && (*p == ' ' || *p == '\t') && *p != sep) p++;
        if (q && p < end && *p == q) {
            /* quoted: up to the closing quote - unquoted in place */
            char *open = p;
            char *w;
            p++;
            start = w = p;
            for (;;) {
                /* (a run with nothing special: all at once) */
                if (w == p) {
                    while (end - p >= 8) {
                        uint64_t v;
                        memcpy(&v, p, 8);
                        if (pc__has(v, (uint8_t)q) | pc__has(v, '\r') | pc__has(v, '\n') | (esc ? pc__has(v, (uint8_t)esc) : 0)) break;
                        p += 8;
                    }
                    w = p;
                }
                if (p >= end) return pc__fail(rd, open, "unterminated quoted field");
                char c = *p;
                if (c == q) {
                    if (!esc && p + 1 < end && p[1] == q) { *w++ = q; p += 2; continue; }
                    p++;
                    break;
                }
                if (esc && c == esc) {
                    if (p + 1 >= end) return pc__fail(rd, open, "unterminated quoted field");
                    *w++ = p[1];
                    p += 2;
                    continue;
                }
                if (c == '\r' || c == '\n') {
                    /* (a line break inside: always \n) */
                    p = pc__newline(rd, p, end);
                    *w++ = '\n';
                    continue;
                }
                *w++ = c;
                p++;
            }
            /* (anything right after it, before the separator: an error - or,
             * if lenient, part of it) */
            if (p < end && *p != sep && *p != '\n' && *p != '\r') {
                if (!rd->o.lenient) return pc__fail(rd, p, "separator expected after a quoted field");
                while (p < end && *p != sep && *p != '\n' && *p != '\r') *w++ = *p++;
            }
            len = (size_t)(w - start);
        } else {
            /* plain: up to the separator, or the end of the line */
            start = p;
            while (end - p >= 8) {
                uint64_t v;
                memcpy(&v, p, 8);
                if (pc__has(v, (uint8_t)sep) | pc__has(v, '\n') | pc__has(v, '\r')) break;
                p += 8;
            }
            while (p < end && *p != sep && *p != '\n' && *p != '\r') p++;
            len = (size_t)(p - start);
        }
        if (!pc__add(rd, start, len)) return pc__fail(rd, p, "out of memory");
        if (p < end && *p == sep) {
            /* (written over, below: the field's NUL) */
            char *after = p + 1;
            start[len] = 0;
            p = after;
            /* (a separator, & then the very end: no field after it - as Nim) */
            if (p >= end) break;
            continue;
        }
        /* the end of the line - or of everything */
        if (p < end) p = pc__newline(rd, p, end);
        start[len] = 0;
        break;
    }
    rd->at = p;
    rd->row++;
    return 1;
}

/*----------------------------------------------------------------------------
 * All at once
 *--------------------------------------------------------------------------*/

struct pc_doc {
    char       *text;
    const char **fields;
    size_t     *lengths;
    size_t     *rows;       /* where each row starts, in fields (& one more) */
    size_t      nfields, nrows;
};

PC_DEF pc_doc *pc_parse(const char *text, size_t len, const pc_options *o, pc_error *err) {
    pc_reader rd;
    pc_doc *doc = (pc_doc *)PC_MALLOC(sizeof(pc_doc));
    size_t fcap = 256, rcap = 64;
    int r;
    if (err) memset(err, 0, sizeof *err);
    if (!doc || !pc_reader_init(&rd, text, len, o)) {
        PC_FREE(doc);
        if (err) err->msg = "out of memory";
        return NULL;
    }
    memset(doc, 0, sizeof *doc);
    doc->fields = (const char **)PC_MALLOC(fcap * sizeof(char *));
    doc->lengths = (size_t *)PC_MALLOC(fcap * sizeof(size_t));
    doc->rows = (size_t *)PC_MALLOC((rcap + 1) * sizeof(size_t));
    if (doc->fields && doc->lengths && doc->rows) doc->rows[0] = 0;
    else rd.err.msg = "out of memory";
    while ((r = pc_next_row(&rd)) > 0) {
        if (doc->nfields + rd.count > fcap) {
            const char **f;
            size_t *l;
            while (doc->nfields + rd.count > fcap) fcap *= 2;
            f = (const char **)PC_REALLOC((void *)doc->fields, fcap * sizeof(char *));
            if (f) doc->fields = f;
            l = f ? (size_t *)PC_REALLOC(doc->lengths, fcap * sizeof(size_t)) : NULL;
            if (!l) { r = pc__fail(&rd, rd.at, "out of memory"); break; }
            doc->lengths = l;
        }
        if (doc->nrows == rcap) {
            size_t *rows;
            rcap *= 2;
            rows = (size_t *)PC_REALLOC(doc->rows, (rcap + 1) * sizeof(size_t));
            if (!rows) { r = pc__fail(&rd, rd.at, "out of memory"); break; }
            doc->rows = rows;
        }
        memcpy((void *)(doc->fields + doc->nfields), rd.fields, rd.count * sizeof(char *));
        memcpy(doc->lengths + doc->nfields, rd.lengths, rd.count * sizeof(size_t));
        doc->nfields += rd.count;
        doc->rows[++doc->nrows] = doc->nfields;
    }
    doc->text = rd.owned;
    rd.owned = NULL;
    if (r < 0) {
        if (err) *err = rd.err;
        pc_reader_free(&rd);
        pc_free(doc);
        return NULL;
    }
    pc_reader_free(&rd);
    return doc;
}

PC_DEF void pc_free(pc_doc *doc) {
    if (!doc) return;
    PC_FREE(doc->text);
    PC_FREE((void *)doc->fields);
    PC_FREE(doc->lengths);
    PC_FREE(doc->rows);
    PC_FREE(doc);
}

PC_DEF size_t pc_rows(const pc_doc *doc) { return doc ? doc->nrows : 0; }

PC_DEF size_t pc_cols(const pc_doc *doc, size_t row) {
    if (!doc || row >= doc->nrows) return 0;
    return doc->rows[row + 1] - doc->rows[row];
}

PC_DEF const char *pc_field(const pc_doc *doc, size_t row, size_t col, size_t *len) {
    if (!doc || row >= doc->nrows || col >= pc_cols(doc, row)) { if (len) *len = 0; return NULL; }
    size_t i = doc->rows[row] + col;
    if (len) *len = doc->lengths[i];
    return doc->fields[i];
}

PC_DEF long pc_column(const pc_doc *doc, const char *name, size_t len) {
    if (len == (size_t)-1) len = strlen(name);
    for (size_t c = 0; c < pc_cols(doc, 0); c++) {
        size_t n;
        const char *f = pc_field(doc, 0, c, &n);
        if (n == len && memcmp(f, name, len) == 0) return (long)c;
    }
    return -1;
}

/*----------------------------------------------------------------------------
 * Writing
 *--------------------------------------------------------------------------*/

static int pc__room(pc_writer *w, size_t more) {
    if (w->failed) return 0;
    if (w->len + more + 1 <= w->cap) return 1;
    size_t cap = w->cap ? w->cap : 256;
    while (cap < w->len + more + 1) cap *= 2;
    char *b = (char *)PC_REALLOC(w->buf, cap);
    if (!b) { w->failed = 1; return 0; }
    w->buf = b;
    w->cap = cap;
    return 1;
}

PC_DEF void pc_writer_init(pc_writer *w, const pc_options *o) {
    memset(w, 0, sizeof *w);
    w->o = o ? *o : pc_defaults();
}

PC_DEF void pc_write_field(pc_writer *w, const char *s, size_t len) {
    const char sep = w->o.separator, q = w->o.quote, esc = w->o.escape;
    if (len == (size_t)-1) len = strlen(s);
    if (w->rowStarted) { if (pc__room(w, 1)) w->buf[w->len++] = sep; }
    w->rowStarted = 1;
    int needs = len > 0 && (s[0] == ' ' || s[0] == '\t' || s[len - 1] == ' ' || s[len - 1] == '\t');
    size_t quotes = 0;
    for (size_t i = 0; i < len; i++) {
        char c = s[i];
        if (c == sep || c == '\n' || c == '\r') needs = 1;
        else if (q && (c == q || (esc && c == esc))) { needs = 1; quotes++; }
    }
    if (!needs || !q) {
        if (pc__room(w, len)) { memcpy(w->buf + w->len, s, len); w->len += len; }
        return;
    }
    if (!pc__room(w, len + quotes + 2)) return;
    char *o = w->buf + w->len;
    *o++ = q;
    for (size_t i = 0; i < len; i++) {
        char c = s[i];
        if (c == q || (esc && c == esc)) *o++ = esc ? esc : q;
        *o++ = c;
    }
    *o++ = q;
    w->len = (size_t)(o - w->buf);
}

PC_DEF void pc_end_row(pc_writer *w) {
    const char q = w->o.quote;
    /* (just an empty field: it'd be a blank line - & skipped, when read) */
    if (q && !w->o.keep_blank && w->rowStarted && (!w->len || w->buf[w->len - 1] == '\n') && pc__room(w, 2)) {
        w->buf[w->len++] = q;
        w->buf[w->len++] = q;
    }
    if (w->o.crlf) { if (pc__room(w, 2)) { w->buf[w->len++] = '\r'; w->buf[w->len++] = '\n'; } }
    else if (pc__room(w, 1)) w->buf[w->len++] = '\n';
    w->rowStarted = 0;
}

PC_DEF char *pc_writer_finish(pc_writer *w, size_t *len) {
    char *b;
    if (w->failed || !pc__room(w, 0)) {
        pc_options o = w->o;
        PC_FREE(w->buf);
        pc_writer_init(w, &o);
        if (len) *len = 0;
        return NULL;
    }
    w->buf[w->len] = 0;
    b = w->buf;
    if (len) *len = w->len;
    w->buf = NULL;
    w->len = w->cap = 0;
    w->rowStarted = 0;
    return b;
}

#endif /* PC_IMPLEMENTATION */
