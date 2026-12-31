# pegen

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
`clang-release` preset. The CLI is `build-clang/src/pegen_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/pegen/PegenGrammar.hpp` |
| The AST | `src/core/pegen/ast.hpp` |
| Which rules a name can link to | `src/core/pegen/references/` |
| Validation checks and token names | `src/core/pegen/validation/` |
| Services of your own | `src/core/pegen/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/pegen/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

Pegen is CPython’s `.gram` metagrammar. A rule contains alternatives of named,
guarded or repeated atoms, optionally followed by a target-language action.

```
start[mod_ty]: a=statements ENDMARKER { a }

statements[asdl_stmt_seq*]: a=statement+ { seq_flatten(a) }

statement[stmt_ty]:
    | 'pass' { make_pass() }
    | a=NAME '=' b=expression { make_assign(a, b) }

expression[expr_ty]:
    | l=expression '+' r=term { make_add(l, r) }
    | term

term[expr_ty]: NAME | NUMBER
```

A name in a rule links to the rule of that name, in the same file or across an
`@include` line. Token names such as `NAME` need no rule. Any other unknown name
is an error, except in a part of a grammar, which has no `@trailer` and no
`start` rule.

## The command line

```bash
./build/src/pegen_cli example/python-10.gram
./build/src/pegen_cli --dump example/python-10.gram   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`pegen_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
