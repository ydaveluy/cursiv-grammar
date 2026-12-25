#pragma once
#include <string>

#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "wkt/ast.hpp"
#include "wkt/generated/Wkt/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = wkt::generated::Wkt::createParser();

  namespace ast = wkt::ast;
  cursiv::test::expectCleanParse(*parser, "POINT (+1 .5)");
}
}  // namespace audit_regressions
