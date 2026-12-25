# gml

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
`clang-release` preset. The CLI is `build-clang/src/gml_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/gml/GmlGrammar.hpp` |
| The AST | `src/core/gml/ast.hpp` |
| Validation checks | `src/core/gml/validation/` |
| Services of your own | `src/core/gml/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/gml/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

[GML](https://en.wikipedia.org/wiki/Graph_Modelling_Language) (Graph
Modelling Language) is a plain-text format for attributed graphs: a
document is a run of `key value` pairs, and a value can itself be a
bracketed run of pairs, nested to any depth.

```
graph
[
  directed 1
  label "a tiny graph"
  node [ id 1 label "A" ]
  node [ id 2 label "B" ]
  edge [ source 1 target 2 label "A to B" ]
]
```

`graph`, `node`, `edge`, `id`, `label`, `source` and `target` are not
keywords -- the grammar is fully generic, a key is any bare word and a
value is a number, a string, a bare word, or a `[ ... ]` list. The
convention above is just the most common one.

## The command line

```bash
./build/src/gml_cli example/karate.gml
./build/src/gml_cli --dump example/karate.gml   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`gml_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
