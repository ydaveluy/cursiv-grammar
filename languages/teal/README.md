# teal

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
`clang-release` preset. The CLI is `build-clang/src/teal_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/teal/TealGrammar.hpp` |
| The AST | `src/core/teal/ast.hpp` |
| Validation checks | `src/core/teal/validation/` |
| Services of your own | `src/core/teal/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/teal/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

A partial Teal 0.24.8 syntax parser with typed Lua statements and named type declarations. It builds syntax trees without Teal type checking.

```lua
local record Point
   x: number
   y: number
end

local function distance(a: Point, b: Point): number
   local dx: number = a.x - b.x
   local dy: number = b.y - a.y
   return (dx * dx + dy * dy) ^ 0.5
end

local origin: Point = { x = 0, y = 0 }
```

## The command line

```bash
./build/src/teal_cli example/functions.tl
./build/src/teal_cli --dump example/functions.tl   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`teal_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
