#pragma once
#include <string>

#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "stl/ast.hpp"
#include "stl/generated/Stl/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = stl::generated::Stl::createParser();

  namespace ast = stl::ast;
  cursiv::test::expectCleanParse(
      *parser,
      "solid x\nfacet normal 0 0 -1\nouter loop\nvertex -1 0 0\nvertex 1 0 "
      "0\nvertex 0 1 0\nendloop\nendfacet\nendsolid x\n");
}
}  // namespace audit_regressions
