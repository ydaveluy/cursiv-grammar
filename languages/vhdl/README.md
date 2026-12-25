# vhdl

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
`clang-release` preset. The CLI is `build-clang/src/vhdl_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/vhdl/VhdlGrammar.hpp` |
| The AST | `src/core/vhdl/ast.hpp` |
| Validation checks | `src/core/vhdl/validation/` |
| Services of your own | `src/core/vhdl/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/vhdl/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```vhdl
package add_pkg is
  procedure add_unsigned (
    signal a : in  std_logic_vector;
    signal b : in  std_logic_vector;
    signal z : out std_logic_vector
    );
end add_pkg;

package body add_pkg is
  procedure add_unsigned (
    signal a : in  std_logic_vector;
    signal b : in  std_logic_vector;
    signal z : out std_logic_vector
    )
  is
  begin
    z <= std_logic_vector(unsigned(a) + unsigned(b));
  end add_unsigned;
end add_pkg;
```

VHDL-2008 keywords and basic identifiers are case-insensitive; extended
identifiers between backslashes preserve case. Comments run from `--` to
end of line, or use `/* ... */`. `example/` contains package, entity, architecture, configuration
and context declarations, generate statements and protected types.
`coverage.vhd` demonstrates additional constructs: block statements,
force/release, guarded signals, package and subprogram instantiation, and
groups.

## The command line

```bash
./build/src/vhdl_cli example/add_pkg.vhd
./build/src/vhdl_cli --dump example/add_pkg.vhd   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`vhdl_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
