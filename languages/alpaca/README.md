# alpaca

An [ALPACA](https://catseye.tc/article/Languages.md#alpaca) cellular-automaton
description language library built with
[cursiv](https://github.com/ydaveluy/cursiv).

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
`clang-release` preset. The CLI is `build-clang/src/alpaca_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/alpaca/AlpacaGrammar.hpp` |
| The AST | `src/core/alpaca/ast.hpp` |
| Which names a reference sees | `src/core/alpaca/references/` |
| Validation checks | `src/core/alpaca/validation/` |
| Services of your own | `src/core/alpaca/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/alpaca/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```
state Dead  " " to Alive when 3 Alive and 5 Dead;
state Alive "*" to Dead when 4 Alive or 7 Dead.
```

An ALPACA 1.1 document declares `state`s, `class`es and `neighbourhood`s,
separated by `;`. A final `.` ends the description; `begin` introduces an
initial configuration whose exact source is retained in the AST. A state carries a display
glyph and transition rules (`to <state> when <condition>`); a condition
counts neighbours matching a state or class, tests equality between two
state references, or combines those with `and`/`or`/`xor`/`not`.
Adjacency counts retain their decimal spelling without a machine-integer
bound. The lowercase `v` is an arrow, as defined by ALPACA 1.1.

State, class and neighbourhood names link to their definition in the same
description. An unknown name is an error.

## The command line

```bash
./build/src/alpaca_cli example/conway.alp
./build/src/alpaca_cli --dump example/conway.alp   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`alpaca_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
