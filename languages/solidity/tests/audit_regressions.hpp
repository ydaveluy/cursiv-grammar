#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "solidity/ast.hpp"
#include "solidity/generated/Solidity/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = solidity::generated::Solidity::createParser();

  namespace ast = solidity::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser,
      "contract C { function f() public { (uint a,,uint b) = g(); } }");

  auto* u = as<ast::SourceUnit>(r.value);
  auto* c = u && !u->items.empty() ? as<ast::ContractDefinition>(u->items[0])
                                   : nullptr;
  auto* f =
      c && !c->body.empty() ? as<ast::FunctionDefinition>(c->body[0]) : nullptr;
  auto* d = f && f->body && !as<ast::Block>(f->body)->statements.empty()
                ? as<ast::VariableDeclarationStatement>(
                      as<ast::Block>(f->body)->statements[0])
                : nullptr;
  CHECK(d && d->tuple.size() == 3 && d->tuple[0]->name == "a" &&
        d->tuple[1]->type == nullptr && d->tuple[2]->name == "b");
}
}  // namespace audit_regressions
