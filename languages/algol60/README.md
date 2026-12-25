# algol60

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
`clang-release` preset. The CLI is `build-clang/src/algol60_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/algol60/Algol60Grammar.hpp` |
| The AST | `src/core/algol60/ast.hpp` |
| Validation checks | `src/core/algol60/validation/` |
| Services of your own | `src/core/algol60/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/algol60/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

Structural reference: the Revised Report on ALGOL 60 (1963). The port uses
an unstropped, case-insensitive spelling of keywords and retains corpus
extensions for identifiers, quotes and operators. Flattening the report's
raised-ten exponent notation to ordinary `10` introduces an ambiguity, so
this is a transliteration with explicit limits rather than an exact hardware
representation of the report. Native name/type checking and external code
procedure bodies are not implemented.

## The sample

```
begin
  integer procedure SIGMA(x, i, n);
    value n;
    integer x, i, n;
  begin
    integer sum;
    sum:=0;
    for i:=1 step 1 until n do
        sum:=sum+x;
    SIGMA:=sum;
  end;
  integer q;
  printnln(SIGMA(q*2-1, q, 7));
end
```

A procedure with a value parameter and a specifier, a `for`/`step`/`until`
loop, and a call whose argument is itself an expression — `example/` holds
the rest of the ALGOL 60 corpus this port was measured against.

## The command line

```bash
./build/src/algol60_cli example/jensen.a60
./build/src/algol60_cli --dump example/jensen.a60   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`algol60_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
