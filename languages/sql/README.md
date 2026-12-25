# sqlite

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
`clang-release` preset. The CLI is `build-clang/src/sqlite_cli.exe`.

CMake generates the parser automatically, including when the grammar changes.

## What to edit

| What you want to change | File |
|---|---|
| The grammar | `src/core/sqlite/SqliteGrammar.hpp` |
| The AST | `src/core/sqlite/ast.hpp` |
| Validation checks | `src/core/sqlite/validation/` |
| Services of your own | `src/core/sqlite/CoreServices.hpp` + `CoreModule.cpp` |
| The command line | `src/cli.cpp` |
| LSP features | `src/lsp/sqlite/LspModule.cpp` |
| Test cases | `tests/grammar_test.cpp` |

Generated files live under `build/src/generated-src/`; do not edit them.

## The sample

```sql
-- a common table expression feeding an aggregate query
WITH totals AS (
  SELECT customer_id, SUM(amount) AS spent
    FROM orders
   GROUP BY customer_id
)
SELECT c.name, t.spent
  FROM customers AS c
  JOIN totals AS t ON t.customer_id = c.id
 WHERE t.spent > 100
 ORDER BY t.spent DESC
 LIMIT 10;
```

This is SQLite's dialect: the twelve-level expression grammar (`IS`,
`BETWEEN`, `LIKE`, window functions, `->`/`->>` JSON arrows...), statements
including DDL, DML, `PRAGMA`, `ATTACH`, transactions, triggers and virtual
tables, quoted identifiers in four spellings, and SQLite's own
case-insensitive, mostly-unreserved keyword set. An arbitrary parenthesised
run inside a `CREATE VIRTUAL TABLE` module argument is not supported.

## The command line

```bash
./build/src/sqlite_cli example/cte.sql
./build/src/sqlite_cli --dump example/cte.sql   # the syntax tree
```

The exit code is the verdict: 0 clean, 1 the document carries an error, 2 the
command was wrong, 3 something threw.

## The language server

`sqlite_lsp` speaks LSP over stdio. In VS Code, open this folder and
press **F5**: the task builds the server in the tree of the preset you have
selected. GCC/Clang presets run the host binary; WASI presets run the wasm
module. A second window opens on `example/` with the extension loaded. The preset is
read through the CMake Tools extension, which the workspace recommends along
with clangd. Native servers require VS Code 1.91 or later; WASI servers require
1.101 or later.

```bash
(cd vscode && npm install && npm run compile)
```
