# AmigaOS library PGO experiments

This is an opt-in GCC contrib tool. It builds private test executables
from source and never replaces installed archives. Each suite compares
a baseline with a profile-use build of the same selected modules. Use
the results to choose candidates for production builds. The profiles
belong to these experiments, including their private symbol names.

## Running

Use Python 3.9 or newer, AmigaPorts GCC and volamos on PATH. Tested with
16.2-rc28 and volamos 0.27.0 on Windows. Use source trees compatible with
the installed headers and runtime. Run from gcc/contrib/library-pgo.
Only the roots requested on the command line are needed.

```sh
python3 -B -m unittest
python3 -B run.py --libnix ../../../libnix --only stdio --out ../../../stdio-test
python3 -B report.py ../../../stdio-test/summary.json
```

For the usual m68k-amigaos-gcc projects layout, the optional Makefile
defaults to GCC, both libnix variants, newlib, clib2 and pthreads.
Adjust PROJECTS if these are elsewhere. Supply EXTRA for additional roots.

```sh
make profile CPU=68040 JOBS=4 OUT=../../../results-040
```

The full matrix below assumes sibling checkouts and extracted release
sources. Set IX_LIBS to the directory containing ixemul.library, for
example the installed m68k-amigaos/ixemul/libs directory.

```sh
python3 -B run.py --gcc ../.. --libnix ../../../libnix --nix13 ../../../libnix \
  --newlib ../../../newlib-cygwin --clib2 ../../../clib2 \
  --pthreads ../../../aros-stuff --ixemul ../../../ixemul --ix-libs "$IX_LIBS" \
  --zlib ../../../zlib-1.4 --libpng ../../../libpng \
  --cpu 68000 --opt O2 -j 4 --out ../../../results-000
python3 -B report.py ../../../results-000/summary.json > ../../../results.md
```

Use --only with group names or individual names, for example
`--only stdio gcc-rtti libnix-heap`. CPU choices are 68000, 68020, 68040
and 68060, with O2 or Os. The complete matrix was tested at O2 on
68000 and 68040. The output directory must be new. Keep it outside
source trees. Tool overrides should be absolute paths or PATH names.

## Coverage

| Source | Groups and scope |
|---|---|
| libnix, nix13, newlib, clib2 | stdio, memory, strings, numbers, search, calendar, math, match |
| libnix, nix13 | heap allocation and growth, FastRand and RangeRand |
| ixemul | qsort and bsearch |
| GCC | libgcc thread keys, libatomic lock helpers, libobjc selectors, libsupc++ dynamic casts, libstdc++ list and tree operations |
| aros-stuff | Uncontended pthread mutex lock, trylock and unlock |
| zlib | DEFLATE compression and decompression |
| libpng | RGBA memory encode and decode with zlib held constant |

The 45 suites use 186 profiled object builds per CPU, counting shared
sources separately for different runtime configurations. See recipes.py
for the exact list. Coverage is intentionally selective. For example
math covers round and trunc, calendar covers gmtime_r, and synchronization
does not model contention. Assembly, OS library implementations, stubs,
networking, SDK libraries, libdebug, FreeType and libgcov itself are
outside this matrix. The compiler and emulator are prerequisites.

## How to read a run

1. Compile the driver once. Build baseline and instrumented executables.
   Use private names where libgcov or startup needs the stock functions.
   Training ixemul search uses a newlib driver because the installed
   libgcov references _impure_ptr. Its qsort and bsearch sources retain
   ixemul compilation flags. Both measured programs use ixemul.library.
2. Run only the training case on the instrumented executable. The host
   checks the output and uses gcov-dump to require nonzero arc counts
   in every selected object. This catches driver macros bypassing a
   whole module. It does not guarantee every function ran.
3. Recompile the selected objects with -fprofile-use and missing-profile
   errors. Run baseline and optimized programs over the same held-out
   inputs. All output must match the host reference exactly. Each suite
   has independent files and profiles. A failed suite leaves diagnostics,
   the other suites continue and the runner exits nonzero.
4. Read summary.json for tool versions, source revisions where available,
   per-case guest instructions, modeled cycles, native calls and stripped
   executable sizes. Pairs are always baseline then PGO. Per-suite logs,
   raw emulator JSON, profiles and binaries are retained. For a rerun on
   hardware, recreate the desired input with the corresponding Python
   fixture. The guest reads PROGDIR:input and replaces PROGDIR:output.

The stdio sets are described in [the original experiment](../stdio-pgo/README.md).
Other groups use 1,536 deterministic training values, then 2,039 values
with a different stride and 1,021 values clustered around 500,000.
The latter exercise duplicates, small signed values and repeated sizes.
Codec groups use three different byte distributions and dimensions.
Compression tests verify decoded bytes, not the exact compressed stream.
These are synthetic workloads with deliberate common-path bias.
They do not establish a general application workload distribution.

Native calls have zero modeled cost. Watch for changes in their counts
and for disagreements between cycles and instructions. Driver overhead,
startup and directly linked support code affect results. Avoid pooling
different workloads into an application speedup. Check real applications,
hardware timings and runtime regression tests before adopting a profile.

## Extending

Add a Suite in recipes.py and a driver branch in vector.c or a separate
driver selected by Suite.driver. Give each object a unique basename.
Put unprofiled dependencies in support. Add independently computed input
and expected bytes in vectors.py, with disjoint training and validation
inputs. Check the symbols and the saved counter dumps, then run both
CPU configurations. The Python tests cover fixture separation, basename
collisions and the empty-counter rejection path.

## Selective archive experiment

Keep this separate from the toolchain build. One runtime-level candidate
list in selective.py applies to all selected CPUs. Measure the candidate
on each target before opting in. Nothing is installed or enabled by default.

```sh
make selective RUNTIME=libnix CPU=68000 SELECT_OUT=../../../trial-nix
m68k-amigaos-gcc -mcrt=nix20 -m68000 -specs=../../../trial-nix/pgo.specs app.o -o app
```

Use a new output directory without spaces. SOURCE overrides the checkout
path. The Make target uses -Os for libnix and nix13, -O2 for newlib and
clib2. The clib2 block I/O experiment disables loop unrolling and peeling
in both comparison builds. The Python entry point accepts --opt for
exploration. The candidates are getc, putc, __vfprintf_total_size and
vfscanf for both libnix variants, svfscanf for newlib and fread and
fwrite for clib2.

The training link uses objcopy to isolate its stdio calls from libgcov.
The two staged archives replace only selected members, preserving public
names. The script checks member lists, exported symbol names and types,
linker maps and output bytes. It compares the installed library, a matched
rebuild without profiles and the profile-use rebuild. Look in comparison.json
for detailed results.

The provisional filter requires at least one case with 1% fewer modeled
cycles against both controls, no case over 1% slower against either, and
at most 2% growth in the stripped workload executable against either.
A rejected trial exits 2 and withholds the top-level pgo.specs. These are
experimental thresholds. They do not qualify a build for distribution.

Use the top-level specs file only with the matching explicit runtime,
one CPU flag and the flat soft-float ABI. It uses an absolute library
path. Keep the directory in place and regenerate after any toolchain
change. Omit the specs flag to use the installed runtime again. The
68040 build is CPU-specific even when GCC shares the installed archive
with other 68020-class CPUs.

### Hardware timing

Add `--hardware` to the selective command. For example, from this directory:

```sh
python3 -B selective.py libnix ../../../libnix --cpu 68020-60 --hardware --out ../../../trial-nix
```

Selective builds accept `68000`, `68020-60`, `68040` and `68060`. The
shared `-m68020-60` target trains and validates on the volamos 68040
model. The others use the named CPU. See `cpu` and `model` in
`comparison.json`. Only use binaries compatible with the physical CPU.
The timer needs timer.device with ReadEClock (V36 or later), even for
nix13. Never install the staged archives over a shared multilib.

This option leaves the cycle comparison on the original `app-*` binaries.
It also links `time-stock`, `time-baseline` and `time-optimized` from
the same driver object with its entry point renamed. Each gets a records
smoke test under volamos. The timer builds and `fixtures/` are available
even if the emulator filter withholds the specs file (exit 2).

1. Use a new scratch directory on the Amiga RAM disk. Copy the three
   `app-*` and three `time-*` programs there. Do not run `generate`.
2. Copy `fixtures/records.in` there as `input`. Run `app-stock records`.
   Compare `output` byte for byte with `fixtures/records.expected` before
   running the next program. Repeat for baseline and optimized, and for
   chars, lines, small and large with the corresponding fixtures. Stop on
   a nonzero exit or a mismatch. Every invocation overwrites `output`.
3. Restore the desired input and run, for example, `time-stock records 3`.
   Use the same count (1 to 1000) in all three arms. Each launch warms up
   once, then times that many complete passes, including reopening the
   input and flushing and closing the output. The final pass leaves its
   output for verification. No console output or transfers are timed.
4. Read `hz` and `repeat` as decimal and `ticks` as one 64-bit hexadecimal
   value. Milliseconds per pass are `1000 * int(ticks, 16) / hz / repeat`.
   Reject failed commands and incomplete timer lines. Rotate all six
   permutations of the three arms twice for twelve samples per arm.
   Compare medians and spread against both controls. Report normal
   executable sizes using `app-*`, excluding the timer.
