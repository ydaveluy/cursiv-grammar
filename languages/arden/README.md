# arden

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
`clang-release` preset. The CLI is `build-clang/src/arden_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/arden/ArdenGrammar.hpp` |
| The AST | `src/core/arden/ast.hpp` |
| Validation checks | `src/core/arden/validation/` |
| Services of your own | `src/core/arden/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/arden/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

An Arden Syntax Medical Logic Module consists of maintenance, library, knowledge and resources categories. Slots carry metadata or statement trees.

```
maintenance:
title: Check for penicillin allergy;;
mlmname: pen_allergy;;
arden: version 3;;
version: 1.00;;
institution: Columbia-Presbyterian Medical Center;;
author: George Hripcsak, M.D.;;
specialist: ;;
date: 1991-03-18;;
validation: testing;;
library:
purpose: When a penicillin is prescribed, check for an allergy.;;
explanation: Evoked when a penicillin medication is ordered.;;
keywords: penicillin; allergy;;
citations: ;;
knowledge:
type: data-driven;;
data: penicillin_order := event {medication_order where class = penicillin};
penicillin_allergy := read last {allergy where agent_class = penicillin};
;;
evoke: penicillin_order;
;;
logic: if exist(penicillin_allergy) then
conclude true;
endif;
;;
action: write "Caution: an allergy to penicillin is documented." || penicillin_allergy;
;;
urgency: 50;;
resources:
default: en;;
language: en;;
end:
```

## The command line

```bash
./build/src/arden_cli "example/Contraindication Alert.mlm"
./build/src/arden_cli --dump "example/Contraindication Alert.mlm"   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`arden_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
