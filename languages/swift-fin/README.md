# swiftfin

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
`clang-release` preset. The CLI is `build-clang/src/swiftfin_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/swiftfin/SwiftFinGrammar.hpp` |
| The AST | `src/core/swiftfin/ast.hpp` |
| Validation checks | `src/core/swiftfin/validation/` |
| Services of your own | `src/core/swiftfin/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/swiftfin/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

A structural S.W.I.F.T. FIN message parser: five numbered blocks, braces delimited, each
optional but block 1. Block 4, the text block, holds the actual message
fields (`:20:reference`, `:23G:instruction`, ...), one per line, continuation
lines allowed; blocks 3 and 5 (and block 4 itself, in its other form) are
`{key:value}` maps whose values retain nested source text.

```
{1:F01ASDFQQQQAXXX0103027010}{2:O9502015150713ASDFQQQQAXXX91266335941507132015N}{3:{108:55094429070-07-G}}{4:
:20:55094429070-0713
:25:999-55.094.429
:28C:00135/00001
:60F:C150710USD2470123,19
-}
```

## The command line

```bash
./build/src/swiftfin_cli example/complex2.swiftfin
./build/src/swiftfin_cli --dump example/complex2.swiftfin   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`swiftfin_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
