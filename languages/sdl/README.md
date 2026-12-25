# sdl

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
`clang-release` preset. The CLI is `build-clang/src/sdl_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/sdl/SdlGrammar.hpp` |
| The AST | `src/core/sdl/ast.hpp` |
| Validation checks | `src/core/sdl/validation/` |
| Services of your own | `src/core/sdl/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/sdl/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

SDL (the HP/DEC Structure Definition Language) describes a data structure once
and translates it into several target languages. A module holds constants,
items and aggregates:

```
MODULE example;

CONSTANT max_entries EQUALS 10;

AGGREGATE record STRUCTURE PREFIX "rec_";
    id        LONGWORD;
    flags     BITFIELD MASK LENGTH 4;
    entries   WORD DIMENSION 0:max_entries-1;
END record;

ITEM record_count ADDRESS GLOBAL;

END_MODULE example;
```

`AGGREGATE`/`END` declares a `STRUCTURE` or `UNION`; `ITEM` and `CONSTANT`
declare a single field or value. `example/` contains sample SDL documents.

## The command line

```bash
./build/src/sdl_cli example/test1.sdl
./build/src/sdl_cli --dump example/test1.sdl   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`sdl_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
