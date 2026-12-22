<h1 align="center">
    PocketCSV
</h1>

<p align="center">
    <b>Small, fast & portable<br>CSV reading & writing, in a single C header</b>
    <br><br>
    <img src="https://img.shields.io/badge/license-MIT-blue.svg?style=for-the-badge">
    <img src="https://img.shields.io/badge/language-C-6489E2.svg?style=for-the-badge" alt="Language"/>
</p>

---

<!--ts-->

* [What does this library do?](#what-does-this-library-do)
* [How do I use it?](#how-do-i-use-it)
    * [Reading](#reading)
    * [Writing](#writing)
    * [Options](#options)
* [How fast is it?](#how-fast-is-it)
* [Testing](#testing)
* [License](#license)

<!--te-->

---

### What does this library do?

It reads CSV - all at once into a table, or row by row without keeping anything - and writes it, quoting only what has to be quoted. Any separator, any quote character, doubled quotes or an escape character; `\n`, `\r\n` or `\r` line breaks, inside quoted fields too. No dependencies: one header file, in C99 (it compiles as C++ too).

With the defaults, it reads exactly as Nim's `parsecsv` does (the one Arturo uses): the same fields, the same blank lines skipped, the same errors.

### How do I use it?

Include it, and define `PC_IMPLEMENTATION` in exactly one `.c` file.

#### Reading

All at once:

```c
#define PC_IMPLEMENTATION
#include "pocketcsv.h"

pc_error err;
pc_doc *doc = pc_parse(text, len, NULL, &err);       /* NULL: the defaults */
if (!doc) {
    printf("%s, at line %zu, column %zu\n", err.msg, err.line, err.column);
    return;
}
long age = pc_column(doc, "age", (size_t)-1);         /* by header */
for (size_t r = 1; r < pc_rows(doc); r++) {
    size_t n;
    const char *field = pc_field(doc, r, (size_t)age, &n);   /* NUL-terminated, too */
    ...
}
pc_free(doc);
```

Row by row:

```c
pc_reader rd;
pc_reader_init(&rd, text, len, NULL);     /* or pc_reader_init_insitu: no copy */
int r;
while ((r = pc_next_row(&rd)) > 0) {
    for (size_t c = 0; c < rd.count; c++)
        use(rd.fields[c], rd.lengths[c]);
}
if (r < 0) printf("%s\n", rd.err.msg);
pc_reader_free(&rd);
```

#### Writing

```c
pc_writer w;
pc_writer_init(&w, NULL);
pc_write_field(&w, "name", 4);    pc_write_field(&w, "says", 4);      pc_end_row(&w);
pc_write_field(&w, "Doe, J", 6);  pc_write_field(&w, "\"hi\"", 4);    pc_end_row(&w);
size_t len;
char *csv = pc_writer_finish(&w, &len);     /* name,says\n"Doe, J","""hi"""\n - free() it */
```

#### Options

`pc_options o = pc_defaults();`, then:

| | default | |
|---|---|---|
| `separator` | `,` | |
| `quote` | `"` | `\0`: no quoting at all |
| `escape` | `\0` | a quote inside a quoted field is written twice - or, with an escape character, after it |
| `skip_space` | 0 | spaces & tabs right before a field: skipped |
| `keep_blank` | 0 | blank lines: rows (with one empty field) - otherwise, skipped |
| `lenient` | 0 | `"a"b` is `ab` - otherwise, an error |
| `crlf` | 0 | writing: lines end with `\r\n` |

At compile time: `PC_STATIC` (everything `static`), `PC_MALLOC`/`PC_REALLOC`/`PC_FREE`.

### How fast is it?

Against Nim's `parsecsv` (`-d:danger`), on a 35.7 MB file (400,000 rows, some of them quoted), on an x86-64 Mac:

| | |
|---|---:|
| PocketCSV, row by row | 567 MB/s |
| PocketCSV, all at once | 399 MB/s |
| Nim parsecsv, row by row | 206 MB/s |

Fields are found 8 bytes at a time (SWAR), and unquoted in place - only when there's something to unquote.

### Testing

`make test`: the API, options, errors, and thousands of random tables written & read back. `tools/gen_csv.py` makes random CSV (quotes, line breaks inside fields, blank lines, broken fields...) - every one of them read just as Nim's `parsecsv` reads it.

### License

MIT License

Copyright (c) 2026 Yanis Zafirópulos
