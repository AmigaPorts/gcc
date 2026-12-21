# libnix stdio PGO experiment

This entry point uses the shared [library suite](../library-pgo/README.md).
Keep both contrib directories together.

Run from the AmigaPorts/gcc checkout with Python 3.9+, m68k-amigaos-gcc
and volamos on PATH. Supply the root of a matching AmigaPorts/libnix
checkout. No toolchain rebuild or installation step is involved.

```sh
python3 contrib/stdio-pgo/run.py ../libnix --cpu 68000 --out ../pgo-000
python3 contrib/stdio-pgo/run.py ../libnix --cpu 68040
python3 contrib/stdio-pgo/run.py ../libnix --opt Os
```

The default is 68000 at -O2. --out must name a new directory. It keeps
the three executables, prof/*.gcda, the last input/output pair and
per-run JSON reports. Otherwise a temporary directory is used. Use
absolute paths for --cc and --volamos when specifying executables
outside PATH. Run kept binaries from a scratch directory on AmigaOS,
as they read PROGDIR:input and overwrite PROGDIR:output.

## Design

The driver is compiled once. Only the 19 selected nix20 stdio modules
are rebuilt with -fprofile-generate and then -fprofile-use. Both measured
builds link those objects directly. Private bench_ names keep libgcov
on the installed runtime. Without isolation, writing the profile changed
fwrite's own counters during serialization and GCC rejected the result.
The installed runtime still handles startup, fclose and underlying OS I/O.
The non-instrumented baseline uses the same private names and source files.

Training runs once over 1,536 generated text records. It copies the file
by character, by line and in 64, 512, 4096 and 8192 byte blocks, rewinding
between passes. Then it parses and formats each record with sscanf,
snprintf and fprintf. EOF, partial final reads and buffer boundaries occur
naturally. These weights are a starting hypothesis. There are no timed
loops, failure injections, floating-point formats or console workloads.

Validation uses the same driver with separate inputs. Character and block
copies use all byte values, lines vary from 0 to 152 characters, and the
1,023 validation records change the names, values and output formats.
Python checks all output bytes including training against its own reference.
Only the generate binary runs train. Missing profiles and compilation
mismatches fail the run. Edit ../library-pgo/stdio_cases.py and workload.c together to change
the mix. Keep the validation cases fixed when comparing training sets.

## Initial measurements

Windows x86-64, AmigaDev 16.2-rc28, libnix c4bcdebc2075e8e5bd7f7885fd60f4244034c66c,
volamos 0.27.0. Each cell gives percent change in guest instructions /
modeled cycles relative to the same flags without PGO. Negative is fewer.
The repeated 68000 -O2 run gave identical counts.

| Validation | 68000 -O2 | 68020 -O2 | 68040 -O2 | 68000 -Os |
|---|---:|---:|---:|---:|
| Character copy | -6.37 / -2.49 | -2.22 / -1.02 | -2.38 / -1.63 | -4.25 / -1.62 |
| Line copy | -5.12 / -1.74 | -1.78 / -0.81 | -1.98 / -1.31 | -3.50 / -1.40 |
| 127-byte blocks | -2.37 / -7.30 | +6.83 / -15.94 | +4.90 / -22.14 | -0.01 / 0.00 |
| 6144-byte blocks | -0.06 / -1.28 | +1.69 / -4.13 | +1.35 / -4.87 | -0.14 / -0.04 |
| Parse and format | -11.87 / -8.95 | -7.90 / -5.84 | -9.87 / -7.54 | -3.96 / -3.99 |
| Stripped executable bytes, before â†’ after | 22264 â†’ 20708 | 21644 â†’ 20480 | 21816 â†’ 20596 | 16028 â†’ 16124 |

These are whole-program counts including startup. --clock-mhz enables
volamos accounting. The clock setting does not establish real elapsed
time. Native library calls cost zero modeled cycles. For example, the
68000 -O2 records test went from 4,875 to 179 native calls, eliminating
4,698 utility.library/SMult32 calls. Check the JSON native_calls breakdown
when comparing builds. Large transfers spend much of their time outside
the model. Verify the conflicting instruction and cycle changes on hardware.

The size figures include unused directly linked modules and potentially
both private and installed routines. Measure normally linked applications
before drawing conclusions about shipped program sizes. Test a separate
application corpus and run the libnix regression suite before adoption.
