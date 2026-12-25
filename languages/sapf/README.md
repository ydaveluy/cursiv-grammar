# sapf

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
`clang-release` preset. The CLI is `build-clang/src/sapf_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/sapf/SapfGrammar.hpp` |
| The AST | `src/core/sapf/ast.hpp` |
| Validation checks | `src/core/sapf/validation/` |
| Services of your own | `src/core/sapf/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/sapf/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

[sapf](https://github.com/lfnoise/sapf) is concatenative: a document is a flat
sequence of numbers, words, lists, forms and functions that a stack-based
interpreter folds left to right.

```
{analog_bubbles :rate1 -.2 :decay 8}.out play  ; change parameters
```

`{...}` is a form (`:rate1`/`:decay` its keys), `.out` a word prefixed by `.`,
and `analog_bubbles`/`play` plain words — every atom stands for a stack
operation the real interpreter carries out; the grammar only fixes their
shape.

## The command line

```bash
./build/src/sapf_cli example/example28.sapf
./build/src/sapf_cli --dump example/example28.sapf   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`sapf_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
