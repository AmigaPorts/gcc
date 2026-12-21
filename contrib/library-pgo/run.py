#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Run fixed-work AmigaOS library PGO experiments under volamos."""
import argparse
import concurrent.futures
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys

import recipes
import stdio_cases
import vectors


def command(cmd, work):
    p = subprocess.run(cmd, cwd=work, capture_output=True, text=True,
                       errors="replace", timeout=180)
    with (work / "build.log").open("a", encoding="utf8") as log:
        print(subprocess.list2cmdline(cmd), p.stdout, p.stderr, sep="\n", file=log)
    if p.returncode or "profiling error" in p.stderr:
        raise RuntimeError(f"{cmd[0]} exited {p.returncode}: {p.stderr[:450]}")
    return p.stdout


def check_profile(path, dump):
    text = command([dump, "-l", path.name], path.parent)
    arcs = False
    for line in text.splitlines():
        if "COUNTERS " in line:
            arcs = "COUNTERS arcs " in line
        elif arcs and re.search(r":\s+\d+:\s+.*[1-9]", line):
            return
    raise RuntimeError(f"No executed arcs in {path.name}")


def experiment(args, suite, work):
    work.mkdir()
    cpp = suite.group in ("containers", "rtti")
    compiler = args.cxx if cpp else args.cc
    flags = [compiler, "-mcrt=" + suite.crt, "-m" + args.cpu, "-" + args.opt,
             *suite.flags, *(f"-D{s}=bench_{s}" for s in suite.symbols)]
    prefix = "-fprofile-prefix-path=" + str(work)
    objects = [p.stem + ".o" for p in suite.sources]

    if suite.group == "image":
        shutil.copyfile(suite.sources[0].parent / "scripts/pnglibconf.h.prebuilt",
                        work / "pnglibconf.h")
    if suite.support:
        command([*flags, "-c", *suite.support], work)
        objects.extend(p.stem + ".o" for p in suite.support)

    def build(name, *pgo):
        command([*flags, *pgo, "-c", *suite.sources], work)
        link = ["-fprofile-generate"] if name == "generate" else []
        link_flags = flags
        driver = "driver.o"
        if suite.runtime == "ixemul" and name == "generate":
            # libgcov needs newlib's _impure_ptr. Only the training harness
            # uses newlib. The two pure sort/search objects keep the ix ABI.
            driver = "trainer.o"
            link_flags = ["-mcrt=newlib" if f == "-mcrt=ixemul" else f for f in flags]
            command([*link_flags, "-DSEARCH", "-c", suite.driver,
                     "-o", driver], work)
        command([*link_flags, *link, "-s", "-o", name, driver, *objects, *suite.libs], work)

    def run(name, case):
        if suite.group == "stdio":
            data, expected = stdio_cases.fixture(case)
        else:
            data, expected = vectors.fixture(suite.group, case)
        (work / "input").write_bytes(data)
        output = work / "output"
        output.unlink(missing_ok=True)
        report = f"{name}-{case}.json"
        options = []
        if suite.runtime == "ixemul" and name != "generate":
            options = ["-V", "LIBS:" + str(args.ix_libs.resolve())]
        command([args.volamos, *options, "--cpu", args.cpu, "--clock-mhz", "7",
                 "--report-json", report, name, case], work)
        if output.read_bytes() != expected:
            raise RuntimeError(f"{name}/{case}: incorrect output")
        result = json.loads((work / report).read_text())
        return result["clock"]

    language = ["-x", "c++"] if cpp else []
    command([*flags, *language, "-D" + suite.group.upper(), "-c", suite.driver,
             "-o", "driver.o"], work)
    build("baseline")
    build("generate", prefix, "-fprofile-generate=PROGDIR:prof")
    run("generate", "train")
    for src in suite.sources:
        check_profile(work / "prof" / (src.stem + ".gcda"), args.dump)
    build("optimized", prefix, "-fprofile-use=prof", "-Werror=missing-profile")
    names = ("baseline", "optimized")
    sizes = [(work / name).stat().st_size for name in names]
    cases = stdio_cases.CASES if suite.group == "stdio" else ("mixed", "cluster")
    results = {}
    for case in cases:
        a, b = (run(name, case) for name in names)
        results[case] = {k: [a[k], b[k]] for k in ("instructions", "cycles")}
        results[case]["native"] = [v["native_calls"]["total"] for v in (a, b)]
    return dict(bytes=sizes, cases=results, modules=[s.stem for s in suite.sources])


def main():
    p = argparse.ArgumentParser(description=__doc__)
    keys = ("libnix", "newlib", "clib2", "gcc", "pthreads", "zlib", "libpng", "nix13", "ixemul")
    for key in keys:
        p.add_argument("--" + key, type=Path)
    p.add_argument("--ix-libs", type=Path)
    p.add_argument("--only", nargs="+", help="suite names or groups")
    p.add_argument("--cpu", choices=["68000", "68020", "68040", "68060"], default="68000")
    p.add_argument("--opt", choices=["O2", "Os"], default="O2")
    p.add_argument("--cc", default="m68k-amigaos-gcc")
    p.add_argument("--cxx", default="m68k-amigaos-g++")
    p.add_argument("--dump", default="m68k-amigaos-gcov-dump")
    p.add_argument("--volamos", default="volamos")
    p.add_argument("--out", type=Path, required=True)
    p.add_argument("-j", type=int, default=1)
    args = p.parse_args()
    roots = {key: getattr(args, key).resolve() for key in keys
             if getattr(args, key)}
    if "libpng" in roots and "zlib" not in roots:
        p.error("--libpng also requires --zlib")
    if "ixemul" in roots and not args.ix_libs:
        p.error("--ixemul requires --ix-libs pointing to the ixemul.library directory")
    suites = list(recipes.suites(roots))
    if args.only:
        missing = set(args.only) - {v for s in suites for v in (s.name, s.group)}
        if missing:
            p.error(f"unknown suites: {sorted(missing)}")
        suites = [s for s in suites if s.name in args.only or s.group in args.only]
    if not suites or args.j < 1:
        p.error("supply a source root and a positive job count")
    out = args.out.resolve()
    out.mkdir()
    versions = {}
    for tool in (args.cc, args.volamos, args.dump):
        versions[tool] = command([tool, "--version"], out).splitlines()[0]
    for name, root in roots.items():
        if (root / ".git").exists() and shutil.which("git"):
            versions[name] = command(["git", "-C", str(root), "rev-parse", "HEAD"], out).strip()
        else:
            versions[name] = root.name
    results = {}
    with concurrent.futures.ThreadPoolExecutor(args.j) as pool:
        jobs = {pool.submit(experiment, args, s, out / s.name): s for s in suites}
        for job in concurrent.futures.as_completed(jobs):
            name = jobs[job].name
            try:
                r = job.result()
                results[name] = r
                changes = []
                for case, metrics in r["cases"].items():
                    before, after = metrics["cycles"]
                    changes.append(f"{case} {100 * (after / before - 1):+.1f}%")
                print(name, r["bytes"], "cycles", *changes, flush=True)
            except Exception as e:
                results[name] = {"error": str(e)}
                print(name, str(e)[:180], file=sys.stderr, flush=True)
    (out / "summary.json").write_text(json.dumps(dict(cpu=args.cpu, opt=args.opt,
        versions=versions, results=results), indent=2, sort_keys=True))
    return int(any("error" in v for v in results.values()))


if __name__ == "__main__":
    sys.exit(main())
