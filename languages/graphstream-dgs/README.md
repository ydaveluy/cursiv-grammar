# graphstreamdgs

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
`clang-release` preset. The CLI is `build-clang/src/graphstreamdgs_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/graphstreamdgs/GraphstreamDgsGrammar.hpp` |
| The AST | `src/core/graphstreamdgs/ast.hpp` |
| Which node or edge a name links to | `src/core/graphstreamdgs/references/` |
| Validation checks | `src/core/graphstreamdgs/validation/` |
| Services of your own | `src/core/graphstreamdgs/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| What a completion inserts | `src/lsp/graphstreamdgs/GraphstreamDgsCompletionProvider.hpp` |
| LSP features | `src/lsp/graphstreamdgs/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```
DGS004
triangle 0 6
an A
an B
an C
ae AB A B
ae BC B C
ae CA C A
```

[GraphStream DGS](http://graphstream-project.org/doc/Advanced-Concepts/The-DGS-File-Format/)
is the event log a GraphStream graph reads or writes: a header naming the
format version and the graph, then a stream of `an`/`cn`/`dn` (node),
`ae`/`ce`/`de` (edge) and `cg`/`st`/`cl` (graph, time step, clear) events,
each carrying `name:value` attributes.

A node or edge name links to the last `an` or `ae` before it that no `dn`, `de`
or `cl` has removed since. As a strict GraphStream graph does, `ae`, `dn` and
`de` report a missing name as an error, and `cn` and `ce` ignore it. The edges
of a removed node are not removed with it.

## The command line

```bash
./build/src/graphstreamdgs_cli example/triangle1.dgs
./build/src/graphstreamdgs_cli --dump example/triangle1.dgs   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`graphstreamdgs_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
