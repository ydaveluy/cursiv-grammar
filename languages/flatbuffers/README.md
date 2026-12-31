# flatbuffers

A language library built with [cursiv](https://github.com/ydaveluy/cursiv).

This library parses textual FlatBuffers 25.9.23 schemas and JSON-like data.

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
`clang-release` preset. The CLI is `build-clang/src/flatbuffers_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/flatbuffers/FlatbuffersGrammar.hpp` |
| The AST | `src/core/flatbuffers/ast.hpp` |
| What a name can link to | `src/core/flatbuffers/references/` |
| Which unknown names are reported | `src/core/flatbuffers/validation/FlatbuffersDocumentValidator.cpp` |
| Validation checks | `src/core/flatbuffers/validation/` |
| Services of your own | `src/core/flatbuffers/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/flatbuffers/LspModule.cpp` |
| How a qualified name is renamed | `src/lsp/flatbuffers/FlatbuffersRenameProvider.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

A FlatBuffers schema declares tables, structs, enums and unions, with metadata
and a root type identifying the document’s entry type.

```
namespace MyGame.Sample;

enum Color:byte { Red = 0, Green, Blue = 2 }

union Equipment { Weapon }

struct Vec3 {
  x:float;
  y:float;
  z:float;
}

table Monster {
  pos:Vec3;
  mana:short = 150;
  hp:short = 100;
  name:string;
  friendly:bool = false (deprecated);
  inventory:[ubyte];
  color:Color = Blue;
  weapons:[Weapon];
  equipped:Equipment;
}

table Weapon {
  name:string;
  damage:short;
}

root_type Monster;
```

The type of a field, a union member, an rpc method or `root_type` links to its
table, struct, enum or union, read from the current namespace outwards in the
file and in what it includes, found from the folder of the including file. An
unknown name is an error, unless an included file is not in the workspace.

## The command line

```bash
./build/src/flatbuffers_cli example/monster.fbs
./build/src/flatbuffers_cli --dump example/monster.fbs   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`flatbuffers_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
