#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Render one or more summary.json files as Markdown."""
import argparse
import json
from pathlib import Path


def change(pair):
    a, b = pair
    return 100 * (b / a - 1)


def render(summary):
    suites = summary["results"]
    passed = {k: v for k, v in suites.items() if "error" not in v}
    rows = [(name, case, m) for name, r in passed.items() for case, m in r["cases"].items()]
    deltas = [change(m["cycles"]) for _, _, m in rows]
    smaller = sum(change(r["bytes"]) < 0 for r in passed.values())
    print(f'## {summary["cpu"]} -{summary["opt"]}\n')
    print(f'{len(passed)} of {len(suites)} suites passed. '
          f'{sum(len(r["modules"]) for r in passed.values())} profiled objects. '
          f'{smaller} executables shrank.\n')
    print(f'Of {len(rows)} cases, {sum(v <= -1 for v in deltas)} used at least 1% fewer '
          f'modeled cycles and {sum(v >= 1 for v in deltas)} used at least 1% more.\n')
    for name, r in suites.items():
        if "error" in r:
            print(f'**Failed** {name} -> {r["error"].splitlines()[0]}\n')
    print('| Suite | Case | Instructions | Cycles | Native calls | Bytes |')
    print('|---|---|---:|---:|---:|---:|')
    for name, case, metrics in rows:
        size = passed[name]["bytes"]
        native = metrics["native"]
        print(f'| {name} | {case} | {change(metrics["instructions"]):+.2f}% '
              f'| {change(metrics["cycles"]):+.2f}% | {native[0]} -> {native[1]} '
              f'| {size[0]} -> {size[1]} |')
    print()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("summary", nargs="+", type=Path)
    args = parser.parse_args()
    print("# AmigaOS library PGO results\n")
    print("Negative percentages mean fewer guest instructions or modeled cycles. "
          "Arrows show baseline and PGO totals. Bytes refer to the entire stripped "
          "executable. Native OS calls cost zero modeled cycles. "
          "Counts include driver and startup. No hardware timing is implied.\n")
    for path in args.summary:
        render(json.loads(path.read_text()))
