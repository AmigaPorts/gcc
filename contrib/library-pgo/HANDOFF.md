# AmigaOS library PGO handoff

**Update:** [A3000 results](A3000.md) and [hardware timing instructions](README.md#hardware-timing) supersede the original hardware plan below.

## Original Windows handoff

Read this first when resuming on the machine with the real Amiga.
The working branch is `work/library-pgo` in `AmigaPorts/gcc`. The user
requested a branch without a pull request. Keep the work on that branch.
The main question is whether a small maintainable change to library builds
can make ordinary Amiga programs faster on real machines.

**The original Windows trials did not include physical measurements.**
The previous host ran Windows, a cross compiler and volamos. Local
A3000-named disks and a WinUAE serial capture script were emulator
resources. Do not count those as hardware access. The next host is
expected to have the actual connection details. Consult its project
instructions and established test workflow before attempting a run.

## First hour on the next machine

1. Check the current branch, working tree and the local instructions. Keep
   unrelated work intact. Fetch `origin/work/library-pgo` if necessary.
   The starting GCC commit was `8205e8e304a61fecc7360625cedd7fc77a51ceb1`
   on `amiga16.2`. The suite and first selection prototype are in
   `6a36a5faf8584df0f1127625f441dfa43639fc0a`.
2. Identify the actual A3000, CPU, accelerator, FPU, clock, OS version,
   memory layout, cache state, transfer method and remote command facility.
   Keep passwords and local access details out of Git. Record enough
   machine information to reproduce timings. The toolchain manual mentions
   an A3000 with a 50 MHz 68060 in an older experiment. This does not
   establish the configuration of the machine you can reach.
3. Read `contrib/library-pgo/README.md` and `contrib/stdio-pgo/README.md`.
   The related toolchain repository is `AmigaPorts/m68k-amigaos-gcc`.
   Its `doc/pgo.md` documents profile paths, volamos and historical
   hardware tests. Its `doc/options.md` describes CPU and runtime options.
4. Run host tests, then one complete libnix selective build. Inspect the
   map and the comparison report. Confirm that the same compiler and
   runtime headers are used for all arms of the comparison.
5. Prove that stock, matched baseline and PGO binaries produce identical
   expected results on the A3000. Then measure them there. Timing support
   for real hardware is the main missing piece. Start with libnix records
   and character copying. Try the clib2 block cases next.
6. Report measurements and anomalies before proposing production changes.
   The user is concerned about maintenance cost. A decision to leave a
   module alone is a useful outcome.

## Repository layout and reproduction

All new code lives under `contrib`. There are no changes to the compiler,
the default GCC build, installed libraries or the other repositories.
The old stdio entry point imports the shared runner. Keep both directories.
The following commands assume that GCC and the runtime repositories
are siblings under one projects directory. Use absolute paths when the
layout differs. Run commands from `gcc/contrib/library-pgo` unless noted.

```sh
git status -sb
python3 -B -m unittest
m68k-amigaos-gcc --version
m68k-amigaos-gcov-dump --version
volamos --version
python3 -B selective.py libnix ../../../libnix --cpu 68000 --out ../../../trial-nix
```

The last command is also available as

```sh
make selective RUNTIME=libnix CPU=68000 SELECT_OUT=../../../trial-nix
```

The output directory must be new. Give each independent run a unique
directory. Keep the path simple and free of whitespace. Generated specs
contain absolute paths to the staged library. Rebuild them on the new
host. Copying a specs file from Windows to a Unix system will not work.
Use the same checkout of libnix for `libnix` and `nix13`. The `newlib`
argument takes the root of `newlib-cygwin`. The `clib2` argument takes
the root of `clib2`. Supply the runtime source tree matching the installed
headers. All cross binutils should come from the same toolchain.

The initial runs used AmigaDev 16.2-rc28, volamos 0.27.0, and the
following source revisions. They are a reproduction reference. If using
newer revisions, log them and regenerate both controls and profiles.

| Repository | Revision |
|---|---|
| m68k-amigaos-gcc | eb29eef6c6e0fa6010b5edc9aab8aa65ee75d709 |
| libnix | c4bcdebc2075e8e5bd7f7885fd60f4244034c66c |
| newlib-cygwin | 2fa03968945dfdcfbb2281df4a7b9cd5176c9353 |
| clib2 | 61ed33b6ae0203b85b173a655172b40d1c84fbf6 |
| ixemul | 6500cecc00862a0b96a5f26e6219140207a3e238 |
| aros-stuff | 622d69af242de28fcb840d3bd0caf44b0e01b5f6 |
| libpng | 3061454d980de7d53608f594194cfac722721d2a |
| zlib | 1.4 from the toolchain default-archives file |

The original GCC checkout was sparse. A complete checkout also works.
The GCC suites use libgcc/config/m68k, libatomic/config/amigaos, libobjc,
libstdc++-v3/libsupc++ and libstdc++-v3/src/c++98. Use a full newlib tree
or include the internal locale, ctype, posix and AmigaOS headers as well
as the obvious source directories.

## Two experiments with different questions

### Broad survey

`run.py` runs the suites in `recipes.py`. It measures how a selected
group of source files responds to PGO at fixed options. Most suites use
private symbols and directly linked objects. This is good for isolating
code under test. Size comparisons there include objects that normal
archive linking might omit. The survey does not install or build a
general-purpose replacement libc.

The full survey covered 45 suites, 186 profiled object builds and 102
held-out validation cases per CPU. The counts include repeated builds of
the same source under different runtime configurations. All validation
outputs matched at -O2 on the emulated 68000 and 68040. On 68000, 43 cases
used at least 1% fewer modeled cycles and 21 used at least 1% more. On
68040 those counts were 55 and 14. Only 11 and 10 executables respectively
shrank. Some Amiga random number workloads regressed by about 19%.
This is the reason to avoid global profile-use flags.

`stdio_cases.py` supplies the expected byte streams for `../stdio-pgo/workload.c`.
`vectors.py` and `vector.c` handle other groups. `report.py` renders the
broad survey summary.json files. It does not parse selective comparison.json.
The complete survey command and details for optional source roots are in
the README. For a quick check, run

```sh
python3 -B run.py --libnix ../../../libnix --only stdio --cpu 68000 --out ../../../survey-nix
python3 -B report.py ../../../survey-nix/summary.json
```

### Selective archive experiment

`selective.py` addresses the much narrower question of what a normally
linked application receives. It locates the installed archive through
GCC, copies it into two private build directories and replaces only
the selected members. It checks the member list, external definitions
and linker map. It compares three builds of the same workload driver.

| Binary | What it measures |
|---|---|
| `app-stock` | What the installed compiler and libraries give a user today |
| `app-baseline` | Same selected source, flags and archive layout as the candidate, without PGO |
| `app-optimized` | Same rebuild with the training counts consumed |

The comparison against baseline estimates the contribution of PGO.
The comparison against stock estimates the practical effect of switching
from the current installation. A newer runtime source, a different CPU
tuning, or changing -Os to -O2 can move the stock comparison substantially.
Keep all three controls in hardware tests. In the initial 68040 libnix
test, character copying improved against a rebuilt -O2 control yet
regressed against stock. The libnix build normally uses -Os for these
objects. This is why the default for that runtime is now -Os.

The following candidate lists are provisional. Their definitions are
centralized in SELECT in selective.py. The same list is tested per CPU.

| Runtime | Archive members | Build choice |
|---|---|---|
| libnix and nix13 | getc, putc, __vfprintf_total_size, vfscanf | -Os with libnix builtin and loop-pattern restrictions |
| newlib | libc_a-svfscanf.o | -O2 |
| clib2 | stdio_fread.o and stdio_fwrite.o | -O2 with loop unrolling and peeling disabled in both controls built from source |

For clib2, the ordinary libc and the floating point versions of formatted
I/O in libm are separate. Linking -lm changed which archive supplied the
formatters. The selective trial intentionally covers only block I/O.
Check the maps again when adding floating point or changing link flags.
For newlib, give GCC the final member filename with -o. Renaming a
compiled file after the fact left the wrong name in its Amiga HUNK_UNIT.
For the shared libnix archive, keep nix13 and nix20 trials isolated.

## Observations from the selective runs

These are emulator cycle changes for the indicated cases in the initial
archive trials. Negative numbers mean fewer modeled cycles. Size is the
stripped test executable. No row is evidence of physical A3000 latency.

| Runtime / CPU | Case | vs matched build | vs stock | Stock to candidate bytes | Filter |
|---|---|---:|---:|---:|---|
| nix20 68000 | records | -3.86% | -3.86% | 15964 to 16076 | pass |
| nix13 68000 | records | -3.86% | -3.86% | 15988 to 16100 | pass |
| nix20 68040 | records | -1.33% | -1.12% | 15464 to 15592 | pass |
| nix13 68040 | records | -1.33% | -1.12% | 15484 to 15612 | pass |
| clib2 68000 | large blocks | -6.21% | -12.96% | 34116 to 34116 | pass |
| clib2 68040 | large blocks | +2.73% | -9.70% | 33888 to 33888 | hold |
| newlib 68000 | records | -1.13% | -1.94% | 79368 to 80944 | pass |
| newlib 68040 | records | -0.89% | -3.43% | 77920 to 79696 | hold |

The provisional assess() filter requires the same case to improve at
least 1% against both controls. No case may regress more than 1% against
either control, and executable size may grow at most 2% against either.
These cutoffs are engineering choices made during exploration. They are
not user requirements. They were chosen while looking at this corpus,
so fresh real application tests matter. Exit 2 with WITHHELD means the
experiment completed but the selection failed. Read comparison.json for
the reason. An actual build or validation error should be investigated
separately. Only a passing run produces a top-level pgo.specs.

## Physical A3000 verification plan

### Target compatibility

The original selective command offered 68000 and 68040. A stock 68030
A3000 must not be given a 68040 binary. Start with 68000 code for a
compatibility run. Confirm the actual processor before choosing any
more specific target. The 68000 timing on a 68060 would still be a
68060 running 68000 code. Label both the code target and the actual CPU.

For a useful production comparison consider the existing -m68020-60
multilib. Check `m68k-amigaos-gcc -print-multi-lib` and the actual
`-print-file-name=libnix.a` output under the chosen flags. The installed
archive can be shared across 020/030/040/060 while a replacement member
compiled for one processor can contain instructions unsuitable for the
others. Never put a tuned 040 archive into the shared multilib directory.
Separate compile target from volamos CPU when adding this support.
The -m68020-60 flag is a compiler option, not an emulator CPU name.
Use the actual machine's normal ABI. The prototype was tested for flat
soft-float builds only.

### Prepare a correctness run

The selective output has three application binaries, linker maps, profiles,
logs, per-run JSON files, comparison.json and the last input/output pair.
The last input cannot stand in for the whole corpus. To create all five
validation fixtures on the host from `contrib/library-pgo`, run

```sh
python3 -B - <<'PY'
from pathlib import Path
import stdio_cases
out = Path("../../../a3000-fixtures")
out.mkdir()
for case in stdio_cases.CASES:
    data, expected = stdio_cases.fixture(case)
    (out / (case + ".in")).write_bytes(data)
    (out / (case + ".expected")).write_bytes(expected)
PY
```

Transfer the three application binaries and the matching input using the
machine's established binary transfer method. Preserve file contents and
executable permissions. Use a dedicated scratch directory with enough
space. The programs read `PROGDIR:input` and replace `PROGDIR:output`.
Do not point them at existing user files. Put the binaries in that
same directory. For example, copy records.in there as input and run
`app-stock records`, retrieve output and compare it byte-for-byte against
records.expected on the host. Repeat for app-baseline and app-optimized.
Collect each result before it is overwritten. Then do the same for
chars, lines, small and large. Abort timings if any return code or byte
comparison fails. Do not transfer generate or use it for timings.

The chars case copies 131,332 bytes, including every byte value.
The small and large cases use the same payload with 127 and 6144 byte
requests. The lines case uses varied line lengths. Records combines
fgets, sscanf, snprintf and fprintf on 1,023 input rows with formats and
data that differ from training. The profile generator used 1,536 other
records plus copies with different block sizes. Keep correctness and
rare error cases out of the training distribution.

### Measure what the user cares about

The original workload had no internal hardware timer. A successful launch
alone gives no useful performance measurement. Check the next host for
an existing trusted timing harness before writing another one. If needed,
add a separate benchmark mode or a small companion program that measures
fixed batches with timer.device ReadEClock. Record the returned frequency
and use full-width tick differences. Capture raw counts, avoid formatting
or remote console output in the timed region, and make sure writes have
actually been flushed when measuring end-to-end I/O.

* Start on a RAM disk to reduce device latency. A separate disk-backed
  pass is valuable for real-world impact. Keep both clearly labeled.
* Measure each arm with the same inputs, output handling, compiler options,
  cache setup and memory class. Use enough fixed repetitions to make each
  sample long relative to timer overhead. Keep the repeat count identical
  for all three arms. Do not use timed loops for profile generation.
* Warm up, rotate the order of stock, baseline and candidate, and collect
  multiple interleaved samples. A starting point is nine samples per arm.
  Record all raw timings, medians and spread. Repeat borderline cases.
  Do not claim a small improvement when it is within the observed noise.
* Prefer on-machine timing over measuring the host transfer or remote-shell
  round trip. OS library calls, filesystem overhead and real cache effects
  can materially change the ordering seen under volamos. For example,
  volamos charges zero guest cycles to native CopyMem calls.
* Include at least one independent application or input corpus not used
  to choose the candidate list. A text conversion tool and an archive
  utility are useful examples. Check real linked program sizes too.
* Report stock versus PGO and matched baseline versus PGO separately.
  If the gain is from flags alone, prefer the simpler flag change.
  Keep any result that disproves the optimization.

## How the current prototype avoids corrupt profiles

Instrumenting fwrite directly in an ordinary statically linked libc
allowed libgcov to alter its own counters while serializing them.
GCC rejected inconsistent branch and value counts. The survey uses
preprocessor naming for many isolated routines. The selective builder
instead compiles the chosen source with its normal names, then applies
objcopy symbol renames to the training link only. This leaves the normal
profile-use object with the correct C symbol names. Wrappers in the
training driver are ordinary uninstrumented objects. The driver and
wrapper references must reach the isolated implementations.

Do not suppress missing-profile or coverage-mismatch diagnostics.
check_profile() uses the target gcov-dump to find a nonzero arc count
per selected object. A .gcda file by itself is insufficient. Earlier,
libnix string header inlines bypassed whole functions. The count check
caught this. It does not prove coverage of every function or establish
that the case mix is representative. Inspect the profile dump if a
result looks implausible. An alternate path for future production builds
would be a runtime-specific counter transport. Avoid adding one until
hardware evidence justifies the maintenance cost.

## Maintainability and known limitations

The user's concern is that bespoke build variants will grow out of
control. Keep the policy outside ordinary compilation. A good end state
would be one optional training job, one small reviewed list of eligible
objects per runtime, and the runtime's own existing build rules consuming
profiles with their original flags and ABI. Keep default non-PGO builds
working without Python, volamos or profile files. Reuse the existing
multilib definitions. Prefer dropping an inconsistent candidate over
adding an ever-growing table of CPU exceptions.

The current selective script is a research harness. It is deliberately
isolated from the production toolchain. It reimplements a subset of
runtime compile flags and has not proved ABI compatibility across all
configurations. Comparing exported names and types does not establish
full ABI or behavioral equivalence. Run the relevant runtime regression
suites and inspect compiler diagnostics before considering adoption.
Do not commit generated .gcda files, local paths, staged libraries or
machine-specific connection settings.

Several practical details matter for the next iteration.

* GCC's specs put the installed libnix directory before a normal user
  -L on this toolchain. A private -specs file puts the staged archive
  first. Always inspect the map. The nested check.specs are internal
  test inputs, including in rejected trials. Only the top-level
  pgo.specs represents a passing candidate. Remove that flag to revert.
* The generated guard checks for an expected CPU option, the runtime
  and incompatible ABI flags. A command line with two conflicting -m
  CPU flags can pass the presence check. This was observed with -m68000
  followed by -m68020. Use exactly one target flag. Strengthen this
  check or remove the specs workaround when integrating into native
  build rules. Do not rely on it as general multilib validation.
* The broad survey and selective runner have some shared logic but
  different report formats. If retaining both, factor common fixture
  execution and report handling into one small module. The wrapper
  under stdio-pgo is for compatibility.
* The ixemul survey only covers qsort and bsearch. The installed
  libgcov needed _impure_ptr. The training driver therefore uses
  newlib with ixemul-compiled pure search objects. Both measured
  binaries run with ixemul.library using an explicit LIBS mapping.
  Do not generalize this to stateful ixemul code.
* No production build integration, default flag changes, release
  artifacts, or hardware performance claims have been made.
  The next decision should follow physical measurements.

## What to leave for the user

Give the actual hardware configuration, the exact compiler and source
versions, the commands needed to reproduce the trials, a table of paired
timings and size changes and a recommendation for each retained group.
Explain what remains uncertain. If the physical machine is unavailable,
identify the concrete connection problem and keep the emulator and
hardware results separate. Keep working on `work/library-pgo`. The user
asked to push that branch without opening a PR.
