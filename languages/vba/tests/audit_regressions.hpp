#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "vba/ast.hpp"
#include "vba/generated/Vba/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = vba::generated::Vba::createParser();

  namespace ast = vba::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser, "Sub Test()\nx = 2 ^ 3 ^ 2\ny = -2 ^ 2\nz = 2 ^ -2\nEnd Sub\n");

  auto* m = as<ast::Module>(r.value);
  auto* p = m && !m->body.empty() ? as<ast::Procedure>(m->body[0]) : nullptr;
  auto* st = p && !p->body.empty() ? as<ast::AssignStmt>(p->body[0]) : nullptr;
  auto* b = st ? as<ast::BinaryExpr>(st->value) : nullptr;
  CHECK(b && b->op == "^" && as<ast::BinaryExpr>(b->left) &&
        as<ast::BinaryExpr>(b->left)->op == "^");
}
}  // namespace audit_regressions
