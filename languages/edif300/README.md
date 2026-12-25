# edif300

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
`clang-release` preset. The CLI is `build-clang/src/edif300_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/edif300/Edif300Grammar.hpp` |
| The AST | `src/core/edif300/ast.hpp` |
| Validation checks | `src/core/edif300/validation/` |
| Services of your own | `src/core/edif300/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/edif300/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

EDIF 3 0 0 is one syntax throughout: a parenthesized keyword followed by its
children, `(keyword arg...)`, nested arbitrarily deep. `example/empty.edf`
(the reference's own minimal-but-complete document) opens like this:

```
(edif EXAMPLE_EMPTY
    (edifVersion 3 0 0)
    (edifHeader
        (edifLevel 1)
        (keywordMap
            (k0KeywordLevel)
        )
        (unitDefinitions
            (unit micrometer 1 (e 1 -6) (meter 1))
        )
        ...
    )
    (library LIB ...)
    (design DESIGN ...)
)
```

Because every one of the format's ~670 named constructs shares that one
shape, the AST mirrors it: one class, `ast::Form` (`keyword` plus an ordered
`args` list), covers all of them — `Form::keyword` says which construct a
node is.

## The command line

```bash
./build/src/edif300_cli example/empty.edf
./build/src/edif300_cli --dump example/empty.edf   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`edif300_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
