# parkingsign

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
`clang-release` preset. The CLI is `build-clang/src/parkingsign_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/parkingsign/ParkingsignGrammar.hpp` |
| The AST | `src/core/parkingsign/ast.hpp` |
| Validation checks | `src/core/parkingsign/validation/` |
| Services of your own | `src/core/parkingsign/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/parkingsign/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

A stream of Los Angeles parking-sign texts, one sign after another, the shape
a text-recognition pass over sign photos would hand you:

```
NO PARKING 9AM TO 12 NOON MONDAY STREET CLEANING
NO STOPPING 7AM TO 9AM 4PM TO 7PM EXCEPT SATURDAY & SUNDAY
2 HOUR PARKING 8AM TO 6PM EXCEPT SUNDAY
TOW-AWAY TEMPORARY NO PARKING 6:30AM TO 4PM EXCEPT SATURDAY & SUNDAY
DISTRICT NO. 78 PERMITS EXEMPT
```

A sign is recognized from its syntax, its kind read off the words alone (`NO PARKING`, `NO
STOPPING`, `N HOUR PARKING`, `PERMITS`, …); the document is the sequence of
signs a single pole carries.

## The command line

```bash
./build/src/parkingsign_cli example/example1.parkingsign
./build/src/parkingsign_cli --dump example/example1.parkingsign   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`parkingsign_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
