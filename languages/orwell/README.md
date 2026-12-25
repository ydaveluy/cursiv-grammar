# orwell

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
`clang-release` preset. The CLI is `build-clang/src/orwell_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/orwell/OrwellGrammar.hpp` |
| The AST | `src/core/orwell/ast.hpp` |
| Validation checks | `src/core/orwell/validation/` |
| Services of your own | `src/core/orwell/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/orwell/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

Orwell is a small lazy functional language (Wadler, 1985): equations with
guards, patterns, list comprehensions, and fixity declarations for
user-defined operators.

```
classify n = "negative", if n < 0
           = "zero", if n <= 0
           = "positive", otherwise

squares xs = [x * x | x <- xs ; x > 1]

fact 0 = 1
%else fact n = n, if n > 0
```

A function is a sequence of `pattern = expression` equations; `%else`
introduces another one explicitly, `where` attaches local definitions, and a
comma-guard (`, if ...` / `, otherwise`) picks the branch. `tests/` also
carries type synonyms (`==`), data declarations (`:==`), operator type
signatures (`::`), and fixity declarations (`%left`, `%prefix`, ...), each in
its own small document.

## The command line

```bash
./build/src/orwell_cli example/example1.orwell
./build/src/orwell_cli --dump example/example1.orwell   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`orwell_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
