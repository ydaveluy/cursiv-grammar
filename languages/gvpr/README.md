# gvpr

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
`clang-release` preset. The CLI is `build-clang/src/gvpr_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/gvpr/GvprGrammar.hpp` |
| The AST | `src/core/gvpr/ast.hpp` |
| Validation checks | `src/core/gvpr/validation/` |
| Services of your own | `src/core/gvpr/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/gvpr/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

[gvpr](https://graphviz.org/pdf/gvpr.1.pdf) is Graphviz's graph-pattern
scanning language: a `BEGIN`/`N`/`E`/`END`-shaped script with C-flavoured
statements and expressions, run over one or more graphs.

```
N[layer=="(*a*)"]
```

`t1.gvpr`: a bare pattern with no action -- every node whose `layer`
attribute is `"(*a*)"` matches. A fuller shape:

```
BEG_G {
  node_t n = isNode($, ARGV[0]);
}
N [(indegree == 1) && (outdegree == 1)] {
  color = "blue";
}
```

`BEG_G`/`N`/`E`/`END_G` blocks run once per graph, once per node, once per
edge; `N`/`E` additionally take a `[...]` guard evaluated before the `{...}`
action runs.

## The command line

```bash
./build/src/gvpr_cli example/t1.gvpr
./build/src/gvpr_cli --dump example/t1.gvpr   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`gvpr_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
