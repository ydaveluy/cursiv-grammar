# dart2

A [Dart 2](https://dart.dev) parser built with
[cursiv](https://github.com/ydaveluy/cursiv).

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
`clang-release` preset. The CLI is `build-clang/src/dart2_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/dart2/Dart2Grammar.hpp` |
| The AST | `src/core/dart2/ast.hpp` |
| Validation checks | `src/core/dart2/validation/` |
| Services of your own | `src/core/dart2/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/dart2/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

The syntax is based on the [Dart 2.10 specification](https://dart.dev/resources/language/spec/versions/DartLangSpec-v2.10.pdf),
with selected later Dart 2 features such as null safety, enhanced enums,
super parameters and [interleaved named arguments (2.17)](https://github.com/dart-lang/language/blob/main/accepted/2.17/named-arguments-anywhere/feature-specification.md).
This is a syntax port, not a complete Dart analyzer: type checking,
contextual keyword restrictions and language-version gates are not implemented.
String pieces preserve their source escapes and interpolation nodes.

## The sample

```dart
void main() {
  print('Hello, World!');
}
```

`example/` holds ten documents from the reference grammar's own corpus
(classes, generics, async/await, string interpolation, collections...) and
one written for this port, `language_features.dart`, covering constructs the
reference corpus does not exercise on its own (mixins, extensions, enums,
cascades, `is`/`as`, spreads, labeled loops, operator overloading, factory
and redirecting constructors).

## The command line

```bash
./build/src/dart2_cli example/hw.dart
./build/src/dart2_cli --dump example/hw.dart   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`dart2_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
