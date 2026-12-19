# Benchmarks

After building a language, run its `<id>_bench` executable from the repository root:

```sh
build/csv/src/csv_bench languages/csv/example/example1.csv --iterations 5 --json build/csv/bench.json
```

The report includes parsing, workspace and language-server feature timings.
Use `--help` for options, including `--csv`, `--rss` and `--no-lsp`.

To benchmark several languages together:

```sh
cmake -S . -B build/selected -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCURSIV_GRAMMARS=csv;json"
cmake --build build/selected --target bench --parallel 2
cmake --build build/selected --target run-bench
```

Reports are written to `build/selected/bench/`. The runner uses each language's
CLI test input and runs only benchmark executables already built.

## Balanced comparisons

The balanced suite gives each language equal weight. It requires Python 3.10
or later and uses the same native executables as `run-bench`. Build the same
ports in two directories, then run these commands from the repository root.

```sh
cmake --build build/before --target run-bench-balanced
cmake --build build/after --target run-bench-balanced
python3 bench/balanced.py compare build/before/bench/balanced.csv build/after/bench/balanced.csv \
        --details build/changes.csv
```

Defaults are three runs of five iterations with one process at a time. Use
the script to change these settings or select a subset. Keep the hardware,
load, parallelism and build options consistent.

```sh
cmake -DBUILD_DIR=build/selected -DSUITE=balanced -DOUT_DIR=build/subset \
      -DLANGUAGES=csv,json -DRUNS=5 -DITERATIONS=15 -DJOBS=4 -P bench/run.cmake
```

Each port contributes its CLI fixture and files of the same extension under
`example/` as candidates. The runner picks one nonempty document per size
band, closest by ratio to 256 bytes, 1 KiB, 4 KiB, 16 KiB, 64 KiB and so on.
Twice the target starts the next band. The relative path breaks ties.
Missing bands stay empty. A new parse failure stops the run.

Each run uses the fastest build's stage timings. Each row gives the median
`parse+index` time, cycles per byte and instructions per byte across runs,
without LSP or worker threads. The comparison checks
input hashes, iteration counts, diagnostics and references. It takes the
geometric mean of after/before ratios within each language, then across
languages. Negative changes indicate faster execution or lower counts.
The median describes the middle language. The total time includes every
file at its actual cost. A missing hardware counter yields `n/a` for its group.

## Recovery

Use `run-bench-recovery` or `-DSUITE=recovery` with a Cursiv build supporting
`--recovery`. This writes `recovery.csv` for the syntax repairs listed in
[diagnostics.csv](diagnostics.csv). The parser must recover and build a tree
on each input. Conversion errors are excluded from both suites. Compare two
recovery reports with the same `compare` command.

## Code generation

The [21 November 2026 report](generation-2026-11-21.csv) covers all 315
languages in a local GCC 16.2.1 Release build. To extract the same columns
from an existing top-level Ninja build, run this read-only command:

```sh
python3 bench/generation.py build/selected > generation.csv
```

`generation_ms` is the wall time Ninja recorded for the last generation step,
including output directory setup and file writes. Parallel build activity and
existing outputs can affect it. `generated_cpp_bytes` is the total size of
the generated `.cpp` and `.hpp` files. Compilation time is excluded.
