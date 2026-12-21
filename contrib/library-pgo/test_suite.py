# SPDX-License-Identifier: GPL-3.0-or-later
"""Host checks. Run with python3 -B -m unittest from this directory."""
import unittest
from pathlib import Path
from unittest.mock import patch

import recipes
import run
import stdio_cases
import vectors


class SuiteTests(unittest.TestCase):
    def test_fixtures(self):
        roots = {name: Path(name) for name in
                 "libnix newlib clib2 nix13 ixemul gcc pthreads zlib libpng".split()}
        names = set()
        for suite in recipes.suites(roots):
            self.assertNotIn(suite.name, names)
            names.add(suite.name)
            objects = [s.stem for s in [*suite.sources, *suite.support]]
            self.assertEqual(len(set(objects)), len(objects))
            if suite.group == "stdio":
                fixture = stdio_cases.fixture
                cases = stdio_cases.CASES
            else:
                def fixture(case):
                    return vectors.fixture(suite.group, case)
                cases = ("mixed", "cluster")
            train = fixture("train")
            self.assertEqual(train, fixture("train"))
            for case in cases:
                data, expected = fixture(case)
                self.assertNotEqual(data, train[0])
                self.assertTrue(expected)

    @patch("run.command")
    def test_unused_profile_rejected(self, command):
        path = Path("example.gcda")
        command.return_value = ("x: COUNTERS arcs 2 counts\nx:    0: 0 0\n"
                                "x: COUNTERS time_profiler 1 counts\nx:    0: 9\n")
        with self.assertRaises(RuntimeError):
            run.check_profile(path, "dump")
        command.return_value = "x: COUNTERS arcs 2 counts\nx:    0: 0 5\n"
        run.check_profile(path, "dump")


class SelectionTests(unittest.TestCase):
    def test_timer(self):
        from selective import check_timer

        line = "case=records repeat=1 hz=715909 ticks="
        check_timer(line + "0000000100000000\n")
        for result in (line + "0000000000000000", line + "0123",
                       line.replace("715909", "0") + "0000000000000001"):
            with self.assertRaises(RuntimeError):
                check_timer(result)

    def test_both_controls_and_size(self):
        from selective import assess

        def sample(records, blocks, size=1000):
            return dict(bytes=size, cases=dict(records=dict(cycles=records),
                                               blocks=dict(cycles=blocks)))

        results = dict(stock=sample(1000, 1000), baseline=sample(995, 1000))
        for candidate, accepted in [(sample(980, 1010, 1020), True),
                                    (sample(990, 1000), False),
                                    (sample(980, 1011), False),
                                    (sample(980, 1000, 1021), False)]:
            results["optimized"] = candidate
            self.assertEqual(not assess(results), accepted)
