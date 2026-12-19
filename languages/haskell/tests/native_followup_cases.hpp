#pragma once
#include <cstdio>
#include <string>

#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "haskell/ast.hpp"

namespace haskell_native_followup {
inline bool run(const cursiv::CoreServices& language) {
  const cursiv::Parser& parser = *language.parser;
  bool ok = true;
  const auto check = [&](bool value, const char* message) {
    if (!value) {
      std::fprintf(stderr, "haskell native: %s\n", message);
      ok = false;
    }
  };
  for (const std::string& source :
       {std::string("x\u00a0=\u20031\n"), std::string("x\v=\v1\n"),
        std::string("{-# custom ignored body #-}\nmodule Audit where x = 1\n"),
        std::string("x = 1\f"),
        std::string("\f\t{-# LANGUAGE DataKinds #-}{ x = 1 }\n"),
        std::string("{-# LANGUAGE DataKinds #-}\n  { x = 1 }\n"),
        std::string("x = 1 -- comment\fy = 2\n"),
        std::string("s = \"left\\\n  \\right\\&\\SOH\"\n"),
        std::string("f :: [] a -> (->) a a\n"),
        std::string("f :: (,) a b -> ( )\n"),
        std::string(
            "f = (1 `mod`)\ng = (`mod` 2)\nh = (Data.List.++ [1])\n")}) {
    const auto result = parser.parse(source, cursiv::kNoCancel);
    check(result.accepted && !result.cst().recovered() &&
              result.diagnostics.empty() && result.value,
          "report lexical form, builtin type constructor or qualified/backtick "
          "section");
  }
  {
    const auto result =
        parser.parse("f = do putStrLn \"a\"\n       putStrLn \"b\"\ng = 1\n",
                     cursiv::kNoCancel);
    const auto* mod = result.valueAs<haskell::ast::Module>();
    bool twoStatements = false;
    for (const auto* node : result.nodes())
      if (const auto* expr = cursiv::ast_cast<haskell::ast::DoExpr>(node))
        twoStatements = expr->stmts.size() == 2;
    check(result.accepted && !result.cst().recovered() &&
              result.diagnostics.empty() && mod && mod->decls.size() == 2 &&
              twoStatements,
          "inline do layout");
    for (const char* source :
         {"f = do putStrLn \"a\"\n       putStrLn \"b\"\n",
          "f = do\tputStrLn \"a\"\n        putStrLn \"b\"\n",
          "f = do { putStrLn \"a\";\n putStrLn \"b\" }\n"}) {
      const auto validation = cursiv::test::validationHelper(language, source);
      check(validation.diagnostics.empty(), "valid do layout");
    }
    const auto validation = cursiv::test::validationHelper(
        language, "f = do putStrLn \"a\"\n      putStrLn \"b\"\n");
    check(!validation.diagnostics.empty(), "misaligned do layout");
  }
  {
    const auto result = parser.parse(
        "{-# LANGUAGE LambdaCase #-}\n -- another extension\n  {-# LANGUAGE "
        "DataKinds #-}\n"
        "module M where\n  f = 1\n  g = f\n",
        cursiv::kNoCancel);
    const auto* mod = result.valueAs<haskell::ast::Module>();
    check(result.accepted && !result.cst().recovered() &&
              result.diagnostics.empty() && mod && mod->pragmas.size() == 2 &&
              mod->decls.size() == 2,
          "header pragmas at different columns precede the module layout");
  }
  for (const char* source : {"x = '\\q'\n", "x = '\\&'\n", "x = '\\^a'\n",
                             "s = \"a\nb\"\n", "s = \"\\unknown\"\n"}) {
    const auto result = parser.parse(source, cursiv::kNoCancel);
    check(!result.accepted || result.cst().recovered() ||
              !result.diagnostics.empty(),
          "invalid escape or literal newline must not parse clean");
  }
  {
    const auto result = parser.parse(
        "module M where\n  f = let\n    x = 1\n    y = x\n    in y\n  g = 2\n",
        cursiv::kNoCancel);
    const auto* module = result.valueAs<haskell::ast::Module>();
    const haskell::ast::LetExpr* let = nullptr;
    for (const auto* node : result.nodes())
      if (const auto* expr = cursiv::ast_cast<haskell::ast::LetExpr>(node))
        let = expr;
    const auto* body =
        let ? cursiv::ast_cast<haskell::ast::Var>(let->body) : nullptr;
    check(result.accepted && result.diagnostics.empty() &&
              !result.cst().recovered() && module &&
              module->decls.size() == 2 && let && let->decls.size() == 2 &&
              body && body->name == "y",
          "a let closes before the next module declaration");
    const auto outer =
        parser.parse("f = let\n  x = 1\nin x\n", cursiv::kNoCancel);
    check(!outer.accepted || outer.cst().recovered() ||
              !outer.diagnostics.empty(),
          "in cannot start a new module declaration");
  }
  {
    const auto result = parser.parse(
        "module M where\n  f = a where\n  a = b where\n    b = 1\n  g = 2\n",
        cursiv::kNoCancel);
    const auto* module = result.valueAs<haskell::ast::Module>();
    const bool three = module && module->decls.size() == 3;
    const auto* f =
        three ? cursiv::ast_cast<haskell::ast::ValueDecl>(module->decls[0])
              : nullptr;
    const auto* a =
        three ? cursiv::ast_cast<haskell::ast::ValueDecl>(module->decls[1])
              : nullptr;
    check(
        result.accepted && result.diagnostics.empty() &&
            !result.cst().recovered() && f && f->whereDecls.empty() && a &&
            a->whereDecls.size() == 1,
        "where at the enclosing column leaves the next binding in the module");
  }
  {
    const std::string source =
        "{-# options_ghc -Wall #-}\n"
        "module Audit (Data.List.map, (Data.List.++)) where { "
        "type role T nominal _; data T a b = T a; "
        "type Applied = Proxy @Type Int; "
        "{-# INLINE [1] f #-}; f = 1 }\n";
    const auto result = parser.parse(source, cursiv::kNoCancel);
    const auto* module = result.valueAs<haskell::ast::Module>();
    check(result.accepted && !result.cst().recovered() &&
              result.diagnostics.empty() && module &&
              module->exports.size() == 2 &&
              module->exports[0]->name == "Data.List.map" &&
              module->exports[1]->name == "(Data.List.++)",
          "qualified export spellings");
    bool role = false, visible = false, options = false, inlinePragma = false;
    for (const auto* node : result.nodes()) {
      if (const auto* declaration =
              cursiv::ast_cast<haskell::ast::RoleDecl>(node)) {
        const auto* name =
            cursiv::ast_cast<haskell::ast::TyCon>(declaration->header);
        role |= name && name->name == "T" && declaration->roles.size() == 2 &&
                declaration->roles[0] == "nominal" &&
                declaration->roles[1] == "_";
      }
      if (const auto* argument =
              cursiv::ast_cast<haskell::ast::TyVisibleArg>(node))
        visible |= argument->type && argument->type->parent == argument;
      if (const auto* pragma =
              cursiv::ast_cast<haskell::ast::PragmaDecl>(node)) {
        options |=
            pragma->kind == "options_ghc" && pragma->body == " -Wall #-}";
        inlinePragma |=
            pragma->kind == "INLINE" && pragma->body == " [1] f #-}";
      }
    }
    check(role && visible && options && inlinePragma,
          "role lists, explicit kind arguments and pragma payloads survive in "
          "AST");
  }
  return ok;
}
}  // namespace haskell_native_followup
