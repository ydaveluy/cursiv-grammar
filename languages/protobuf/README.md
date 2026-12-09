# protobuf

A language library built with [cursiv](https://github.com/ydaveluy/cursiv).
Parses proto2/proto3 declarations, including groups and extension ranges.

## Build

Requires CMake 3.30+, Git and a C++20 compiler with `std::format` and `musttail`
support. Cursiv's CI uses GCC 16 and Clang 22.

```bash
cmake -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

The build generates the parser automatically. Rebuild after changing the grammar.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/protobuf/ProtobufGrammar.hpp` |
| The AST | `src/core/protobuf/ast.hpp` |
| Validation checks | `src/core/protobuf/validation/` |
| Services of your own | `src/core/protobuf/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/protobuf/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```protobuf
syntax = "proto3";

message SearchRequest {
  string query = 1;
  int32 page_number = 2;
  int32 result_per_page = 3;
}
```

The example declares a greeting service using Protocol Buffers.

## The command line

```bash
./build/src/protobuf_cli example/helloworld.proto
./build/src/protobuf_cli --dump example/helloworld.proto   # the syntax tree
./build/src/protobuf_cli --root path/to/project path/to/project/client.proto
```

Extension-range validation follows direct imports and public re-exports. Import
paths are relative to the workspace root, or to the checked file's directory
when the CLI runs without `--root`.

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`protobuf_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
