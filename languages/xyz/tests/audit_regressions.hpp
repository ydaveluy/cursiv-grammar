#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "xyz/ast.hpp"
#include "xyz/generated/Xyz/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = xyz::generated::Xyz::createParser();

  namespace ast = xyz::ast;
  auto r = cursiv::test::expectCleanParse(*parser, "1\n\nH 1e-3 +.5 1.\n");

  auto* d = as<ast::Document>(r.value);
  CHECK(d && d->frames.size() == 1 && d->frames[0]->description.empty() &&
        d->frames[0]->atoms.size() == 1 && d->frames[0]->atoms[0]->x == 0.001 &&
        d->frames[0]->atoms[0]->y == 0.5);
}
}  // namespace audit_regressions
