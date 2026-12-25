# informix

An Informix 4GL language built with [cursiv](https://github.com/ydaveluy/cursiv).
Informix 4GL is a screen-oriented procedural language with embedded SQL:
`MAIN`/`FUNCTION`/`REPORT` blocks, `DEFINE`d variables (scalars, arrays,
records), control flow, and SQL statements (`SELECT`, cursors, `PREPARE`)
written directly inline.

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
`clang-release` preset. The CLI is `build-clang/src/informix_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/informix/InformixGrammar.hpp` |
| The AST | `src/core/informix/ast.hpp` |
| Validation checks | `src/core/informix/validation/` |
| Services of your own | `src/core/informix/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/informix/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```
MAIN
DEFINE i SMALLINT
FOR i = 1 TO 10
   DISPLAY i
END FOR
END MAIN
```

A `MAIN` block: a `DEFINE`d variable, a `FOR` loop, a `DISPLAY` statement.
`example/` contains sample programs; `tests/coverage.4gl` demonstrates
embedded SQL, cursors, records/arrays, datetime types and screen statements.

The port models core Informix 4GL statements and an embedded SQL subset,
using HCL Informix 4GL 7.51 as its reference. Function/report modules can omit
`MAIN`; the AST retains SQL qualifiers, UI/report options and expression
formatting. It does not execute 4GL or provide database catalogue/type checking.

## The command line

```bash
./build/src/informix_cli example/example2.4gl
./build/src/informix_cli --dump example/example2.4gl   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`informix_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
