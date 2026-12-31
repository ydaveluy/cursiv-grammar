# antlr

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
`clang-release` preset. The CLI is `build-clang/src/antlr_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/antlr/AntlrGrammar.hpp` |
| The AST | `src/core/antlr/ast.hpp` |
| Which grammars a name can link to | `src/core/antlr/references/AntlrScopeProvider.cpp` |
| The built-in names | `src/core/antlr/workspace/AntlrWorkspaceManager.cpp` |
| Validation checks | `src/core/antlr/validation/` |
| Which unknown names are reported | `src/core/antlr/validation/AntlrDocumentValidator.cpp` |
| Services of your own | `src/core/antlr/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/antlr/LspModule.cpp` |
| What can be renamed | `src/lsp/antlr/AntlrRenameProvider.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

ANTLR grammar files with parser and lexer rules, options, modes and actions.

```antlr
grammar Smoke;

prog: stat+ EOF;

stat: ID '=' expr ';'   # AssignStat
    | 'print' expr ';'  # PrintStat
    ;

expr: expr '*' expr  # MulExpr
    | expr '+' expr  # AddExpr
    | ID              # IdExpr
    | INT             # IntExpr
    ;

ID: [a-zA-Z_][a-zA-Z_0-9]*;
INT: [0-9]+;
WS: [ \t\r\n]+ -> skip;
```

A rule or token name links to its declaration, and so does the argument of
`type`, `mode`, `pushMode` and `channel`. A grammar sees its own names, those of
the grammars that it imports, the tokens of its `tokenVocab`, and the names built
into ANTLR, such as `EOF` and `HIDDEN`. `import X` and `tokenVocab = X` read
`X.g4` in the same folder; when it is not there, the names it may declare are
not reported. A grammar cannot be renamed, since its name is also the name of
its file.

An imported grammar may also use the names of the one that imports it. They are
not reported, but they do not link either: a rename does not reach them.

## The command line

```bash
./build/src/antlr_cli example/ANTLRv4Parser.g4
./build/src/antlr_cli --dump example/ANTLRv4Parser.g4   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`antlr_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
