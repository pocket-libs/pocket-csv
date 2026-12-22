#!/usr/bin/env python3
# tools/gen_csv.py <seed> [rows] [separator]: a random CSV - with quotes, line
# breaks inside fields, blank lines, \r\n... (to compare with other readers)
import random, sys
random.seed(int(sys.argv[1]))
rows = int(sys.argv[2]) if len(sys.argv) > 2 else 200
sep = sys.argv[3] if len(sys.argv) > 3 else ","
bits = ["a", "b c", " x ", "\"", sep, "\n", "\r\n", "\r", "é€😀", "123", "", "\t"]
out = []
for _ in range(rows):
    fields = []
    for _ in range(random.randint(1, 6)):
        f = "".join(random.choice(bits) for _ in range(random.randint(0, 4)))
        k = random.random()
        if k < 0.15 and all(c not in f for c in (sep, '"', "\n", "\r")): fields.append(f)
        elif k < 0.97 or int(sys.argv[1]) % 10: fields.append('"' + f.replace('"', '""') + '"')
        else: fields.append('"' + f + '"x')                 # (broken, now & then)
    out.append(sep.join(fields))
    if random.random() < 0.1: out.append("")
nl = random.choice(["\n", "\r\n"])
text = nl.join(out)
if random.random() < 0.5: text += nl
if random.random() < 0.2: text += sep
sys.stdout.write(text)
