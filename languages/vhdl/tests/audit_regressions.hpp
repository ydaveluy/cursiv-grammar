#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "vhdl/ast.hpp"
#include "vhdl/generated/Vhdl/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = vhdl::generated::Vhdl::createParser();

  namespace ast = vhdl::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser, "package p is constant x : integer := -2 ** 2; end package p;");

  auto* d = as<ast::DesignFile>(r.value);
  auto* u = d && !d->units.empty() ? as<ast::DesignUnit>(d->units[0]) : nullptr;
  auto* p = u ? as<ast::PackageDecl>(u->unit) : nullptr;
  auto* c = p && !p->decls.empty() ? as<ast::ObjectDecl>(p->decls[0]) : nullptr;
  auto* neg = c ? as<ast::UnaryExpr>(c->defaultValue) : nullptr;
  CHECK(neg && neg->op == "-" && as<ast::BinaryExpr>(neg->operand) &&
        as<ast::BinaryExpr>(neg->operand)->op == "**");
}
}  // namespace audit_regressions
