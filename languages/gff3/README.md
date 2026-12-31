# gff3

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
`clang-release` preset. The CLI is `build-clang/src/gff3_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/gff3/Gff3Grammar.hpp` |
| The AST | `src/core/gff3/ast.hpp` |
| What an `ID` names and `Parent` links to | `src/core/gff3/references/` |
| Validation checks | `src/core/gff3/validation/` |
| Services of your own | `src/core/gff3/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/gff3/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```
##gff-version 3
#!gff-spec-version 1.20
NC_001792.2	RefSeq	region	1	1758	.	+	.	ID=id0;gbkey=Src;genome=genomic
NC_001792.2	RefSeq	gene	55	993	.	+	.	ID=gene0;Name=V1;Parent=id0
```

A document is a line at a time: a `#` comment
kept verbatim, or a tab-separated feature with nine columns and a `;`-list of
`key=value` attributes. Every field is text — GFF3 spells a missing value as
a literal `.`, so `start`, `end`, `score`, `strand` and `phase` stay
`string_view` rather than a typed number that `.` could not hold.

The values of `Parent` and `Derives_from` link to the features of that `ID` in
the file, before or after them. Blanks may stand before these three names. A
missing `Parent` is an error, a missing `Derives_from` a warning. The lines that
share an `ID` are one feature and are renamed together.

## The command line

```bash
./build/src/gff3_cli example/NC_001792.gff
./build/src/gff3_cli --dump example/NC_001792.gff   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`gff3_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
