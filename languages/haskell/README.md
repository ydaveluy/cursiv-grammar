# haskell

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
`clang-release` preset. The CLI is `build-clang/src/haskell_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/haskell/HaskellGrammar.hpp` |
| The AST | `src/core/haskell/ast.hpp` |
| Validation checks | `src/core/haskell/validation/` |
| Services of your own | `src/core/haskell/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/haskell/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```haskell
data Tree a = Leaf a | Branch (Tree a) (Tree a)

depth :: Tree a -> Int
depth (Leaf _) = 1
depth (Branch l r) = 1 + max (depth l) (depth r)
```

An indented line opens a `where`, `let`, `do` or `of` block. A local
`where` can have an empty declaration list when the next declaration starts
at the enclosing indentation. A right-hand side, its guards and its `where`
can start on indented lines, and a `let` expression can put `in` on a
continuation line. An outdent must return to an open indentation level, and
only an outdent closes a block: a `where` cannot stand left of the guards above
it, nor in the column of the statements or alternatives above it. Other
unbracketed continuations have limited support. Block comments can nest.

## The command line

```bash
./build/src/haskell_cli example/tree.hs
./build/src/haskell_cli --dump example/tree.hs   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`haskell_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
