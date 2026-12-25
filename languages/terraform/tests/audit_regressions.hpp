#pragma once
#include <string>

#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "terraform/ast.hpp"
#include "terraform/generated/Terraform/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = terraform::generated::Terraform::createParser();

  namespace ast = terraform::ast;
  cursiv::test::expectCleanParse(
      *parser,
      "locals { a = [for k, v in xs : v if v > 0] b = {for "
      "k, v in xs : k => v... if v > 0} }");
}
}  // namespace audit_regressions
