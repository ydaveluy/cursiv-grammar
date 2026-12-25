# clu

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
`clang-release` preset. The CLI is `build-clang/src/clu_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/clu/CluGrammar.hpp` |
| The AST | `src/core/clu/ast.hpp` |
| Validation checks | `src/core/clu/validation/` |
| Services of your own | `src/core/clu/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/clu/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

The syntax is checked against the MIT Portable CLU 3.7 parser sources
(release dated 2016-11-30), with the 1978/1981 reference syntax as historical
context. Keywords and identifiers ignore ASCII case. Formal parameters use
brackets (`proc [t: type] (...)`), as do array/sequence element types and
`force[t]`; a cluster contains its operation definitions directly.

The port builds the syntax tree of one file. It does not perform native
name/type checking, instantiate clusters, or implement every PCLU extension
and directive. Some context-dependent restrictions remain unchecked.

## The sample

CLU, Barbara Liskov's language for data abstraction: a file holds
procedures, iterators and clusters, with top-level constant equates.

```
start_up = proc ()
   own po: stream := stream$primary_output()
   for i: int in int$from_to_by(99, 1, -1) do
      if i = 1 then
         stream$putl(po, int$unparse(i) || " bottle of beer on the wall")
      else
         stream$putl(po, int$unparse(i) || " bottles of beer on the wall")
      end
      end
   end start_up
```

`own` declares a routine-local variable; `type$op(...)` invokes an
operation of a type, the closest CLU comes to a method call. Names are not
cross references here: a call like `stream$putl` is not resolved against a
declaration in the same document (routines and clusters live one to a
module, in separate files), so it stays a plain string rather than a
`reference<>`.

## The command line

```bash
./build/src/clu_cli example/bottles-133.clu
./build/src/clu_cli --dump example/bottles-133.clu   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`clu_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
