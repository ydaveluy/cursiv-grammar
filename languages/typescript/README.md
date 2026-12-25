# typescript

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
`clang-release` preset. The CLI is `build-clang/src/typescript_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/typescript/TypeScriptGrammar.hpp` |
| The AST | `src/core/typescript/ast.hpp` |
| Validation checks | `src/core/typescript/validation/` |
| Services of your own | `src/core/typescript/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/typescript/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```ts
interface Shape {
  area(): number;
}

class Circle implements Shape {
  constructor(private radius: number) {}
  area(): number {
    return Math.PI * this.radius ** 2;
  }
}

function describe<T extends Shape>(shape: T): string {
  return `area = ${shape.area()}`;
}

console.log(describe(new Circle(2)));
```

A program is a sequence of statements and declarations: variables, functions,
classes, interfaces, type aliases, enums, namespaces, `import`/`export`, the
full expression grammar (arrow functions, destructuring, template literals,
optional chaining, generators, async/await), and TypeScript's own additions --
generics, type annotations, decorators, abstract members, non-null assertions,
`as`/old-style casts.

## The command line

```bash
./build/src/typescript_cli example/Class.ts
./build/src/typescript_cli --dump example/Class.ts   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`typescript_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
