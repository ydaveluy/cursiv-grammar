#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "stellaris/ast.hpp"
#include "stellaris/generated/Stellaris/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = stellaris::generated::Stellaris::createParser();

  namespace ast = stellaris::ast;
  auto r = cursiv::test::expectCleanParse(*parser, "x = -0.5\ny = 1.25");

  auto* d = as<ast::Document>(r.value);
  CHECK(d && d->items.size() == 2);
  if (d && d->items.size() == 2) {
    const auto* first = cursiv::ast_cast<ast::KeyValue>(d->items[0]);
    const auto* scalar =
        first ? cursiv::ast_cast<ast::Scalar>(first->value) : nullptr;
    CHECK(scalar && scalar->text == "-0.5" && !scalar->quoted);
  }
}
}  // namespace audit_regressions
