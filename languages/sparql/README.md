# sparql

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
`clang-release` preset. The CLI is `build-clang/src/sparql_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/sparql/SparqlGrammar.hpp` |
| The AST | `src/core/sparql/ast.hpp` |
| How a prefix links to its declaration | `src/core/sparql/references/` |
| Validation checks | `src/core/sparql/validation/` |
| Services of your own | `src/core/sparql/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/sparql/LspModule.cpp` |
| Rename | `src/lsp/sparql/SparqlRenameProvider.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```sparql
PREFIX dc: <http://purl.org/dc/elements/1.1/>
SELECT ?node ?title
WHERE{
  ?node dc:title ?title .
}
LIMIT 3
```

A SPARQL 1.0 query: a prologue of `BASE`/`PREFIX` declarations, then one of
`SELECT`/`CONSTRUCT`/`DESCRIBE`/`ASK`, a `WHERE` graph pattern of triples,
`OPTIONAL`/`UNION`/`GRAPH`/`FILTER`, and a solution modifier (`ORDER BY`,
`LIMIT`, `OFFSET`).

The prefix of a prefixed name, such as `dc:` or `:`, links to the `PREFIX` of
the same query that declares it; an unknown one is an error. Variables are plain
text.

## The command line

```bash
./build/src/sparql_cli example/example4.rq
./build/src/sparql_cli --dump example/example4.rq   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`sparql_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
