# yara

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
`clang-release` preset. The CLI is `build-clang/src/yara_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/yara/YaraGrammar.hpp` |
| The AST | `src/core/yara/ast.hpp` |
| What a name can link to | `src/core/yara/references/` |
| Validation checks | `src/core/yara/validation/` |
| Services of your own | `src/core/yara/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/yara/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```
rule _d0
{
 strings:
  $a = { 11 }
  $b = { ?? }
  $f = "text"
 condition:
  1 of them
}
```

A rule names its detection logic; `strings:` declares the patterns it looks
for (plain text, a case wildcard `??`, a masked nibble `0?`), and
`condition:` is the boolean expression that decides a match. `example/`
holds the upstream corpus; `tests/coverage.yar` exercises the
constructs that corpus does not reach (regex string values, the bitwise and
case-insensitive operators, `not`/`or`, and the rarer `in`/`of` forms).

`$a`, `#a`, `@a` and `!a` link to the string `$a` of their rule, and a name in a
condition links to its loop variable or to a rule: one declared above it in the
file, else one of a file it includes, else one of any other file. Go to
definition, find references, rename and completion work. An unknown string is an
error. An unknown name stays quiet, as it may be a module or an external
variable. `$` alone, patterns such as `$a*` and `abc*`, and `them` are not
links.

## The command line

```bash
./build/src/yara_cli example/test.yar
./build/src/yara_cli --dump example/test.yar   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`yara_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
