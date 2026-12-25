# sieve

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
`clang-release` preset. The CLI is `build-clang/src/sieve_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/sieve/SieveGrammar.hpp` |
| The AST | `src/core/sieve/ast.hpp` |
| Validation checks | `src/core/sieve/validation/` |
| Services of your own | `src/core/sieve/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/sieve/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```
require ["fileinto"];

if header :is "Sender" "owner-ietf-mta-filters@imc.org"
    {
    fileinto "filter";
    }
else
    {
    fileinto "personal";
    }
```

A Sieve script (RFC 5228) is a sequence of commands: an action ends in `;`,
a control command opens a `{ }` block of nested commands. `if`/`elsif`/`else`
are not keywords of the grammar — every command name is an identifier, and
what follows (a `;` or a block) is what the grammar reads.

## The command line

```bash
./build/src/sieve_cli example/example1.sieve
./build/src/sieve_cli --dump example/example1.sieve   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`sieve_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
