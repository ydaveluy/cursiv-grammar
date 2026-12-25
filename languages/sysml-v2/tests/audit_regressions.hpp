#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "sysmlv2/ast.hpp"
#include "sysmlv2/generated/SysmlV2/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = sysmlv2::generated::SysmlV2::createParser();

  namespace ast = sysmlv2::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser,
      "send s to r; connect end a : Node to end b : Node; transition t first "
      "s1 accept e : Signal if ready then s2; first x then y;");

  auto* d = as<ast::RootNamespace>(r.value);
  auto* e = d && d->members.size() > 1 ? d->members[1] : nullptr;
  CHECK(e && e->kind == "connect" && e->connectorEnds.size() == 2 &&
        e->connectorEnds[0]->isEnd && e->connectorEnds[0]->specs.size() == 1 &&
        e->connectorEnds[1]->name == "b");
  auto* t = d && d->members.size() > 2 ? d->members[2] : nullptr;
  CHECK(t && t->clauses.size() == 4 && t->clauses[1]->kind == "accept" &&
        t->clauses[1]->endpoint->specs.size() == 1 &&
        t->clauses[2]->expression);
}
}  // namespace audit_regressions
