# xquery

An XQuery 4.0 draft syntax subset with batch query input, built with [cursiv](https://github.com/ydaveluy/cursiv).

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
`clang-release` preset. The CLI is `build-clang/src/xquery_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/xquery/XQueryGrammar.hpp` |
| The AST | `src/core/xquery/ast.hpp` |
| Validation checks | `src/core/xquery/validation/` |
| Services of your own | `src/core/xquery/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/xquery/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```xquery
xquery version "4.0";
declare namespace ex = "http://example.com";
declare variable $base as xs:string := "http://example.com/";
declare function ex:greet($name as xs:string) as xs:string {
    concat("Hello, ", $name, "!")
};
ex:greet("World")
```

A module's prolog declares namespaces, variables and functions; the query body
after it is the expression the document evaluates. `example/` contains XQuery
4 modules with FLWOR expressions, direct and computed constructors, the type
system, switch/typeswitch, try/catch, and the XQuery Update Facility.

## The command line

```bash
./build/src/xquery_cli example/module.xq
./build/src/xquery_cli --dump example/module.xq   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`xquery_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
