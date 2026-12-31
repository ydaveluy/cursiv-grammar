# flowmatic

A language library built with [cursiv](https://github.com/ydaveluy/cursiv).

This port reads a compact FLOW-MATIC dialect inspired by the 1958 UNIVAC
examples. The [U1518 manual, pp. 76–78](https://bitsavers.trailing-edge.com/pdf/univac/flow-matic/U1518_FLOW-MATIC_Programming_System_1958.pdf#page=85)
uses X-1 routines for addition and multiplication. The compiler ignores the
English descriptions of those routines.

The port parses arithmetic expressions as an extension. Its operand and
`GIVING` checks follow local conventions. For example, `SUBTRACT` requires
a field as its first operand. The grammar accepts case-insensitive keywords,
empty operations and omitted periods or `(END)` markers.

The AST keeps `hasEnd`. The port does not implement execution, arithmetic
typing or the full data-description language.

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
`clang-release` preset. The CLI is `build-clang/src/flowmatic_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/flowmatic/FlowmaticGrammar.hpp` |
| The AST | `src/core/flowmatic/ast.hpp` |
| Which operations and files a name can link to | `src/core/flowmatic/references/` |
| Validation checks | `src/core/flowmatic/validation/` |
| Services of your own | `src/core/flowmatic/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/flowmatic/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```
 (0)  INPUT INVENTORY FILE-A PRICE FILE-B ; OUTPUT PRICED-INV FILE-C UNPRICED-INV
     FILE-D ; HSP D .
 (1)  COMPARE PRODUCT-NO (A) WITH PRODUCT-NO (B) ; IF GREATER GO TO OPERATION 10 ;
     IF EQUAL GO TO OPERATION 5 ; OTHERWISE GO TO OPERATION 2 .
     ...
(17)  STOP . (END)
```

[FLOW-MATIC](https://en.wikipedia.org/wiki/FLOW-MATIC) (1958) is a numbered
sequence of lines: each opens on a `(N)` label and holds one or more
statements — `INPUT`/`OUTPUT` file bindings, `COMPARE`/`MOVE`/`TEST` on a
field within a file letter, `IF`/`OTHERWISE ... GO TO OPERATION N` control
transfer. Canonical examples end each operation with `.` and the program with
`(END)`; this import grammar also accepts their omission.

`OPERATION N` links to the line with that number, and a file letter to the
`INPUT` or `OUTPUT` that declares `FILE-N`, in any letter case. A missing one is
an error, except `W`, the working storage. Field names are not linked.

## The command line

```bash
./build/src/flowmatic_cli example/example1.flowmatic
./build/src/flowmatic_cli --dump example/example1.flowmatic   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`flowmatic_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
