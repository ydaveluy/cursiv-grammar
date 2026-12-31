# thrift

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
`clang-release` preset. The CLI is `build-clang/src/thrift_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/thrift/ThriftGrammar.hpp` |
| The AST | `src/core/thrift/ast.hpp` |
| What a name can link to | `src/core/thrift/references/` |
| Which files a change reaches | `src/core/thrift/workspace/ThriftIndexManager.hpp` |
| Which unknown names are reported | `src/core/thrift/validation/ThriftDocumentValidator.cpp` |
| Validation checks | `src/core/thrift/validation/` |
| Services of your own | `src/core/thrift/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/thrift/LspModule.cpp` |
| How a qualified name is renamed | `src/lsp/thrift/ThriftRenameProvider.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

Apache Thrift IDL with types, constants, services and annotations. Constants require an initializer.

```thrift
namespace cpp example

struct Point {
  1: required i32 x,
  2: required i32 y,
}

service Geometry {
  double distance(1: Point a, 2: Point b),
}
```

The name of a type, a parent service or a constant links to its declaration, and
`Enum.VALUE` to the value of the enum. Where an enum is expected, a dotted name
that nothing else declares is the value named by its last part. A constant or a
parent service of the same file is declared above its use. After
`include "shared.thrift"`, the names of that file are written `shared.Point`. An
unknown type or service is an error and an unknown constant a warning; the names
of an included file that is not in the workspace are not reported.

## The command line

```bash
./build/src/thrift_cli example/literal.thrift
./build/src/thrift_cli --dump example/literal.thrift   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`thrift_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
