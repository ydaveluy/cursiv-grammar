# argus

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
`clang-release` preset. The CLI is `build-clang/src/argus_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/argus/ArgusGrammar.hpp` |
| The AST | `src/core/argus/ast.hpp` |
| Validation checks | `src/core/argus/validation/` |
| Services of your own | `src/core/argus/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/argus/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

[Argus](https://en.wikipedia.org/wiki/Argus_(programming_language)) is
Barbara Liskov's CLU-family language for distributed guardians. A procedure:

```
Fact = proc(n: int) returns(int)
  if n < 2 then
    return 1
  end
  r: int := Fact(n − 1)
  return n * r
end Fact
```

Sample documents live under `tests/`: `statements.arg`, `expressions.arg`,
`types.arg`, `guardian.arg`, `cluster.arg`, `iterator.arg` and
`equates_generic.arg` each exercise a slice of the language.

## The command line

```bash
./build/src/argus_cli tests/statements.arg
./build/src/argus_cli --dump tests/statements.arg   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`argus_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected -- GCC/Clang presets run the host binary, WASI presets the wasm module -- and a
second window opens on `tests/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
