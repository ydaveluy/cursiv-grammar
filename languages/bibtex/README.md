# bibtex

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
`clang-release` preset. The CLI is `build-clang/src/bibtex_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/bibtex/BibtexGrammar.hpp` |
| The AST | `src/core/bibtex/ast.hpp` |
| Which `@string` a name links to | `src/core/bibtex/references/` |
| Validation checks | `src/core/bibtex/validation/` |
| Services of your own | `src/core/bibtex/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/bibtex/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

BibTeX bibliography entries with citation keys and field values, plus string and preamble declarations.

```
@article{ding_bloccess_2023,
	title = {Bloccess: {Enabling} {Fine}-{Grained} {Access} {Control} {Based} on {Blockchain}},
	volume = {31},
	journal = {Journal of Network and Systems Management},
	author = {Ding, Yepeng and Sato, Hiroyuki},
	year = {2023},
	pages = {1--34},
}
```

A bare word in a value links to the `@string` of that name above it in the
same file, in any case, or else to one of another file. An unknown word is a
warning, except for the months and journals of the standard styles.

## The command line

```bash
./build/src/bibtex_cli example/references.bib
./build/src/bibtex_cli --dump example/references.bib   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`bibtex_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
