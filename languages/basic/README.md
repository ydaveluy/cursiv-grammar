# basic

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
`clang-release` preset. The CLI is `build-clang/src/basic_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/basic/BasicGrammar.hpp` |
| The AST | `src/core/basic/ast.hpp` |
| Which lines a jump can link to | `src/core/basic/references/` |
| Validation checks | `src/core/basic/validation/` |
| Services of your own | `src/core/basic/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/basic/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```basic
100 PRINT "Hello world"
```

jvmBASIC ([source](https://github.com/teverett/jvmBASIC)) is a line-numbered
BASIC: every line starts with a `NUMBER`, and `GOTO`/`GOSUB` jump to one.
Whitespace, newlines included, is insignificant: a line boundary is wherever the
next line number can start, not a token of its own.

```basic
100 FOR I = 1 TO 10
110   PRINT I; " squared is "; I * I
120 NEXT I
130 IF I > 5 THEN GOTO 200
200 END
```

The number after `GOTO`, `GOSUB` or `THEN` links to that line of the program. A
missing line is an error for a `GOTO` or `GOSUB` statement and a warning for the
other jumps; a program with an `INCLUDE` reports none. Computed `GOSUB` targets
and `FN` names are not linked.

## The command line

```bash
./build/src/basic_cli example/hello.bas
./build/src/basic_cli --dump example/hello.bas   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`basic_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
