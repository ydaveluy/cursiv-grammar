#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "zig/ast.hpp"
#include "zig/generated/Zig/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = zig::generated::Zig::createParser();

  namespace ast = zig::ast;
  auto r = cursiv::test::expectCleanParse(*parser, "//\nconst x = 1;\n");

  auto* d = as<ast::ContainerMembers>(r.value);
  CHECK(d && d->members.size() == 1);
}
}  // namespace audit_regressions
