#pragma once
#include <cstdio>
#include <string>

#include "cursiv/parser/Parser.hpp"
#include "vb6/ast.hpp"
#include "vb6/generated/Vb6/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline bool run() {
  auto parser = vb6::generated::Vb6::createParser();
  bool ok = true;
  auto check = [&](bool value, const char* message) {
    if (!value) {
      std::fprintf(stderr, "audit regression: %s\n", message);
      ok = false;
    }
  };
  namespace ast = vb6::ast;
  auto r = parser->parse(
      "Sub Test()\nx = 2 ^ 3 ^ 2\ny = -2 ^ 2\nz = 2 ^ -2\nEnd Sub\n",
      cursiv::kNoCancel);
  check(r.accepted && !r.cst().recovered(), "power and signed operands");
  auto* m = as<ast::Module>(r.value);
  auto* p = m && !m->body.empty() ? as<ast::Procedure>(m->body[0]) : nullptr;
  auto* st = p && !p->body.empty() ? as<ast::LetStmt>(p->body[0]) : nullptr;
  auto* b = st ? as<ast::BinaryExpr>(st->value) : nullptr;
  check(b && b->op == "^" && as<ast::BinaryExpr>(b->left) &&
            as<ast::BinaryExpr>(b->left)->op == "^",
        "exponentiation is left associative");
  auto typed = parser->parse("Function F%()\nF = 1E-3 + 1.\nEnd Function\n",
                             cursiv::kNoCancel);
  check(typed.accepted && !typed.cst().recovered(),
        "scientific literal, trailing dot, typed function");
  auto* tm = as<ast::Module>(typed.value);
  auto* tf =
      tm && !tm->body.empty() ? as<ast::Procedure>(tm->body[0]) : nullptr;
  check(tf && tf->typeChar && *tf->typeChar == "%",
        "function type suffix retained");
  return ok;
}
}  // namespace audit_regressions
