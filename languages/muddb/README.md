# muddb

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
`clang-release` preset. The CLI is `build-clang/src/muddb_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/muddb/MuddbGrammar.hpp` |
| The AST | `src/core/muddb/ast.hpp` |
| Which object a number links to | `src/core/muddb/references/` |
| Validation checks | `src/core/muddb/validation/` |
| Services of your own | `src/core/muddb/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/muddb/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

A LambdaMOO-style room dump: one record per line, sixteen lines per room,
closed by a marker:

```
#0
Room Zero
You are in Room Zero.  It's very dark here.
-1
1
-1
-1
-1



is briefly visible through the mist.
1
0
0

***END OF DUMP***
```

Each room is `roomno name description location contents exits next key
fail_message succ_message ofail osuccess owner pennies flags password`, one
field per line; a blank line is a field left absent rather than empty or
zero.

The numbers in `location`, `contents`, `exits`, `next`, `owner` and in a key
link to the object `#number` of the dump. A missing object is a warning;
negative numbers name no object. Object numbers follow the order of the dump, so
they cannot be renamed.

## The command line

```bash
./build/src/muddb_cli example/minimal.muddb
./build/src/muddb_cli --dump example/minimal.muddb   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`muddb_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
