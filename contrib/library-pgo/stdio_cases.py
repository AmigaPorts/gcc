# SPDX-License-Identifier: GPL-3.0-or-later
"""Shared stdio fixtures and libnix source list."""

MODULES = """fopen fseek fread fwrite fgets fputs getc putc __srget __swbuf
             __fflush fprintf vfprintf __vfprintf_total_size snprintf vsnprintf
             sscanf vsscanf vfscanf""".split()
CASES = ("chars", "lines", "small", "large", "records")


def fixture(case):
    if case in ("chars", "small", "large"):
        data = bytes(range(256)) * 513 + b"tail"
        return data, data
    if case == "lines":
        data = "".join("x" * (i % 153) + "\n" for i in range(1200)).encode()
        return data, data
    train = case == "train"
    rows = [(f"item{i % 71}", i * 37 - 9700) if train
            else (f"part{i:05}", 31415 - i * 53)
            for i in range(1536 if train else 1023)]
    data = "".join(f"{key} {v}\n" for key, v in rows).encode()
    expected = "".join(f"{i} {key}={v} {i:04x}\n" if train
                       else f"{i:08X} {key:<12} {v:+d}\n"
                       for i, (key, v) in enumerate(rows)).encode()
    return data, (data * 6 if train else b"") + expected
