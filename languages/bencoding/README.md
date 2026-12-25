# bencoding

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
`clang-release` preset. The CLI is `build-clang/src/bencoding_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/bencoding/BencodingGrammar.hpp` |
| The AST | `src/core/bencoding/ast.hpp` |
| Validation checks | `src/core/bencoding/validation/` |
| Services of your own | `src/core/bencoding/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/bencoding/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

[Bencoding](https://wiki.theory.org/BitTorrentSpecification#Bencoding) is
BitTorrent's data format: four shapes, no delimiters beyond a length count.

```
d4:infod6:lengthi1024e4:name8:file.txt12:piece lengthi16384e6:pieces0:e4:urlsl21:http://example.com:80ee
```

A dictionary (`d...e`) whose `info` key holds a nested dictionary
(`length`, `name`, `piece length`, an empty `pieces` string), and whose
`urls` key holds a list (`l...e`) of one string. A string is
`<byte length>:<that many bytes>` — `8:file.txt` is the 8 bytes after the
colon. The scanner reads the decimal header and skips exactly that many bytes,
including NUL and delimiters. A truncated string is a syntax error. An integer
is `i<decimal>e`.

## The command line

```bash
./build/src/bencoding_cli example/dictionary.torrent
./build/src/bencoding_cli --dump example/dictionary.torrent   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`bencoding_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
