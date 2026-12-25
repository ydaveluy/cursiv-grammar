# modula2pim4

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
`clang-release` preset. The CLI is `build-clang/src/modula2pim4_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/modula2pim4/Modula2pim4Grammar.hpp` |
| The AST | `src/core/modula2pim4/ast.hpp` |
| Validation checks | `src/core/modula2pim4/validation/` |
| Services of your own | `src/core/modula2pim4/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/modula2pim4/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```
MODULE Main;

IMPORT IO;       (* So we can print things *)

VAR name: TEXT;  (* a string variable called "name" *)

BEGIN
  IO.Put("Enter your name: ");
  name:=IO.GetLine();
  IO.Put("Your name is: " & name & "\n");
END Main.
```

Modula-2 (PIM, 4th edition): Wirth's language between Pascal and Oberon. A
compilation unit is a `MODULE` (a program, optionally prefixed
`IMPLEMENTATION`) or a `DEFINITION MODULE` (an interface); modules can
import from and nest inside one another. This port is syntax-only: names are
plain text, never resolved.

## The command line

```bash
./build/src/modula2pim4_cli example/example1.mod
./build/src/modula2pim4_cli --dump example/example1.mod   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`modula2pim4_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
