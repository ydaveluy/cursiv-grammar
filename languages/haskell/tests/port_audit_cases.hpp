#pragma once
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "haskell/ast.hpp"
namespace port_audit_cases {
using namespace haskell;
template <class T>
const T* as(const cursiv::AstNode* n) {
  return cursiv::ast_cast<T>(n);
}
inline void run(const cursiv::Parser& parser) {
  for (const auto text : {"0b1010", "1_000", "0x_1f", "0o7_7"}) {
    const std::string source = std::string("x = ") + text + "\n";
    const auto result = cursiv::test::expectCleanParse(parser, source);
    const auto* module = as<ast::Module>(result.value);

    const auto* decl = module && module->decls.size() == 1
                           ? as<ast::ValueDecl>(module->decls[0])
                           : nullptr;
    const auto* rhs = decl && decl->rhs.size() == 1 ? decl->rhs[0] : nullptr;
    const auto* literal = rhs ? as<ast::IntLit>(rhs->value) : nullptr;
    CHECK(literal && literal->text == text);
    CHECK(literal && literal->parent == rhs && rhs->parent == decl &&
          decl->parent == module);
  }
  for (const auto text : {"0x1.fp3", "1_2.3_4e+2"}) {
    const std::string source = std::string("x = ") + text + "\n";
    const auto result = cursiv::test::expectCleanParse(parser, source);
    bool found = false;
    for (const auto* node : result.nodes())
      if (const auto* literal = as<ast::FloatLit>(node))
        found |= literal->text == text;
    CHECK(found);
  }
  for (const auto text : {"'\\x41'", "'\\65'", "'\\NUL'", "'\\^A'"}) {
    const std::string source = std::string("x = ") + text + "\n";
    const auto result = cursiv::test::expectCleanParse(parser, source);
    bool found = false;
    for (const auto* node : result.nodes())
      if (const auto* literal = as<ast::CharLit>(node))
        found |= literal->text == text;
    CHECK(found);
  }
  for (const auto op : {"-->", "---+", "⊕", "Data.List.++"}) {
    const std::string source = std::string("x = 1 ") + op + " 2\n";
    const auto result = cursiv::test::expectCleanParse(parser, source);
    bool found = false;
    for (const auto* node : result.nodes()) {
      if (const auto* chain = as<ast::OpChain>(node))
        found |= chain->ops.size() == 1 && chain->ops[0] == op &&
                 chain->operands.size() == 1 && as<ast::IntLit>(chain->first) &&
                 as<ast::IntLit>(chain->operands[0]) &&
                 chain->first->parent == chain &&
                 chain->operands[0]->parent == chain;
    }
    CHECK(found);
  }
  {
    const std::string source = "变量 = 1\nx́ = 变量\n";
    const auto result = cursiv::test::expectCleanParse(parser, source);
    const auto* module = as<ast::Module>(result.value);
    const auto* decl = module && module->decls.size() == 2
                           ? as<ast::ValueDecl>(module->decls[1])
                           : nullptr;
    const auto* name = decl ? as<ast::Var>(decl->lhs) : nullptr;
    CHECK(name && name->name == "x́");
  }
  {
    const std::string source =
        "module Audit where { import {-# SOURCE #-} safe qualified \"base\" "
        "Data.List as L; import Data.Map qualified; x = 1; y = 2 }\n";
    const auto result = cursiv::test::expectCleanParse(parser, source);
    const auto* module = as<ast::Module>(result.value);
    CHECK(module && module->name == "Audit" && module->imports.size() == 2 &&
          module->decls.size() == 2);
    if (module && module->imports.size() == 2) {
      const auto* first = module->imports[0];
      CHECK(first->qualified && first->source && first->safe &&
            first->packageLiteral == "\"base\"" &&
            first->moduleName == "Data.List" && first->asName == "L" &&
            first->parent == module);
      CHECK(module->imports[1]->qualified &&
            module->imports[1]->moduleName == "Data.Map");
    }
  }
  {
    const std::string source = "class C a b | a -> b where { f :: a -> b }\n";
    const auto result = cursiv::test::expectCleanParse(parser, source);
    const auto* module = as<ast::Module>(result.value);
    const auto* decl = module && module->decls.size() == 1
                           ? as<ast::ClassDecl>(module->decls[0])
                           : nullptr;
    CHECK(decl && decl->dependencies.size() == 1);
    if (decl && decl->dependencies.size() == 1) {
      const auto* dep = decl->dependencies[0];
      CHECK(dep->from.size() == 1 && dep->from[0] == "a" &&
            dep->to.size() == 1 && dep->to[0] == "b" && dep->parent == decl);
    }
  }
  for (const auto source :
       {"f x =\n  x\n  where\n    y = x\n", "f x\n  = x\n  where y = x\n",
        "f x = x\n  where y = x\n"}) {
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    const auto* module = as<ast::Module>(result.value);
    const auto* decl = module && module->decls.size() == 1
                           ? as<ast::ValueDecl>(module->decls[0])
                           : nullptr;
    CHECK(decl && decl->rhs.size() == 1 && as<ast::Var>(decl->rhs[0]->value) &&
          decl->whereDecls.size() == 1);
  }
  for (const auto source :
       {"f x\n  | x = 1\n  | True =\n      2\n  where\n    y = x\n",
        "f x | x = 1\n    | True = 2\n    where y = x\n"}) {
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    const auto* module = as<ast::Module>(result.value);
    const auto* decl = module && module->decls.size() == 1
                           ? as<ast::ValueDecl>(module->decls[0])
                           : nullptr;
    CHECK(decl && decl->rhs.size() == 2 && decl->rhs[1]->guards.size() == 1 &&
          decl->whereDecls.size() == 1);
  }
  {
    const std::string source =
        "f x = case x of\n  Just y\n    | y -> 1\n    | True ->\n        2\n"
        "  _ -> 3\n";
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    bool found = false;
    for (const auto* node : result.nodes())
      if (const auto* expr = as<ast::CaseExpr>(node))
        found = expr->alts.size() == 2 && expr->alts[0]->guards.size() == 2;
    CHECK(found);
  }
  // Which of an equation and an alternative owns the `where`.
  for (const auto& [source, equation] :
       {std::pair{"f x = case x of\n  A\n    | x -> y\n    where y = x\n"
                  "  B -> 2\n",
                  false},
        std::pair{"f x = case x of\n  A -> y\n    where y = x\n  B -> 2\n",
                  false},
        std::pair{"f x\n  | x = 1\n  | True = case x of\n      A -> y\n"
                  "  where y = x\n",
                  true}}) {
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    int equations = 0, alternatives = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* decl = as<ast::ValueDecl>(node))
        equations += decl->whereDecls.size() == 1;
      if (const auto* alt = as<ast::CaseAlt>(node))
        alternatives += alt->whereDecls.size() == 1;
    }
    CHECK(equations == equation && alternatives == !equation);
  }
  // A `where` or a guard whose owner only its column tells, and a value that is
  // not deeper than its equation.
  for (const auto source :
       {"f x = case x of\n  _\n    | x -> y\n  where\n    y = x\n",
        "f x = case x of\n  A | x -> y\n    | True -> 1\n  where y = x\n",
        "f x = case x of\n  A -> do\n    y\n  where y = x\n",
        "g = 1\n  where\n    f x\n      | x = y\n    where y = 1\n",
        "f x = case x of A -> y\n                  where y = 1\n",
        "f x = y where y = z\n     where z = x\n",
        "f x | x = y where y | x = 1\n    | True = 2\n",
        "f x = case x of\n  A | x -> if | y -> 1\n    | True -> 2\n",
        "f = y\n  where\n    y =\n   1\n"}) {
    const auto result = parser.parse(source, {});
    CHECK(!result.accepted || !result.diagnostics.empty());
  }
  // The value of the only declaration, an equation.
  const auto value = [&](const cursiv::ParseResult& result) {
    const auto* module = as<ast::Module>(result.value);
    const auto* decl = module && module->decls.size() == 1
                           ? as<ast::ValueDecl>(module->decls[0])
                           : nullptr;
    return decl && decl->rhs.size() == 1 ? decl->rhs[0]->value : nullptr;
  };
  const auto sum = [](const cursiv::AstNode* node, std::string_view op) {
    const auto* chain = as<ast::OpChain>(node);
    return chain && chain->ops.size() == 1 && chain->ops[0] == op;
  };
  // `-`, `!` and `$` are operators with no gap on either side.
  for (const std::string op : {"-", "!", "$"}) {
    const std::string source = "f a b = a" + op + "b\n";
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    CHECK(sum(value(result), op));
  }
  // No splice starts with a keyword: the `$` before one is the operator.
  for (const std::string block :
       {"do x", "mdo x", "if x then x else x", "case x of y -> y"}) {
    const std::string source = "f g x = g $" + block + "\n";
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    CHECK(sum(value(result), "$"));
  }
  // A comment before an argument is a blank, not the end of the equation.
  for (const std::string argument : {"$x", "!x", "$(x)"}) {
    const std::string source = "f = a{- c -}" + argument + "\n";
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    CHECK(as<ast::App>(value(result)));
  }
  {
    const auto result = cursiv::test::expectCleanParse(parser, "f !x = x\n");
    const auto* module = as<ast::Module>(result.value);
    const auto* decl = as<ast::ValueDecl>(module->decls.at(0));
    const auto* head = decl ? as<ast::App>(decl->lhs) : nullptr;
    CHECK(head && as<ast::BangPat>(head->arg));
  }
  // A lambda, a `let` and an `if` take all that can follow them.
  {
    const auto lambda =
        cursiv::test::expectCleanParse(parser, "f = \\x -> x + 1\n");
    const auto* node = as<ast::Lambda>(value(lambda));
    CHECK(node && sum(node->body, "+"));
    const auto last =
        cursiv::test::expectCleanParse(parser, "f = a $ \\x -> x + 1\n");
    const auto* chain = as<ast::OpChain>(value(last));
    CHECK(sum(chain, "$") && as<ast::Lambda>(chain->operands.at(0)));
    const auto choice =
        cursiv::test::expectCleanParse(parser, "f = if a then b else c + d\n");
    const auto* branch = as<ast::IfExpr>(value(choice));
    CHECK(branch && sum(branch->elseBranch, "+"));
    const auto local =
        cursiv::test::expectCleanParse(parser, "f = let x = 1 in x + 2\n");
    const auto* let = as<ast::LetExpr>(value(local));
    CHECK(let && sum(let->body, "+"));
  }
  // Tuple sections keep their missing fields; view patterns keep both sides.
  {
    const std::string source = "f (g -> x, ) R{a = k -> w} = [(,y,), h -> z]\n";
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    int views = 0;
    std::vector<std::string> tuples;
    for (const auto* node : result.nodes()) {
      if (const auto* view = as<ast::ViewPat>(node))
        views += view->view && view->pattern;
      if (const auto* tuple = as<ast::TupleExpr>(node)) {
        std::string& holes = tuples.emplace_back();
        for (const auto* item : tuple->items)
          holes += as<ast::MissingExpr>(item) ? '_' : 'x';
      }
    }
    CHECK(views == 3 && tuples == std::vector<std::string>{"x_", "_x_"});
  }
  // Member lists, namespaces, a module warning and a pattern signature.
  {
    const std::string source =
        "module M {-# DEPRECATED \"old\" #-} (pattern P, T(.., (:+))) where { "
        "import N (NonEmpty((:|)), type (++)(..)); pattern P :: Int }\n";
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    const auto* module = as<ast::Module>(result.value);
    REQUIRE(module && module->warning && module->exports.size() == 2 &&
            module->imports.size() == 1 && module->decls.size() == 1);
    CHECK((*module->warning)->kind == "DEPRECATED");
    CHECK(module->exports[0]->nameSpace == "pattern" &&
          module->exports[1]->wildcard &&
          module->exports[1]->subNames.size() == 1);
    const auto& items = module->imports[0]->items;
    CHECK(items.size() == 2 && items[0]->subNames.size() == 1 &&
          items[0]->subNames[0] == "(:|)" && items[1]->nameSpace == "type" &&
          items[1]->name == "(++)" && items[1]->wildcard);
    const auto* signature = as<ast::TypeSigDecl>(module->decls[0]);
    CHECK(signature && signature->isPattern);
  }
  // Type operators, an unpacked field and a `forall` in parentheses.
  {
    const std::string source =
        "data T = !a :+: {-# UNPACK #-} !b | C (forall m. m -> m)\n";
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    int operators = 0, unpacked = 0, foralls = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* type = as<ast::TyApp>(node)) {
        const auto* con =
            type->atoms.size() == 3 ? as<ast::TyCon>(type->atoms[1]) : nullptr;
        operators += con && con->name == ":+:";
      }
      if (const auto* bang = as<ast::TyBang>(node))
        unpacked += bang->marker == "UNPACK" && as<ast::TyBang>(bang->type);
      foralls += as<ast::TyForall>(node) != nullptr;
    }
    CHECK(operators == 1 && unpacked == 1 && foralls == 1);
  }
  // Comprehensions, name quotes, an expression pragma and a bare splice.
  {
    const std::string source =
        "f = {-# HLINT ignore #-} [x|x <- a | y <- b]\n"
        "makeLenses ''T\n";
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    bool pragma = false, comprehension = false, quote = false, splice = false;
    for (const auto* node : result.nodes()) {
      if (const auto* expr = as<ast::PragmaExpr>(node))
        pragma = expr->pragma->kind == "HLINT" && expr->value;
      if (const auto* list = as<ast::ListCompExpr>(node)) {
        const auto* body = as<ast::Var>(list->body);
        comprehension = body && body->name == "x" && list->quals.size() == 1 &&
                        list->parallel.size() == 1;
      }
      if (const auto* name = as<ast::NameQuote>(node))
        quote = name->marker == "''" && name->name == "T";
      if (const auto* decl = as<ast::SpliceDecl>(node))
        splice = as<ast::App>(decl->value) != nullptr;
    }
    CHECK(pragma && comprehension && quote && splice);
  }
  // The declaration of a text that holds one.
  const auto only = [](const cursiv::ParseResult& result) {
    const auto* module = as<ast::Module>(result.value);
    return module && module->decls.size() == 1 ? module->decls[0] : nullptr;
  };
  // The head of an equation is one application or one chain, even where its
  // parts touch.
  for (const std::string head :
       {"f(x)", "f[]", "f (x)y", "f 1(x)", "f{- c -} x", "f R{..}(x)"}) {
    for (const std::string rest : {" = 1\n", "\n  | a = 1\n  | b = 2\n"}) {
      const std::string source = head + rest;
      const auto result =
          cursiv::test::expectCleanParse(parser, source, source);
      const auto* equation = as<ast::ValueDecl>(only(result));
      CHECK(equation && as<ast::App>(equation->lhs));
    }
  }
  for (const std::string op : {"-", "!", "$", "`g`"}) {
    const std::string source = "a" + op + "b = 1\n";
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    const auto* equation = as<ast::ValueDecl>(only(result));
    CHECK(equation && sum(equation->lhs, op));
  }
  // A bare splice is any expression, up to a separator or the end of a block.
  for (const std::string splice :
       {"f(x)", "f <$> g [''T]", "f do\n  x", "f $ do\n  x",
        "f $ \\x -> do\n  y", "let x = 1 in x"}) {
    const auto alone = cursiv::test::expectCleanParse(parser, splice, splice);
    CHECK(as<ast::SpliceDecl>(only(alone)));
    const std::string source = splice + "\ng(y) = 1\n";
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    const auto* module = as<ast::Module>(result.value);
    CHECK(module && module->decls.size() == 2 &&
          as<ast::SpliceDecl>(module->decls[0]) &&
          as<ast::ValueDecl>(module->decls[1]));
  }
  cursiv::test::expectCleanParse(parser, "module M where\n  f x");
  // GHC refuses these.
  for (const auto source :
       {"f = (a -> )\n", "f = [1,,2]\n", "f x = y -> z\n",
        "module M (T(..,)) where\n", "module M (pattern x) where\n",
        "import N (T(..,P))\n", "import N (T(P,..))\n", "import N (type x)\n",
        "pattern p :: Int\n", "f :: (forall a.)\n",
        "f = {-# INLINABLE f #-} x\n", "f = {-# SPECIALIZE f #-} x\n",
        "f = {-# UNPACK #-} x\n", "f = {-# SOURCE #-} x\n",
        "s = \"\u2028\"\n"}) {
    const auto result = parser.parse(source, {});
    CHECK(!result.accepted || !result.diagnostics.empty());
  }
  // A line that starts with `#!` is a comment.
  {
    const std::string source =
        "#!/usr/bin/env nix-shell\n"
        "#!nix-shell -i runhaskell\n"
        "{-# LANGUAGE CPP #-}\n"
        "f = a #! b\n"
        "#! x\n"
        "g = f\n";
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    const auto* module = as<ast::Module>(result.value);
    CHECK(module && module->hashbang == "#!/usr/bin/env nix-shell" &&
          module->pragmas.size() == 1 && module->decls.size() == 2);
  }
  // A file may start with an indented brace, and a string holds a no-break
  // space.
  cursiv::test::expectCleanParse(parser, " { x = \"a\u00a0b\" }\n");
}
}  // namespace port_audit_cases
