# protobuf

A language library built with [cursiv](https://github.com/ydaveluy/cursiv).
Parses proto2/proto3 declarations, including groups and extension ranges.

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
`clang-release` preset. The CLI is `build-clang/src/protobuf_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/protobuf/ProtobufGrammar.hpp` |
| The AST | `src/core/protobuf/ast.hpp` |
| What a name can link to | `src/core/protobuf/references/` |
| Which unknown names are reported | `src/core/protobuf/validation/ProtobufDocumentValidator.cpp` |
| Validation checks | `src/core/protobuf/validation/` |
| Services of your own | `src/core/protobuf/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/protobuf/LspModule.cpp` |
| How a message is renamed | `src/lsp/protobuf/ProtobufRenameProvider.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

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

The type of a field, a map value, an rpc and an `extend` links to its message or
enum, looked up from the innermost message outwards, then by the parts of the
package. Only the file and its imports are seen, with `import public` followed
further. In a service, the name of an rpc alone is no type. An unknown type is
an error, unless an import is not in the workspace
or two folders hold it. Names inside options are text: a rename leaves them.

## The command line

```bash
./build/src/protobuf_cli example/helloworld.proto
./build/src/protobuf_cli --dump example/helloworld.proto   # the syntax tree
./build/src/protobuf_cli --root path/to/project path/to/project/client.proto
```

An import path is looked up under each folder above the file, then under each
workspace folder. Without `--root`, the command line loads one file, so it
reports no unknown type in a file with imports; the extension ranges of imported
messages are still checked, read from disk.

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
