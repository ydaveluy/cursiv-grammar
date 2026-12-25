# gdscript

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
`clang-release` preset. The CLI is `build-clang/src/gdscript_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/gdscript/GdscriptGrammar.hpp` |
| The AST | `src/core/gdscript/ast.hpp` |
| Validation checks | `src/core/gdscript/validation/` |
| Services of your own | `src/core/gdscript/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/gdscript/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```gdscript
extends Node

class_name Player

var health: int = 100
signal died

func _ready():
	if health <= 0:
		emit_signal("died")

func take_damage(amount):
	health -= amount
	for i in range(3):
		print(i)
```

A class body is declarations (`var`, `const`, `signal`, `enum`, `func`,
nested `class`); a method body is statements, blocks delimited by
indentation the way `INDENT`/`DEDENT` are in the reference grammar.

## The command line

```bash
./build/src/gdscript_cli example/getting_started.gd
./build/src/gdscript_cli --dump example/getting_started.gd   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`gdscript_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
