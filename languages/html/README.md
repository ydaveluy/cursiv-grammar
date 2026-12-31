# html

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
`clang-release` preset. The CLI is `build-clang/src/html_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/html/HtmlGrammar.hpp` |
| The AST | `src/core/html/ast.hpp` |
| Validation checks | `src/core/html/validation/` |
| Services of your own | `src/core/html/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/html/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

The HTML tree preserves the source structure and the spelling of character
references. It keeps both attributes in a tag such as `<img id="a"class="b">`.
Validation reports `html.attribute-separator` on `class` because the closing
quote must be followed by ASCII whitespace before the next attribute.

```html
<!DOCTYPE html>
<html>
<body>
  <div id="myDiv" class="a b">Some <b>text</b>.</div>
  <img src="x.png"/>
</body>
</html>
```

## The command line

```bash
./build/src/html_cli example/html4.html
./build/src/html_cli --dump example/html4.html   # the syntax tree
```

The CLI returns 0 for a clean document, 1 for a document with errors, 2 for an
invalid command and 3 for an exception. The archived `example/nbc.com.html`
still parses, and its ten missing attribute separators produce exit code 1.

## The language server

`html_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
