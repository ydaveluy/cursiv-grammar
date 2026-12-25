# webidl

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
`clang-release` preset. The CLI is `build-clang/src/webidl_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/webidl/WebidlGrammar.hpp` |
| The AST | `src/core/webidl/ast.hpp` |
| Validation checks | `src/core/webidl/validation/` |
| Services of your own | `src/core/webidl/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/webidl/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```webidl
[Exposed=Window]
interface Counter {
  constructor(optional long start = 0);
  attribute long value;
  readonly attribute boolean atLimit;
  undefined increment(optional long by = 1);
};

Counter includes EventTarget;
```

WebIDL (Web IDL) describes the interfaces web APIs expose to script:
interfaces, mixins, callbacks, namespaces, dictionaries and enums, each
optionally decorated with `[ExtendedAttributes]`. Names such as `EventTarget`
above are read as plain text, not resolved: a fragment routinely names
interfaces declared in another `.webidl` file entirely.

## The command line

```bash
./build/src/webidl_cli example/html_link_element.webidl
./build/src/webidl_cli --dump example/html_link_element.webidl   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`webidl_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
