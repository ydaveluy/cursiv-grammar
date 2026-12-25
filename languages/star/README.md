# star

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
`clang-release` preset. The CLI is `build-clang/src/star_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/star/StarGrammar.hpp` |
| The AST | `src/core/star/ast.hpp` |
| Validation checks | `src/core/star/validation/` |
| Services of your own | `src/core/star/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/star/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

[STAR](https://en.wikipedia.org/wiki/Self-defining_Text_Archive_and_Retrieval)
(Self-defining Text Archive and Retrieval, the syntax behind the
crystallography CIF format) is a tag/value data format: a data block holds
tagged values, save frames and loop tables.

```
data_coverage

_title            "A double-quoted title"
_matrix           loop_ _row_a _row_b 1 2 3 4 stop_
```

`_title` and `_matrix` are `dataname_` tags; a value is a quoted string, a
bare literal, or a `loop_` table -- a loop can itself hold another loop as
one of its values.

## The command line

```bash
./build/src/star_cli example/example1.star
./build/src/star_cli --dump example/example1.star   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`star_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
