# verilog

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
`clang-release` preset. The CLI is `build-clang/src/verilog_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/verilog/VerilogGrammar.hpp` |
| The AST | `src/core/verilog/ast.hpp` |
| Validation checks | `src/core/verilog/validation/` |
| Services of your own | `src/core/verilog/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/verilog/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```verilog
module gates(input a, input b, output y1, output y2);
  wire w;
  and  (y1, a, b);
  bufif0 (w, a, b);
  not  (y2, w);
endmodule
```

Verilog (IEEE 1364-2005): modules, ports, nets and registers, continuous
assignment, procedural blocks and statements, gate and switch primitives,
generate constructs, functions and tasks, UDPs and specify blocks. A
compiler directive (`` `ifdef ``, `` `define ``, ...) is preserved as opaque
preprocessor text; macros and conditional branches are not expanded.
`example/` holds the corpus (ZipCPU FPGA cores) plus one file per construct
the corpus does not exercise (gates, UDPs, specify blocks, configuration
declarations).

## The command line

```bash
./build/src/verilog_cli example/wbuart.v
./build/src/verilog_cli --dump example/wbuart.v   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`verilog_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
