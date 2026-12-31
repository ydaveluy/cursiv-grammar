# javacc

A port of [JavaCC](https://javacc.github.io/javacc/)'s own grammar language
(the `.jj`/`.jjt` files a JavaCC or JJTree parser generator reads) built with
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
`clang-release` preset. The CLI is `build-clang/src/javacc_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/javacc/JavaccGrammar.hpp` |
| The AST | `src/core/javacc/ast.hpp` |
| Which declaration a name can link to | `src/core/javacc/references/` |
| Validation checks | `src/core/javacc/validation/` |
| Services of your own | `src/core/javacc/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/javacc/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```
PARSER_BEGIN(Simple1)

public class Simple1 {
  public static void main(String args[]) throws ParseException {
    Simple1 parser = new Simple1(System.in);
    parser.Input();
  }
}

PARSER_END(Simple1)

void Input() :
{}
{
  MatchedBraces() ("\n"|"\r")* <EOF>
}

void MatchedBraces() :
{}
{
  "{" [ MatchedBraces() ] "}"
}
```

A JavaCC 7 grammar file contains options, a parser compilation unit and
productions. Expansions, regular expressions and embedded code have AST nodes;
JJTree node descriptors and selected C++ generation forms are also recognized.

A call links to the production of that name and `<NAME>` to the token of that
label, in the same file; in an expansion, a private or `SKIP`, `MORE` or
`SPECIAL_TOKEN` label cannot be used alone. An unknown name is an error, or a
warning alone in a `TOKEN` list; under `USER_TOKEN_MANAGER = true` an unknown
token is allowed. Names in Java code are text: a rename leaves them.

## The command line

```bash
./build/src/javacc_cli example/Simple1.jj
./build/src/javacc_cli --dump example/Simple1.jj   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`javacc_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
