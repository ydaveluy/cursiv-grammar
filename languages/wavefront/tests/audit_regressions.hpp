#pragma once
#include <string>

#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "wavefront/ast.hpp"
#include "wavefront/generated/Wavefront/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = wavefront::generated::Wavefront::createParser();

  namespace ast = wavefront::ast;
  cursiv::test::expectCleanParse(
      *parser, "v +1e-3 .5 1.\nmtllib materials/a.mtl b.mtl\n");
}
}  // namespace audit_regressions
