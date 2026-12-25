# evmbytecode

A language library built with [cursiv](https://github.com/ydaveluy/cursiv).

This port reads textual disassembler notation, never raw bytecode. Its opcode
set combines historical aliases, legacy EVM and proposal families; it does not
identify a single deployed fork. Immediate syntax is compared with
[EIP-4200](https://eips.ethereum.org/EIPS/eip-4200),
[EIP-4750](https://eips.ethereum.org/EIPS/eip-4750),
[EIP-6206](https://eips.ethereum.org/EIPS/eip-6206),
[EIP-7480](https://eips.ethereum.org/EIPS/eip-7480),
[EIP-7620](https://eips.ethereum.org/EIPS/eip-7620) and
[EIP-8024](https://eips.ethereum.org/EIPS/eip-8024), as consulted 2026-10-28.
The EOF proposals are marked Stagnant and EIP-8024 is under review; accepting
them does not imply deployment. `RETURNCONTRACT` is retained as a historical
alias for the proposal's `RETURNCODE` spelling.

Validation checks selected operand widths and reserved immediate values.
It does not verify EOF containers, jump targets, stack effects, gas, fork
availability or whether an unknown-byte annotation matches an opcode table.
Final truncated PUSH immediates retain the disassembly spelling.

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
`clang-release` preset. The CLI is `build-clang/src/evmbytecode_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/evmbytecode/EvmBytecodeGrammar.hpp` |
| The AST | `src/core/evmbytecode/ast.hpp` |
| Validation checks | `src/core/evmbytecode/validation/` |
| Services of your own | `src/core/evmbytecode/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/evmbytecode/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```
PUSH1 0x80
PUSH1 0x40
MSTORE
PUSH1 0x04
CALLDATASIZE
LT
PUSH2 0x004e
JUMPI
'fe'(Unknown Opcode)
```

A document is a flat sequence of EVM opcodes: plain mnemonics (`STOP`,
`MSTORE`, `JUMPI`...), a `PUSHn` with its `n`-byte hex immediate, or a byte
the disassembler could not name, `'xx'(Unknown Opcode)`.

## The command line

```bash
./build/src/evmbytecode_cli example/0xcDA72070E455bb31C7690a170224Ce43623d0B6f.evm
./build/src/evmbytecode_cli --dump example/0xcDA72070E455bb31C7690a170224Ce43623d0B6f.evm   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`evmbytecode_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
