# fusiontables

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
`clang-release` preset. The CLI is `build-clang/src/fusiontables_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/fusiontables/FusionTablesGrammar.hpp` |
| The AST | `src/core/fusiontables/ast.hpp` |
| Validation checks | `src/core/fusiontables/validation/` |
| Services of your own | `src/core/fusiontables/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/fusiontables/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```sql
SELECT Cities.Name, COUNT(Cities.Population)
FROM Cities AS c
LEFT OUTER JOIN Countries ON Cities.CountryId = Countries.Id
WHERE Cities.Population > 1000 AND Cities.Name LIKE 'San%'
GROUP BY Cities.Name
ORDER BY Cities.Name ASC
OFFSET 10 LIMIT 20;
```

Google Fusion Tables' SQL-shaped query language: SELECT/INSERT/UPDATE/DELETE,
ALTER/CREATE/DROP TABLE, DESCRIBE and SHOW TABLES, plus geospatial WHERE
conditions (`ST_INTERSECTS`, `ST_DISTANCE`, `CIRCLE`, `RECTANGLE`). The
sample lives at `tests/select.fql`; `example/` is empty because the upstream
corpus ships no files of its own.

## The command line

```bash
./build/src/fusiontables_cli tests/select.fql
./build/src/fusiontables_cli --dump tests/select.fql   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`fusiontables_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
