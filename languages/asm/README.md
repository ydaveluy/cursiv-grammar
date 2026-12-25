# nasm

A language library built with [cursiv](https://github.com/ydaveluy/cursiv).

This is a textual NASM port, compared with NASM 2.16.01 (2022-12-21),
its native assembler and [language manual](https://www.nasm.us/doc/nasm03.html).
It is not a generic assembly language or an instruction-encoding validator.
`FloatLit::text` preserves real literals exactly, including NASM radix prefixes,
underscores and exponents beyond the range of a C++ double.

The preprocessor is only skipped for selected directives; it is not executed.
Instruction prefixes, backtick strings, address modifiers,
ISA operand constraints, object-format details and full macro syntax are not
covered. Most directives keep positional name/value lists rather than typed
attribute pairs; the CST retains their spelling. A label without a colon can
be indistinguishable from an unknown mnemonic in this open-mnemonic syntax.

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
`clang-release` preset. The CLI is `build-clang/src/nasm_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/nasm/NasmGrammar.hpp` |
| The AST | `src/core/nasm/ast.hpp` |
| Validation checks | `src/core/nasm/validation/` |
| Services of your own | `src/core/nasm/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/nasm/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```asm
        extern  printf

        SECTION .data
fmt:    db "a=%ld, rax=%ld", 10, 0

        SECTION .text
        global main
main:
        push    rbp
        mov     rax, [a]
        add     rax, 2
        mov     rdi, fmt
        mov     rsi, [a]
        mov     rdx, rax
        mov     rax, 0
        call    printf
        pop     rbp
        mov     rax, 0
        ret

        SECTION .data
a:      dq 5
```

A [NASM](https://www.nasm.us/) x86-64 source: labels, sections, the
mnemonic/operand shape of an instruction, and the `db`/`dq` data declarations.
No cross reference resolves (a label is text, not a `reference<>`), so there
is nothing here for go-to-definition to follow; diagnostics still flag an
unparsed construct.

## The command line

```bash
./build/src/nasm_cli example/hello_64.asm
./build/src/nasm_cli --dump example/hello_64.asm   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`nasm_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
