# oncrpc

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
`clang-release` preset. The CLI is `build-clang/src/oncrpc_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/oncrpc/OncrpcGrammar.hpp` |
| The AST | `src/core/oncrpc/ast.hpp` |
| Which declaration a name links to | `src/core/oncrpc/references/` |
| Validation checks | `src/core/oncrpc/validation/` |
| Services of your own | `src/core/oncrpc/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/oncrpc/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

XDR (RFC 4506) type and constant definitions, and ONCRPCv2's (RFC 5531)
`program`/`version`/procedure declarations on top:

```
struct CalculationResult {
    hyper  result;
    unsigned hyper startMillis;
    unsigned hyper finishMillis;
};

program CALCULATOR {
    version CALCULATORVERS {
        CalculationResult add(hyper, hyper) = 1;
        hyper addSimple(hyper, hyper) = 2;
    } = 1;
} = 117;
```

`example/types.x` exercises the rest: `const`, `typedef`, fixed and variable
arrays, `opaque`, `string`, pointers, a discriminated `union` with a
`default` arm, and anonymous `enum`/`struct` type specifiers.

The name of a type or constant links to its declaration in the same file, in
any order. An unknown one is not reported, since a C header may declare it.

## The command line

```bash
./build/src/oncrpc_cli example/CalculatorService.x
./build/src/oncrpc_cli --dump example/CalculatorService.x   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`oncrpc_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
