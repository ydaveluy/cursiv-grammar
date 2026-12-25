# terraform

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
`clang-release` preset. The CLI is `build-clang/src/terraform_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/terraform/TerraformGrammar.hpp` |
| The AST | `src/core/terraform/ast.hpp` |
| Validation checks | `src/core/terraform/validation/` |
| Services of your own | `src/core/terraform/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/terraform/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```
resource "aws_instance" "server" {
  instance_type = "t2.micro"
  ami           = data.aws_ami.ami.id

  tags = {
    Name = "my server"
  }
}

data "aws_ami" "ami" {
  most_recent = true
  name_regex  = "my-ami"
}

output "out" {
  value = aws_instance.server.instance_type
}
```

The port models HCL2 native syntax (v2.24.0) for Terraform configuration,
with generic blocks/arguments, expressions, traversals, splats and quoted
templates. References form nested member/index nodes; heredocs retain raw
source text. Terraform provider schemas and evaluation are separate.

## The command line

```bash
./build/src/terraform_cli example/top_level_nodes.tf
./build/src/terraform_cli --dump example/top_level_nodes.tf   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`terraform_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
