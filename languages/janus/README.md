# janus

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
`clang-release` preset. The CLI is `build-clang/src/janus_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/janus/JanusGrammar.hpp` |
| The AST | `src/core/janus/ast.hpp` |
| Which names a reference sees | `src/core/janus/references/` |
| Validation checks | `src/core/janus/validation/` |
| Services of your own | `src/core/janus/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/janus/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

Janus is the reversible imperative language created by Christopher Lutz and Howard Derby. This port follows the explicit syntax in their 1986 description and preserves CALL/UNCALL, inverse updates and control-flow assertions.

```
n acc history[9]

PROCEDURE double
  READ n
  acc += n
  n += acc
  acc -= n/2
  WRITE n

PROCEDURE main
  CALL double
  UNCALL double
  ...
```

`CALL` and `UNCALL` link to a procedure of the same file, which gives go to
definition, find references, rename and completion. An unknown procedure is an
error.

## The command line

```bash
./build/src/janus_cli example/example1.janus
./build/src/janus_cli --dump example/example1.janus   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`janus_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
