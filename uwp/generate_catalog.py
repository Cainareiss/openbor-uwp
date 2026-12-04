"""Build the single-byte Spanish text table used by the engine's bitmap fonts."""
from pathlib import Path
import re
import sys


def literal(text):
    data = text.encode("latin-1")
    return '"' + "".join(chr(b) if 32 <= b < 127 and b not in (34, 92)
                         else f"\\{b:03o}" for b in data) + '"'


def main(source, target):
    rows = {}
    formats = re.compile(r"%[-+ #0-9.*hlL]*[diuoxXfFeEgGaAcsp%]")
    for number, line in enumerate(source.read_text(encoding="utf-8").splitlines(), 1):
        key, value = line.split("\t")
        if not value or key in rows or formats.findall(key) != formats.findall(value):
            raise ValueError(f"Invalid translation at {source}:{number}")
        rows[key] = value
    target.write_text("".join(f"    {{{literal(k)}, {literal(rows[k])}}},\n"
                              for k in sorted(rows)), encoding="ascii")


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]))
