# restructuredtext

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
`clang-release` preset. The CLI is `build-clang/src/restructuredtext_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/restructuredtext/RestructuredtextGrammar.hpp` |
| The AST | `src/core/restructuredtext/ast.hpp` |
| Validation checks | `src/core/restructuredtext/validation/` |
| Which names a use can link to | `src/core/restructuredtext/references/` |
| Completion of a reference | `src/lsp/restructuredtext/RestructuredtextCompletionProvider.hpp` |
| Services of your own | `src/core/restructuredtext/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/restructuredtext/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```rst
Title
=====

A paragraph with *emphasis*, **strong text**, and an inline ``literal``.

* A bullet item.
- Another bullet item.

1. A numbered item.

See target_ for the definition, and _`target` marks it inline.

.. A comment.
```

A structural reStructuredText parser using Docutils 0.23 as its reference.

`name_`, `` `a name`_ `` and `` `text <name_>`_ `` link to the explicit or inline
target of that name in the same file, ignoring case and extra blanks. An unknown
name is not reported, as titles, footnotes and directives also declare names.
Uses in directive and footnote bodies are not links, so there is no rename.

## The command line

```bash
./build/src/restructuredtext_cli tests/sections.rst
./build/src/restructuredtext_cli --dump tests/sections.rst   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`restructuredtext_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
