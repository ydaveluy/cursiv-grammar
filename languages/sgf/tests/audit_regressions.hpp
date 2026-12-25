#pragma once
#include <string>

#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "sgf/ast.hpp"
#include "sgf/generated/Sgf/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = sgf::generated::Sgf::createParser();

  namespace ast = sgf::ast;
  cursiv::test::expectCleanParse(*parser, "(;A[hello])");
}
}  // namespace audit_regressions
