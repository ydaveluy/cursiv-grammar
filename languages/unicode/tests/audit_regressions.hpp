#pragma once
#include <string>

#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "graphemes/ast.hpp"
#include "graphemes/generated/Graphemes/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = graphemes::generated::Graphemes::createParser();

  namespace ast = graphemes::ast;
  cursiv::test::expectCleanParse(*parser, "́");
}
}  // namespace audit_regressions
