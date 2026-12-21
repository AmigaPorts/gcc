#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Stage a private CRT archive with PGO on explicitly selected members."""
import argparse
import json
from pathlib import Path
import re
import shutil

import recipes
from run import check_profile, command
import stdio_cases

NIX = ("getc", "putc", "__vfprintf_total_size", "vfscanf")
SELECT = {
    "libnix": NIX,
    "nix13": NIX,
    "newlib": ("svfscanf",),
    "clib2": ("stdio_fread", "stdio_fwrite"),
}


def assess(results):
    """Return reasons to withhold a specs file, using both controls."""
    candidate = results["optimized"]
    failures = []
    for control in ("stock", "baseline"):
        base = results[control]
        if candidate["bytes"] * 100 > base["bytes"] * 102:
            failures.append(f"over 2% executable growth vs {control}")
        for case, metrics in base["cases"].items():
            if candidate["cases"][case]["cycles"] * 100 > metrics["cycles"] * 101:
                failures.append(f"{case} over 1% slower vs {control}")
    if not any(all(candidate["cases"][case]["cycles"] * 100 <=
                   results[control]["cases"][case]["cycles"] * 99
                   for control in ("stock", "baseline"))
               for case in candidate["cases"]):
        failures.append("no case improved at least 1% against both controls")
    return failures


def exports(directory, member):
    text = command(["m68k-amigaos-nm", "-g", "--defined-only", member], directory)
    return {tuple(line.split()[-2:]) for line in text.splitlines() if line.strip()}


def check_timer(text):
    """Smoke-test one batch under volamos without using its elapsed time."""
    match = re.fullmatch(r"case=records repeat=1 hz=([1-9][0-9]*) ticks=([0-9a-fA-F]{16})",
                         text.strip())
    if not match or not int(match[2], 16):
        raise RuntimeError("Invalid EClock result: " + text[:200])


def stage(runtime, root, cpu, work, opt, hardware=False):
    if any(c.isspace() or c in "%{}*" for c in work.as_posix()):
        raise ValueError("Use a simple output path without whitespace or GCC specs metacharacters")
    work.mkdir()
    suite = next(s for s in recipes.suites({runtime: root.resolve()}) if s.group == "stdio")
    cc = ["m68k-amigaos-gcc", "-mcrt=" + suite.crt, "-m" + cpu, "-" + opt]
    # -m68020-60 is a compiler target, not a volamos CPU.
    model = "68040" if cpu == "68020-60" else cpu
    cpu_spec = "m68020-60" if cpu == "68020-60" else "mcpu=" + cpu
    ar = "m68k-amigaos-ar"
    archive = "libnix.a" if suite.crt.startswith("nix") else "libc.a"
    installed = Path(command([*cc, "-print-file-name=" + archive], work).strip()).resolve(strict=True)
    members = command([ar, "t", installed], work).splitlines()
    prefix = "libc_a-" if runtime == "newlib" else ""
    selected = [prefix + name + ".o" for name in SELECT[runtime]]
    if any(members.count(m) != 1 for m in selected):
        raise RuntimeError("Missing or ambiguous archive member")
    original = work / "original"
    original.mkdir()
    command([ar, "x", installed, *selected], original)
    sources = {p.stem: p for p in suite.sources}
    source_flags = [*cc, *suite.flags]
    if runtime == "clib2":
        # The floating-point formatters come from libm and are a separate variant.
        source_flags.remove("-DFLOATING_POINT_SUPPORT")
        source_flags.extend(["-DUSE_64_BIT_INTS", "-fno-builtin", "-fno-common", "-fno-unroll-loops", "-fno-peel-loops"])
        if cpu != "68000":
            source_flags.append("-DM68020")
    if suite.crt.startswith("nix"):
        source_flags.extend(["-fno-builtin", "-fno-tree-loop-distribute-patterns"])
    profile = "-fprofile-prefix-path=" + str(work)

    def execute(binary, case, timed=False):
        data, expected = stdio_cases.fixture(case)
        (work / "input").write_bytes(data)
        output = work / "output"
        output.unlink(missing_ok=True)
        if timed:
            check_timer(command(["volamos", "--cpu", model, binary, case, "1"], work))
        else:
            report = binary + "-" + case + ".json"
            command(["volamos", "--cpu", model, "--clock-mhz", "7", "--report-json",
                     report, binary, case], work)
        if output.read_bytes() != expected:
            raise RuntimeError(f"{binary}/{case} output mismatch")
        if not timed:
            return json.loads((work / report).read_text())["clock"]

    # Compile with real names. Rename only the training link's references
    # after instrumentation so that gcov has independent file operations.
    command([*cc, "-c", suite.driver, "-o", "driver.o"], work)
    def compile_members(flags):
        for stem, member in zip(SELECT[runtime], selected):
            command([*source_flags, *flags, "-c", sources[stem], "-o", member], work)

    generate = [profile, "-fprofile-generate=PROGDIR:prof"]
    compile_members(generate)
    wrappers = [s for s in sources if s not in SELECT[runtime]]
    command([*source_flags, "-c", *(sources[s] for s in wrappers)], work)
    (work / "rename").write_text("".join(f"_{s} _bench_{s}\n" for s in suite.symbols))
    train = []
    for obj in ["driver", *wrappers, *(prefix + s for s in SELECT[runtime])]:
        train.append("train-" + obj + ".o")
        command(["m68k-amigaos-objcopy", "--redefine-syms=rename",
                 obj + ".o", train[-1]], work)
    command([*cc, "-fprofile-generate", "-o", "generate", *train], work)
    execute("generate", "train")
    for stem in SELECT[runtime]:
        check_profile(work / "prof" / (prefix + stem + ".gcda"), "m68k-amigaos-gcov-dump")

    def build(label, flags):
        dest = work / label
        dest.mkdir()
        compile_members(flags)
        for member in selected:
            shutil.copyfile(work / member, dest / member)
            if exports(original, member) != exports(dest, member):
                raise RuntimeError("Changed external definitions in " + member)
        shutil.copyfile(installed, dest / archive)
        command([ar, "rs", archive, *selected], dest)
        if command([ar, "t", archive], dest).splitlines() != members:
            raise RuntimeError("Archive member list changed")
        (dest / "check.specs").write_text(
            "%rename link original_link\n\n*link:\n"
            f"%{{!mcrt={suite.crt}:%ePGO requires -mcrt={suite.crt}}} "
            f"%{{!{cpu_spec}:%ePGO requires -m{cpu}}} "
            "%{fbaserel*|m68881|mhard-float:%ePGO requires flat soft-float ABI} "
            "-L" + dest.as_posix() + " %(original_link)\n\n")
        return ["-specs=" + str(dest / "check.specs")]

    links = {"stock": [], "baseline": build("baseline", []),
             "optimized": build("optimized", [profile, "-fprofile-use=prof", "-Werror=missing-profile"])}

    def link(label, binary, map_name, *objects):
        specs = links[label]
        command([*cc, *specs, "-Wl,-Map," + map_name, "-s", "-o", binary,
                 *objects], work)
        link_map = (work / map_name).read_text().replace("\\", "/")
        if specs:
            for member in selected:
                if (work / label / archive).as_posix() + "(" + member + ")" not in link_map:
                    raise RuntimeError("Linker did not select " + member)

    results = {}
    for label in links:
        binary = "app-" + label
        link(label, binary, label + ".map", "driver.o")
        results[label] = {"bytes": (work / binary).stat().st_size,
                          "cases": {case: execute(binary, case) for case in stdio_cases.CASES}}
    if hardware:
        # Keep the measured driver identical to the one validated above.
        command(["m68k-amigaos-objcopy", "--redefine-sym", "_main=_pgo_workload",
                 "driver.o", "workload.o"], work)
        command([*cc, "-c", recipes.HERE / "eclock.c",
                 "-o", "eclock.o"], work)
        for label in links:
            link(label, "time-" + label, "time-" + label + ".map",
                 "workload.o", "eclock.o")
            execute("time-" + label, "records", timed=True)
        fixtures = work / "fixtures"
        fixtures.mkdir()
        for case in stdio_cases.CASES:
            data, expected = stdio_cases.fixture(case)
            (fixtures / (case + ".in")).write_bytes(data)
            (fixtures / (case + ".expected")).write_bytes(expected)
    rejected = assess(results)
    (work / "comparison.json").write_text(json.dumps(dict(cpu=cpu, model=model, opt=opt, runtime=runtime,
        rejected=rejected, installed=str(installed), selected=selected, results=results), indent=2))
    if rejected:
        print("WITHHELD", ", ".join(rejected))
    else:
        shutil.copyfile(work / "optimized/check.specs", work / "pgo.specs")
        print("Accepted", work / "pgo.specs")
    print(runtime, cpu, [r["bytes"] for r in results.values()])
    for case in stdio_cases.CASES:
        a, b, c = [r["cases"][case]["cycles"] for r in results.values()]
        print(case, f"vs {opt} {100*(c/b-1):+.2f}%, vs stock {100*(c/a-1):+.2f}%")
    return not rejected


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("runtime", choices=SELECT)
    p.add_argument("root", type=Path)
    p.add_argument("--cpu", choices=["68000", "68020-60", "68040", "68060"], default="68000")
    p.add_argument("--opt", choices=["O2", "Os"])
    p.add_argument("--out", type=Path, required=True)
    p.add_argument("--hardware", action="store_true",
                   help="also link AmigaOS EClock drivers and export validation fixtures")
    args = p.parse_args()
    opt = args.opt or ("Os" if args.runtime in ("libnix", "nix13") else "O2")
    if not stage(args.runtime, args.root, args.cpu, args.out.resolve(), opt, args.hardware):
        raise SystemExit(2)
