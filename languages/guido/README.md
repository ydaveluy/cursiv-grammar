# guido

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
`clang-release` preset. The CLI is `build-clang/src/guido_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/guido/GuidoGrammar.hpp` |
| The AST | `src/core/guido/ast.hpp` |
| Which declaration a variable links to | `src/core/guido/references/` |
| Validation checks | `src/core/guido/validation/` |
| Services of your own | `src/core/guido/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/guido/LspModule.cpp` |
| Rename | `src/lsp/guido/GuidoRenameProvider.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

[GUIDO Music Notation](https://en.wikipedia.org/wiki/GUIDO_music_notation) is
a text format for a musical score: a sequence of notes and tags between
brackets.

```
[ \clef<"treble"> \key<"D"> \meter<"4/4">
  a1*1/2 b a/4. g/8 f#/4 g a/2 b a/4. g/8 f#/4 g
  a/2 a b c#2/4 d c#/2 b1 a/1 ]
```

A note is a letter (`a`-`g`, or `_` for a rest), an optional accidental (`#`
or `&`), an optional octave, an optional duration (`*`, a numerator, `/`, a
denominator) and optional dots. A tag (`\clef<"treble">`) names a property
and takes parameters between `<` `>`; some carry a parenthesised note list of
their own (`\t<"Cm7", 13> ({e&1*1, g1})`), a chord annotated with a chord
symbol. Braces group several bracketed sequences into a segment — a staff.

A `$variable` in a voice or in a tag parameter links to the declaration of that
name at the start of the same file; of two, the last counts. As in GuidoLib, an
unknown variable is an error. A `$variable` written inside the string of another
is not linked, but a rename rewrites it too.

## The command line

```bash
./build/src/guido_cli example/example1.gmn
./build/src/guido_cli --dump example/example1.gmn   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`guido_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
