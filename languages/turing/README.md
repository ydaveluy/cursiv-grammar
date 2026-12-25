# turing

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
`clang-release` preset. The CLI is `build-clang/src/turing_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/turing/TuringGrammar.hpp` |
| The AST | `src/core/turing/ast.hpp` |
| Validation checks | `src/core/turing/validation/` |
| Services of your own | `src/core/turing/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/turing/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

[Turing](https://en.wikipedia.org/wiki/Turing_(programming_language)) is
Ontario's teaching language: Pascal-like declarations and control flow, plus
`put`/`get` for formatted I/O and `1-indexed` substrings.

```turing
var name : string
put "What is your name?"
get name
put "Hello, ", name, "!"
```

`tests/showcase.t`, which exercises constants, types
(standard, subrange, array, record, named), procedures and functions,
`if`/`case`/`for`/`loop`, and expressions including
`init(...)` and substrings.

## The command line

```bash
./build/src/turing_cli example/example1.t
./build/src/turing_cli --dump example/example1.t   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`turing_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
