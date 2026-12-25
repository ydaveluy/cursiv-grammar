# rexx

A REXX language library built with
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
`clang-release` preset. The CLI is `build-clang/src/rexx_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/rexx/RexxGrammar.hpp` |
| The AST | `src/core/rexx/ast.hpp` |
| Validation checks | `src/core/rexx/validation/` |
| Services of your own | `src/core/rexx/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/rexx/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```rexx
do while end_this_game <> 'N'

   the_number = random(1,5)  /* generate the random number */

   say "I'm thinking of a number between 1 and 5, what is it?"

   pull your_guess
   say "You entered: " your_guess

   if your_guess = the_number then
     say 'You guessed it! The number was: ' the_number
   else do
     say 'Sorry, the number was: ' the_number
     say 'We should have bet on this!'
   end

   say 'Try again? [Y or N]: '
   pull end_this_game
end
```

A clause is a label, an assignment, a keyword instruction (`DO`, `IF`,
`SAY`, `PARSE`, ...) or a bare expression sent as a command. No instruction
follows another on the same line without a `;`: a keyword there is a symbol.
`"a" "b"`, `"a"||"b"` and `"a"b` are three different concatenations, told
apart by the blank between the operands, an explicit `||`, or its absence. A
sign after an operand is an operator: `a -1` subtracts.

## The command line

```bash
./build/src/rexx_cli example/example1.rex
./build/src/rexx_cli --dump example/example1.rex   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`rexx_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
