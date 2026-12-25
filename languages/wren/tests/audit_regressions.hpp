#pragma once
#include <string>

#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "wren/ast.hpp"
#include "wren/generated/Wren/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = wren::generated::Wren::createParser();

  namespace ast = wren::ast;
  cursiv::test::expectCleanParse(
      *parser, "System.print(\"value %(foo(\"nested\")) tail\")\n");
}
}  // namespace audit_regressions
