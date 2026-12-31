# pbm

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
`clang-release` preset. The CLI is `build-clang/src/pbm_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/pbm/PbmGrammar.hpp` |
| The AST | `src/core/pbm/ast.hpp` |
| Validation checks | `src/core/pbm/validation/` |
| Services of your own | `src/core/pbm/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/pbm/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

PBM streams can contain plain (P1) and binary (P4) bitmaps. Each image starts
with its format, width and height. P1 stores one `0` or `1` per pixel. P4 packs
eight pixels per byte and pads the last byte of each row.

```
P1
# This is an example bitmap of the letter "J"
6 10
0 0 0 0 1 0
0 0 0 0 1 0
0 0 0 0 1 0
0 0 0 0 1 0
0 0 0 0 1 0
0 0 0 0 1 0
1 0 0 0 1 0
0 1 1 1 0 0
0 0 0 0 0 0
0 0 0 0 0 0
```

P1 accepts adjacent pixels, so the first row can also be written `000010`.

For streams of multiple images, call
`cursiv::parseDocumentText(services, uri, text, cursiv::kNoCancel)`. The PBM
source translator uses the image dimensions to distinguish P4 pixel bytes
from an embedded header. The CLI and language server use this service.
Calling `parser->parse` directly bypasses it and can split an image early.

## The command line

```bash
./build/src/pbm_cli example/example1.pbm
./build/src/pbm_cli --dump example/example1.pbm   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`pbm_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
