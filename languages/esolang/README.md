# lolcode

A language library built with [cursiv](https://github.com/ydaveluy/cursiv).

This library parses LOLCODE 1.2 programs and the corpus compatibility spellings shown below.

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
`clang-release` preset. The CLI is `build-clang/src/lolcode_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/lolcode/LolcodeGrammar.hpp` |
| The AST | `src/core/lolcode/ast.hpp` |
| Which declaration a name can link to | `src/core/lolcode/references/` |
| Validation checks | `src/core/lolcode/validation/` |
| Services of your own | `src/core/lolcode/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/lolcode/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```
HAI 1.3
VISIBLE "Hai world!"
KTHXBYE
```

`HAI` opens a program and `KTHXBYE` closes it. `VISIBLE` prints its arguments; programs can also declare variables, functions, loops and conditionals.

A name links to its `I HAS A`, function, parameter or loop variable declared
above it in the same file (a function body may also name what comes below the
function), and an unknown one is a warning; `IT` is built in. Names inside
strings, such as `:{x}`, are not linked, so rename leaves them.

## The command line

```bash
./build/src/lolcode_cli example/hai.lol
./build/src/lolcode_cli --dump example/hai.lol   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`lolcode_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
