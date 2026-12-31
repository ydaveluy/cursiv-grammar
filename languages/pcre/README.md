# pcre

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
`clang-release` preset. The CLI is `build-clang/src/pcre_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/pcre/PcreGrammar.hpp` |
| The AST | `src/core/pcre/ast.hpp` |
| Validation checks | `src/core/pcre/validation/` |
| How names link | `src/core/pcre/references/` |
| Services of your own | `src/core/pcre/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/pcre/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```
^[A-Z0-9._%+-]+@[A-Z0-9.-]+\.[A-Z]{2,}\b$
```

A PCRE pattern, as `pcre.org` describes it: anchors (`^`, `$`, `\b`), a
character class (`[A-Z0-9._%+-]`), an escaped literal (`\.`), and a
quantifier (`{2,}`). Every byte is significant — there is no trivia, and a
space in a default-mode pattern is a literal to match.

Backreferences, subroutine calls and conditions such as `\k<year>`, `(?&year)`
and `(?(year)x)` link to the named group, anywhere in the pattern, so go to
definition, find references, rename and completion work; completion is not
offered inside `(?(<name>)` and `(?('name')`. An unknown name is an error.
Numbers, `R`, `R1` and `DEFINE` are not links, even when a group has that name.

## The command line

```bash
./build/src/pcre_cli example/example1.pcre
./build/src/pcre_cli --dump example/example1.pcre   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`pcre_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
