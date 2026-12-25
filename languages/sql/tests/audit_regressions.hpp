#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "sqlite/ast.hpp"
#include "sqlite/generated/Sqlite/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = sqlite::generated::Sqlite::createParser();

  namespace ast = sqlite::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser, "SELECT 9007199254740993 LIMIT 5, 10;");

  auto* f = as<ast::Script>(r.value);
  if (f && !f->statements.empty()) {
    auto* s = as<ast::Select>(f->statements[0]->statement);
    CHECK(s && as<ast::NumberLit>(s->offset) &&
          as<ast::NumberLit>(s->offset)->value == "5" &&
          as<ast::NumberLit>(s->limit) &&
          as<ast::NumberLit>(s->limit)->value == "10");
    CHECK(s && !s->parts.empty() && !s->parts[0]->core->columns.empty() &&
          as<ast::NumberLit>(s->parts[0]->core->columns[0]->value)->value ==
              "9007199254740993");
  } else
    CHECK(!"SQL script");
}
}  // namespace audit_regressions
