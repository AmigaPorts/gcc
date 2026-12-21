# SPDX-License-Identifier: GPL-3.0-or-later
import datetime
import struct


def reference(group, x):
    if group in ("memory", "heap"):
        return (1 + x % (1024 if group == "memory" else 2048)) * 256 + x % 256
    if group == "strings":
        return len(f"DH{x % 4}:projects/data/file{x}.c") * 256 + ord("c" if x % 2 else "o")
    if group == "numbers":
        return 2 * x - 500000
    if group == "calendar":
        day = datetime.date(1970, 1, 1) + datetime.timedelta(days=(630720000 + x * 997) // 86400)
        return day.year * 10000 + day.month * 100 + day.day
    if group == "math":
        v = x - 500000
        return (1 if v >= 0 else -1) * (3 * ((abs(v) + 8) // 16) + abs(v) // 16)
    if group == "match":
        return 2 + x % 2
    if group in ("atomic", "keys", "mutex"):
        return x + 1
    if group == "objc":
        return (5, 7, 9, 6)[x % 4]
    if group == "rtti":
        return x % 3 != 0
    if group == "amiga":
        seed = x * 8191 & 0xffffffff
        for _ in range(9):
            seed = ((seed << 1) & 0xffffffff) ^ (0x1d872b41 if not 0 < seed < 2**31 else 0)
        return (seed >> 8) & 255
    raise ValueError(group)


def fixture(group, case):
    if group in ("deflate", "image"):
        width = {"train": 48, "mixed": 63, "cluster": 40}[case]
        data = bytes(((i // 4 + i // width) % 256 if case == "train" else
                      (i * 41 + i // 31) % 256 if case == "mixed" else i // 128)
                     for i in range(width * 4 * 32))
        return data, data
    # Fixed arithmetic progression modulo a prime, independent of host RNG.
    size, step, start = {"train": (1536, 7919, 11), "mixed": (2039, 40009, 101),
                         "cluster": (1021, 37, 499907)}[case]
    xs = [(start + i * step) % 999983 for i in range(size)]
    if case == "cluster":
        xs = [x % 113 + 499943 for x in xs]
    ys = sorted(xs) if group in ("search", "containers") else [reference(group, x) for x in xs]

    def pack(seq):
        return struct.pack(f">{size}I", *(x & 0xffffffff for x in seq))

    return pack(xs), pack(ys)
