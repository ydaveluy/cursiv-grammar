# cto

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
`clang-release` preset. The CLI is `build-clang/src/cto_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/cto/CtoGrammar.hpp` |
| The AST | `src/core/cto/ast.hpp` |
| What a name can link to | `src/core/cto/references/` |
| Which unknown names are reported | `src/core/cto/validation/CtoDocumentValidator.cpp` |
| Validation checks | `src/core/cto/validation/` |
| Services of your own | `src/core/cto/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/cto/LspModule.cpp` |
| How a type is renamed | `src/lsp/cto/CtoRenameProvider.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

cto is the Hyperledger Composer Modeling Language: a namespace, imports, and
a handful of class kinds (`asset`, `concept`, `participant`, `transaction`,
`event`) each with typed fields.

```
namespace org.sample.car

import org.sample.owner.Owner

enum CarType {
  o VAN
  o CONVERTIBLE
}

asset Vehicle identified by id {
  o String id default = '0815'
  o Integer [] wheels
  o Boolean damaged default=false
  --> Owner owner
}

asset Car extends Vehicle {
  o String model
  o CarType type
  o Integer year range=[1990,]
}
```

`asset`/`concept`/`participant` declare a class, `identified by`/`extends`
its identity or its parent, `o` a contained field and `-->` a relationship to
another declared asset or participant.

The type of a field, of a relationship, of a map entry and after `extends` links
to its declaration in the file, or in a namespace that an `import` names,
including `ns.*`, `ns.{A, B}` and `as` aliases. An unknown type is an error,
unless the namespace that could declare it is not in the workspace.

## The command line

```bash
./build/src/cto_cli example/car.cto
./build/src/cto_cli --dump example/car.cto   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`cto_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
