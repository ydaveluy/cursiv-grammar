import argparse
import csv
import io
import statistics
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path
from unittest.mock import patch

import balanced as bench


class CorpusTest(unittest.TestCase):
    def test_selection(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            examples = root / "p/example"
            examples.mkdir(parents=True)
            sizes = {"empty.x": 0, "small.x": 18, "other.y": 256, "broken.x": 256,
                     "b.x": 257, "a.x": 257, "lower.x": 2048, "upper.x": 8192}
            for name, size in sizes.items():
                (examples / name).write_bytes(b"x" * size)
            fixture = root / "p/test.x"
            fixture.write_bytes(b"x" * 1024)
            broken = examples / "broken.x"
            with patch.object(bench, "LANGUAGES", root), patch.object(
                    bench, "DIAGNOSTICS", {broken: "recovery"}):
                self.assertEqual([p.name for p in bench.select("p", fixture, False)],
                                 ["a.x", "test.x", "lower.x", "upper.x"])
                self.assertEqual(bench.select("p", fixture, True), [broken])

    def test_recovery_catalog(self):
        for path, kind in bench.DIAGNOSTICS.items():
            self.assertTrue(path.is_file(), path)
            self.assertIn(kind, ("recovery", "conversion"))


class ScoreTest(unittest.TestCase):
    def test_equal_languages(self):
        pairs = [
            (dict(language="a", ms=4), dict(ms=1)),
            (dict(language="a", ms=1), dict(ms=1)),
            (dict(language="b", ms=1000), dict(ms=2000)),
        ]
        scores = bench.ratios(pairs, "ms")
        self.assertEqual(scores, {"a": 0.5, "b": 2})
        self.assertAlmostEqual(statistics.geometric_mean(scores.values()), 1)

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root = Path(tmp.name)
        self.args = argparse.Namespace(before=root / "old.csv", after=root / "new.csv",
                                       details=root / "changes.csv")

    def report(self, path, *rows):
        base = dict(language="a", file="x", suite="balanced", target=256, bytes=20,
                    runs=1, iterations=1, diagnostics=0, references=0, resolved=0,
                    sha256="hash", **dict.fromkeys(bench.METRICS, 1))
        with path.open("w", newline="") as stream:
            writer = csv.DictWriter(stream, fieldnames=base)
            writer.writeheader()
            writer.writerows(base | row for row in rows)

    def test_incomplete_counters(self):
        self.report(self.args.before, {}, dict(file="y"), dict(language="b"))
        self.report(self.args.after, {"cycles/B": ""}, dict(file="y"), dict(language="b"))
        with redirect_stdout(io.StringIO()) as output:
            bench.compare(self.args)
        self.assertIn("n/a", output.getvalue())
        with self.args.details.open(newline="") as stream:
            changes = {r["language"]: r["cycles/B change (%)"] for r in csv.DictReader(stream)}
        self.assertEqual(changes, {"a": "", "b": "0.0"})

    def test_different_inputs_are_refused(self):
        self.report(self.args.before, {})
        for field in ("sha256", "suite", "iterations", "diagnostics", "references"):
            self.report(self.args.after, {field: "changed"})
            with self.assertRaisesRegex(ValueError, field):
                bench.compare(self.args)
        self.report(self.args.after, {}, {})
        with self.assertRaisesRegex(ValueError, "duplicate"):
            bench.compare(self.args)
