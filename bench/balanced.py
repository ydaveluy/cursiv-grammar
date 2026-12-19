"""Measure real documents with language_bench and compare language-level ratios."""

import argparse
import csv
import hashlib
import json
import math
import os
import statistics
import subprocess
import sys
import tempfile
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
LANGUAGES = HERE.parent / "languages"
with (HERE / "diagnostics.csv").open(encoding="utf-8") as catalog:
    DIAGNOSTICS = {LANGUAGES / r["file"]: r["kind"] for r in csv.DictReader(catalog)}
STAGE = "parse+index"
METRICS = ("ms", "cycles/B", "instructions/B")


def target(n):
    # Adjacent targets are a factor of four apart. Their geometric midpoint
    # belongs to the larger band.
    size = 256
    while n >= 2 * size:
        size *= 4
    return size


def select(port, fixture, recovery):
    if recovery:
        return sorted(p for p, kind in DIAGNOSTICS.items()
                      if kind == "recovery" and p.is_relative_to(LANGUAGES / port))
    examples = LANGUAGES / port / "example"
    chosen = {}
    for path in [fixture, *examples.rglob("*")]:
        if path in DIAGNOSTICS or path.suffix != fixture.suffix or not path.is_file():
            continue
        n = path.stat().st_size
        if not n:
            continue
        size = target(n)
        candidate = (max(n, size) / min(n, size), path)
        if size not in chosen or candidate < chosen[size]:
            chosen[size] = candidate
    if not chosen:
        raise ValueError(f"{port}: no nonempty input for {fixture}")
    return [chosen[size][1] for size in sorted(chosen)]


def measure(port, exe, paths, args):
    recovery = args.suite == "recovery"
    results = defaultdict(list)
    with tempfile.TemporaryDirectory() as tmp:
        for i in range(args.runs):
            report = Path(tmp) / f"{i}.json"
            order = paths[::-1] if i % 2 else paths
            cmd = [exe, "--iterations", str(args.iterations), "--single-workers", "0",
                   "--no-lsp", "--json", str(report)]
            if recovery:
                cmd.append("--recovery")
            subprocess.run([*cmd, "--", *order], stdout=subprocess.DEVNULL,
                           env={**os.environ, "CURSIV_WORKERS": "0"}, check=True)
            rows = json.loads(report.read_text(encoding="utf-8"))["rows"]
            for path, row in zip(order, rows, strict=True):
                ms = row["stages"][STAGE]
                if (row["source"] != "disk:" + str(path) or row["bytes"] != path.stat().st_size
                        or row.get("recovery", False) != recovery or row["iterations"] != args.iterations
                        or ms is None or not 0 < ms < math.inf):
                    raise ValueError(f"{port}: unexpected result for {path}")
                results[path].append(row)

    for path, rows in results.items():
        data = path.read_bytes()
        counts = {(r["diagnostics"], r["references"], r["resolved"]) for r in rows}
        if len(counts) != 1:
            raise ValueError(f"{port}: inconsistent build results for {path}")
        diag, refs, resolved = counts.pop()
        perf = [r["perf"][STAGE] for r in rows]
        result = dict(suite=args.suite, language=port, file=path.relative_to(LANGUAGES).as_posix(),
                      sha256=hashlib.sha256(data).hexdigest(), bytes=len(data), target=target(len(data)),
                      runs=args.runs, iterations=args.iterations, diagnostics=diag,
                      references=refs, resolved=resolved,
                      ms=statistics.median(r["stages"][STAGE] for r in rows))
        for name in ("cycles", "instructions"):
            result[name + "/B"] = (statistics.median(p[name] for p in perf) / len(data)
                                   if all(perf) else None)
        yield result


def run(args):
    with args.ports.open(encoding="utf-8") as f:
        ports = [(port, exe, select(port, Path(source), args.suite == "recovery"))
                 for port, exe, source in csv.reader(f, delimiter="\t", quoting=csv.QUOTE_NONE)]
    jobs = [(p, exe, paths) for p, exe, paths in ports if paths]
    if not jobs:
        raise ValueError("no matching inputs")
    with ThreadPoolExecutor(args.jobs) as pool:
        groups = pool.map(lambda job: list(measure(*job, args)), jobs)
        rows = [r for group in groups for r in group]
    with args.output.open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=rows[0])
        writer.writeheader()
        writer.writerows(rows)
    print(f"{args.suite}: {len(rows)} files, {len(jobs)} languages, {args.output}")


def load(path):
    data = {}
    with path.open(newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            key = row["language"], row["file"]
            if key in data:
                raise ValueError(f"{path}: duplicate {key}")
            for metric in METRICS:
                if not row[metric] and metric != "ms":
                    continue
                if not 0 < float(row[metric]) < math.inf:
                    raise ValueError(f"{path}: invalid {metric} for {key}")
            data[key] = row
    if not data or len({r["suite"] for r in data.values()}) != 1:
        raise ValueError(f"{path}: expected one nonempty suite")
    return data


def ratios(pairs, metric):
    by_language = defaultdict(list)
    missing = set()
    for before, after in pairs:
        if not before[metric] or not after[metric]:
            missing.add(before["language"])
        else:
            by_language[before["language"]].append(float(after[metric]) / float(before[metric]))
    return {lang: statistics.geometric_mean(values)
            for lang, values in by_language.items() if lang not in missing}


def compare(args):
    before, after = load(args.before), load(args.after)
    if before.keys() != after.keys():
        raise ValueError(f"input sets differ at {min(before.keys() ^ after.keys())}")
    groups = defaultdict(list)
    for key, a in before.items():
        b = after[key]
        for field in ("suite", "target", "bytes", "sha256", "runs", "iterations",
                      "diagnostics", "references", "resolved"):
            if a[field] != b[field]:
                raise ValueError(f"{key}: {field} changed from {a[field]} to {b[field]}")
        groups[int(a["target"])].append((a, b))
        groups[0].append((a, b))

    suite = next(iter(before.values()))["suite"]
    print(f"{suite} · {STAGE} · change vs {args.before}")
    print(" target(B)  files  langs   equal time    median     cycles/B    instr./B")
    scores = [ratios(groups[0], metric) for metric in METRICS]
    for band, pairs in sorted(groups.items()):
        times, cycles, instructions = scores if not band else [ratios(pairs, m) for m in METRICS]

        def delta(values, fn=statistics.geometric_mean):
            return f"{fn(values.values()) - 1:+.2%}" if len(values) == len(times) else "n/a"

        print(f"{band or 'all':>10} {len(pairs):6} {len(times):6} {delta(times):>12}"
              f" {delta(times, statistics.median):>9} {delta(cycles):>12} {delta(instructions):>11}")
    total = sum(float(r["ms"]) for r in after.values()) / sum(float(r["ms"]) for r in before.values())
    print(f"Total time change {total - 1:+.2%}")
    if args.details:
        with args.details.open("w", newline="", encoding="utf-8") as f:
            writer = csv.writer(f)
            writer.writerow(["language", *(m + " change (%)" for m in METRICS)])
            for lang in sorted(scores[0], key=scores[0].get, reverse=True):
                writer.writerow([lang, *(100 * (s[lang] - 1) if lang in s else "" for s in scores)])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(required=True)
    measure_cmd = commands.add_parser("run", help="run the ports listed by run.cmake")
    measure_cmd.add_argument("ports", type=Path)
    measure_cmd.add_argument("output", type=Path)
    measure_cmd.add_argument("--suite", choices=["balanced", "recovery"], default="balanced")
    measure_cmd.add_argument("--iterations", type=int, default=5)
    measure_cmd.add_argument("--runs", type=int, default=3)
    measure_cmd.add_argument("--jobs", type=int, default=1)
    measure_cmd.set_defaults(action=run)
    diff = commands.add_parser("compare", help="compare two runs of the same suite")
    diff.add_argument("before", type=Path)
    diff.add_argument("after", type=Path)
    diff.add_argument("--details", type=Path)
    diff.set_defaults(action=compare)
    args = parser.parse_args()
    if args.action == run and min(args.iterations, args.runs, args.jobs) <= 0:
        parser.error("iterations, runs and jobs must be positive")
    try:
        args.action(args)
    except (KeyError, OSError, ValueError, subprocess.CalledProcessError) as error:
        sys.exit(str(error))


if __name__ == "__main__":
    main()
