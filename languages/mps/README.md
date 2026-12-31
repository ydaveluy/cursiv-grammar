# mps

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
`clang-release` preset. The CLI is `build-clang/src/mps_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/mps/MpsGrammar.hpp` |
| The AST | `src/core/mps/ast.hpp` |
| Which rows a name can link to | `src/core/mps/references/` |
| Validation checks | `src/core/mps/validation/` |
| Services of your own | `src/core/mps/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/mps/LspModule.cpp` |
| Rename | `src/lsp/mps/MpsRenameProvider.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

MPS describes optimization models in fixed columns or whitespace-separated
fields. `NAME … FREE` selects free format. When a model fits both layouts,
an aligned header and matching row and column references select fixed columns.
The parser preserves numeric spellings, including Fortran `D` exponents.

A row name in `COLUMNS`, `QSECTION` or `QCMATRIX` links to its row in `ROWS`.
As lp_solve does, an unknown row is not reported. The names of the `RHS`,
`RANGES` and `BOUNDS` cards, and of the columns, stay plain text; renaming a
row still rewrites it in the `RHS` and `RANGES` cards.

```
NAME          TESTPROB
ROWS
 N  COST
 L  LIM1
 G  LIM2
 E  MYEQN
COLUMNS
    XONE      COST                 1   LIM1                 1
    XONE      LIM2                 1
    YTWO      COST                 4   LIM1                 1
    YTWO      MYEQN               -1
    ZTHREE    COST                 9   LIM2                 1
    ZTHREE    MYEQN                1
RHS
    RHS1      LIM1                 5   LIM2                10
    RHS1      MYEQN                7
BOUNDS
 UP BND1      XONE                 4
 LO BND1      YTWO                -1
 UP BND1      YTWO                 1
ENDATA
```

## The command line

```bash
./build/src/mps_cli example/example1.mps
./build/src/mps_cli --dump example/example1.mps   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`mps_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
