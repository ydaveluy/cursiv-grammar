#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "upnp/ast.hpp"
#include "upnp/generated/Upnp/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = upnp::generated::Upnp::createParser();

  namespace ast = upnp::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser,
      "dc:title = \"a\" or dc:title = \"b\" and dc:title "
      "doesNotContain \"2001: A Space Odyssey\"");

  auto* d = as<ast::SearchCrit>(r.value);
  auto* o = d ? as<ast::BinaryExpr>(d->expr) : nullptr;
  CHECK(o && o->op == ast::LogOp::or_ && as<ast::BinaryExpr>(o->right) &&
        as<ast::BinaryExpr>(o->right)->op == ast::LogOp::and_);
}
}  // namespace audit_regressions
