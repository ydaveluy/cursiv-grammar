#pragma once
#include <string>

#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "smtlibv2/ast.hpp"
#include "smtlibv2/generated/Smtlibv2/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = smtlibv2::generated::Smtlibv2::createParser();

  namespace ast = smtlibv2::ast;
  cursiv::test::expectCleanParse(*parser, "(assert (= #b1 #x1)) (echo \"\")");
}
}  // namespace audit_regressions
