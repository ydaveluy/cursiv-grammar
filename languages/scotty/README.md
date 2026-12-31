# scotty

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
`clang-release` preset. The CLI is `build-clang/src/scotty_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/scotty/ScottyGrammar.hpp` |
| The AST | `src/core/scotty/ast.hpp` |
| Which names a reference sees | `src/core/scotty/references/` |
| Validation checks | `src/core/scotty/validation/` |
| Services of your own | `src/core/scotty/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/scotty/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

Scotty ([esolangs.org/wiki/Scotty](https://esolangs.org/wiki/Scotty)) is
written fully prefixed: an operator names both its operands, so `+ 1 1` is
`1 + 1` and no operator ever needs a precedence table.

```
fun inc n = + n 1
fun double x = * x 2
five = 5
result = (double (inc five))
(inc -5)
```

A program is zero or more function definitions and variable assignments,
followed by one final expression — its result. `(f x)` calls a function on
one argument. A bare name in a function body is its parameter; elsewhere it is
the last assignment of that variable above it. A file sees its own names only,
and an unknown name is an error.

## The command line

```bash
./build/src/scotty_cli example/example1.scotty
./build/src/scotty_cli --dump example/example1.scotty   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`scotty_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
