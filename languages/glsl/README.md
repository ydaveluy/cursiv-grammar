# glsl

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
`clang-release` preset. The CLI is `build-clang/src/glsl_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/glsl/GlslGrammar.hpp` |
| The AST | `src/core/glsl/ast.hpp` |
| Validation checks | `src/core/glsl/validation/` |
| Services of your own | `src/core/glsl/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/glsl/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```glsl
#version 150
#extension GL_ARB_gpu_shader5 : require

uniform int u1;
uniform int u2;
out vec4 result;

void main()
{
    uint v = 0;
    v = uint(u2) - u1; // implicit conversions
}
```

A shader is a translation unit of declarations, function definitions and
preprocessor directives (`#version`, `#extension`, `#define`, `#if`/`#ifdef`
and friends). This grammar recognises every directive syntactically but does
not run a macro-expansion or conditional-inclusion pass.

## The command line

```bash
./build/src/glsl_cli example/simpleFunctionCall.frag
./build/src/glsl_cli --dump example/simpleFunctionCall.frag   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`glsl_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
