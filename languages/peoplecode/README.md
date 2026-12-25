# peoplecode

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
`clang-release` preset. The CLI is `build-clang/src/peoplecode_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/peoplecode/PeoplecodeGrammar.hpp` |
| The AST | `src/core/peoplecode/ast.hpp` |
| Validation checks | `src/core/peoplecode/validation/` |
| Services of your own | `src/core/peoplecode/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/peoplecode/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```
class Sample
   property number Rate get set;
   method Compute(&n As number) Returns number;
end-class;

method Compute
   Local number &total = 0;
   For &i = 1 To 10;
      &total = &total + &i;
   End-For;
   Return &total;
end-method;
```

A PeopleCode program is a flat sequence of statements: imports, class
declarations, method/function implementations and ordinary statements all
mixed in one list, closed by explicit `End-*` keywords rather than braces or
indentation. `example/` contains real PeopleCode programs for record, page,
component and application-class events; `tests/coverage.pc` demonstrates
additional constructs.

## The command line

```bash
./build/src/peoplecode_cli tests/coverage.pc
./build/src/peoplecode_cli --dump tests/coverage.pc   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`peoplecode_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
