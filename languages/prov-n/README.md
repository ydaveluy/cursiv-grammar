# provn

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
`clang-release` preset. The CLI is `build-clang/src/provn_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/provn/ProvNGrammar.hpp` |
| The AST | `src/core/provn/ast.hpp` |
| How a prefix links to its declaration | `src/core/provn/references/` |
| Validation checks | `src/core/provn/validation/` |
| Services of your own | `src/core/provn/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/provn/LspModule.cpp` |
| Rename | `src/lsp/provn/ProvNRenameProvider.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

[PROV-N](https://www.w3.org/TR/2013/REC-prov-n-20130430/) is the W3C provenance notation (2013 recommendation).

```
document
  prefix ex <http://example.org/>

  entity(ex:e1, [ex:note="a document"])
  agent(ex:ag1)
  activity(ex:a1, 2020-01-01T00:00:00, -)
  wasGeneratedBy(ex:e1, ex:a1, -)
  wasAssociatedWith(ex:a1, ex:ag1, -)
endDocument
```

The prefix of a qualified name, such as `ex:`, links to its `prefix`
declaration in the bundle or the document; an unknown one is an error, except
`prov` and `xsd`, which need no declaration. Identifiers are plain text.

## The command line

```bash
./build/src/provn_cli example/example1.provn
./build/src/provn_cli --dump example/example1.provn   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`provn_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
