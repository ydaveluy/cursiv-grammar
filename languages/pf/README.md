# pf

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
`clang-release` preset. The CLI is `build-clang/src/pf_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/pf/PfGrammar.hpp` |
| The AST | `src/core/pf/ast.hpp` |
| What a name can link to | `src/core/pf/references/` |
| Validation checks | `src/core/pf/validation/` |
| Services of your own | `src/core/pf/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/pf/LspModule.cpp` |
| Renaming a macro | `src/lsp/pf/PfRenameProvider.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```
ext_if = "kue0"

table <bruteforce> persist

set skip on lo0
set block-policy drop

block log
pass in quick on $ext_if proto tcp from any to any port ssh \
  flags S/SA keep state (max-src-conn-rate 10/30, overload <bruteforce> flush)
pass out on $ext_if proto { tcp, udp } from any to any keep state
```

pf.conf, OpenBSD's packet-filter configuration language: macros (`$ext_if`),
tables, options and filter rules read top to bottom, last matching `pass`/
`block` deciding — except `quick`, which stops the ruleset there.

A `$macro` used as an interface, an address, a port, a protocol, an ICMP type,
an OS, a tag or a queue name of a filter option links to the last definition
above it, and an unknown one is an error unless the file has an include or
another file includes it; renaming it renames every `$name` of the file. A
`<table>` links to its declaration, and an undeclared one is accepted.

## The command line

```bash
./build/src/pf_cli example/example11.pf
./build/src/pf_cli --dump example/example11.pf   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`pf_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
