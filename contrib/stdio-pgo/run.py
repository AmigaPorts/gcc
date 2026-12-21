#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Compatibility entry point for the original libnix experiment."""
import argparse
from pathlib import Path
import sys
import tempfile

suite_dir = Path(__file__).resolve().parents[1] / "library-pgo"
sys.path.insert(0, str(suite_dir))
import recipes
from run import experiment


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("libnix", type=Path)
    parser.add_argument("--cpu", choices=["68000", "68020", "68040", "68060"], default="68000")
    parser.add_argument("--opt", choices=["O2", "Os"], default="O2")
    parser.add_argument("--cc", default="m68k-amigaos-gcc")
    parser.add_argument("--dump", default="m68k-amigaos-gcov-dump")
    parser.add_argument("--volamos", default="volamos")
    parser.add_argument("--out", type=Path)
    args = parser.parse_args()
    suite = next(s for s in recipes.suites({"libnix": args.libnix.resolve()})
                 if s.group == "stdio")
    with tempfile.TemporaryDirectory() as tmp:
        out = args.out.resolve() if args.out else Path(tmp).resolve() / "stdio"
        result = experiment(args, suite, out)
    print("Stripped bytes", *result["bytes"])
    for name, metrics in result["cases"].items():
        print(name, *(f"{k} {a} -> {b} ({100*(b/a-1):+.2f}%)"
                      for k, (a, b) in metrics.items()))


if __name__ == "__main__":
    main()
