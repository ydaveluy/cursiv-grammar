#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "modelica/ast.hpp"

namespace modelica_native {
inline void run(const cursiv::Parser& parser) {
  using namespace modelica::ast;
  const std::string source = R"MO(model M
import A . {B,C};
import D . *;
Real 'a b"c' = .5;
Real '';
Real 'if';
equation
x = a[1].f();
a[1].f();
y = pure(f());
algorithm
x := -a*b + c;
end M;)MO";
  const auto result = cursiv::test::expectCleanParse(parser, source);

  bool quoted = false, empty = false, keyword = false, decimal = false;
  bool indexedExpr = false, indexedEq = false, pure = false, sign = false;
  bool selective = false, wildcard = false;
  for (const auto* node : result.nodes()) {
    if (const auto* n = cursiv::ast_cast<ComponentDecl>(node)) {
      quoted = quoted || n->name == "'a b\"c'";
      empty = empty || n->name == "''";
      keyword = keyword || n->name == "'if'";
    }
    if (const auto* n = cursiv::ast_cast<NumberLit>(node))
      decimal = decimal || n->value == .5;
    const auto indexed = [](const ComponentRef* ref) {
      return ref && ref->parts.size() == 2 && ref->parts[0]->name == "a" &&
             ref->parts[0]->subscripts.size() == 1 &&
             ref->parts[1]->name == "f";
    };
    if (const auto* n = cursiv::ast_cast<CallExpr>(node)) {
      indexedExpr = indexedExpr || indexed(n->callee);
      pure = pure || (n->callee && n->callee->parts.size() == 1 &&
                      n->callee->parts[0]->name == "pure");
    }
    if (const auto* n = cursiv::ast_cast<CallEquation>(node))
      indexedEq = indexedEq || indexed(n->callee);
    if (const auto* n = cursiv::ast_cast<AssignStmt>(node)) {
      const auto* sum = cursiv::ast_cast<BinaryExpr>(n->value);
      const auto* unary =
          sum ? cursiv::ast_cast<UnaryExpr>(sum->left) : nullptr;
      sign = sign || (sum && sum->op == "+" && unary && unary->op == "-" &&
                      cursiv::ast_cast<BinaryExpr>(unary->operand));
    }
    if (const auto* n = cursiv::ast_cast<ImportClause>(node)) {
      selective = selective || n->selective.size() == 2;
      wildcard = wildcard || n->wildcard;
    }
  }
  REQUIRE(quoted);
  REQUIRE(empty);
  REQUIRE(keyword);
  REQUIRE(decimal);
  REQUIRE(indexedExpr);
  REQUIRE(indexedEq);
  REQUIRE(pure);
  REQUIRE(sign);
  REQUIRE(selective);
  REQUIRE(wildcard);
  for (const auto* source :
       {"model if end if;", "model M algorithm x:=a+-b; end M;",
        "model M Real x[1]={a=1}; end M;",
        "model M equation x=f(1,2 for i in 1:3); end M;",
        "model M equation x=f(function A() for i in 1:3); end M;",
        "within A; within B; model M end M;"}) {
    const auto parsed = parser.parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
}
}  // namespace modelica_native
