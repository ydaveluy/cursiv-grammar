# solidity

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
`clang-release` preset. The CLI is `build-clang/src/solidity_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/solidity/SolidityGrammar.hpp` |
| The AST | `src/core/solidity/ast.hpp` |
| Validation checks | `src/core/solidity/validation/` |
| Services of your own | `src/core/solidity/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/solidity/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```solidity
pragma solidity ^0.8.20;

contract Ballot {
    function x(address to) external {
        while (foo[to].delegate != address(0)) {
            to = foo[to].delegate;
        }
    }
}
```

A source unit is a run of pragmas, imports, `using` directives and
declarations (contracts, interfaces, libraries, free functions, structs,
enums, errors, events, constants); a contract's body is the same kind of
list plus constructors, state variables and modifiers. Expressions,
statements and inline-assembly (Yul) blocks nest inside function bodies the
way solc's own grammar has them.

## The command line

```bash
./build/src/solidity_cli example/small_test.sol
./build/src/solidity_cli --dump example/small_test.sol   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`solidity_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
