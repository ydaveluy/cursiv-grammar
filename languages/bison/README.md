# bison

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
`clang-release` preset. The CLI is `build-clang/src/bison_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/bison/BisonGrammar.hpp` |
| The AST | `src/core/bison/ast.hpp` |
| What a symbol links to | `src/core/bison/references/` |
| The predefined tokens | `src/core/bison/workspace/BisonWorkspaceManager.cpp` |
| How a symbol is renamed | `src/lsp/bison/BisonRenameProvider.cpp` |
| Validation checks | `src/core/bison/validation/` |
| Services of your own | `src/core/bison/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/bison/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

Bison/Yacc files contain declarations, grammar rules between `%%` separators, and optional target-language code.

```
%token NUM

%left '+' '-'
%left '*' '/'
%left NEG
%right '^'

%%
exp
    : NUM
    | exp '+' exp
    | '-' exp %prec NEG
    | '(' exp ')'
    ;
%%
```

A symbol links to its rule, or else to the `%token` or other list that declares
it in the same file, or to a token that Bison predefines, such as `error`. A
string links to the token that has it as an alias, and keeps its text when that
token is renamed. As in Bison, an unknown name is an error in a rule body and in
`%start`, and a warning elsewhere. Named references and the `$name` of actions
are plain text: a rename does not reach them.

## The command line

```bash
./build/src/bison_cli example/calc.y
./build/src/bison_cli --dump example/calc.y   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`bison_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
