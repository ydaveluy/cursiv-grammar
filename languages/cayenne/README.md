# cayenne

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
`clang-release` preset. The CLI is `build-clang/src/cayenne_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/cayenne/CayenneGrammar.hpp` |
| The AST | `src/core/cayenne/ast.hpp` |
| Validation checks | `src/core/cayenne/validation/` |
| Services of your own | `src/core/cayenne/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/cayenne/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

This library parses one compact expression with dependent function types,
lambdas, data constructors, signatures and structures. Its syntax follows a
Core Cayenne style; the implementation's exact source edition is unpinned.
Full Cayenne's surface declarations, layout, literals, syntactic sugar and
type checking are outside the implemented scope. The native paper/compiler
has not been fully compared with this port.

## The sample

```
struct
  public concrete Unit :: # = data MkUnit | ;

  public concrete id :: (a :: #) -> (x :: a) -> a
    = \(a :: #) -> \(x :: a) -> x;

  private applied :: Unit = id Unit MkUnit;

  public abstract Type :: # = #;
.applied
```

A document is one expression. `#` is the type of types; `data` declares a
type's constructors; `struct`/`sig` hold named definitions/signatures;
application is juxtaposition (`f x`), left-associative, with no call syntax
of its own. See `example/` for a constructor pattern (`nat.cayenne`), a
signature block (`showable.cayenne`) and a bare top-level `case`
(`boolean.cayenne`).

## The command line

```bash
./build/src/cayenne_cli tests/unit.cayenne
./build/src/cayenne_cli --dump tests/unit.cayenne   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`cayenne_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
