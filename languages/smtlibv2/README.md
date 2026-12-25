# smtlibv2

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
`clang-release` preset. The CLI is `build-clang/src/smtlibv2_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/smtlibv2/Smtlibv2Grammar.hpp` |
| The AST | `src/core/smtlibv2/ast.hpp` |
| Validation checks | `src/core/smtlibv2/validation/` |
| Services of your own | `src/core/smtlibv2/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/smtlibv2/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```smt2
(set-logic QF_LIA)
(declare-const x Int)
(declare-const y Int)
(assert (= (+ x y) 10))
(assert (> x 0))
(check-sat)
(get-value (x y))
```

A document is one of four things: a script of commands (above), a `logic`
declaration, a `theory` declaration, or a solver response such as `sat` or
`(error "...")` — the four shapes `ast::Doc` covers. `declare-const` and
`assert` build `ast::Command` nodes; `check-sat` and `get-value` do too, kept
in `ast::Script::commands` in source order.

## The command line

```bash
./build/src/smtlibv2_cli example/test1.smt2
./build/src/smtlibv2_cli --dump example/test1.smt2   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`smtlibv2_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
