#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "vb6/ast.hpp"
#include "vb6/generated/Vb6/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = vb6::generated::Vb6::createParser();

  namespace ast = vb6::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser, "Sub Test()\nx = 2 ^ 3 ^ 2\ny = -2 ^ 2\nz = 2 ^ -2\nEnd Sub\n");

  auto* m = as<ast::Module>(r.value);
  auto* p = m && !m->body.empty() ? as<ast::Procedure>(m->body[0]) : nullptr;
  auto* st = p && !p->body.empty() ? as<ast::LetStmt>(p->body[0]) : nullptr;
  auto* b = st ? as<ast::BinaryExpr>(st->value) : nullptr;
  CHECK(b && b->op == "^" && as<ast::BinaryExpr>(b->left) &&
        as<ast::BinaryExpr>(b->left)->op == "^");
  auto typed = cursiv::test::expectCleanParse(
      *parser, "Function F%()\nF = 1E-3 + 1.\nEnd Function\n");

  auto* tm = as<ast::Module>(typed.value);
  auto* tf =
      tm && !tm->body.empty() ? as<ast::Procedure>(tm->body[0]) : nullptr;
  CHECK(tf && tf->typeChar && *tf->typeChar == "%");
}
}  // namespace audit_regressions
