# cobol85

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
`clang-release` preset. The CLI is `build-clang/src/cobol85_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/cobol85/Cobol85Grammar.hpp` |
| The AST | `src/core/cobol85/ast.hpp` |
| Validation checks | `src/core/cobol85/validation/` |
| How names link | `src/core/cobol85/references/` |
| Services of your own | `src/core/cobol85/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/cobol85/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

A grammar for normalized free-format COBOL text: divisions, data descriptions
and procedure paragraphs, including selected vendor extensions.

```cobol
IDENTIFICATION DIVISION.
PROGRAM-ID. HelloWorld.

PROCEDURE DIVISION.
DISPLAY "Hello World".
STOP RUN.
```

The data names of `REDEFINES`, `RENAMES` and `DEPENDING ON` link to their
items, in any letter case. The statements keep names as plain text, so rename
is not offered.

## The command line

```bash
./build/src/cobol85_cli example/example1.cbl
./build/src/cobol85_cli --dump example/example1.cbl   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`cobol85_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
