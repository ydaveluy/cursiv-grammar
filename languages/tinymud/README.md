# tinymud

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
`clang-release` preset. The CLI is `build-clang/src/tinymud_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/tinymud/TinymudGrammar.hpp` |
| The AST | `src/core/tinymud/ast.hpp` |
| Validation checks | `src/core/tinymud/validation/` |
| Services of your own | `src/core/tinymud/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/tinymud/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```
@desc me=Igor is a ferret with an evil glint in his eye.
@lock me=me
@fail me=Igor chomps you on the knee with his little sharp teeth.
@ofail me=howls in pain as Igor bites them.
```

A document is a transcript of selected TinyMUD1.5.4 commands and actions,
one per line; blank lines are ignored. Names/references, exit aliases and
free text use their native delimiters. Argument whitespace is normalized;
the CST retains the input spelling. Game state and privileges are separate.

## The command line

```bash
./build/src/tinymud_cli example/example1.tinymud
./build/src/tinymud_cli --dump example/example1.tinymud   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`tinymud_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
