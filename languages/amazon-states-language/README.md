# amazonstateslanguage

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
`clang-release` preset. The CLI is `build-clang/src/amazonstateslanguage_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/amazonstateslanguage/AmazonStatesLanguageGrammar.hpp` |
| The AST | `src/core/amazonstateslanguage/ast.hpp` |
| Which states a name can link to | `src/core/amazonstateslanguage/references/` |
| Validation checks | `src/core/amazonstateslanguage/validation/` |
| Services of your own | `src/core/amazonstateslanguage/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/amazonstateslanguage/LspModule.cpp` |
| Rename and completion of state names | `src/lsp/amazonstateslanguage/` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

Amazon States Language state machines, with typed states, transitions and JSON values. Numeric values use `int64` and `double`.

```json
{
  "StartAt": "FailState",
  "States": {
    "FailState": {
      "Type": "Fail",
      "ErrorPath": "States.Format('{}', $.Error)",
      "CausePath": "States.Format('This is a custom error message for {}, caused by {}.', $.Error, $.Cause)"
    }
  }
}
```

`StartAt`, `Next` and `Default` link to a state of their own `States` object, so
a machine inside `Parallel` or `Map` cannot name an outer state. A missing state
is an error.

## The command line

```bash
./build/src/amazonstateslanguage_cli example/choice_state.asl
./build/src/amazonstateslanguage_cli --dump example/choice_state.asl   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`amazonstateslanguage_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
