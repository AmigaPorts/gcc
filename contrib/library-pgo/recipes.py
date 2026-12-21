# SPDX-License-Identifier: GPL-3.0-or-later
"""Source recipes. Each entry describes one separately profiled binary."""
from dataclasses import dataclass
from pathlib import Path

import stdio_cases

HERE = Path(__file__).resolve().parent


@dataclass
class Suite:
    runtime: str
    group: str
    crt: str
    sources: list
    symbols: list
    flags: tuple = ()
    libs: tuple = ()
    support: tuple = ()

    @property
    def name(self):
        return self.runtime + "-" + self.group

    @property
    def driver(self):
        if self.group == "stdio":
            return HERE.parent / "stdio-pgo/workload.c"
        return HERE / "vector.c"


def suites(roots):
    for runtime, root in roots.items():
        if runtime in ("zlib", "libpng"):
            z = roots["zlib"]
            common = [z / (name + ".c") for name in
                      "adler32 compress deflate inffast inflate inftrees trees uncompr zutil".split()]
            crc = z / "crc32.c"
            flags = ("-I" + str(z),)
            if runtime == "zlib":
                yield Suite(runtime, "deflate", "newlib", common, [], flags, support=(crc,))
            else:
                png = [root / (name + ".c") for name in
                       "png pngmem pngread pngrio pngrtran pngrutil pngset pngtrans pngwio pngwrite pngwutil".split()]
                support = [root / (name + ".c") for name in
                           "pngerror pngget pngpread pngwtran".split()]
                yield Suite(runtime, "image", "newlib", png, [],
                            flags + ("-I.", "-I" + str(root)), ("-lm",),
                            tuple(common + [crc] + support))
            continue
        if runtime == "pthreads":
            src = root / "pthreads"
            yield Suite(runtime, "mutex", "newlib", [src / "pthread_mutex.c"],
                        ["pthread_mutex_" + s for s in ("init", "destroy", "lock", "trylock", "unlock")])
            continue
        if runtime == "ixemul":
            yield Suite(runtime, "search", "ixemul",
                        [root / "stdlib/qsort.c", root / "stdlib/bsearch.c"],
                        ["qsort", "bsearch"], ("-fgnu89-inline", "-I" + str(root / "library")))
            continue
        if runtime == "gcc":
            yield Suite(runtime, "objc", "newlib", [root / "libobjc/selector.c"],
                        [], ("-I" + str(root / "libobjc"),), ("-lobjc",))
            yield Suite(runtime, "keys", "nix20",
                        [root / "libgcc/config/m68k/gthr-amigaos.c"], [],
                        ("-I" + str(root / "libgcc"),))
            yield Suite(runtime, "atomic", "newlib",
                        [root / "libatomic/config/amigaos/lock/lock.c"], [], libs=("-latomic",))
            yield Suite(runtime, "rtti", "newlib",
                        [root / "libstdc++-v3/libsupc++/dyncast.cc"], [], ("-std=gnu++17",))
            src = root / "libstdc++-v3/src/c++98"
            yield Suite(runtime, "containers", "newlib",
                        [src / "tree.cc", src / "list.cc"], [], ("-std=gnu++17",))
            continue
        nix = runtime in ("libnix", "nix13")
        new = runtime == "newlib"
        crt = {"libnix": "nix20", "nix13": "nix13", "newlib": "newlib", "clib2": "clib2"}[runtime]
        src = root / {"libnix": "sources/nix", "nix13": "sources/nix", "newlib": "newlib/libc",
                      "clib2": "library"}[runtime]

        def recipe(group, folder, names, extra=(), flags=(), libs=()):
            names = names.split()
            paths = []
            for name in names:
                if runtime == "clib2":
                    path = src / f"{folder}_{name}.c"
                elif group == "math":
                    path = src.parent / ("math" if nix else "libm") / "common" / f"s_{name}.c"
                else:
                    path = src / folder / (name + ".c")
                paths.append(path)
            if runtime == "clib2":
                flags += ("-DNDEBUG", "-DFLOATING_POINT_SUPPORT")
            if new:
                flags += ("-I" + str(src / "string"),)
            return Suite(runtime, group, crt, paths, names + list(extra), flags, libs)

        if nix:
            yield recipe("stdio", "stdio", " ".join(stdio_cases.MODULES), ["__sprepread"])
            yield recipe("heap", "stdlib", "malloc calloc realloc",
                         ["free", "__memorylist", "__memsema", "__initmalloc", "__exitmalloc"])
            yield recipe("amiga", "../amiga/misc", "FastRand RangeRand", ["RangeSeed"])
        else:
            io = "fread fwrite fgets fputs fseek fopen fprintf snprintf sscanf"
            if new:
                aliases = ["_" + m + "_r" for m in io.split()]
                aliases += ["_vfprintf_r", "_svfprintf_r", "__ssvfscanf_r"]
                # getc.c and putc.c explicitly undefine the public macros.
                item = recipe("stdio", "stdio", io + " vfprintf svfprintf svfscanf", aliases)
                item.sources.extend([src / "stdio/getc.c", src / "stdio/putc.c"])
                yield item
            else:
                yield recipe("stdio", "stdio", io + " vfprintf vfscanf vsnprintf vsscanf fgetc fputc",
                             ["__fgetc", "__fputc", "__fgetc_check", "__fputc_check"], libs=("-lm",))
        yield recipe("strings", "string", "strlen strcmp strncmp strcpy strchr strrchr strstr")
        yield recipe("memory", "string", "memcpy memmove memset memcmp memchr")
        yield recipe("numbers", "stdlib", "strtol strtoul", ["_strtol_r", "_strtoul_r", "strtol_l", "strtoul_l"] if new else [])
        yield recipe("search", "search" if new else "stdlib", "qsort bsearch")
        yield recipe("calendar", "time", "gmtime_r")
        yield recipe("math", "math", "round trunc", libs=("-lm",))
        yield recipe("match", "extra" if nix else "sys/amigaos" if new else "unistd", "fnmatch")
