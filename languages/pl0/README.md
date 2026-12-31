# pl0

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
`clang-release` preset. The CLI is `build-clang/src/pl0_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/pl0/Pl0Grammar.hpp` |
| The AST | `src/core/pl0/ast.hpp` |
| Which declaration a name can link to | `src/core/pl0/references/` |
| Validation checks | `src/core/pl0/validation/` |
| Services of your own | `src/core/pl0/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/pl0/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

[PL/0](https://en.wikipedia.org/wiki/PL/0) is Wirth's teaching language: a
`CONST`/`VAR`/`PROCEDURE` header, one statement, and nothing else.

```
VAR x, squ;

PROCEDURE square;
BEGIN
   squ:= x * x
END;

BEGIN
   x := 1;
   WHILE x <= 10 DO
   BEGIN
      CALL square;
      ! squ;
      x := x + 1
   END
END.
```

`CALL` invokes a procedure, `?x` reads a value into `x`, `!e` prints an
expression, `WRITE x` prints a variable. Keywords and names match in any case,
and names hold letters only. `example/` contains PL/0 programs covering nested
parentheses, a leading sign, `>=` and an empty statement.

A name links to the constant, variable or procedure of the innermost block that
declares one of the kind the statement needs above it; a procedure also sees
itself. Other files are not visible.

## The command line

```bash
./build/src/pl0_cli example/example1.pl0
./build/src/pl0_cli --dump example/example1.pl0   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`pl0_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
