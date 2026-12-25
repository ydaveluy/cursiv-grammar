# hexpat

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
`clang-release` preset. The CLI is `build-clang/src/hexpat_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/hexpat/HexpatGrammar.hpp` |
| The AST | `src/core/hexpat/ast.hpp` |
| Validation checks | `src/core/hexpat/validation/` |
| Services of your own | `src/core/hexpat/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/hexpat/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

hexpat is [ImHex](https://github.com/WerWolv/ImHex)'s pattern language for
describing binary file formats: structs, unions, bitfields and enums laid
over a byte stream, with C-like expressions and functions to compute offsets
and sizes.

```
struct map_item {
    u16 type;
    u16 unused;
    u32 size;
    u32 offset;
};

struct map_list {
    u32 size;
    map_item list[size];
};

map_list list @ header.map_off;
```

A field's size may be another field read earlier in the same struct
(`list[size]`), and `@` places a value at a byte offset instead of the next
free one -- both ordinary reads of the AST, not special cases.

## The command line

```bash
./build/src/hexpat_cli example/dex.hexpat
./build/src/hexpat_cli --dump example/dex.hexpat   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`hexpat_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
