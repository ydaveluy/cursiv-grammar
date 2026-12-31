# turtle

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
`clang-release` preset. The CLI is `build-clang/src/turtle_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/turtle/TurtleGrammar.hpp` |
| The AST | `src/core/turtle/ast.hpp` |
| How a prefix links to its declaration | `src/core/turtle/references/` |
| Validation checks | `src/core/turtle/validation/` |
| Services of your own | `src/core/turtle/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/turtle/LspModule.cpp` |
| Rename | `src/lsp/turtle/TurtleRenameProvider.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

RDF 1.1 Turtle with prefixes, IRIs, literals, blank nodes and collections. Escapes are decoded; graph semantics are not evaluated.

```turtle
@prefix ex: <http://example.org/> .
@prefix foaf: <http://xmlns.com/foaf/0.1/> .

ex:Alice a foaf:Person ;
    foaf:name "Alice" ;
    foaf:knows ex:Bob .
```

The prefix of a prefixed name, such as `ex:` or `:`, links to the last
`@prefix` or `PREFIX` that declares it before, in the same file; an unknown one is
an error. Renaming a prefix stops where it is declared again.

## The command line

```bash
./build/src/turtle_cli example/Vehicle.ttl
./build/src/turtle_cli --dump example/Vehicle.ttl   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`turtle_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
