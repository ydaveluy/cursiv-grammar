#pragma once
#include <string>

#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "xpath/ast.hpp"
#include "xpath/generated/Xpath/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = xpath::generated::Xpath::createParser();

  namespace ast = xpath::ast;
  cursiv::test::expectCleanParse(*parser, "é");
}
}  // namespace audit_regressions
