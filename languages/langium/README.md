# langium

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
`clang-release` preset. The CLI is `build-clang/src/langium_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/langium/LangiumGrammar.hpp` |
| The AST | `src/core/langium/ast.hpp` |
| Validation checks | `src/core/langium/validation/` |
| How names link | `src/core/langium/references/` |
| Services of your own | `src/core/langium/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/langium/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

Langium grammar files declare parser rules, terminals, interfaces and type aliases.

```
grammar Sql

entry SqlFile:
    statements+=Statement*
;

Statement:
    (DefinitionRule | RootLevelSelectStatement) ';'?;

CatalogDefinition:
    'CREATE' (catalogSyntax?='CATALOG' | 'DATABASE') name=Identifier;
```

Rule calls and type names link to the rules, interfaces, types and inferred
types of the grammar and of the files it imports, so go to definition, find
references, rename and completion work, and an unknown name is an error. While
an imported file is not in the workspace, no unknown name is reported.
Parameters and the grammar names after `with` are plain text.

## The command line

```bash
./build/src/langium_cli example/sql.langium
./build/src/langium_cli --dump example/sql.langium   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`langium_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
