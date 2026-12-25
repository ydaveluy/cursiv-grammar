# tinybasic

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
`clang-release` preset. The CLI is `build-clang/src/tinybasic_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/tinybasic/TinybasicGrammar.hpp` |
| The AST | `src/core/tinybasic/ast.hpp` |
| Validation checks | `src/core/tinybasic/validation/` |
| Services of your own | `src/core/tinybasic/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/tinybasic/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```
50 INPUT "GUESS A NUMBER?", G
60 C = C+1
70 IF G=N GOTO 110
80 IF G>N PRINT "LOWER"
90 IF G<N PRINT "HIGHER"
100 GOTO 50
110 PRINT "YOU GUESSED IT IN", C, " TRIES!"
```

This port follows the educational `tinybasic.g4` dialect of
[TinyBASIC](https://en.wikipedia.org/wiki/Tiny_BASIC): each line optionally
starts with a line number, and holds one statement -- `PRINT`, `IF`, `GOTO`,
`INPUT`, an assignment (`LET` is itself optional), `GOSUB`/`RETURN`, or one of
`CLEAR`/`LIST`/`RUN`/`END`. A variable is a single letter `A`-`Z`; arithmetic
is `+ - * /` over variables and numbers, with `IF` comparing two expressions
with `< <= <> >< > >= =`.

## The command line

```bash
./build/src/tinybasic_cli example/example1.tinybasic
./build/src/tinybasic_cli --dump example/example1.tinybasic   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`tinybasic_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
