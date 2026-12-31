# pest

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
`clang-release` preset. The CLI is `build-clang/src/pest_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/pest/PestGrammar.hpp` |
| The AST | `src/core/pest/ast.hpp` |
| Which rules a name can link to | `src/core/pest/references/PestScopeProvider.cpp` |
| The built-in rules | `src/core/pest/workspace/PestWorkspaceManager.cpp` |
| Validation checks | `src/core/pest/validation/` |
| Services of your own | `src/core/pest/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/pest/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

A pest document is itself a grammar description — the syntax [pest](https://pest.rs)
uses to describe the language it parses, PEG rules over rules:

```
digit = { '0'..'9' }
num   = @{ digit+ ~ ("." ~ digit*)? }
expr  = { num ~ ((add | subtract) ~ num)* }
add      = { "+" }
subtract = { "-" }

WHITESPACE = _{ " " | "\t" }
```

`=` declares a rule; `_`/`@`/`$`/`!` before the `{` mark it silent, atomic,
compound-atomic or non-atomic; `~` sequences, `|` chooses; `'a'..'z'` is a
character range, and `PUSH(...)` / `PEEK[..]` read and match the rule's own
stack. `example/` contains sample grammars.

A rule name links to the rule of that name in the same file, or else to one of
pest's built-in rules, such as `ANY` or `ASCII_DIGIT`. The rules of other files
are not visible.

## The command line

```bash
./build/src/pest_cli example/json.pest
./build/src/pest_cli --dump example/json.pest   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`pest_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
