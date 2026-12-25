# spl

A language library built with [cursiv](https://github.com/ydaveluy/cursiv).

## Build

You need Git, Ninja, CMake 3.30 or later and a C++20 compiler with
`std::format` and `musttail` support. Use GCC 16 or Clang 22 on Linux, Apple
Clang from Xcode 26.4 or later on macOS, or Clang from MSYS2 CLANG64 on
Windows.

```bash
cmake --preset gcc-release
cmake --build build
ctest --test-dir build --output-on-failure
```

On Windows, run the build and tests from the MSYS2 CLANG64 shell with the
`clang-release` preset. The CLI is `build-clang/src/spl_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/spl/SplGrammar.hpp` |
| The AST | `src/core/spl/ast.hpp` |
| Validation checks | `src/core/spl/validation/` |
| Services of your own | `src/core/spl/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/spl/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```
index=web sourcetype=access_combined
  | rex field=_raw "user=(?<user>\w+)"
  | table _time user status
```

A search: a leading, comma-less list of terms (here two field comparisons,
ANDed by mere juxtaposition), piped into `rex` and `table`. `search` may be
written or dropped; `|` starts every stage after the first.

## Lookup fields

In `| lookup prices.csv sku AS id OUTPUT price AS amount, currency`, the
command has one `ast::Lookup` operation. Its `table` is `prices.csv`.
Each entry in `inputs` or `outputs` is a `LookupField` in source order.
The input maps table field `sku` to event field `id`. The outputs map
`price` to `amount` and keep `currency` under its own name. An omitted
`AS` leaves `eventField` empty. `outputNew` records the use of `OUTPUTNEW`,
and `local` and `update` hold the search options.

## The command line

```bash
./build/src/spl_cli example/simple_query.spl
./build/src/spl_cli --dump example/simple_query.spl   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`spl_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
