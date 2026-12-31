# objc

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
`clang-release` preset. The CLI is `build-clang/src/objc_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/objc/ObjcGrammar.hpp` |
| The AST | `src/core/objc/ast.hpp` |
| Validation checks | `src/core/objc/validation/` |
| How names link | `src/core/objc/references/` |
| Services of your own | `src/core/objc/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/objc/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp`, `tests/references_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```objc
NS_ASSUME_NONNULL_BEGIN

@interface Counter : NSObject <NSCopying>

@property (nonatomic, readonly) NSInteger value;

- (instancetype)initWithValue:(NSInteger)value NS_DESIGNATED_INITIALIZER;
- (void)incrementBy:(NSInteger)amount;

@end

NS_ASSUME_NONNULL_END

@implementation Counter

- (instancetype)initWithValue:(NSInteger)value {
  self = [super init];
  if (self) {
    _value = value;
  }
  return self;
}

- (void)incrementBy:(NSInteger)amount {
  _value += amount;
}

@end
```

A class, its properties, a designated initializer, a message send — the
grammar covers declarations and statements the way C does, plus the
language's own: interfaces, categories, protocols, properties, blocks and
the `@`-literals.

A `goto` or `&&label` links to a label of its function, method or block
literal, or of the block that declares it with `__label__`.

## The command line

```bash
./build/src/objc_cli example/BoxPhoto.m
./build/src/objc_cli --dump example/BoxPhoto.m   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`objc_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
