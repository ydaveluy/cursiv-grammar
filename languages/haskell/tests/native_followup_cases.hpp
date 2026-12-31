#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "haskell/ast.hpp"

namespace haskell_native_followup {
inline void run(const cursiv::CoreServices& language) {
  const cursiv::Parser& parser = *language.parser;

  for (const char* source :
       {"x = '\\1114111'\n", "x = '\\o4177777'\n", "x = \"\\x10ffff\\&a\"\n",
        "x = \"\\000000000000000000065\\\\x110000\"\n"})
    cursiv::test::expectCleanParse(parser, source, source);

  for (const char* source : {"infix 0 +++\n", "infixl 9 +++\n", "infixr +++\n",
                             "x = do { a <- action; pure a }\n",
                             "x = mdo { rec { a <- action }; pure a }\n"}) {
    cursiv::test::expectCleanParse(parser, source, source);
    CHECK(cursiv::test::validationHelper(language, source).diagnostics.empty());
  }
  const auto expectError = [&](const char* source, std::string_view code) {
    cursiv::test::expectCleanParse(parser, source, source);
    const auto validation = cursiv::test::validationHelper(language, source);
    REQUIRE(validation.diagnostics.size() == 1);
    const auto& diagnostic = validation.diagnostics.front();
    CHECK(diagnostic.code && diagnostic.code->isString() &&
          diagnostic.code->string() == code);
  };
  for (const char* source :
       {"x = do {}\n", "x = do { a <- action }\n", "x = mdo { let a = 1 }\n",
        "x = do { rec { a <- action } }\n"})
    expectError(source, "haskell.do-result");
  for (const char* source : {"infix 10 +++\n", "infixr 1_0 +++\n",
                             "infixl 999999999999999999999999 +++\n"})
    expectError(source, "haskell.fixity-precedence");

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
    cursiv::test::expectCleanParse(parser, source, source);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        parser, "f = do putStrLn \"a\"\n       putStrLn \"b\"\ng = 1\n");
    const auto* mod = result.valueAs<haskell::ast::Module>();
    bool twoStatements = false;
    for (const auto* node : result.nodes())
      if (const auto* expr = cursiv::ast_cast<haskell::ast::DoExpr>(node))
        twoStatements = expr->stmts.size() == 2;
    CHECK(mod && mod->decls.size() == 2 && twoStatements);
    for (const char* source :
         {"f = do putStrLn \"a\"\n       putStrLn \"b\"\n",
          "f = do\tputStrLn \"a\"\n        putStrLn \"b\"\n",
          "f = do { putStrLn \"a\";\n putStrLn \"b\" }\n"}) {
      const auto validation = cursiv::test::validationHelper(language, source);
      CHECK(validation.diagnostics.empty());
    }
    const auto validation = cursiv::test::validationHelper(
        language, "f = do putStrLn \"a\"\n      putStrLn \"b\"\n");
    CHECK(!validation.diagnostics.empty());
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        parser,
        "{-# LANGUAGE LambdaCase #-}\n -- another extension\n  {-# LANGUAGE "
        "DataKinds #-}\n"
        "module M where\n  f = 1\n  g = f\n");
    const auto* mod = result.valueAs<haskell::ast::Module>();
    CHECK(mod && mod->pragmas.size() == 2 && mod->decls.size() == 2);
  }
  {
    // The pragmas that open a file belong to its header, up to the first one
    // that is a declaration.
    const auto result = cursiv::test::expectCleanParse(
        parser,
        "{-# LANGUAGE GADTs #-}\n{-# OPTIONS_GHC -Wall #-}\n{-# other x #-}\n"
        "{-# INLINE f #-}\n{-# LANGUAGE MagicHash #-}\nf = 1\n"
        "{-# RULES \"r\" f = g #-}\n");
    const auto* mod = result.valueAs<haskell::ast::Module>();
    REQUIRE(mod && mod->pragmas.size() == 3 && mod->decls.size() == 4);
    const auto kind = [](const cursiv::AstNode* node) {
      const auto* pragma = cursiv::ast_cast<haskell::ast::PragmaDecl>(node);
      return pragma ? std::string(pragma->kind) : std::string();
    };
    CHECK(kind(mod->pragmas[1]) == "OPTIONS_GHC" &&
          kind(mod->pragmas[2]) == "other" && kind(mod->decls[0]) == "INLINE" &&
          kind(mod->decls[3]) == "RULES");
    CHECK(cursiv::ast_cast<haskell::ast::LanguagePragmaDecl>(mod->decls[1]) !=
          nullptr);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        parser, "{-# LANGUAGE GADTs #-};{-# LANGUAGE MagicHash #-} f = 1\n");
    const auto* mod = result.valueAs<haskell::ast::Module>();
    CHECK(mod && mod->pragmas.size() == 2 && mod->decls.size() == 1);
  }
  for (const char* source :
       {"x = '\\1114112'\n", "x = '\\o4200000'\n", "x = \"\\x110000\"\n",
        "x = \"\\99999999999999999999999\"\n", "x = '\\q'\n", "x = '\\&'\n",
        "x = '\\^a'\n", "s = \"a\nb\"\n", "s = \"\\unknown\"\n",
        "{-# LANGUAGE GADTs #-}\nmodule = 1\n",
        "{-# LANGUAGE GADTs #-};{-# LANGUAGE MagicHash #-}\nmodule = 1\n",
        "f = a where\n  b = 1 c = 2\n"}) {
    const auto result = parser.parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        parser,
        "module M where\n  f = let\n    x = 1\n    y = x\n    in y\n  g = 2\n");
    const auto* module = result.valueAs<haskell::ast::Module>();
    const haskell::ast::LetExpr* let = nullptr;
    for (const auto* node : result.nodes())
      if (const auto* expr = cursiv::ast_cast<haskell::ast::LetExpr>(node))
        let = expr;
    const auto* body =
        let ? cursiv::ast_cast<haskell::ast::Var>(let->body) : nullptr;
    CHECK(module && module->decls.size() == 2 && let &&
          let->decls.size() == 2 && body && body->name == "y");
    const auto outer =
        parser.parse("f = let\n  x = 1\nin x\n", cursiv::kNoCancel);
    CHECK(!outer.accepted || outer.cst().recovered() ||
          !outer.diagnostics.empty());
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        parser,
        "module M where\n  f = a where\n  a = b where\n    b = 1\n  g = 2\n");
    const auto* module = result.valueAs<haskell::ast::Module>();
    const bool three = module && module->decls.size() == 3;
    const auto* f =
        three ? cursiv::ast_cast<haskell::ast::ValueDecl>(module->decls[0])
              : nullptr;
    const auto* a =
        three ? cursiv::ast_cast<haskell::ast::ValueDecl>(module->decls[1])
              : nullptr;
    CHECK(f && f->whereDecls.empty() && a && a->whereDecls.size() == 1);
  }
  {
    const std::string source =
        "{-# options_ghc -Wall #-}\n"
        "module Audit (Data.List.map, (Data.List.++)) where { "
        "type role T nominal _; data T a b = T a; "
        "type Applied = Proxy @Type Int; "
        "{-# INLINE [1] f #-}; f = 1 }\n";
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    const auto* module = result.valueAs<haskell::ast::Module>();
    CHECK(module && module->exports.size() == 2 &&
          module->exports[0]->name == "Data.List.map" &&
          module->exports[1]->name == "(Data.List.++)");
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
    CHECK(role && visible && options && inlinePragma);
  }
}
}  // namespace haskell_native_followup
