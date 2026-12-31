# asn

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
`clang-release` preset. The CLI is `build-clang/src/asn_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/asn/AsnGrammar.hpp` |
| The AST | `src/core/asn/ast.hpp` |
| Which declaration a name links to | `src/core/asn/references/` |
| Which files a change reaches | `src/core/asn/workspace/AsnIndexManager.hpp` |
| Validation checks | `src/core/asn/validation/` |
| Services of your own | `src/core/asn/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/asn/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```
MyModule DEFINITIONS ::=
BEGIN

MyTypes ::= SEQUENCE {
    myObjectId   OBJECT IDENTIFIER,
    mySeqOf      SEQUENCE OF MyInt,
    myBitString  BIT STRING {
                        muxToken(0),
                        modemToken(1)
                 }
}

MyInt ::= INTEGER (0..65535)

END
```

A module is a named sequence of type and value assignments, `::=` reading as
"is defined as". The name of a type or class links to its assignment in the
module, to a parameter, or to the module that `IMPORTS` or `Module.Name` asks
for, in any file of the workspace; an unknown one is an error, unless that
module is not loaded. A value, a value set or an object set links where it is
an actual parameter, stands for a type, or is listed in `EXPORTS` or `IMPORTS`.
Elsewhere it is plain text, as is a type named inside a constraint, such as
`INTEGER (Small)`.

Textual ASN.1 subset based on ITU-T X.680 (02/2021), with selected X.681–X.683
forms. Tags and REAL scalar/associated-sequence values preserve their written structure.

## The command line

```bash
./build/src/asn_cli example/example1.asn
./build/src/asn_cli --dump example/example1.asn   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`asn_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
